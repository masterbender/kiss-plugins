#include "PluginEditor.h"

namespace
{
    constexpr int kWidth = 960, kHeight = 176; // ~2U proportions
    constexpr int kEar = 36;
    constexpr int kKnobSize = 74, kKnobY = 46;
    constexpr int kReadoutY = 124, kLabelY = 142;
    constexpr int kRightPanel = 200;           // width reserved right of the knobs
    constexpr int kBrandPanel = 190;           // width reserved left of the knobs
    constexpr size_t kMakeup = 5;

    juce::String formatMs (float ms)
    {
        return ms >= 1000.0f ? juce::String (ms / 1000.0f, 2) + " s" : juce::String (ms, ms < 100.0f ? 1 : 0) + " ms";
    }

    juce::String formatDb (float db, bool signedValue = false)
    {
        return (signedValue && db > 0.05f ? "+" : "") + juce::String (db, 1) + " dB";
    }
}

RackCompressorEditor::RackCompressorEditor (RackCompressorProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);

    const char* ids[]   = { "threshold", "ratio", "attack", "release", "knee", "makeup", "mix" };
    const char* names[] = { "THRESHOLD", "RATIO", "ATTACK", "RELEASE", "KNEE", "MAKEUP", "MIX" };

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

    addAndMakeVisible (autoButton);
    addAndMakeVisible (scButton);
    autoAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "auto", autoButton);
    scAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "schpf", scButton);

    bypassButton.getProperties().set ("bypass", true);
    addAndMakeVisible (bypassButton);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bypass", bypassButton);

    setSize (kWidth, kHeight);
    timerCallback();
    startTimerHz (30);
}

RackCompressorEditor::~RackCompressorEditor() { setLookAndFeel (nullptr); }

void RackCompressorEditor::timerCallback()
{
    // fast attack, slow release ballistics for both meters
    const float gr = proc.gainReductionDb.load();
    grMeter = gr > grMeter ? gr : grMeter * 0.85f;
    outMeter = proc.outputLevel.load();

    // manual makeup is ignored while auto gain is on
    knobs[kMakeup].slider.setAlpha (autoButton.getToggleState() ? 0.4f : 1.0f);

    repaint (kEar + kBrandPanel, kReadoutY, getWidth() - 2 * kEar - kBrandPanel, 18);
    repaint (getWidth() - kEar - 90, 20, 90, getHeight() - 40);
}

void RackCompressorEditor::resized()
{
    bypassButton.setBounds (kEar + 14, getHeight() - 38, 108, 24);
    const int left = kEar + kBrandPanel, right = getWidth() - kEar - kRightPanel;
    const int step = (right - left) / (int) knobs.size();

    for (size_t i = 0; i < knobs.size(); ++i)
        knobs[i].slider.setBounds (left + (int) i * step + (step - kKnobSize) / 2, kKnobY, kKnobSize, kKnobSize);

    autoButton.setBounds (right + 4, 38, 52, 84);
    scButton.setBounds (right + 62, 38, 52, 84);
}

juce::String RackCompressorEditor::readoutFor (size_t i) const
{
    const auto& id = knobs[i].id;
    const auto raw = [this] (const char* n) { return proc.apvts.getRawParameterValue (n)->load(); };

    if (id == "threshold") return formatDb (raw ("threshold"));
    if (id == "ratio")     return raw ("ratio") >= 19.95f ? juce::String ("INF:1") : juce::String (raw ("ratio"), 1) + ":1";
    if (id == "attack" || id == "release") return formatMs (raw (id.toRawUTF8()));
    if (id == "knee")      return formatDb (raw ("knee"));
    if (id == "makeup")
        return formatDb (autoButton.getToggleState()
                             ? RackCompressorProcessor::autoMakeupDb (raw ("threshold"), raw ("ratio"))
                             : raw ("makeup"), true);
    return juce::String ((int) std::round (raw ("mix") * 100.0f)) + " %";
}

void RackCompressorEditor::drawScrew (juce::Graphics& g, juce::Point<float> c) const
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

void RackCompressorEditor::paint (juce::Graphics& g)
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
    g.drawText ("RACK-COMP", kEar + 14, 24, 160, 28, juce::Justification::centredLeft);
    g.setFont (rack::label (10.0f, false));
    g.drawText ("STEREO COMPRESSOR", kEar + 14, 50, 150, 14, juce::Justification::centredLeft);
    g.setFont (rack::label (9.0f, false));
    g.drawText ("MODEL RC-1", kEar + 14, 66, 150, 12, juce::Justification::centredLeft);

    const int left = kEar + kBrandPanel, right = getWidth() - kEar - kRightPanel;
    const int step = (right - left) / (int) knobs.size();


    // knob labels + LED-style readouts
    const bool autoOn = autoButton.getToggleState();
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int cx = left + (int) i * step;
        const bool dimmed = i == kMakeup && autoOn;

        g.setColour (rack::ink.withAlpha (dimmed ? 0.45f : 1.0f));
        g.setFont (rack::label (11.0f));
        g.drawText (knobs[i].name, cx, kLabelY, step, 16, juce::Justification::centred);

        const auto box = juce::Rectangle<float> ((float) cx + 8.0f, (float) kReadoutY, (float) step - 16.0f, 16.0f);
        g.setColour (juce::Colour (0xff140a08));
        g.fillRoundedRectangle (box, 2.0f);
        g.setColour (rack::ledAmber.withAlpha (dimmed ? 0.6f : 0.95f));
        g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 10.5f, juce::Font::bold)));
        g.drawText (readoutFor (i), box.toNearestInt(), juce::Justification::centred);
    }

    // button labels
    const int bx = right;
    g.setColour (rack::ink);
    g.setFont (rack::label (10.0f));
    g.drawText ("AUTO", bx + 4, 126, 52, 12, juce::Justification::centred);
    g.drawText ("GAIN", bx + 4, 138, 52, 12, juce::Justification::centred);
    g.drawText ("SC",   bx + 62, 126, 52, 12, juce::Justification::centred);
    g.drawText ("HPF",  bx + 62, 138, 52, 12, juce::Justification::centred);

    // meters: gain reduction (0..24 dB, fills downward) and output level (-48..0 dB), each with its own dB scale
    const float outDb = juce::Decibels::gainToDecibels (outMeter, -60.0f);
    rack::drawLedMeter (g, { bx + 118, 40, 12, 92 }, "GR",  rack::MeterKind::gainReduction, grMeter, 24.0f);
    rack::drawLedMeter (g, { bx + 164, 40, 12, 92 }, "OUT", rack::MeterKind::level, outDb, 48.0f);
}
