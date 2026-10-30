// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include "PluginProcessor.h"
#include "RackLookAndFeel.h"

// Response curve of the current (dynamic) band gains. Nodes sit at each band's target gain (drag = freq/gain,
// wheel = Q, double-click = on/off); a small dot on the line below/above shows the gain the band applies right now.
class DynEqDisplay : public juce::Component
{
public:
    explicit DynEqDisplay (RackDynamicEQProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        const auto area = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff140a08));
        g.fillRoundedRectangle (area, 3.0f);

        g.setFont (rack::label (8.5f, false));
        for (float f : { 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
        {
            const float x = freqToX (f);
            g.setColour (rack::ledAmber.withAlpha (0.12f));
            g.drawVerticalLine ((int) x, 0.0f, area.getHeight());
            if (f != 20.f && f != 20000.f)
            {
                g.setColour (rack::ledAmber.withAlpha (0.45f));
                g.drawText (f >= 1000.f ? juce::String ((int) (f / 1000.f)) + "k" : juce::String ((int) f),
                            (int) x + 2, getHeight() - 12, 30, 10, juce::Justification::left);
            }
        }
        for (float db = -12.0f; db <= 12.0f; db += 6.0f)
        {
            const float y = dbToY (db);
            g.setColour (rack::ledAmber.withAlpha (db == 0.0f ? 0.35f : 0.12f));
            g.drawHorizontalLine ((int) y, 0.0f, area.getWidth());
            if (db != 0.0f)
            {
                g.setColour (rack::ledAmber.withAlpha (0.45f));
                g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), 3, (int) y - 10, 24, 10, juce::Justification::left);
            }
        }

        const double sr = proc.sampleRateForGui.load();
        const int w = getWidth();
        // above Nyquist the filters only have mirror images: stop the curves there
        const int wEnd = juce::jmin (w, (int) freqToX ((float) juce::jmin ((double) maxF, sr * 0.5)));
        std::vector<double> total ((size_t) w + 1, 0.0);

        g.saveState();
        g.reduceClipRegion (getLocalBounds());

        for (int b = 0; b < RackDynamicEQProcessor::numBands; ++b)
        {
            if (! isOn (b)) continue;
            const auto c = eq::Coeffs::make (typeOf (b), sr, raw (b, "freq"), currentGain (b), raw (b, "q"));
            juce::Path p;
            p.startNewSubPath (0.0f, dbToY (0.0f));
            for (int x = 0; x <= wEnd; ++x)
            {
                const double db = c.magnitudeDb (xToFreq ((float) x), sr);
                total[(size_t) x] += db;
                p.lineTo ((float) x, dbToY ((float) db));
            }
            p.lineTo ((float) wEnd, dbToY (0.0f));
            p.closeSubPath();
            g.setColour (rack::bandColours[b].withAlpha (0.13f));
            g.fillPath (p);
        }

        juce::Path sum;
        for (int x = 0; x <= wEnd; ++x)
        {
            const float y = dbToY ((float) total[(size_t) x]);
            if (x == 0) sum.startNewSubPath (0.0f, y); else sum.lineTo ((float) x, y);
        }
        g.setColour (rack::ledAmber.withAlpha (0.25f));
        g.strokePath (sum, juce::PathStrokeType (4.0f));
        g.setColour (rack::ledAmber);
        g.strokePath (sum, juce::PathStrokeType (1.6f));
        if (wEnd < w)
        {
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (wEnd, 0, w - wEnd, getHeight());
            g.setColour (rack::ledAmber.withAlpha (0.45f));
            g.drawVerticalLine (wEnd, 0.0f, area.getHeight());
        }
        g.restoreState();

        for (int b = 0; b < RackDynamicEQProcessor::numBands; ++b)
        {
            const auto c = nodeCentre (b);
            const bool on = isOn (b);
            const auto col = rack::bandColours[b].withAlpha (on ? 1.0f : 0.3f);

            if (on && dynamic (b))   // live gain marker on the line down from the node
            {
                const float y = dbToY (currentGain (b));
                g.setColour (col.withAlpha (0.6f));
                g.drawLine (c.x, c.y, c.x, y, 1.2f);
                g.setColour (juce::Colours::white);
                g.fillEllipse (c.x - 2.5f, y - 2.5f, 5.0f, 5.0f);
            }

            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.fillEllipse (c.x - 8.0f, c.y - 8.0f, 16.0f, 16.0f);
            g.setColour (col);
            g.fillEllipse (c.x - 6.5f, c.y - 6.5f, 13.0f, 13.0f);
            if (b == dragged)
            {
                g.setColour (juce::Colours::white.withAlpha (0.8f));
                g.drawEllipse (c.x - 9.0f, c.y - 9.0f, 18.0f, 18.0f, 1.2f);
            }
            g.setColour (juce::Colours::black);
            g.setFont (rack::label (9.0f));
            g.drawText (juce::String (b + 1), (int) c.x - 8, (int) c.y - 6, 16, 12, juce::Justification::centred);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        dragged = nodeAt (e.position, 14.0f);
        if (dragged >= 0)
        {
            param (dragged, "freq")->beginChangeGesture();
            param (dragged, "gain")->beginChangeGesture();
        }
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragged < 0) return;
        set (param (dragged, "freq"), juce::jlimit (20.0f, 20000.0f, xToFreq (e.position.x)));
        set (param (dragged, "gain"), juce::jlimit (-18.0f, 18.0f, yToDb (e.position.y)));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragged >= 0)
        {
            param (dragged, "freq")->endChangeGesture();
            param (dragged, "gain")->endChangeGesture();
        }
        dragged = -1;
        repaint();
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        const int b = nodeAt (e.position, 14.0f);
        if (b < 0) return;
        auto* p = param (b, "on");
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
    }

    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int b = nodeAt (e.position, 16.0f);
        if (b < 0) return;
        auto* p = param (b, "q");
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + w.deltaY * 0.3f));
        p->endChangeGesture();
    }

