// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "RackLookAndFeel.h"
#include <array>

// Shared LED meter: 32 segments over the given dB span, with a dB scale drawn beside the bar.
// Level meters read dBFS (sample peak, 0 dB = digital full scale); gain-reduction meters read dB of reduction.
namespace rack
{
    constexpr int kMeterSegs = 32;

    enum class MeterKind { level, gainReduction };

    // `value` is in dB: level meters take -inf..0 (filled from the bottom), gain-reduction meters take 0..+span
    // (positive = dB of reduction, filled from the top). `scaleOnRight` puts the ticks right of the bar, else left.
    inline void drawLedMeter (juce::Graphics& g, juce::Rectangle<int> bar, const juce::String& title,
                              MeterKind kind, float value, float span, bool scaleOnRight = true)
    {
        const bool isGr = kind == MeterKind::gainReduction;
        const float segH = (float) bar.getHeight() / (float) kMeterSegs;
        const float dbPerSeg = span / (float) kMeterSegs;

        g.setColour (ink);
        g.setFont (label (9.0f));
        g.drawText (title, bar.getX() - 12, bar.getY() - 18, bar.getWidth() + 24, 12, juce::Justification::centred);

        std::array<juce::Rectangle<float>, kMeterSegs> lit {};
        std::array<juce::Colour, kMeterSegs> litCol {};

        for (int s = 0; s < kMeterSegs; ++s)
        {
            // s = 0 is the quietest / smallest-reduction segment; frac = position along the scale (0..1)
            const float frac = ((float) s + 0.5f) / (float) kMeterSegs;
            const int row = isGr ? s : kMeterSegs - 1 - s;                       // visual row from the top
            const juce::Rectangle<float> r ((float) bar.getX(), (float) bar.getY() + (float) row * segH,
                                            (float) bar.getWidth(), juce::jmax (1.0f, segH - 1.0f));

            const float level = isGr ? value : value + span;                     // level: -span..0 -> 0..span
            const bool on = (float) s * dbPerSeg < level;

            juce::Colour col;
            if (isGr) col = frac > 0.75f ? ledOn : (frac > 0.375f ? ledAmber : juce::Colour (0xffffd24a));
            else      col = frac > 0.875f ? ledOn : (frac > 0.625f ? ledAmber : juce::Colour (0xff6cd44a));

            g.setColour (on ? col : juce::Colour (0xff1b1c1f));
            g.fillRect (r);

            if (on)
            {
                lit[(size_t) s] = r;
                litCol[(size_t) s] = col;
            }
        }

        // light effect on the lit segments (second pass, so neighbouring segments do not paint over the bloom)
        for (int s = 0; s < kMeterSegs; ++s)
        {
            const auto r = lit[(size_t) s];
            if (r.isEmpty())
                continue;

            const auto col = litCol[(size_t) s];
            g.setColour (col.withAlpha (0.04f));
            g.fillRoundedRectangle (r.expanded (3.0f, 1.5f), 2.0f);
            g.setColour (col.withAlpha (0.09f));
            g.fillRoundedRectangle (r.expanded (1.5f, 0.8f), 1.5f);
            g.setColour (col.brighter (0.5f).withAlpha (0.9f));                  // hot core
            g.fillRect (r.reduced (2.0f, r.getHeight() * 0.3f));
            g.setColour (juce::Colours::white.withAlpha (0.22f));                // top edge sheen
            g.fillRect (r.withHeight (1.0f));
        }

        g.setColour (ink.withAlpha (0.7f));
        g.setFont (label (8.0f, false));
        g.drawText (isGr ? "dB" : "dBFS", bar.getX() - 12, bar.getBottom() + 3, bar.getWidth() + 24, 10, juce::Justification::centred);

        // dB scale: minor tick every 6 dB, labelled every 12 dB (level) / 6 dB (gain reduction)
        const int tickEvery = 6, labelEvery = isGr ? 6 : 12;
        const float tickX = scaleOnRight ? (float) bar.getRight() + 2.0f : (float) bar.getX() - 5.0f;
        g.setFont (label (8.0f, false));
        for (int db = 0; db <= (int) span; db += tickEvery)
        {
            const float frac = (float) db / span;
            const float y = (float) bar.getY() + (isGr ? frac : 1.0f - frac) * (float) bar.getHeight();
            const bool major = db % labelEvery == 0;

            g.setColour (ink.withAlpha (major ? 0.9f : 0.5f));
            g.drawHorizontalLine ((int) y, tickX, tickX + (major ? 4.0f : 2.0f));

            if (major)
            {
                const juce::String txt = isGr ? juce::String (db) : juce::String (db - (int) span);
                const float tx = scaleOnRight ? tickX + 6.0f : tickX - 24.0f;
                g.drawText (txt, juce::Rectangle<float> (tx, y - 5.0f, 22.0f, 10.0f).toNearestInt(),
                            scaleOnRight ? juce::Justification::centredLeft : juce::Justification::centredRight);
            }
        }
    }
}
