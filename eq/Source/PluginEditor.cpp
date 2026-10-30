// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginEditor.h"

namespace
{
    constexpr int kDisplayY = 38, kDisplayH = 200;
    constexpr int kHeaderY = 248;
    constexpr int kEqKnobSize = 62, kEqKnobY = 272;
    constexpr int kEqReadoutY = 334, kEqLabelY = 352;
}

RackEQEditor::RackEQEditor (RackEQProcessor& p)
    : PanelEditor (p, p.apvts, { "RACK-EQ", "4-BAND PARAMETRIC", "MODEL RQ-4", 1100, 380, 140, 120, kDisplayH }),
      proc (p), display (p)
{
    addAndMakeVisible (display);

    const char* ids[]   = { "freq", "gain", "q" };
    const char* names[] = { "FREQ", "GAIN", "Q" };

    for (int b = 0; b < RackEQProcessor::numBands; ++b)
    {
        auto& ui = bandUi[(size_t) b];
        for (size_t k = 0; k < 3; ++k)
        {
            auto& knob = ui.knobs[k];
            knob.id = RackEQProcessor::bandId (b, ids[k]);
            knob.name = names[k];
            setupRotary (knob.slider, proc.apvts, knob.id);
            addAndMakeVisible (knob.slider);
            knob.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, knob.id, knob.slider);
        }

        ui.on.getProperties().set ("ledColour", (int) rack::bandColours[b].getARGB());
        addAndMakeVisible (ui.on);
        ui.onAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, RackEQProcessor::bandId (b, "on"), ui.on);

        addAndMakeVisible (ui.type);
        ui.type.onClick = [this, b]
        {
            auto* t = proc.apvts.getParameter (RackEQProcessor::bandId (b, "type"));
            const int cur = (int) std::round (t->convertFrom0to1 (t->getValue()));
            t->beginChangeGesture();
            t->setValueNotifyingHost (t->convertTo0to1 ((float) ((cur + 1) % eq::numTypes)));
            t->endChangeGesture();
        };
    }

    outKnob.id = "out";
    outKnob.name = "OUTPUT";
    setupRotary (outKnob.slider, proc.apvts, "out");
    addAndMakeVisible (outKnob.slider);
    outKnob.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out", outKnob.slider);

    addMeter ("OUT", rack::MeterKind::level, 48.0f, [this] { return rack::meterTake (proc.outputLevel); });

    finishSetup();
}

bool RackEQEditor::knobDimmed (int band, size_t knob) const
{
    const int type = (int) proc.apvts.getRawParameterValue (RackEQProcessor::bandId (band, "type"))->load();
    const bool on = proc.apvts.getRawParameterValue (RackEQProcessor::bandId (band, "on"))->load() > 0.5f;
    return ! on || (knob == 1 && ! eq::usesGain (type));
}

void RackEQEditor::update()
{
    for (int b = 0; b < RackEQProcessor::numBands; ++b)
    {
        auto& ui = bandUi[(size_t) b];
        const int type = (int) proc.apvts.getRawParameterValue (RackEQProcessor::bandId (b, "type"))->load();
        ui.type.setButtonText (eq::typeName (juce::jlimit (0, eq::numTypes - 1, type)));
        for (size_t k = 0; k < 3; ++k)
            ui.knobs[k].slider.setAlpha (knobDimmed (b, k) ? 0.4f : 1.0f);
    }

    display.repaint();
    repaint (controlsLeft(), kEqLabelY - 20, getWidth() - 2 * kEar - 140, 20);
}

void RackEQEditor::resized()
{
    PanelEditor::resized();

    const int left = controlsLeft(), right = controlsRight(), rightPanel = getWidth() - kEar - right;
    const int step = (right - left) / RackEQProcessor::numBands;
    const int col = step / 3;

    display.setBounds (left + 6, kDisplayY, right - left - 12, kDisplayH);

    for (int b = 0; b < RackEQProcessor::numBands; ++b)
    {
        const int x0 = left + b * step;
        auto& ui = bandUi[(size_t) b];
        ui.on.setBounds (x0 + 12, kHeaderY, 24, 22);
        ui.type.setBounds (x0 + 44, kHeaderY + 1, step - 44 - 14, 20);
        for (size_t k = 0; k < 3; ++k)
            ui.knobs[k].slider.setBounds (x0 + (int) k * col + (col - kEqKnobSize) / 2, kEqKnobY, kEqKnobSize, kEqKnobSize);
    }

    outKnob.slider.setBounds (right + (rightPanel - kEqKnobSize) / 2, kEqKnobY, kEqKnobSize, kEqKnobSize);
}

juce::String RackEQEditor::readoutFor (int band, size_t k) const
{
    const auto& id = bandUi[(size_t) band].knobs[k].id;
    const float v = proc.apvts.getRawParameterValue (id)->load();
    if (k == 0) return rack::formatHz (v);
    if (k == 1) return rack::formatDb (v, true);
    return juce::String (v, 2);
}

void RackEQEditor::paint (juce::Graphics& g)
{
    PanelEditor::paint (g);   // plate, brand block, meter

    const int left = controlsLeft(), right = controlsRight(), rightPanel = getWidth() - kEar - right;
    const int step = (right - left) / RackEQProcessor::numBands;
    const int col = step / 3;

    // knob labels + LED readouts
    for (int b = 0; b < RackEQProcessor::numBands; ++b)
    {
        for (size_t k = 0; k < 3; ++k)
        {
            const int cx = left + b * step + (int) k * col;
            const bool dimmed = knobDimmed (b, k);

            g.setColour (rack::ink.withAlpha (dimmed ? 0.45f : 1.0f));
            g.setFont (rack::label (11.0f));
            g.drawText (bandUi[(size_t) b].knobs[k].name, cx, kEqLabelY, col, 16, juce::Justification::centred);
            drawReadout (g, { (float) cx + 3.0f, (float) kEqReadoutY, (float) col - 6.0f, 16.0f }, readoutFor (b, k), dimmed, 10.0f);
        }
    }

    // output knob label + readout
    const int cx = right + (rightPanel - col) / 2;
    g.setColour (rack::ink);
    g.setFont (rack::label (11.0f));
    g.drawText ("OUTPUT", cx, kEqLabelY, col, 16, juce::Justification::centred);
    drawReadout (g, { (float) cx + 3.0f, (float) kEqReadoutY, (float) col - 6.0f, 16.0f },
                 rack::formatDb (proc.apvts.getRawParameterValue ("out")->load(), true), false, 10.0f);
}
