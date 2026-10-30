// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include <PanelEditor.h>
#include "DynEqDisplay.h"

class RackDynamicEQEditor : public rack::PanelEditor
{
public:
    explicit RackDynamicEQEditor (RackDynamicEQProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void update() override;

    struct Cell
    {
        juce::Slider slider;
        juce::String id;
        bool dynamicOnly = false;                 // dimmed while the band's DYN is off
        int band = -1;                            // -1 = global
        std::function<juce::String (float)> format;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    struct BandUi
    {
        juce::ToggleButton on, dyn;
        juce::TextButton type;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttach, dynAttach;
    };

    Cell& addCell (const juce::String& id, int band, bool dynamicOnly, std::function<juce::String (float)> format);
    float raw (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    bool bandOn (int b) const { return raw (RackDynamicEQProcessor::bandId (b, "on")) > 0.5f; }
    bool bandDyn (int b) const { return raw (RackDynamicEQProcessor::bandId (b, "dyn")) > 0.5f; }
    bool dimmed (const Cell&) const;

    RackDynamicEQProcessor& proc;
    DynEqDisplay display;
    std::array<BandUi, RackDynamicEQProcessor::numBands> bandUi;
    std::vector<std::unique_ptr<Cell>> cells;   // 7 per band, then the output knob

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackDynamicEQEditor)
};
