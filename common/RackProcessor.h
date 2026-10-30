// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Bits every Rack processor needs: bypass parameter + bypass pass-through, and the peak hand-over to the GUI meters.
namespace rack
{
    inline void addBypassParameter (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    }

    // Meter values travel to the GUI as "highest value since the GUI last looked": the audio thread keeps the maximum,
    // the editor takes (and clears) it at its refresh rate and applies the time-based ballistics itself. That keeps
    // short peaks visible and the meter behaviour independent of the host's buffer size.
    inline void meterMax (std::atomic<float>& value, float v)
    {
        float cur = value.load();
        while (v > cur && ! value.compare_exchange_weak (cur, v)) {}
    }

    inline float meterTake (std::atomic<float>& value) { return value.exchange (0.0f); }

    // When bypassed the buffer is left untouched (input passes through) and the meter keeps following it.
    // Returns true if the caller should skip processing.
    inline bool processBypassed (const std::atomic<float>* bypassParam, juce::AudioBuffer<float>& buffer,
                                 std::atomic<float>& level)
    {
        if (bypassParam->load() <= 0.5f)
            return false;

        meterMax (level, buffer.getMagnitude (0, buffer.getNumSamples()));
        return true;
    }
}
