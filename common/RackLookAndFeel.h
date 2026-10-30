// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// 90s rack-unit look: brushed-metal faceplate, chunky knurled knobs, amber/red LEDs.
namespace rack
{
    const juce::Colour plateTop   { 0xffd9d6cf };
    const juce::Colour plateBot   { 0xffb9b5ad };
    const juce::Colour ink        { 0xff1c1c1e };
    const juce::Colour ledOn      { 0xffff3b1f };
    const juce::Colour ledAmber   { 0xffffb020 };
    const juce::Colour ledOff     { 0xff3a1612 };

    const juce::Colour bandColours[4] { juce::Colour (0xffff5a3c), juce::Colour (0xffffb020),
                                        juce::Colour (0xff6cd44a), juce::Colour (0xff4ac0ff) };

    inline juce::Font label (float h, bool bold = true)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

class RackLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (7.0f);
        const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);

        // tick marks
        g.setColour (rack::ink);
        for (int t = 0; t <= 10; ++t)
        {
            const float a = startAngle + (float) t / 10.0f * (endAngle - startAngle);
            const float r0 = r + 1.0f, r1 = r + (t % 5 == 0 ? 6.0f : 4.0f);
            g.drawLine (c.x + std::sin (a) * r0, c.y - std::cos (a) * r0,
                        c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, t % 5 == 0 ? 1.6f : 1.0f);
        }

        const float kr = r - 2.0f;

        // drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - kr + 2.0f, c.y - kr + 3.0f, kr * 2.0f, kr * 2.0f);

        // knurled skirt
        g.setColour (juce::Colour (0xff111113));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
        const int teeth = 36;
        g.setColour (juce::Colour (0xff2a2a2e));
        for (int i = 0; i < teeth; ++i)
        {
            const float a = juce::MathConstants<float>::twoPi * (float) i / (float) teeth;
            g.drawLine (c.x + std::sin (a) * (kr - 3.0f), c.y - std::cos (a) * (kr - 3.0f),
                        c.x + std::sin (a) * kr,          c.y - std::cos (a) * kr, 1.4f);
        }

        // cap with gradient
        const float cr = kr * 0.78f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff55555a), c.x - cr, c.y - cr,
                                                 juce::Colour (0xff1b1b1e), c.x + cr, c.y + cr, false));
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.drawEllipse (c.x - cr, c.y - cr, cr * 2.0f, cr * 2.0f, 1.0f);

        // pointer
        juce::Path p;
        p.addRoundedRectangle (-1.8f, -cr + 2.0f, 3.6f, cr * 0.55f, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.92f));
        g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        if (b.getProperties().contains ("bypass"))   // compact bypass switch: rocker + LED + label
        {
            const auto area = b.getLocalBounds().toFloat();
            const bool on = b.getToggleState();
            const auto btn = juce::Rectangle<float> (34.0f, 22.0f).withCentre ({ area.getX() + 17.0f, area.getCentreY() });
            const auto led = juce::Rectangle<float> (14.0f, 14.0f).withCentre ({ btn.getRight() + 14.0f, area.getCentreY() });

            if (on)
            {
                g.setColour (rack::ledOn.withAlpha (0.25f));
                g.fillEllipse (led.expanded (5.0f));
            }
            g.setColour (on ? rack::ledOn : rack::ledOff);
            g.fillEllipse (led);
            g.setColour (juce::Colours::white.withAlpha (on ? 0.5f : 0.15f));
            g.fillEllipse (led.reduced (4.0f).translated (-1.0f, -1.5f));

            g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xff2a2a2e : 0xff5a5a60), btn.getX(), btn.getY(),
                                                     juce::Colour (on ? 0xff4a4a50 : 0xff1c1c1f), btn.getX(), btn.getBottom(), false));
            g.fillRoundedRectangle (btn, 3.0f);

            g.setColour (rack::ink);
            g.setFont (rack::label (10.0f));
            g.drawText ("BYPASS", juce::Rectangle<float> (led.getRight() + 6.0f, area.getY(), 50.0f, area.getHeight()).toNearestInt(),
                        juce::Justification::centredLeft);
            return;
        }

        if (b.getProperties().contains ("ledColour"))   // compact per-band on/off LED
        {
            const auto col = juce::Colour ((juce::uint32) (int) b.getProperties()["ledColour"]);
            const bool lit = b.getToggleState();
            const auto led = juce::Rectangle<float> (14.0f, 14.0f).withCentre (b.getLocalBounds().toFloat().getCentre());
            if (lit)
            {
                g.setColour (col.withAlpha (0.25f));
                g.fillEllipse (led.expanded (5.0f));
            }
            g.setColour (lit ? col : col.darker (0.85f));
            g.fillEllipse (led);
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.drawEllipse (led, 1.5f);
            g.setColour (juce::Colours::white.withAlpha (lit ? 0.5f : 0.15f));
            g.fillEllipse (led.reduced (4.0f).translated (-1.0f, -1.5f));
            return;
        }

        auto area = b.getLocalBounds().toFloat();
        const auto led = juce::Rectangle<float> (14.0f, 14.0f).withCentre ({ area.getCentreX(), area.getY() + 12.0f });

        // chunky rocker-style push button
        auto btn = juce::Rectangle<float> (34.0f, 22.0f).withCentre ({ area.getCentreX(), area.getBottom() - 16.0f });
        const bool on = b.getToggleState();

        if (on)
        {
            g.setColour (rack::ledOn.withAlpha (0.25f));
            g.fillEllipse (led.expanded (6.0f));
        }
        g.setColour (on ? rack::ledOn : rack::ledOff);
        g.fillEllipse (led);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (led, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.5f : 0.15f));
        g.fillEllipse (led.reduced (4.0f).translated (-1.0f, -1.5f));

        g.setGradientFill (juce::ColourGradient (juce::Colour (on ? 0xff2a2a2e : 0xff5a5a60), btn.getX(), btn.getY(),
                                                 juce::Colour (on ? 0xff4a4a50 : 0xff1c1c1f), btn.getX(), btn.getBottom(), false));
        g.fillRoundedRectangle (btn, 3.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (down ? 0xff2a2a2e : 0xff5a5a60), r.getX(), r.getY(),
                                                 juce::Colour (down ? 0xff4a4a50 : 0xff1c1c1f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        if (over)
        {
            g.setColour (juce::Colours::white.withAlpha (0.25f));
            g.drawRoundedRectangle (r, 3.0f, 1.2f);
        }
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (rack::ledAmber);
        g.setFont (rack::label (10.0f));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }
};
