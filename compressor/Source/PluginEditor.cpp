// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginEditor.h"

RackCompressorEditor::RackCompressorEditor (RackCompressorProcessor& p)
    : PanelEditor (p, p.apvts, { "RACK-COMP", "STEREO COMPRESSOR", "MODEL RC-1" }), proc (p)
{
    using namespace rack;

    addKnob ("threshold", "THRESHOLD", [this] { return formatDb (raw ("threshold")); });
    addKnob ("ratio", "RATIO", [this]
    {
        return raw ("ratio") >= 19.95f ? juce::String ("INF:1") : juce::String (raw ("ratio"), 1) + ":1";
    });
    addKnob ("attack", "ATTACK", [this] { return formatMs (raw ("attack")); });
    addKnob ("release", "RELEASE", [this] { return formatMs (raw ("release")); });
    addKnob ("knee", "KNEE", [this] { return formatDb (raw ("knee")); });

    // manual makeup is ignored while auto gain is on
    addKnob ("makeup", "MAKEUP",
             [this]
             {
                 return formatDb (autoButton->getToggleState()
                                      ? RackCompressorProcessor::autoMakeupDb (raw ("threshold"), raw ("ratio"))
                                      : raw ("makeup"), true);
             },
             [this] { return autoButton->getToggleState(); });
    addKnob ("mix", "MIX", [this] { return formatPercent (raw ("mix")); });

    autoButton = &addSwitch ("auto", "AUTO", "GAIN");
    addSwitch ("schpf", "SC", "HPF");

    addMeter ("GR", MeterKind::gainReduction, 24.0f, [this] { return rack::meterTake (proc.gainReductionDb); });
    addMeter ("OUT", MeterKind::level, 48.0f, [this] { return rack::meterTake (proc.outputLevel); });

    finishSetup();
}
