// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginEditor.h"

namespace
{
    constexpr int kDisplayY = 38, kDisplayH = 112;
    constexpr int kColHeaderY = 158;
    constexpr int kRowsY = 174, kRowH = 76;
    constexpr int kKnob = 56, kReadoutH = 15;
    constexpr int kBandCell = 100;           // solo LED + band name, left of each row
    constexpr int kCols = 5;
    constexpr int kGlobalHeaderY = kRowsY + 4 * kRowH + 2;
    constexpr int kGlobalY = kGlobalHeaderY + 16;

    juce::String compactHz (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + "k" : juce::String ((int) std::round (hz));
    }

    const char* bandNames[] = { "LOW", "LOW-MID", "HIGH-MID", "HIGH" };
    const char* bandMeterTitles[] = { "LOW", "L-M", "H-M", "HIGH" };
    const char* bandColumns[kCols] = { "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "MAKEUP" };
    const char* globalColumns[kCols] = { "XOVER 1", "XOVER 2", "XOVER 3", "KNEE", "OUTPUT" };
}

RackMultiCompressorEditor::RackMultiCompressorEditor (RackMultiCompressorProcessor& p)
    : PanelEditor (p, p.apvts, { "RACK-MB", "4-BAND COMPRESSOR", "MODEL RM-4", 1060, kGlobalY + kKnob + kReadoutH + 20, 140, 250, 200 }),
      proc (p), display (p)
{
    using namespace rack;
    using Proc = RackMultiCompressorProcessor;

    addAndMakeVisible (display);

    for (int b = 0; b < Proc::numBands; ++b)
    {
        addCell (Proc::bandId (b, "thr"),   [] (float v) { return formatDb (v); });
        addCell (Proc::bandId (b, "ratio"), [] (float v) { return v >= 19.95f ? juce::String ("INF:1") : juce::String (v, 1) + ":1"; });
        addCell (Proc::bandId (b, "att"),   [] (float v) { return formatMs (v); });
        addCell (Proc::bandId (b, "rel"),   [] (float v) { return formatMs (v); });
        addCell (Proc::bandId (b, "gain"),  [] (float v) { return formatDb (v, true); });

        auto& ui = bandUi[(size_t) b];
        ui.solo.getProperties().set ("ledColour", (int) bandColours[b].getARGB());
        addAndMakeVisible (ui.solo);
        ui.soloAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, Proc::bandId (b, "solo"), ui.solo);
    }

    for (int i = 0; i < Proc::numCrossovers; ++i)
        addCell (Proc::crossoverId (i), [] (float v) { return formatHz (v); });
    addCell ("knee", [] (float v) { return formatDb (v); });
    addCell ("out",  [] (float v) { return formatDb (v, true); });

    for (int b = 0; b < Proc::numBands; ++b)
        addMeter (bandMeterTitles[b], MeterKind::gainReduction, 24.0f, [this, b] { return bandGr[(size_t) b] = rack::meterTake (proc.bandReductionDb[(size_t) b]); });
    addMeter ("OUT", MeterKind::level, 48.0f, [this] { return rack::meterTake (proc.outputLevel); });

    finishSetup();
}

RackMultiCompressorEditor::Cell& RackMultiCompressorEditor::addCell (const juce::String& id, std::function<juce::String (float)> format)
{
    auto c = std::make_unique<Cell>();
    c->id = id;
    c->format = std::move (format);
    setupRotary (c->slider, proc.apvts, id);
    addAndMakeVisible (c->slider);
    c->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, c->slider);
    cells.push_back (std::move (c));
    return *cells.back();
}

// a soloed band silences the others; an inactive band's knobs are dimmed
bool RackMultiCompressorEditor::bandActive (int band) const
{
    bool anySolo = false;
    for (int b = 0; b < RackMultiCompressorProcessor::numBands; ++b)
        anySolo = anySolo || raw (RackMultiCompressorProcessor::bandId (b, "solo")) > 0.5f;
    return ! anySolo || raw (RackMultiCompressorProcessor::bandId (band, "solo")) > 0.5f;
}

