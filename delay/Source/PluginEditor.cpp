#include "PluginEditor.h"

namespace
{
    constexpr int kWidth = 960, kHeight = 176; // ~2U proportions
    constexpr int kEar = 36;
    constexpr int kKnobSize = 74, kKnobY = 46;
    constexpr int kReadoutY = 124, kLabelY = 142;
    constexpr int kRightPanel = 160;           // width reserved right of the knobs
    constexpr int kBrandPanel = 190;           // width reserved left of the knobs
    constexpr size_t kTime = 0, kDivision = 1;

    juce::String formatHz (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String ((int) std::round (hz)) + " Hz";
    }

    juce::String formatTime (float ms)
    {
        return ms >= 1000.0f ? juce::String (ms / 1000.0f, 2) + " s" : juce::String (ms, ms < 100.0f ? 1 : 0) + " ms";
    }
}

RackDelayEditor::RackDelayEditor (RackDelayProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    const char* ids[]   = { "time", "division", "feedback", "lowcut", "highcut", "mod", "mix" };
    const char* names[] = { "TIME", "NOTE", "FEEDBACK", "LOW CUT", "HIGH CUT", "WOBBLE", "MIX" };

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.id = ids[i];
        k.name = names[i];
        auto* param = proc.apvts.getParameter (ids[i]);
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        addAndMakeVisible (k.slider);
        k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
    }

    addAndMakeVisible (syncButton);
    addAndMakeVisible (pingPong);
    syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sync", syncButton);
    pingPongAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "pingpong", pingPong);

    bypassButton.getProperties().set ("bypass", true);
    addAndMakeVisible (bypassButton);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassButton);

    setSize (kWidth, kHeight);
    timerCallback();
    startTimerHz (30);
}

RackDelayEditor::~RackDelayEditor() { setLookAndFeel (nullptr); }

void RackDelayEditor::timerCallback()
{
    meter = proc.outputLevel.load();

    // whichever of TIME / NOTE is inactive gets dimmed
    const bool synced = syncButton.getToggleState();
    knobs[kTime].slider.setAlpha (synced ? 0.4f : 1.0f);
    knobs[kDivision].slider.setAlpha (synced ? 1.0f : 0.4f);

    repaint (kEar + kBrandPanel, kReadoutY, getWidth() - 2 * kEar - kBrandPanel, 18);
    repaint (getWidth() - kEar - 64, 20, 60, getHeight() - 60);
}

void RackDelayEditor::resized()
{
    bypassButton.setBounds (kEar + 14, getHeight() - 38, 108, 24);
    const int left = kEar + kBrandPanel, right = getWidth() - kEar - kRightPanel;
    const int step = (right - left) / (int) knobs.size();

    for (size_t i = 0; i < knobs.size(); ++i)
        knobs[i].slider.setBounds (left + (int) i * step + (step - kKnobSize) / 2, kKnobY, kKnobSize, kKnobSize);

    syncButton.setBounds (right + 4, 38, 52, 84);
    pingPong.setBounds (right + 62, 38, 52, 84);
}

juce::String RackDelayEditor::readoutFor (size_t i) const
{
    const auto& id = knobs[i].id;
    if (i == kTime)     return formatTime (proc.effectiveDelayMs.load());   // actual time, free or synced
    if (id == "division") return proc.apvts.getParameter (id)->getCurrentValueAsText();
    if (id == "feedback" || id == "mod" || id == "mix")
        return juce::String ((int) std::round (proc.apvts.getRawParameterValue (id)->load() * 100.0f)) + " %";
    return formatHz (proc.apvts.getRawParameterValue (id)->load());
}

void RackDelayEditor::drawScrew (juce::Graphics& g, juce::Point<float> c) const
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

void RackDelayEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // faceplate
    g.setGradientFill (juce::ColourGradient (rack::plateTop, 0, 0, rack::plateBot, 0, bounds.getHeight(), false));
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

    // brand block (left)
    g.setColour (rack::ink);
    g.setFont (rack::label (21.0f));
    g.drawText ("RACK-DELAY", kEar + 14, 24, 160, 28, juce::Justification::centredLeft);
    g.setFont (rack::label (10.0f, false));
    g.drawText ("DIGITAL STEREO DELAY", kEar + 14, 50, 150, 14, juce::Justification::centredLeft);
    g.setFont (rack::label (9.0f, false));
    g.drawText ("MODEL RD-1", kEar + 14, 66, 150, 12, juce::Justification::centredLeft);

    const int left = kEar + kBrandPanel, right = getWidth() - kEar - kRightPanel;
    const int step = (right - left) / (int) knobs.size();


    // knob labels + LED-style readouts
    const bool synced = syncButton.getToggleState();
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int cx = left + (int) i * step;
        const bool dimmed = (i == kTime && synced) || (i == kDivision && ! synced);

        g.setColour (rack::ink.withAlpha (dimmed ? 0.45f : 1.0f));
        g.setFont (rack::label (11.0f));
        g.drawText (knobs[i].name, cx, kLabelY, step, 16, juce::Justification::centred);

        const auto box = juce::Rectangle<float> ((float) cx + 8.0f, (float) kReadoutY, (float) step - 16.0f, 16.0f);
        g.setColour (juce::Colour (0xff140a08));
        g.fillRoundedRectangle (box, 2.0f);
        g.setColour (rack::ledAmber.withAlpha (dimmed ? 0.35f : 0.95f));
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::bold)));
        g.drawText (readoutFor (i), box.toNearestInt(), juce::Justification::centred);
    }

    // button labels
    const int bx = right;
    g.setColour (rack::ink);
    g.setFont (rack::label (10.0f));
    g.drawText ("TEMPO", bx + 4, 126, 52, 12, juce::Justification::centred);
    g.drawText ("SYNC",  bx + 4, 138, 52, 12, juce::Justification::centred);
    g.drawText ("PING",  bx + 62, 126, 52, 12, juce::Justification::centred);
    g.drawText ("PONG",  bx + 62, 138, 52, 12, juce::Justification::centred);

    // 32-segment LED output meter with dB scale
    const int mx = getWidth() - kEar - 48;
    rack::drawLedMeter (g, { mx, 40, 12, 92 }, "OUT", rack::MeterKind::level,
                        juce::Decibels::gainToDecibels (meter, -60.0f), 48.0f);
}
