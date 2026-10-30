// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Compressor building blocks shared by the compressor and the multiband compressor.
namespace rack
{
    constexpr float dynamicsFloorDb = -120.0f;

    // Detector level (linear, >= 0) in dB, clamped to the floor.
    inline float levelToDb (float linear)
    {
        return juce::jmax (dynamicsFloorDb, juce::Decibels::gainToDecibels (linear, dynamicsFloorDb));
    }

    // Soft-knee gain computer (dB domain): output level for a given input level.
    inline float compressorOutDb (float levelDb, float thresholdDb, float ratio, float kneeDb)
    {
        const float over = levelDb - thresholdDb;
        if (2.0f * over < -kneeDb)
            return levelDb;
        if (kneeDb > 0.0f && 2.0f * std::abs (over) <= kneeDb)
            return levelDb + (1.0f / ratio - 1.0f) * (over + kneeDb * 0.5f) * (over + kneeDb * 0.5f) / (2.0f * kneeDb);
        return thresholdDb + over / ratio;
    }

    // One-pole coefficient for an attack/release time in ms.
    inline float ballisticsCoef (float ms, double sampleRate)
    {
        return std::exp (-1.0f / (0.001f * ms * (float) sampleRate));
    }

    // Ballistics on the gain reduction: attack while reduction grows, release while it falls.
    struct GainSmoother
    {
        float grDb = 0.0f;   // smoothed gain reduction in dB (<= 0)

        float process (float targetGrDb, float attackCoef, float releaseCoef)
        {
            const float coef = targetGrDb < grDb ? attackCoef : releaseCoef;
            grDb = targetGrDb + coef * (grDb - targetGrDb);
            return grDb;
        }
    };
}
