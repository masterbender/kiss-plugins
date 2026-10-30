#include "PluginEditor.h"

namespace
{
    constexpr int kWidth = 1100, kHeight = 380;
    constexpr int kEar = 36;
    constexpr int kBrandPanel = 140, kRightPanel = 120;
    constexpr int kDisplayY = 38, kDisplayH = 200;
    constexpr int kHeaderY = 248;
    constexpr int kKnobSize = 62, kKnobY = 272;
    constexpr int kReadoutY = 334, kLabelY = 352;

    juce::String formatHz (float hz)
    {
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String ((int) std::round (hz)) + " Hz";
    }

    juce::String formatDb (float db)
    {
        return (db > 0.0f ? "+" : "") + juce::String (db, 1) + " dB";
    }

    void setupKnob (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts, juce::Slider& s, const juce::String& id)
    {
        auto* param = apvts.getParameter (id);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        parent.addAndMakeVisible (s);
    }
}

RackEQEditor::RackEQEditor (RackEQProcessor& p)
    : AudioProcessorEditor (&p), proc (p), display (p)
{
    setLookAndFeel (&laf);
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
            setupKnob (*this, proc.apvts, knob.slider, knob.id);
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
    setupKnob (*this, proc.apvts, outKnob.slider, "out");
    outKnob.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out", outKnob.slider);

    bypassButton.getProperties().set ("bypass", true);
    addAndMakeVisible (bypassButton);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassButton);

    setSize (kWidth, kHeight);
    timerCallback();
    startTimerHz (30);
}

RackEQEditor::~RackEQEditor() { setLookAndFeel (nullptr); }

bool RackEQEditor::knobDimmed (int band, size_t knob) const
{
    const int type = (int) proc.apvts.getRawParameterValue (RackEQProcessor::bandId (band, "type"))->load();
    const bool on = proc.apvts.getRawParameterValue (RackEQProcessor::bandId (band, "on"))->load() > 0.5f;
    return ! on || (knob == 1 && ! eq::usesGain (type));
}

void RackEQEditor::timerCallback()
{
    meter = proc.outputLevel.load();

    for (int b = 0; b < RackEQProcessor::numBands; ++b)
    {
        auto& ui = bandUi[(size_t) b];
        const int type = (int) proc.apvts.getRawParameterValue (RackEQProcessor::bandId (b, "type"))->load();
        ui.type.setButtonText (eq::typeName (juce::jlimit (0, eq::numTypes - 1, type)));
        for (size_t k = 0; k < 3; ++k)
            ui.knobs[k].slider.setAlpha (knobDimmed (b, k) ? 0.4f : 1.0f);
    }

    display.repaint();
    repaint (kEar + kBrandPanel, kLabelY - 20, getWidth() - 2 * kEar - kBrandPanel, 20);
    repaint (getWidth() - kEar - 64, 20, 60, kDisplayH + 4);
}

void RackEQEditor::resized()
{
    bypassButton.setBounds (kEar + 14, getHeight() - 38, 108, 24);
    const int left = kEar + kBrandPanel, right = getWidth() - kEar - kRightPanel;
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
            ui.knobs[k].slider.setBounds (x0 + (int) k * col + (col - kKnobSize) / 2, kKnobY, kKnobSize, kKnobSize);
    }

    outKnob.slider.setBounds (right + (kRightPanel - kKnobSize) / 2, kKnobY, kKnobSize, kKnobSize);
}

juce::String RackEQEditor::readoutFor (int band, size_t k) const
{
    const auto& id = bandUi[(size_t) band].knobs[k].id;
    const float v = proc.apvts.getRawParameterValue (id)->load();
    if (k == 0) return formatHz (v);
    if (k == 1) return formatDb (v);
    return juce::String (v, 2);
}

void RackEQEditor::drawScrew (juce::Graphics& g, juce::Point<float> c) const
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

void RackEQEditor::drawReadout (juce::Graphics& g, juce::Rectangle<float> box, const juce::String& text, bool dimmed) const
{
    g.setColour (juce::Colour (0xff140a08));
    g.fillRoundedRectangle (box, 2.0f);
    g.setColour (rack::ledAmber.withAlpha (dimmed ? 0.35f : 0.95f));
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::bold)));
    g.drawText (text, box.toNearestInt(), juce::Justification::centred);
}

void RackEQEditor::paint (juce::Graphics& g)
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
    g.drawText ("RACK-EQ", kEar + 14, 24, 120, 28, juce::Justification::centredLeft);
    g.setFont (rack::label (10.0f, false));
    g.drawText ("4-BAND PARAMETRIC", kEar + 14, 50, 120, 14, juce::Justification::centredLeft);
    g.setFont (rack::label (9.0f, false));
    g.drawText ("MODEL RQ-4", kEar + 14, 66, 120, 12, juce::Justification::centredLeft);

    const int left = kEar + kBrandPanel, right = getWidth() - kEar - kRightPanel;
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
            g.drawText (bandUi[(size_t) b].knobs[k].name, cx, kLabelY, col, 16, juce::Justification::centred);
            drawReadout (g, { (float) cx + 3.0f, (float) kReadoutY, (float) col - 6.0f, 16.0f }, readoutFor (b, k), dimmed);
        }
    }

    // output knob label + readout
    {
        const int cx = right + (kRightPanel - col) / 2;
        g.setColour (rack::ink);
        g.setFont (rack::label (11.0f));
        g.drawText ("OUTPUT", cx, kLabelY, col, 16, juce::Justification::centred);
        drawReadout (g, { (float) cx + 3.0f, (float) kReadoutY, (float) col - 6.0f, 16.0f },
                     formatDb (proc.apvts.getRawParameterValue ("out")->load()), false);
    }

    // 32-segment LED output meter with dB scale
    const int mx = getWidth() - kEar - 48;
    rack::drawLedMeter (g, { mx, 40, 12, 200 }, "OUT", rack::MeterKind::level,
                        juce::Decibels::gainToDecibels (meter, -60.0f), 48.0f);
}
