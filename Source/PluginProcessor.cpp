#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout VozProProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto add = [&p] (const String& id, const char* name, NormalisableRange<float> range,
                     float def, const String& unit)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, String::fromUTF8 (name), range, def,
            AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto lin  = [] (float lo, float hi, float step = 0.1f) { return NormalisableRange<float> (lo, hi, step); };
    auto skew = [] (float lo, float hi) { return NormalisableRange<float> (lo, hi, 1.0f, 0.35f); };

    // Entrada e filtro
    add ("inGain",   "Ganho Entrada",  lin (-24.f, 24.f),   0.f,    "dB");
    add ("hpf",      "Passa-Altas",    skew (20.f, 400.f),  80.f,   "Hz");
    // EQ
    add ("warmth",   "Calor 200Hz",    lin (-12.f, 12.f),   0.f,    "dB");
    add ("presence", "Presença 3.5k",  lin (-12.f, 12.f),   2.f,    "dB");
    add ("air",      "Brilho 10k",     lin (-12.f, 12.f),   2.f,    "dB");
    // De-esser
    add ("deessFreq","De-Esser Freq",  skew (3000.f, 12000.f), 6500.f, "Hz");
    add ("deessThr", "De-Esser Limiar",lin (-60.f, 0.f),    -30.f,  "dB");
    // Compressor
    add ("compThr",  "Comp Limiar",    lin (-60.f, 0.f),    -18.f,  "dB");
    add ("compRatio","Comp Razão",     lin (1.f, 20.f),     3.f,    ":1");
    add ("compAtk",  "Comp Ataque",    skew (0.5f, 100.f),  8.f,    "ms");
    add ("compRel",  "Comp Release",   skew (10.f, 1000.f), 120.f,  "ms");
    add ("makeup",   "Make-up",        lin (0.f, 24.f),     4.f,    "dB");
    // Saturação
    add ("drive",    "Saturação",      lin (0.f, 1.f, 0.01f), 0.f,  "");
    // Reverb
    add ("revSize",  "Reverb Tamanho", lin (0.f, 1.f, 0.01f), 0.4f, "");
    add ("revMix",   "Reverb Mix",     lin (0.f, 1.f, 0.01f), 0.1f, "");
    // Delay
    add ("delayTime","Delay Tempo",    skew (10.f, 1000.f), 250.f,  "ms");
    add ("delayFb",  "Delay Feedback", lin (0.f, 0.9f, 0.01f), 0.3f, "");
    add ("delayMix", "Delay Mix",      lin (0.f, 1.f, 0.01f), 0.2f, "");
    // Saída
    add ("outGain",  "Ganho Saída",    lin (-24.f, 12.f),   0.f,    "dB");

    return { p.begin(), p.end() };
}

VozProProcessor::VozProProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool VozProProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == l.getMainInputChannelSet();
}

void VozProProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate,
                                  (juce::uint32) samplesPerBlock,
                                  (juce::uint32) getTotalNumOutputChannels() };

    for (auto* g : { &inGain, &makeup, &outGain })
    {
        g->prepare (spec);
        g->setRampDurationSeconds (0.03);
    }

    for (auto* f : { &hpf, &warmth, &presence, &air })
    {
        f->state = new Coeffs (*Coeffs::makeAllPass (sampleRate, 1000.0f));
        f->prepare (spec);
    }

    compressor.prepare (spec);
    reverb.prepare (spec);
    reverb.reset();

    delayLine.prepare (spec);
    delayLine.setMaximumDelayInSamples ((int) (sampleRate * 1.1));
    delayLine.reset();
    dlLp[0] = dlLp[1] = 0.0f;

    for (auto& f : deessFilter)
    {
        f.coefficients = Coeffs::makeHighPass (sampleRate, 6500.0f);
        f.reset();
    }
    deessEnv = 0.0f;

    updateParameters();
}

