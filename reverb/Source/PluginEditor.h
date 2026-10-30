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
