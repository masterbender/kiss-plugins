// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include <PanelEditor.h>

class RackDelayEditor : public rack::PanelEditor
{
public:
    explicit RackDelayEditor (RackDelayProcessor&);

private:
    float raw (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

    RackDelayProcessor& proc;
    juce::ToggleButton* syncButton = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackDelayEditor)
};
