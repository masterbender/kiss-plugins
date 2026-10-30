// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "RackLookAndFeel.h"
#include "LedMeter.h"
#include "Format.h"

// Base editor for the 90s rack-unit look: brushed-metal faceplate with rack ears and screws, brand block, a row of
// rotary knobs with LED readouts, push-button switches, LED meters with dB scale and a bypass switch bottom-left.
//
// A plugin editor derives from this, describes its controls in the constructor (addKnob / addSwitch / addMeter)
// and calls finishSetup(). Plugins with a custom layout (the EQ) skip addKnob and paint their own controls on top
// of PanelEditor::paint().
namespace rack
{
    struct PanelConfig
    {
        juce::String title, subtitle, model;   // brand block, e.g. "RACK-COMP" / "STEREO COMPRESSOR" / "MODEL RC-1"
        int width = 960, height = 176;
        int brandPanel = 190;                  // width reserved left of the controls
        int rightPanel = 0;                    // width reserved right of the controls; 0 = derive from switches + meters
        int meterHeight = 92;
    };

    class PanelEditor : public juce::AudioProcessorEditor, protected juce::Timer
    {
    public:
        static constexpr int kEar = 36;
        static constexpr int kKnobSize = 74, kKnobY = 46;
        static constexpr int kReadoutY = 124, kLabelY = 142;
        static constexpr int kMeterPitch = 46;
        static constexpr float kMeterFloorDb = -60.0f;
        static constexpr float kLevelFallDbPerSec = 20.0f;   // output level (dBFS sample peak)
        static constexpr float kGrFallDbPerSec = 60.0f;      // gain reduction

        PanelEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& state, PanelConfig c)
            : AudioProcessorEditor (&p), apvts (state), cfg (std::move (c))
        {
            setLookAndFeel (&laf);

            bypassButton.getProperties().set ("bypass", true);
            addAndMakeVisible (bypassButton);
            bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "bypass", bypassButton);
        }

        ~PanelEditor() override { setLookAndFeel (nullptr); }

        void paint (juce::Graphics& g) override
        {
            paintPlate (g);

            if (! knobs.empty())
                paintKnobStrip (g);

            paintSwitchLabels (g);
            paintMeters (g);
        }

        void resized() override
        {
            bypassButton.setBounds (kEar + 14, getHeight() - 38, 108, 24);

            const int left = controlsLeft(), right = controlsRight();
            const int step = knobs.empty() ? 0 : (right - left) / (int) knobs.size();

            for (size_t i = 0; i < knobs.size(); ++i)
                knobs[i]->slider.setBounds (left + (int) i * step + (step - kKnobSize) / 2, kKnobY, kKnobSize, kKnobSize);

            for (size_t i = 0; i < switches.size(); ++i)
                switches[i]->button.setBounds (right + 4 + (int) i * 58, 38, 52, 84);
        }

    protected:
        // ---- description of the controls (call from the derived constructor) -------------------------------------

        // Rotary knob bound to parameter `id`. `readout` produces the LED text, `dimmed` greys the knob out.
        juce::Slider& addKnob (const juce::String& id, const juce::String& name,
                               std::function<juce::String()> readout, std::function<bool()> dimmed = {})
        {
            auto k = std::make_unique<Knob>();
            k->id = id;
            k->name = name;
            k->readout = std::move (readout);
            k->dimmed = std::move (dimmed);
            setupRotary (k->slider, apvts, id);
            addAndMakeVisible (k->slider);
            k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, k->slider);
            knobs.push_back (std::move (k));
            return knobs.back()->slider;
        }

        // Push button with LED, labelled on two lines underneath.
        juce::ToggleButton& addSwitch (const juce::String& id, const juce::String& line1, const juce::String& line2)
        {
            auto s = std::make_unique<Switch>();
            s->line1 = line1;
            s->line2 = line2;
            addAndMakeVisible (s->button);
            s->attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, id, s->button);
            switches.push_back (std::move (s));
            return switches.back()->button;
        }

        // LED meter. Level meters read a linear peak (0..1) and span -span..0 dB; gain-reduction meters read dB of
        // reduction (0..span) and get their own release ballistics. Meters are laid out right to left.
        void addMeter (const juce::String& title, MeterKind kind, float span, std::function<float()> source)
        {
            meters.push_back ({ title, kind, span, std::move (source), kind == MeterKind::level ? kMeterFloorDb : 0.0f });
        }

        // Call at the end of the derived constructor, once all controls are described.
        void finishSetup()
        {
            if (cfg.rightPanel == 0)
                cfg.rightPanel = (switches.empty() ? 0 : 114) + kMeterPitch * (int) meters.size();

            setSize (cfg.width, cfg.height);
            timerCallback();
            startTimerHz (30);
        }

        // Hook for the derived editor, called at 30 Hz before the standard repaint.
        virtual void update() {}

        // ---- helpers (also used by the EQ's custom layout) -------------------------------------------------------

        int controlsLeft() const  { return kEar + cfg.brandPanel; }
        int controlsRight() const { return getWidth() - kEar - cfg.rightPanel; }

        static void setupRotary (juce::Slider& s, juce::AudioProcessorValueTreeState& state, const juce::String& id)
        {
            auto* param = state.getParameter (id);
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
            s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        }

        static void drawReadout (juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text,
                                 bool dimmed, float fontSize = 10.5f)
        {
            g.setColour (juce::Colour (0xff140a08));
            g.fillRoundedRectangle (box, 2.0f);
            g.setColour (ledAmber.withAlpha (dimmed ? 0.35f : 0.95f));
            g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), fontSize, juce::Font::bold)));
            g.drawText (text, box.toNearestInt(), juce::Justification::centred);
        }

        void paintPlate (juce::Graphics& g) const
        {
            const auto bounds = getLocalBounds().toFloat();

            g.setGradientFill (juce::ColourGradient (plateTop, 0, 0, plateBot, 0, bounds.getHeight(), false));
            g.fillAll();

            // brushed-metal streaks
            juce::Random rnd (42);
            for (int y = 0; y < getHeight(); ++y)
            {
                g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (rnd.nextFloat() * 0.05f));
                g.drawHorizontalLine (y, 0.0f, bounds.getWidth());
            }

            // rack ears
            for (int side = 0; side < 2; ++side)
            {
                const float x = side == 0 ? 0.0f : bounds.getWidth() - kEar;
                g.setColour (juce::Colours::black.withAlpha (0.18f));
                g.fillRect (x, 0.0f, (float) kEar, bounds.getHeight());
                g.setColour (juce::Colours::black.withAlpha (0.5f));
                g.drawVerticalLine ((int) (side == 0 ? kEar : bounds.getWidth() - kEar), 0.0f, bounds.getHeight());
                drawScrew (g, { x + kEar * 0.5f, 22.0f });
                drawScrew (g, { x + kEar * 0.5f, bounds.getHeight() - 22.0f });
            }

            // top/bottom bevel
            g.setColour (juce::Colours::white.withAlpha (0.5f));
            g.drawHorizontalLine (0, 0.0f, bounds.getWidth());
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawHorizontalLine (getHeight() - 1, 0.0f, bounds.getWidth());

            // brand block
            const int w = cfg.brandPanel - 20;
            g.setColour (ink);
            g.setFont (label (21.0f));
            g.drawText (cfg.title, kEar + 14, 24, w, 28, juce::Justification::centredLeft);
            g.setFont (label (10.0f, false));
            g.drawText (cfg.subtitle, kEar + 14, 50, w, 14, juce::Justification::centredLeft);
            g.setFont (label (9.0f, false));
            g.drawText (cfg.model, kEar + 14, 66, w, 12, juce::Justification::centredLeft);
        }

        void paintMeters (juce::Graphics& g) const
        {
            for (size_t i = 0; i < meters.size(); ++i)
            {
                const auto& m = meters[i];
                drawLedMeter (g, meterBar (i), m.title, m.kind, m.smoothed, m.span);
            }
        }

    private:
        struct Knob
        {
            juce::Slider slider;
            juce::String id, name;
            std::function<juce::String()> readout;
            std::function<bool()> dimmed;
            std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        };

        struct Switch
        {
            juce::ToggleButton button;
            juce::String line1, line2;
            std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
        };

        struct Meter
        {
            juce::String title;
            MeterKind kind;
            float span;
            std::function<float()> source;
            float smoothed;   // dB: level meters -60..0 dBFS, gain-reduction meters 0..span dB
        };

        juce::Rectangle<int> meterBar (size_t i) const
        {
            const int fromRight = (int) meters.size() - 1 - (int) i;
            return { getWidth() - kEar - 48 - fromRight * kMeterPitch, 40, 12, cfg.meterHeight };
        }

        void paintKnobStrip (juce::Graphics& g) const
        {
            const int left = controlsLeft(), step = (controlsRight() - left) / (int) knobs.size();

            for (size_t i = 0; i < knobs.size(); ++i)
            {
                const int cx = left + (int) i * step;
                const bool dimmed = knobs[i]->dimmed && knobs[i]->dimmed();

                g.setColour (ink.withAlpha (dimmed ? 0.45f : 1.0f));
                g.setFont (label (11.0f));
                g.drawText (knobs[i]->name, cx, kLabelY, step, 16, juce::Justification::centred);
                drawReadout (g, { (float) cx + 8.0f, (float) kReadoutY, (float) step - 16.0f, 16.0f },
                             knobs[i]->readout(), dimmed);
            }
        }

        void paintSwitchLabels (juce::Graphics& g) const
        {
            g.setColour (ink);
            g.setFont (label (10.0f));
            for (size_t i = 0; i < switches.size(); ++i)
            {
                const int x = controlsRight() + 4 + (int) i * 58;
                g.drawText (switches[i]->line1, x, 126, 52, 12, juce::Justification::centred);
                g.drawText (switches[i]->line2, x, 138, 52, 12, juce::Justification::centred);
            }
        }

        static void drawScrew (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillEllipse (c.x - 8, c.y - 8, 16, 16);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe8e8e8), c.x - 6, c.y - 6,
                                                     juce::Colour (0xff8a8a8a), c.x + 6, c.y + 6, false));
            g.fillEllipse (c.x - 6, c.y - 6, 12, 12);
            g.setColour (juce::Colour (0xff3a3a3a));
            juce::Path slot;
            slot.addRectangle (-5.0f, -1.0f, 10.0f, 2.0f);
            g.fillPath (slot, juce::AffineTransform::rotation (0.5f).translated (c.x, c.y));
        }

        void timerCallback() override
        {
            // Meters in dB: instant attack, fixed fall rate (dB per second), independent of host buffer size.
            // Sources return the highest value since the previous tick (see rack::meterTake).
            const double now = juce::Time::getMillisecondCounterHiRes();
            const float dt = juce::jlimit (0.0f, 0.25f, (float) (now - lastTickMs) * 0.001f);
            lastTickMs = now;

            for (auto& m : meters)
            {
                const bool isLevel = m.kind == MeterKind::level;
                const float v = m.source();
                const float target = isLevel ? juce::Decibels::gainToDecibels (v, kMeterFloorDb) : v;
                const float fall = (isLevel ? kLevelFallDbPerSec : kGrFallDbPerSec) * dt;
                m.smoothed = target >= m.smoothed ? target : juce::jmax (target, m.smoothed - fall);
            }

            for (auto& k : knobs)
                if (k->dimmed)
                    k->slider.setAlpha (k->dimmed() ? 0.4f : 1.0f);

            update();

            if (! knobs.empty())
                repaint (controlsLeft(), kReadoutY, getWidth() - 2 * kEar - cfg.brandPanel, 18);

            if (! meters.empty())
            {
                const int x = meterBar (0).getX() - 16;
                repaint (x, 20, getWidth() - kEar - x, cfg.meterHeight + 40);
            }
        }

        juce::AudioProcessorValueTreeState& apvts;
        PanelConfig cfg;
        RackLookAndFeel laf;
        std::vector<std::unique_ptr<Knob>> knobs;
        std::vector<std::unique_ptr<Switch>> switches;
        std::vector<Meter> meters;
        double lastTickMs = juce::Time::getMillisecondCounterHiRes();
        juce::ToggleButton bypassButton;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelEditor)
    };
}
