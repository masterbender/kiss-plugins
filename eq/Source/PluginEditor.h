// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include <PanelEditor.h>
#include "EqDisplay.h"

class RackEQEditor : public rack::PanelEditor
{
public:
    explicit RackEQEditor (RackEQProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void update() override;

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

    RackEQProcessor& proc;
    EqDisplay display;
    std::array<BandUi, RackEQProcessor::numBands> bandUi;
    Knob outKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackEQEditor)
};