void VozProProcessor::updateParameters()
{
    inGain.setGainDecibels  (get ("inGain"));
    makeup.setGainDecibels  (get ("makeup"));
    outGain.setGainDecibels (get ("outGain"));

    *hpf.state      = *Coeffs::makeHighPass  (sr, get ("hpf"), 0.707f);
    *warmth.state   = *Coeffs::makeLowShelf  (sr, 200.0f,   0.7f, juce::Decibels::decibelsToGain (get ("warmth")));
    *presence.state = *Coeffs::makePeakFilter(sr, 3500.0f,  0.9f, juce::Decibels::decibelsToGain (get ("presence")));
    *air.state      = *Coeffs::makeHighShelf (sr, 10000.0f, 0.7f, juce::Decibels::decibelsToGain (get ("air")));

    compressor.setThreshold (get ("compThr"));
    compressor.setRatio     (get ("compRatio"));
    compressor.setAttack    (get ("compAtk"));
    compressor.setRelease   (get ("compRel"));

    const float mix = get ("revMix");
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize   = get ("revSize");
    rp.damping    = 0.5f;
    rp.width      = 1.0f;
    rp.wetLevel   = mix * 0.6f;
    rp.dryLevel   = 1.0f - mix * 0.5f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const auto deessCoeffs = Coeffs::makeHighPass (sr, get ("deessFreq"), 0.707f);
    for (auto& f : deessFilter)
        *f.coefficients = *deessCoeffs;
}

void VozProProcessor::processDeEsser (juce::AudioBuffer<float>& buffer)
{
    const float thr    = get ("deessThr");
    if (thr >= -0.01f) { deessGRDb = 0.0f; return; } // desligado

    const int numCh = juce::jmin (2, buffer.getNumChannels());
    const int n     = buffer.getNumSamples();
    constexpr float ratio = 4.0f;
    float maxRed = 0.0f;
    const float atk = std::exp (-1.0f / (0.001f * (float) sr));  // 1 ms
    const float rel = std::exp (-1.0f / (0.060f * (float) sr));  // 60 ms

    for (int i = 0; i < n; ++i)
    {
        float band[2] = { 0.f, 0.f };
        float peak = 0.f;

        for (int c = 0; c < numCh; ++c)
        {
            band[c] = deessFilter[c].processSample (buffer.getSample (c, i));
            peak = juce::jmax (peak, std::abs (band[c]));
        }

        const float coeff = peak > deessEnv ? atk : rel;
        deessEnv = peak + coeff * (deessEnv - peak);

        const float envDb = juce::Decibels::gainToDecibels (deessEnv + 1.0e-9f);
        const float over  = juce::jmax (0.0f, envDb - thr);
        const float gr    = juce::Decibels::decibelsToGain (-over * (1.0f - 1.0f / ratio));
        maxRed = juce::jmax (maxRed, over * (1.0f - 1.0f / ratio));

        // Reduz apenas a banda de sibilância: saída = original - banda * (1 - ganho)
        for (int c = 0; c < numCh; ++c)
            buffer.setSample (c, i, buffer.getSample (c, i) - band[c] * (1.0f - gr));
    }
    deessGRDb = maxRed;
}

void VozProProcessor::processSaturation (juce::AudioBuffer<float>& buffer)
{
    const float drive = get ("drive");
    if (drive < 0.001f) return;

    const float k    = 1.0f + drive * 5.0f;
    const float norm = 1.0f / std::sqrt (k);

    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float wet = std::tanh (k * d[i]) * norm;
            d[i] = d[i] + (wet - d[i]) * drive;
        }
    }
}

void VozProProcessor::processDelay (juce::AudioBuffer<float>& buffer)
{
    const float mix = get ("delayMix");
    if (mix < 0.001f) return;

    const float delaySamples = juce::jlimit (1.0f, (float) sr, get ("delayTime") * 0.001f * (float) sr);
    const float fb = get ("delayFb");
    const float lpCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 4500.0f / (float) sr);
    const int numCh = juce::jmin (2, buffer.getNumChannels());

    for (int c = 0; c < numCh; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float delayed = delayLine.popSample (c, delaySamples, true);
            dlLp[c] += lpCoeff * (delayed - dlLp[c]);   // repetições mais escuras
            delayLine.pushSample (c, d[i] + dlLp[c] * fb);
            d[i] += dlLp[c] * mix * 0.8f;
        }
    }
}

void VozProProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    updateParameters();

    auto peakDb = [&buffer]
    {
        float m = 0.0f;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            m = juce::jmax (m, buffer.getMagnitude (c, 0, buffer.getNumSamples()));
        return juce::Decibels::gainToDecibels (m, -100.0f);
    };
    inLevelDb = peakDb();

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    inGain.process (ctx);
    hpf.process (ctx);
    warmth.process (ctx);
    presence.process (ctx);
    air.process (ctx);
    processDeEsser (buffer);
    compressor.process (ctx);
    makeup.process (ctx);
    processSaturation (buffer);
    processDelay (buffer);
    reverb.process (ctx);
    outGain.process (ctx);
    outLevelDb = peakDb();
}

juce::AudioProcessorEditor* VozProProcessor::createEditor()
{
    return new VozProEditor (*this);
}

const std::vector<VozProProcessor::Preset>& VozProProcessor::presets()
{
    static const std::vector<Preset> list = {
        { "Padrão", {} },
        { "Voz masculina", { { "hpf", 80.f }, { "warmth", 1.f }, { "presence", 3.f }, { "air", 2.f },
                             { "deessFreq", 6000.f }, { "deessThr", -30.f }, { "compThr", -20.f },
                             { "compRatio", 3.5f }, { "compAtk", 10.f }, { "compRel", 120.f },
                             { "makeup", 5.f }, { "drive", 0.1f }, { "revSize", 0.3f },
                             { "revMix", 0.08f }, { "delayMix", 0.f } } },
        { "Voz feminina", { { "hpf", 110.f }, { "warmth", -1.f }, { "presence", 2.f }, { "air", 3.f },
                            { "deessFreq", 7500.f }, { "deessThr", -34.f }, { "compThr", -18.f },
                            { "compRatio", 3.f }, { "compAtk", 8.f }, { "compRel", 100.f },
                            { "makeup", 4.f }, { "drive", 0.05f }, { "revSize", 0.4f },
                            { "revMix", 0.12f }, { "delayTime", 300.f }, { "delayMix", 0.1f } } },
        { "Podcast", { { "hpf", 100.f }, { "warmth", 2.f }, { "presence", 4.f }, { "air", 1.f },
                       { "deessThr", -32.f }, { "compThr", -24.f }, { "compRatio", 4.f },
                       { "compAtk", 5.f }, { "compRel", 150.f }, { "makeup", 6.f },
                       { "drive", 0.15f }, { "revMix", 0.f }, { "delayMix", 0.f } } },
        { "Rádio / locução", { { "hpf", 90.f }, { "warmth", 3.f }, { "presence", 5.f }, { "air", 2.f },
                               { "deessThr", -35.f }, { "compThr", -26.f }, { "compRatio", 6.f },
                               { "compAtk", 3.f }, { "compRel", 80.f }, { "makeup", 8.f },
                               { "drive", 0.25f }, { "revMix", 0.f }, { "delayMix", 0.f } } },
        { "Eco", { { "delayTime", 375.f }, { "delayFb", 0.4f }, { "delayMix", 0.3f }, { "revMix", 0.15f } } },
    };
    return list;
}

int VozProProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String VozProProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        return juce::String::fromUTF8 (presets()[(size_t) index].name);
    return {};
}

void VozProProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms())) return;
    currentProgram = index;

    // 1) volta tudo ao padrão   2) aplica os valores do preset
    for (auto* prm : getParameters())
        prm->setValueNotifyingHost (prm->getDefaultValue());

    for (auto& [id, value] : presets()[(size_t) index].values)
        if (auto* r = apvts.getParameter (id))
            r->setValueNotifyingHost (r->convertTo0to1 (value));
}

void VozProProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VozProProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VozProProcessor();
}
