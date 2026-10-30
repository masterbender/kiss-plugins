// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <juce_core/juce_core.h>

// Readout formatting shared by all Rack editors.
namespace rack
{
    inline juce::String formatHz (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String ((int) std::round (hz)) + " Hz";
    }

    inline juce::String formatMs (float ms)
    {
        return ms >= 1000.0f ? juce::String (ms / 1000.0f, 2) + " s" : juce::String (ms, ms < 100.0f ? 1 : 0) + " ms";
    }

    inline juce::String formatSeconds (float s)
    {
        return juce::String (s, s < 10.0f ? 2 : 1) + " s";
    }

    inline juce::String formatDb (float db, bool signedValue = false)
    {
        return (signedValue && db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB";
    }

    inline juce::String formatPercent (float fraction)
    {
        return juce::String ((int) std::round (fraction * 100.0f)) + " %";
    }
}