void RackMultiCompressorEditor::update()
{
    for (int b = 0; b < RackMultiCompressorProcessor::numBands; ++b)
        for (int k = 0; k < kCols; ++k)
            cells[(size_t) (b * kCols + k)]->slider.setAlpha (bandActive (b) ? 1.0f : 0.4f);

    display.refresh (bandGr);
    repaint (controlsLeft(), kRowsY - 4, controlsRight() - controlsLeft(), getHeight() - kRowsY);
}

void RackMultiCompressorEditor::resized()
{
    PanelEditor::resized();

    const int left = controlsLeft(), right = controlsRight();
    const int knobsLeft = left + kBandCell;
    const int step = (right - knobsLeft) / kCols;

    display.setBounds (left + 6, kDisplayY, right - left - 12, kDisplayH);

    for (int row = 0; row < 5; ++row)
    {
        const int y = row < 4 ? kRowsY + row * kRowH : kGlobalY;
        for (int k = 0; k < kCols; ++k)
            cells[(size_t) (row * kCols + k)]->slider.setBounds (knobsLeft + k * step + (step - kKnob) / 2, y, kKnob, kKnob);

        if (row < 4)
            bandUi[(size_t) row].solo.setBounds (left + 2, y + 6, 22, 22);
    }
}

void RackMultiCompressorEditor::paint (juce::Graphics& g)
{
    PanelEditor::paint (g);   // plate, brand block, meters

    using Proc = RackMultiCompressorProcessor;
    const int left = controlsLeft(), right = controlsRight();
    const int knobsLeft = left + kBandCell;
    const int step = (right - knobsLeft) / kCols;

    std::array<float, Proc::numCrossovers> f {};
    for (int i = 0; i < Proc::numCrossovers; ++i)
        f[(size_t) i] = raw (Proc::crossoverId (i));
    f = Proc::orderedCrossovers (f, proc.sampleRateForGui.load());

    auto columnHeader = [&] (int y, const char* const* names)
    {
        g.setColour (rack::ink);
        g.setFont (rack::label (11.0f));
        for (int k = 0; k < kCols; ++k)
            g.drawText (names[k], knobsLeft + k * step, y, step, 14, juce::Justification::centred);
    };

    columnHeader (kColHeaderY, bandColumns);
    columnHeader (kGlobalHeaderY, globalColumns);

    // thin divider above the global row
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.drawHorizontalLine (kGlobalHeaderY - 4, (float) left, (float) right);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawHorizontalLine (kGlobalHeaderY - 3, (float) left, (float) right);

    for (int row = 0; row < 5; ++row)
    {
        const int y = row < 4 ? kRowsY + row * kRowH : kGlobalY;
        const bool active = row == 4 || bandActive (row);

        if (row < 4)
        {
            const float lo = row == 0 ? 20.0f : f[(size_t) row - 1];
            const float hi = row == 3 ? 20000.0f : f[(size_t) row];

            g.setColour (rack::ink.withAlpha (active ? 1.0f : 0.45f));
            g.setFont (rack::label (11.0f));
            g.drawText (bandNames[row], left + 26, y + 6, kBandCell - 26, 14, juce::Justification::centredLeft);
            g.setFont (rack::label (8.5f, false));
            g.drawText (compactHz (lo) + " - " + compactHz (hi), left + 26, y + 20, kBandCell - 22, 12, juce::Justification::centredLeft);
            g.drawText ("SOLO", left + 2, y + 32, 22, 10, juce::Justification::centred);
        }

        for (int k = 0; k < kCols; ++k)
        {
            const auto& c = *cells[(size_t) (row * kCols + k)];
            drawReadout (g, { (float) (knobsLeft + k * step) + 8.0f, (float) (y + kKnob), (float) step - 16.0f, (float) kReadoutH },
                         c.format (raw (c.id)), ! active, 10.0f);
        }
    }
}
