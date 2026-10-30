// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include "RackLookAndFeel.h"

// Band split view: LR4 band responses on a log frequency axis, live gain reduction hanging from the top of each
// band, and draggable crossover lines.
class MultibandDisplay : public juce::Component
{
public:
    explicit MultibandDisplay (RackMultiCompressorProcessor& p) : proc (p)
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
    }

    // called by the editor at 30 Hz
    void refresh (const std::array<float, RackMultiCompressorProcessor::numBands>& reductionDb)
    {
        for (size_t b = 0; b < (size_t) RackMultiCompressorProcessor::numBands; ++b)
            grShown[b] = reductionDb[b] >= grShown[b] ? reductionDb[b] : grShown[b] * 0.85f;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        const double sr = proc.sampleRateForGui.load();
        const auto freqs = crossovers();
        const int w = getWidth();

        g.setColour (juce::Colour (0xff140a08));
        g.fillRoundedRectangle (area, 3.0f);

        g.setFont (rack::label (8.5f, false));
        for (float f : { 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
        {
            if (f > maxF()) break;
            const float x = freqToX (f);
            g.setColour (rack::ledAmber.withAlpha (0.12f));
            g.drawVerticalLine ((int) x, 0.0f, area.getHeight());
            if (f != 20.f && f != 20000.f && f < maxF() * 0.97f)
            {
                g.setColour (rack::ledAmber.withAlpha (0.45f));
                g.drawText (f >= 1000.f ? juce::String ((int) (f / 1000.f)) + "k" : juce::String ((int) f),
                            (int) x + 2, getHeight() - 12, 30, 10, juce::Justification::left);
            }
        }

        g.saveState();
        g.reduceClipRegion (getLocalBounds());

        // band responses (each crossover is an LR4: two cascaded Butterworth sections, hence 2x the dB)
        for (int b = 0; b < RackMultiCompressorProcessor::numBands; ++b)
        {
            juce::Path p;
            p.startNewSubPath (0.0f, dbToY (minDb));
            for (int x = 0; x <= w; ++x)
                p.lineTo ((float) x, dbToY ((float) bandResponseDb (b, xToFreq ((float) x), sr, freqs)));
            const auto outline = p;
            p.lineTo ((float) w, dbToY (minDb));
            p.closeSubPath();

            const auto col = rack::bandColours[b];
            g.setColour (col.withAlpha (0.14f));
            g.fillPath (p);
            g.setColour (col.withAlpha (0.8f));
            g.strokePath (outline, juce::PathStrokeType (1.2f));
        }

        // gain reduction hanging from the top of each band
        for (int b = 0; b < RackMultiCompressorProcessor::numBands; ++b)
        {
            const float x0 = b == 0 ? 0.0f : freqToX (freqs[(size_t) b - 1]);
            const float x1 = b == RackMultiCompressorProcessor::numBands - 1 ? (float) w : freqToX (freqs[(size_t) b]);
            const float h = juce::jlimit (0.0f, 1.0f, grShown[(size_t) b] / grSpan) * (float) getHeight() * 0.6f;
            g.setColour (rack::bandColours[b].withAlpha (0.45f));
            g.fillRect (x0 + 1.0f, 0.0f, x1 - x0 - 2.0f, h);
            g.setColour (rack::bandColours[b]);
            g.fillRect (x0 + 1.0f, h - 1.0f, x1 - x0 - 2.0f, h > 0.5f ? 2.0f : 0.0f);
        }

        // crossover lines + handles
        for (int i = 0; i < RackMultiCompressorProcessor::numCrossovers; ++i)
        {
            const float x = freqToX (freqs[(size_t) i]);
            g.setColour (rack::ledAmber.withAlpha (i == dragged ? 1.0f : 0.7f));
            g.drawVerticalLine ((int) x, 0.0f, area.getHeight());

            const auto handle = juce::Rectangle<float> (16.0f, 16.0f).withCentre ({ x, area.getHeight() - 24.0f });
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.fillEllipse (handle.expanded (1.5f));
            g.setColour (rack::ledAmber);
            g.fillEllipse (handle);
            g.setColour (juce::Colours::black);
            g.setFont (rack::label (9.0f));
            g.drawText (juce::String (i + 1), handle.toNearestInt(), juce::Justification::centred);
        }

        g.restoreState();
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        setMouseCursor (crossoverAt (e.position.x) >= 0 ? juce::MouseCursor::LeftRightResizeCursor
                                                        : juce::MouseCursor::NormalCursor);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragged = crossoverAt (e.position.x);
        if (dragged >= 0)
            param (dragged)->beginChangeGesture();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragged < 0) return;

        // stay between the neighbouring crossovers
        const auto f = crossovers();
        const float gap = 1.3f;
        const float lo = dragged == 0 ? 30.0f : f[(size_t) dragged - 1] * gap;
        const float hi = dragged == RackMultiCompressorProcessor::numCrossovers - 1 ? juce::jmin (16000.0f, maxF()) : f[(size_t) dragged + 1] / gap;

        auto* p = param (dragged);
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (lo, juce::jmax (lo, hi), xToFreq (e.position.x))));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragged >= 0)
            param (dragged)->endChangeGesture();
        dragged = -1;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int i = crossoverAt (e.position.x);
        if (i < 0) return;
        auto* p = param (i);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }

