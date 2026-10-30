// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Console look: dark faceplate, dark disc knobs with a white index line, lit lens buttons, cyan LED readouts.
namespace rack
{
    const juce::Colour plateTop   { 0xff3a3d42 };
    const juce::Colour plateBot   { 0xff25272b };
    const juce::Colour earColour  { 0xff17181a };
    const juce::Colour ink        { 0xffe9e6dc };   // silkscreen lettering
    const juce::Colour readoutBg  { 0xff0b0c0d };
    const juce::Colour readoutFg  { 0xff8df0ff };
    const juce::Colour ledOn      { 0xffff3b1f };
    const juce::Colour ledAmber   { 0xffffb020 };
    const juce::Colour ledOff     { 0xff3a1612 };

    const juce::Colour bandColours[4] { juce::Colour (0xffff5a3c), juce::Colour (0xffffb020),
                                        juce::Colour (0xff6cd44a), juce::Colour (0xff4ac0ff) };

    inline juce::Font label (float h, bool bold = true)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }

    // ---- LED light effects -----------------------------------------------------------------------------------------

    // Soft radial halo: bright near the centre, long faint tail, so a lit LED seems to light the plate around it.
    inline void drawGlow (juce::Graphics& g, juce::Point<float> c, float radius, juce::Colour col, float strength = 1.0f)
    {
        juce::ColourGradient grad (col.withAlpha (0.40f * strength), c.x, c.y, col.withAlpha (0.0f), c.x + radius, c.y, true);
        grad.addColour (0.35, col.withAlpha (0.14f * strength));
        grad.addColour (0.65, col.withAlpha (0.03f * strength));
        g.setGradientFill (grad);
        g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
    }

    // Round indicator LED: halo, dark bezel, glass body with a hot centre when lit, specular highlight.
    inline void drawRoundLed (juce::Graphics& g, juce::Rectangle<float> led, juce::Colour col, bool lit)
    {
        const auto c = led.getCentre();
        const float r = led.getWidth() * 0.5f;

        if (lit)
            drawGlow (g, c, r * 2.0f, col, 0.8f);

        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.fillEllipse (led.expanded (1.6f));
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.drawEllipse (led.expanded (1.6f), 0.8f);

        const auto hot = lit ? col.interpolatedWith (juce::Colours::white, 0.65f) : col.darker (0.93f);
        const auto edge = lit ? col.darker (0.45f) : col.darker (0.99f);
        juce::ColourGradient body (hot, c.x - r * 0.25f, c.y - r * 0.3f, edge, c.x + r, c.y + r, true);
        body.addColour (0.45, lit ? col : col.darker (0.96f));
        g.setGradientFill (body);
        g.fillEllipse (led);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (led, 1.0f);

        g.setColour (juce::Colours::white.withAlpha (lit ? 0.8f : 0.08f));         // specular
        g.fillEllipse (juce::Rectangle<float> (r * 0.8f, r * 0.5f).withCentre ({ c.x - r * 0.3f, c.y - r * 0.5f }));

        if (lit)                                                                   // light bouncing off the lower rim
        {
            juce::Path rim;
            rim.addCentredArc (c.x, c.y, r * 0.78f, r * 0.78f, 0.0f, 2.2f, 4.0f, true);
            g.setColour (col.brighter (0.4f).withAlpha (0.5f));
            g.strokePath (rim, juce::PathStrokeType (1.2f));
        }
    }

    // Square lens button: light spill on the plate, layered halo, lens with a hot core and top gloss.
    inline void drawLens (juce::Graphics& g, juce::Rectangle<float> lens, juce::Colour col, bool on)
    {
        const auto c = lens.getCentre();

        if (on)
        {
            drawGlow (g, c, lens.getWidth() * 0.6f, col, 0.6f);
            for (int i = 2; i >= 1; --i)
            {
                g.setColour (col.withAlpha (0.04f + 0.02f * (float) (3 - i)));
                g.fillRoundedRectangle (lens.expanded ((float) i * 1.5f), 4.0f + (float) i * 1.5f);
            }
        }

        g.setColour (juce::Colour (0xff0b0b0c));
        g.fillRoundedRectangle (lens.expanded (3.0f), 4.5f);

        g.setGradientFill (juce::ColourGradient (on ? col.brighter (0.35f) : col.darker (0.82f), lens.getX(), lens.getY(),
                                                 on ? col.darker (0.35f) : col.darker (0.96f), lens.getX(), lens.getBottom(), false));
        g.fillRoundedRectangle (lens, 3.0f);

        if (on)   // hot core: the lamp behind the lens
        {
            juce::ColourGradient core (juce::Colours::white.withAlpha (0.55f), c.x, c.y,
                                       juce::Colours::white.withAlpha (0.0f), c.x + lens.getWidth() * 0.55f, c.y, true);
            core.addColour (0.4, col.brighter (0.6f).withAlpha (0.25f));
            g.setGradientFill (core);
            g.fillRoundedRectangle (lens, 3.0f);
        }

        g.setColour (juce::Colours::black.withAlpha (0.4f));                       // inner edge
        g.drawRoundedRectangle (lens.reduced (0.5f), 3.0f, 1.0f);

        auto gloss = lens.reduced (2.5f).removeFromTop (lens.getHeight() * 0.32f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (on ? 0.5f : 0.07f), gloss.getX(), gloss.getY(),
                                                 juce::Colours::white.withAlpha (0.0f), gloss.getX(), gloss.getBottom(), false));
        g.fillRoundedRectangle (gloss, 2.0f);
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

        // dark disc with a soft top-down gradient
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c3e44), c.x, c.y - kr, juce::Colour (0xff17181b), c.x, c.y + kr, false));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

        // index line
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.drawLine (c.x + std::sin (angle) * kr * 0.25f, c.y - std::cos (angle) * kr * 0.25f,
                    c.x + std::sin (angle) * kr * 0.92f, c.y - std::cos (angle) * kr * 0.92f, 2.6f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        if (b.getProperties().contains ("bypass"))   // compact bypass switch: rocker + LED + label
        {
            const auto area = b.getLocalBounds().toFloat();
            const bool on = b.getToggleState();
            const auto frame = juce::Rectangle<float> (112.0f, 30.0f).withCentre ({ area.getX() + 58.0f, area.getCentreY() });
            const auto btn = juce::Rectangle<float> (34.0f, 22.0f).withCentre ({ frame.getX() + 22.0f, frame.getCentreY() });
            const auto led = juce::Rectangle<float> (14.0f, 14.0f).withCentre ({ btn.getRight() + 14.0f, frame.getCentreY() });

            // framed field so the control stands out from the plate; the frame turns red while bypassed
            g.setColour (on ? rack::ledOn.withAlpha (0.14f) : juce::Colours::white.withAlpha (0.06f));
            g.fillRoundedRectangle (frame, 5.0f);
            g.setColour (on ? rack::ledOn.withAlpha (0.8f) : juce::Colours::white.withAlpha (0.38f));
            g.drawRoundedRectangle (frame.reduced (0.5f), 5.0f, 1.2f);

            // silver rocker: raised when off, pressed in (darker, inset shadow) when bypassed
            g.setColour (juce::Colours::black.withAlpha (0.6f));
            g.fillRoundedRectangle (btn.expanded (1.5f), 4.0f);
            g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xff6a6c72) : juce::Colour (0xfff0f1f3), btn.getX(), btn.getY(),
                                                     on ? juce::Colour (0xff3c3e44) : juce::Colour (0xff868a92), btn.getX(), btn.getBottom(), false));
            g.fillRoundedRectangle (btn, 3.0f);
            g.setColour (juce::Colours::white.withAlpha (on ? 0.1f : 0.6f));
            g.drawLine (btn.getX() + 3.0f, btn.getY() + 1.0f, btn.getRight() - 3.0f, btn.getY() + 1.0f, 1.0f);
            g.setColour (juce::Colours::black.withAlpha (on ? 0.5f : 0.3f));
            g.drawRoundedRectangle (btn.reduced (0.5f), 3.0f, 1.0f);

            rack::drawRoundLed (g, led, rack::ledOn, on);

            g.setColour (on ? juce::Colour (0xffffe0d8) : rack::ink);
            g.setFont (rack::label (11.0f));
            g.drawText ("BYPASS", juce::Rectangle<float> (led.getRight() + 5.0f, frame.getY(), 46.0f, frame.getHeight()).toNearestInt(),
                        juce::Justification::centredLeft);
            return;
        }

        if (b.getProperties().contains ("ledColour"))   // compact per-band on/off LED
        {
            const auto col = juce::Colour ((juce::uint32) (int) b.getProperties()["ledColour"]);
            const bool lit = b.getToggleState();
            const auto led = juce::Rectangle<float> (14.0f, 14.0f).withCentre (b.getLocalBounds().toFloat().getCentre());
            rack::drawRoundLed (g, led, col, lit);
            return;
        }

        // square illuminated lens button
        const auto area = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const auto lens = juce::Rectangle<float> (34.0f, 26.0f).withCentre ({ area.getCentreX(), area.getY() + 26.0f });

        rack::drawLens (g, lens, rack::ledOn, on);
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
