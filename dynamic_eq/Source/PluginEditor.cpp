// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginEditor.h"

namespace
{
    constexpr int kDisplayY = 38, kDisplayH = 140;
    constexpr int kHeaderY = 186;
    constexpr int kRowsY = 202, kRowH = 76;
    constexpr int kKnob = 56, kReadoutH = 15;
    constexpr int kBandCell = 110;          // on LED, type button, DYN LED
    constexpr int kCols = 7;
    constexpr int kRightPanel = 110;

    const char* columns[kCols] = { "FREQ", "GAIN", "Q", "THRESH", "RATIO", "ATTACK", "RELEASE" };
}

RackDynamicEQEditor::RackDynamicEQEditor (RackDynamicEQProcessor& p)
    : PanelEditor (p, p.apvts, { "RACK-DEQ", "4-BAND DYNAMIC EQ", "MODEL RD-4", 1060, kRowsY + 4 * kRowH + 14, 140, kRightPanel, 130 }),
      proc (p), display (p)
{
    using namespace rack;
    using Proc = RackDynamicEQProcessor;

    addAndMakeVisible (display);

    for (int b = 0; b < Proc::numBands; ++b)
    {
        addCell (Proc::bandId (b, "freq"), b, false, [] (float v) { return formatHz (v); });
        addCell (Proc::bandId (b, "gain"), b, false, [] (float v) { return formatDb (v, true); });
        addCell (Proc::bandId (b, "q"),    b, false, [] (float v) { return juce::String (v, 2); });
        addCell (Proc::bandId (b, "thr"),  b, true,  [] (float v) { return formatDb (v); });
        addCell (Proc::bandId (b, "ratio"), b, true, [] (float v) { return v >= 19.95f ? juce::String ("INF:1") : juce::String (v, 1) + ":1"; });
        addCell (Proc::bandId (b, "att"),  b, true,  [] (float v) { return formatMs (v); });
        addCell (Proc::bandId (b, "rel"),  b, true,  [] (float v) { return formatMs (v); });

        auto& ui = bandUi[(size_t) b];
        ui.on.getProperties().set ("ledColour", (int) bandColours[b].getARGB());
        ui.dyn.getProperties().set ("ledColour", (int) ledAmber.getARGB());
        addAndMakeVisible (ui.on);
        addAndMakeVisible (ui.dyn);
        ui.onAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, Proc::bandId (b, "on"), ui.on);
        ui.dynAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, Proc::bandId (b, "dyn"), ui.dyn);

        addAndMakeVisible (ui.type);
        ui.type.onClick = [this, b]
        {
            auto* t = proc.apvts.getParameter (Proc::bandId (b, "type"));
            const int cur = (int) std::round (t->convertFrom0to1 (t->getValue()));
            t->beginChangeGesture();
            t->setValueNotifyingHost (t->convertTo0to1 ((float) ((cur + 1) % Proc::numTypes)));
            t->endChangeGesture();
        };
    }

    addCell ("out", -1, false, [] (float v) { return formatDb (v, true); });

    addMeter ("OUT", MeterKind::level, 48.0f, [this] { return rack::meterTake (proc.outputLevel); });

    finishSetup();
}

RackDynamicEQEditor::Cell& RackDynamicEQEditor::addCell (const juce::String& id, int band, bool dynamicOnly,
                                                         std::function<juce::String (float)> format)
{
    auto c = std::make_unique<Cell>();
    c->id = id;
    c->band = band;
    c->dynamicOnly = dynamicOnly;
    c->format = std::move (format);
    setupRotary (c->slider, proc.apvts, id);
    addAndMakeVisible (c->slider);
    c->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, c->slider);
    cells.push_back (std::move (c));
    return *cells.back();
}

bool RackDynamicEQEditor::dimmed (const Cell& c) const
{
    return c.band >= 0 && (! bandOn (c.band) || (c.dynamicOnly && ! bandDyn (c.band)));
}

void RackDynamicEQEditor::update()
{
    for (int b = 0; b < RackDynamicEQProcessor::numBands; ++b)
    {
        const int type = juce::jlimit (0, RackDynamicEQProcessor::numTypes - 1,
                                       (int) raw (RackDynamicEQProcessor::bandId (b, "type")));
        bandUi[(size_t) b].type.setButtonText (eq::typeName (type));
    }

    for (auto& c : cells)
        c->slider.setAlpha (dimmed (*c) ? 0.4f : 1.0f);

    display.repaint();
    repaint (controlsLeft(), kRowsY - 4, getWidth() - kEar - controlsLeft(), getHeight() - kRowsY);
}

void RackDynamicEQEditor::resized()
{
    PanelEditor::resized();

    const int left = controlsLeft(), right = controlsRight();
    const int knobsLeft = left + kBandCell;
    const int step = (right - knobsLeft) / kCols;

    display.setBounds (left + 6, kDisplayY, right - left - 12, kDisplayH);

    for (int b = 0; b < RackDynamicEQProcessor::numBands; ++b)
    {
        const int y = kRowsY + b * kRowH;
        for (int k = 0; k < kCols; ++k)
            cells[(size_t) (b * kCols + k)]->slider.setBounds (knobsLeft + k * step + (step - kKnob) / 2, y, kKnob, kKnob);

        auto& ui = bandUi[(size_t) b];
        ui.on.setBounds (left + 2, y + 2, 22, 22);
        ui.type.setBounds (left + 30, y + 4, kBandCell - 38, 20);
        ui.dyn.setBounds (left + 2, y + 38, 22, 22);
    }

    // output knob in the right panel, level with the first row
    cells.back()->slider.setBounds (right + (kRightPanel - kKnob) / 2, kRowsY, kKnob, kKnob);
}

void RackDynamicEQEditor::paint (juce::Graphics& g)
{
    PanelEditor::paint (g);   // plate, brand block, meter

    const int left = controlsLeft(), right = controlsRight();
    const int knobsLeft = left + kBandCell;
    const int step = (right - knobsLeft) / kCols;

    g.setColour (rack::ink);
    g.setFont (rack::label (11.0f));
    for (int k = 0; k < kCols; ++k)
        g.drawText (columns[k], knobsLeft + k * step, kHeaderY, step, 14, juce::Justification::centred);
    g.drawText ("OUTPUT", right, kHeaderY, kRightPanel, 14, juce::Justification::centred);

    for (int b = 0; b < RackDynamicEQProcessor::numBands; ++b)
    {
        const int y = kRowsY + b * kRowH;
        g.setColour (rack::ink.withAlpha (bandOn (b) ? 1.0f : 0.45f));
        g.setFont (rack::label (8.5f));
        g.drawText ("ON", left + 2, y + 24, 22, 10, juce::Justification::centred);
        g.drawText ("DYN", left + 28, y + 42, 40, 14, juce::Justification::centredLeft);
    }

    for (size_t i = 0; i < cells.size(); ++i)
    {
        const auto& c = *cells[i];
        const bool isOut = c.band < 0;
        const int row = isOut ? 0 : c.band, k = isOut ? 0 : (int) i % kCols;
        const int x = isOut ? right + (kRightPanel - 90) / 2 : knobsLeft + k * step + 8;
        const int w = isOut ? 90 : step - 16;
        drawReadout (g, { (float) x, (float) (kRowsY + row * kRowH + kKnob), (float) w, (float) kReadoutH },
                     c.format (raw (c.id)), dimmed (c), 10.0f);
    }
}
