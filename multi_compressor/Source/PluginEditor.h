// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include <PanelEditor.h>
#include "MultibandDisplay.h"

class RackMultiCompressorEditor : public rack::PanelEditor
{
public:
    explicit RackMultiCompressorEditor (RackMultiCompressorProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void update() override;

    struct Cell
    {
        juce::Slider slider;
        juce::String id;
        std::function<juce::String (float)> format;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    Cell& addCell (const juce::String& id, std::function<juce::String (float)> format);
    float raw (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }
    bool bandActive (int band) const;

    struct BandUi
    {
        juce::ToggleButton solo;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAttach;
    };

    RackMultiCompressorProcessor& proc;
    MultibandDisplay display;
    std::array<BandUi, RackMultiCompressorProcessor::numBands> bandUi;
    std::array<float, RackMultiCompressorProcessor::numBands> bandGr {};   // gain reduction taken by the meters this tick
    std::vector<std::unique_ptr<Cell>> cells;   // 4 band rows of 5, then the global row of 5

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackMultiCompressorEditor)
};
