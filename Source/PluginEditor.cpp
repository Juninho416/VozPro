#include "PluginEditor.h"

static juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

//==============================================================================
VozLookAndFeel::VozLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId,       juce::Colour (0xff12324a));
    setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId,               juce::Colour (0xff2b4a63));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xffe6f4fc));
    setColour (juce::ComboBox::textColourId,       juce::Colour (0xff0d2b43));
    setColour (juce::ComboBox::outlineColourId,    juce::Colour (0xff8fc0de));
    setColour (juce::ComboBox::arrowColourId,      juce::Colour (0xff0d2b43));
    setColour (juce::PopupMenu::backgroundColourId,            juce::Colour (0xffe6f4fc));
    setColour (juce::PopupMenu::textColourId,                  juce::Colour (0xff0d2b43));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xffbfe3f7));
    setColour (juce::PopupMenu::highlightedTextColourId,       juce::Colour (0xff0d2b43));
}

void VozLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                       float pos, float startAngle, float endAngle,
                                       juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float r      = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto  c      = bounds.getCentre();
    const float arcR   = r - 3.0f;
    const float bodyR  = r - 9.0f;
    const float angle  = startAngle + pos * (endAngle - startAngle);
    const auto  accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Trilho
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff2b4a63));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Valor
    juce::Path val;
    val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, angle, true);
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Corpo do knob
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff434b5b), c.x, c.y - bodyR,
                                             juce::Colour (0xff1b1f27), c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (juce::Colour (0xff12151b));
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // Ponteiro
    juce::Path p;
    p.addRoundedRectangle (-1.5f, -bodyR + 4.0f, 3.0f, bodyR * 0.45f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

//==============================================================================
MeterBar::MeterBar (const char* name, float minValue, float maxValue,
                    juce::Colour c, const juce::String& unitSuffix)
    : title (U (name)), suffix (unitSuffix), lo (minValue), hi (maxValue),
      level (minValue), colour (c)
{
}

void MeterBar::setLevel (float v)
{
    v = juce::jlimit (lo, hi, v);
    level = juce::jmax (v, level - (hi - lo) * 0.03f);   // queda suave
    repaint();
}

void MeterBar::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setFont (juce::FontOptions (11.0f));
    g.setColour (juce::Colour (0xff2b4a63));
    g.drawText (title, b.removeFromLeft (66.0f), juce::Justification::centredLeft);
    g.drawText (juce::String (level, 1) + suffix, b.removeFromRight (58.0f), juce::Justification::centredRight);

    auto bar = b.reduced (0.0f, 5.0f);
    g.setColour (juce::Colour (0xff1d3a52));
    g.fillRoundedRectangle (bar, 3.0f);

    const float frac = (level - lo) / (hi - lo);
    g.setColour ((hi <= 0.0f && level > -3.0f) ? juce::Colour (0xffe5484d) : colour);
    g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * frac), 3.0f);
}

//==============================================================================
VozProEditor::VozProEditor (VozProProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);

    addSection ("ENTRADA",    0xff6fdc8c, { { "inGain", "Ganho" }, { "hpf", "Passa-altas" } });
    addSection ("EQ",         0xffffd84d, { { "warmth", "Calor" }, { "presence", "Presença" }, { "air", "Brilho" } });
    addSection ("DE-ESSER",   0xffc3a6ff, { { "deessFreq", "Frequência" }, { "deessThr", "Limiar" } });
    addSection ("COMPRESSOR", 0xffffd84d, { { "compThr", "Limiar" }, { "compRatio", "Razão" },
                                            { "compAtk", "Ataque" }, { "compRel", "Release" },
                                            { "makeup", "Make-up" } });
    addSection ("SATURAÇÃO",  0xff6fdc8c, { { "drive", "Drive" } });
    addSection ("DELAY",      0xffc3a6ff, { { "delayTime", "Tempo" }, { "delayFb", "Feedback" }, { "delayMix", "Mix" } });
    addSection ("REVERB",     0xff6fdc8c, { { "revSize", "Tamanho" }, { "revMix", "Mix" } });
    addSection ("SAÍDA",      0xffffd84d, { { "outGain", "Volume" } });

    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (grMeter);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { processor.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    setSize (780, 560);
    startTimerHz (30);
}

