#pragma once
#include "PluginProcessor.h"
#include "RackLookAndFeel.h"
#include "LedMeter.h"
#include "EqDisplay.h"

class RackEQEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RackEQEditor (RackEQProcessor&);
    ~RackEQEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawScrew (juce::Graphics&, juce::Point<float> centre) const;

    struct Knob
    {
        juce::Slider slider;
        juce::String id, name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    struct BandUi
    {
        std::array<Knob, 3> knobs;   // freq, gain, q
        juce::ToggleButton on;
        juce::TextButton type;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttach;
    };

    juce::String readoutFor (int band, size_t knob) const;
    bool knobDimmed (int band, size_t knob) const;
    void drawReadout (juce::Graphics&, juce::Rectangle<float> box, const juce::String& text, bool dimmed) const;

    RackEQProcessor& proc;
    RackLookAndFeel laf;
    EqDisplay display;
    std::array<BandUi, RackEQProcessor::numBands> bandUi;
    Knob outKnob;
    float meter = 0.0f;

    juce::ToggleButton bypassButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackEQEditor)
};
