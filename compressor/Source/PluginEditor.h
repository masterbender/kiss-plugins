// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include <PanelEditor.h>

class RackCompressorEditor : public rack::PanelEditor
{
public:
    explicit RackCompressorEditor (RackCompressorProcessor&);

private:
    float raw (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }

    RackCompressorProcessor& proc;
    juce::ToggleButton* autoButton = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackCompressorEditor)
};
