// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginEditor.h"

RackDelayEditor::RackDelayEditor (RackDelayProcessor& p)
    : PanelEditor (p, p.apvts, { "RACK-DELAY", "DIGITAL STEREO DELAY", "MODEL RD-1", 960 }), proc (p)
{
    using namespace rack;

    // whichever of TIME / NOTE is inactive gets dimmed
    addKnob ("time", "TIME", [this] { return formatMs (proc.effectiveDelayMs.load()); },   // actual time, free or synced
             [this] { return syncButton->getToggleState(); });
    addKnob ("division", "NOTE", [this] { return proc.apvts.getParameter ("division")->getCurrentValueAsText(); },
             [this] { return ! syncButton->getToggleState(); });
    addKnob ("feedback", "FEEDBACK", [this] { return formatPercent (raw ("feedback")); });
    addKnob ("lowcut", "LOW CUT", [this] { return formatHz (raw ("lowcut")); });
    addKnob ("highcut", "HIGH CUT", [this] { return formatHz (raw ("highcut")); });
    addKnob ("mod", "WOBBLE", [this] { return formatPercent (raw ("mod")); });
    addKnob ("mix", "MIX", [this] { return formatPercent (raw ("mix")); });

    syncButton = &addSwitch ("sync", "TEMPO", "SYNC");
    addSwitch ("pingpong", "PING", "PONG");

    addMeter ("OUT", MeterKind::level, 48.0f, [this] { return rack::meterTake (proc.outputLevel); });

    finishSetup();
}