private:
    static constexpr float minF = 20.0f, maxF = 20000.0f, rangeDb = 18.0f;

    float freqToX (float f) const { return (float) getWidth() * std::log (f / minF) / std::log (maxF / minF); }
    float xToFreq (float x) const { return minF * std::pow (maxF / minF, juce::jlimit (0.0f, 1.0f, x / (float) getWidth())); }
    float dbToY (float db) const { return juce::jmap (db, rangeDb, -rangeDb, 4.0f, (float) getHeight() - 4.0f); }
    float yToDb (float y) const { return juce::jmap (y, 4.0f, (float) getHeight() - 4.0f, rangeDb, -rangeDb); }

    juce::RangedAudioParameter* param (int b, const char* what) const
    {
        return proc.apvts.getParameter (RackDynamicEQProcessor::bandId (b, what));
    }
    float raw (int b, const char* what) const { return proc.apvts.getRawParameterValue (RackDynamicEQProcessor::bandId (b, what))->load(); }
    bool isOn (int b) const { return raw (b, "on") > 0.5f; }
    bool dynamic (int b) const { return raw (b, "dyn") > 0.5f; }
    int typeOf (int b) const { return juce::jlimit (0, RackDynamicEQProcessor::numTypes - 1, (int) raw (b, "type")); }
    float currentGain (int b) const { return dynamic (b) ? proc.appliedGainDb[(size_t) b].load() : raw (b, "gain"); }

    static void set (juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost (p->convertTo0to1 (v)); }

    juce::Point<float> nodeCentre (int b) const { return { freqToX (raw (b, "freq")), dbToY (raw (b, "gain")) }; }

    int nodeAt (juce::Point<float> pos, float radius) const
    {
        int hit = -1;
        for (int b = 0; b < RackDynamicEQProcessor::numBands; ++b)
        {
            const float d = nodeCentre (b).getDistanceFrom (pos);
            if (d < radius) { radius = d; hit = b; }
        }
        return hit;
    }

    RackDynamicEQProcessor& proc;
    int dragged = -1;
};
