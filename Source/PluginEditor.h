#pragma once
#include "PluginProcessor.h"

// Visual dos knobs: trilho + arco colorido + ponteiro
class VozLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VozLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;
};

// Medidor horizontal (entrada, saída, redução do de-esser)
class MeterBar : public juce::Component
{
public:
    MeterBar (const char* name, float minValue, float maxValue,
              juce::Colour c, const juce::String& unitSuffix);
    void setLevel (float v);
    void paint (juce::Graphics&) override;

private:
    juce::String title, suffix;
    float lo, hi, level;
    juce::Colour colour;
};

class VozProEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VozProEditor (VozProProcessor&);
    ~VozProEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Section
    {
        juce::String title;
        juce::Colour colour;
        std::vector<size_t> knobIdx;
        juce::Rectangle<int> bounds;
    };

    void timerCallback() override;
    void addSection (const char* title, juce::uint32 colour,
                     std::vector<std::pair<const char*, const char*>> params);

    VozProProcessor& processor;
    VozLookAndFeel laf;                       // declarado antes dos knobs: destruído depois
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Section> sections;
    std::vector<std::vector<size_t>> rows { { 0, 1, 2 }, { 3, 4 }, { 5, 6, 7 } };
    juce::ComboBox presetBox;

    MeterBar inMeter  { "ENTRADA", -60.0f, 0.0f,  juce::Colour (0xff6fdc8c), " dB" };
    MeterBar outMeter { "SAÍDA",   -60.0f, 0.0f,  juce::Colour (0xffffd84d), " dB" };
    MeterBar grMeter  { "DE-ESSER", 0.0f, 12.0f,  juce::Colour (0xffc3a6ff), " dB" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VozProEditor)
};
