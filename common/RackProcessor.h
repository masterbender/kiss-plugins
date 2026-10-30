#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Bits every Rack processor needs: bypass parameter + bypass pass-through, and the output level meter ballistics.
namespace rack
{
    inline void addBypassParameter (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    }

    // fast attack, slow release; the editor reads the stored linear peak for its LED meter
    inline void updateLevelMeter (std::atomic<float>& level, float peak)
    {
        const float prev = level.load();
        level.store (peak > prev ? peak : prev * 0.85f);
    }

    // When bypassed the buffer is left untouched (input passes through) and the meter keeps following it.
    // Returns true if the caller should skip processing.
    inline bool processBypassed (const std::atomic<float>* bypassParam, juce::AudioBuffer<float>& buffer,
                                 std::atomic<float>& level)
    {
        if (bypassParam->load() <= 0.5f)
            return false;

        updateLevelMeter (level, buffer.getMagnitude (0, buffer.getNumSamples()));
        return true;
    }
}
