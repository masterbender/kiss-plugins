#pragma once
#include "PluginProcessor.h"
#include "RackLookAndFeel.h"
#include "LedMeter.h"

class RackDelayEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RackDelayEditor (RackDelayProcessor&);
    ~RackDelayEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawScrew (juce::Graphics&, juce::Point<float> centre) const;
    juce::String readoutFor (size_t knobIndex) const;

    struct Knob
    {
        juce::Slider slider;
        juce::String id, name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    RackDelayProcessor& proc;
    RackLookAndFeel laf;
    std::array<Knob, 7> knobs;
    juce::ToggleButton syncButton, pingPong;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach, pingPongAttach;
    float meter = 0.0f;

    juce::ToggleButton bypassButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackDelayEditor)
};
