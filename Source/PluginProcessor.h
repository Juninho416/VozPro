#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class VozProProcessor : public juce::AudioProcessor
{
public:
    VozProProcessor();
    ~VozProProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VozPro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };
    static const std::vector<Preset>& presets();
    juce::AudioProcessorValueTreeState apvts;

    // Medidores lidos pela interface
    std::atomic<float> inLevelDb { -100.0f }, outLevelDb { -100.0f }, deessGRDb { 0.0f };

private:
    using Filter  = juce::dsp::IIR::Filter<float>;
    using Coeffs  = juce::dsp::IIR::Coefficients<float>;
    using Stereo  = juce::dsp::ProcessorDuplicator<Filter, Coeffs>;

    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    void updateParameters();
    void processDeEsser (juce::AudioBuffer<float>&);
    void processSaturation (juce::AudioBuffer<float>&);
    void processDelay (juce::AudioBuffer<float>&);

    double sr = 44100.0;
    int currentProgram = 0;

    juce::dsp::Gain<float> inGain, makeup, outGain;
    Stereo hpf, warmth, presence, air;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 1 };
    float dlLp[2] { 0.0f, 0.0f };

    // De-esser (banda lateral por canal, detecção ligada entre canais)
    Filter deessFilter[2];
    float deessEnv = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozProProcessor)
};
