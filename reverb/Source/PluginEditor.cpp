// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginEditor.h"

RackReverbEditor::RackReverbEditor (RackReverbProcessor& p)
    : PanelEditor (p, p.apvts, { "RACK-VERB", "DIGITAL STEREO REVERB", "MODEL RV-1", 1080 }), proc (p)
{
    using namespace rack;

    addKnob ("predelay", "PRE-DELAY", [this] { return formatMs (raw ("predelay")); });
    addKnob ("size", "SIZE", [this] { return formatPercent (raw ("size")); });

    // decay is meaningless while the tank is frozen (loop gain pinned at unity)
    addKnob ("decay", "DECAY",
             [this] { return freezeButton->getToggleState() ? juce::String ("INF") : formatSeconds (raw ("decay")); },
             [this] { return freezeButton->getToggleState(); });
    addKnob ("damp", "DAMPING", [this] { return formatHz (raw ("damp")); });
    addKnob ("lowcut", "LOW CUT", [this] { return formatHz (raw ("lowcut")); });
    addKnob ("mod", "MOTION", [this] { return formatPercent (raw ("mod")); });
    addKnob ("width", "WIDTH", [this] { return formatPercent (raw ("width")); });
    addKnob ("mix", "MIX", [this] { return formatPercent (raw ("mix")); });

    freezeButton = &addSwitch ("freeze", "REVERB", "FREEZE");
    addSwitch ("drykill", "DRY", "KILL");

    addMeter ("OUT", MeterKind::level, 48.0f, [this] { return rack::meterTake (proc.outputLevel); });

    finishSetup();
}