private:
    static constexpr float minF = 20.0f, maxFreq = 20000.0f, maxDb = 6.0f, minDb = -36.0f, grSpan = 24.0f;

    // the axis ends at Nyquist when the host runs below 40 kHz, so no width is wasted on frequencies the filters cannot have
    float maxF() const { return (float) juce::jmin ((double) maxFreq, proc.sampleRateForGui.load() * 0.5); }

    float freqToX (float f) const { return (float) getWidth() * std::log (f / minF) / std::log (maxF() / minF); }
    float xToFreq (float x) const { return minF * std::pow (maxF() / minF, juce::jlimit (0.0f, 1.0f, x / (float) getWidth())); }
    float dbToY (float db) const { return juce::jmap (juce::jlimit (minDb, maxDb, db), maxDb, minDb, 4.0f, (float) getHeight() - 16.0f); }

    juce::RangedAudioParameter* param (int i) const { return proc.apvts.getParameter (RackMultiCompressorProcessor::crossoverId (i)); }

    std::array<float, RackMultiCompressorProcessor::numCrossovers> crossovers() const
    {
        std::array<float, RackMultiCompressorProcessor::numCrossovers> f {};
        for (int i = 0; i < RackMultiCompressorProcessor::numCrossovers; ++i)
            f[(size_t) i] = proc.apvts.getRawParameterValue (RackMultiCompressorProcessor::crossoverId (i))->load();
        return RackMultiCompressorProcessor::orderedCrossovers (f, proc.sampleRateForGui.load());
    }

    int crossoverAt (float x) const
    {
        const auto f = crossovers();
        int hit = -1;
        float best = 8.0f;
        for (int i = 0; i < RackMultiCompressorProcessor::numCrossovers; ++i)
        {
            const float d = std::abs (freqToX (f[(size_t) i]) - x);
            if (d < best) { best = d; hit = i; }
        }
        return hit;
    }

    static double bandResponseDb (int band, double freq, double sr,
                                  const std::array<float, RackMultiCompressorProcessor::numCrossovers>& f)
    {
        double db = 0.0;
        if (band > 0)
            db += 2.0 * eq::Coeffs::make (eq::HighPass, sr, f[(size_t) band - 1], 0.0, 0.70710678).magnitudeDb (freq, sr);
        if (band < RackMultiCompressorProcessor::numBands - 1)
            db += 2.0 * eq::Coeffs::make (eq::LowPass, sr, f[(size_t) band], 0.0, 0.70710678).magnitudeDb (freq, sr);
        return db;
    }

    RackMultiCompressorProcessor& proc;
    std::array<float, RackMultiCompressorProcessor::numBands> grShown {};
    int dragged = -1;
};