VozProEditor::~VozProEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VozProEditor::addSection (const char* title, juce::uint32 colourValue,
                               std::vector<std::pair<const char*, const char*>> params)
{
    Section s;
    s.title  = U (title);
    s.colour = juce::Colour (colourValue);

    for (auto& [id, text] : params)
    {
        auto k = std::make_unique<Knob>();

        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, s.colour);

        k->label.setText (U (text), juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (juce::Font (juce::FontOptions (12.0f)));

        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, id, k->slider);

        // Texto do valor com unidade (ex.: "-18.0 dB", "3.00:1")
        const juce::String unit = processor.apvts.getParameter (id)->getLabel();
        k->slider.textFromValueFunction = [unit] (double v)
        {
            const int d = std::abs (v) >= 100.0 ? 0 : (std::abs (v) >= 10.0 ? 1 : 2);
            const juce::String suffix = unit.isEmpty() ? juce::String()
                                                       : (unit == ":1" ? unit : " " + unit);
            return juce::String (v, d) + suffix;
        };
        k->slider.updateText();

        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);

        s.knobIdx.push_back (knobs.size());
        knobs.push_back (std::move (k));
    }
    sections.push_back (std::move (s));
}

void VozProEditor::timerCallback()
{
    inMeter.setLevel  (processor.inLevelDb.load());
    outMeter.setLevel (processor.outLevelDb.load());
    grMeter.setLevel  (processor.deessGRDb.load());
}

void VozProEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd6eefc), 0.0f, 0.0f,
                                             juce::Colour (0xffa9d6f0), 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (juce::Colour (0xff0d2b43));
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText ("VozPro", 18, 10, 300, 34, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff3d6785));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("CHANNEL STRIP VOCAL", 20, 42, 300, 16, juce::Justification::centredLeft);

    for (auto& s : sections)
    {
        auto b = s.bounds.toFloat();
        g.setColour (juce::Colour (0xffe6f4fc));
        g.fillRoundedRectangle (b, 10.0f);
        g.setColour (juce::Colour (0xff8fc0de));
        g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);

        g.setColour (s.colour);
        g.fillRoundedRectangle (b.getX() + 12.0f, b.getY() + 9.0f, 3.0f, 12.0f, 1.5f);
        g.setColour (juce::Colour (0xff0d2b43));
        g.drawRoundedRectangle (b.getX() + 12.0f, b.getY() + 9.0f, 3.0f, 12.0f, 1.5f, 0.8f);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (s.title, (int) b.getX() + 21, (int) b.getY() + 7, (int) b.getWidth() - 28, 16,
                    juce::Justification::centredLeft);
    }
}

void VozProEditor::resized()
{
    auto area = getLocalBounds().reduced (14);

    auto header = area.removeFromTop (64);
    auto meters = header.removeFromRight (300);
    presetBox.setBounds (header.removeFromRight (180).withSizeKeepingCentre (170, 28));
    const int mh = meters.getHeight() / 3;
    inMeter.setBounds  (meters.removeFromTop (mh));
    outMeter.setBounds (meters.removeFromTop (mh));
    grMeter.setBounds  (meters);

    const int rowH = area.getHeight() / (int) rows.size();

    for (auto& row : rows)
    {
        auto rowArea = area.removeFromTop (rowH).reduced (0, 4);
        const int fullW = rowArea.getWidth();

        int total = 0;
        for (auto si : row) total += (int) sections[si].knobIdx.size();

        for (size_t n = 0; n < row.size(); ++n)
        {
            auto& s = sections[row[n]];
            const int count = (int) s.knobIdx.size();
            const int w = (n == row.size() - 1) ? rowArea.getWidth() : fullW * count / total;

            s.bounds = rowArea.removeFromLeft (w).reduced (4, 0);

            auto inner = s.bounds.reduced (8, 4);
            inner.removeFromTop (26);
            const int cw = inner.getWidth() / count;

            for (auto ki : s.knobIdx)
            {
                auto cell = inner.removeFromLeft (cw);
                knobs[ki]->label.setBounds (cell.removeFromTop (16));
                knobs[ki]->slider.setBounds (cell);
            }
        }
    }
    repaint();
}
