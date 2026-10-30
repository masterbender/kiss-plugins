// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include <PanelEditor.h>

class RackReverbEditor : public rack::PanelEditor
{
public:
    explicit RackReverbEditor (RackReverbProcessor&);

private:
    float raw (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

    RackReverbProcessor& proc;
    juce::ToggleButton* freezeButton = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackReverbEditor)
};
