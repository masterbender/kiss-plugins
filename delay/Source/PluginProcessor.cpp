#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    struct Division { const char* name; float beats; };   // beats = quarter notes

    constexpr Division divisions[] = {
        { "1/1",   4.0f },        { "1/2.",  3.0f },        { "1/2",   2.0f },
        { "1/4.",  1.5f },        { "1/2T",  4.0f / 3.0f }, { "1/4",   1.0f },
        { "1/8.",  0.75f },       { "1/4T",  2.0f / 3.0f }, { "1/8",   0.5f },
        { "1/16.", 0.375f },      { "1/8T",  1.0f / 3.0f }, { "1/16",  0.25f },
        { "1/16T", 1.0f / 6.0f }, { "1/32",  0.125f },
    };
    constexpr int numDivisions = (int) (sizeof (divisions) / sizeof (divisions[0]));
    constexpr int defaultDivision = 5;   // 1/4
}

RackDelayProcessor::RackDelayProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = apvts.getRawParameterValue ("bypass");
    timeParam     = apvts.getRawParameterValue ("time");
    syncParam     = apvts.getRawParameterValue ("sync");
    divisionParam = apvts.getRawParameterValue ("division");
    feedbackParam = apvts.getRawParameterValue ("feedback");
    lowCutParam   = apvts.getRawParameterValue ("lowcut");
    highCutParam  = apvts.getRawParameterValue ("highcut");
    modParam      = apvts.getRawParameterValue ("mod");
    mixParam      = apvts.getRawParameterValue ("mix");
    pingPongParam = apvts.getRawParameterValue ("pingpong");
}

juce::AudioProcessorValueTreeState::ParameterLayout RackDelayProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "time", 1 }, "Time",
           NormalisableRange<float> (1.0f, 2000.0f, 0.01f, 0.4f), 350.0f,
           AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "sync", 1 }, "Sync", false));

    StringArray names;
    for (auto& d : divisions) names.add (d.name);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "division", 1 }, "Division", names, defaultDivision));

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "feedback", 1 }, "Feedback",
           NormalisableRange<float> (0.0f, 0.95f, 0.001f), 0.4f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 1 }, "Low Cut",
           NormalisableRange<float> (20.0f, 2000.0f, 1.0f, 0.35f), 20.0f,
           AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "highcut", 1 }, "High Cut",
           NormalisableRange<float> (1000.0f, 20000.0f, 1.0f, 0.4f), 6000.0f,
           AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mod", 1 }, "Wobble",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.15f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.35f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "pingpong", 1 }, "Ping-Pong", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

void RackDelayProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const auto size = (size_t) (sr * (maxDelayMs + maxModMs) / 1000.0) + 4;
    for (auto& d : delayLine)
        d.assign (size, 0.0f);

    writePos = 0;
    lfoPhase = 0.0f;
    hiState = { 0.0f, 0.0f };
    loState = { 0.0f, 0.0f };

    timeSmooth.reset (sr, 0.15);     // slow glide = tape-style pitch sweep
    feedbackSmooth.reset (sr, 0.03);
    mixSmooth.reset (sr, 0.03);
    lowCutSmooth.reset (sr, 0.03);
    highCutSmooth.reset (sr, 0.03);
    modSmooth.reset (sr, 0.03);
    timeSmooth.setCurrentAndTargetValue (*timeParam);
    feedbackSmooth.setCurrentAndTargetValue (*feedbackParam);
    mixSmooth.setCurrentAndTargetValue (*mixParam);
    lowCutSmooth.setCurrentAndTargetValue (*lowCutParam);
    highCutSmooth.setCurrentAndTargetValue (*highCutParam);
    modSmooth.setCurrentAndTargetValue (*modParam);
}

bool RackDelayProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void RackDelayProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (bypassParam->load() > 0.5f)
    {
        // pass the input through untouched; the meter keeps showing the signal
        const float peak = buffer.getMagnitude (0, buffer.getNumSamples());
        const float prev = outputLevel.load();
        outputLevel.store (peak > prev ? peak : prev * 0.85f);
        return;
    }

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    const int size = (int) delayLine[0].size();
    const bool pingPong = pingPongParam->load() > 0.5f && numCh == 2;

    // host tempo (keeps the last known value when the host doesn't report one)
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 1.0)
                    lastBpm = *bpm;

    float targetMs = timeParam->load();
    if (syncParam->load() > 0.5f)
    {
        const int idx = juce::jlimit (0, numDivisions - 1, (int) divisionParam->load());
        targetMs = divisions[idx].beats * 60000.0f / (float) lastBpm;
    }
    targetMs = juce::jlimit (1.0f, maxDelayMs, targetMs);
    effectiveDelayMs.store (targetMs);

    timeSmooth.setTargetValue (targetMs);
    feedbackSmooth.setTargetValue (*feedbackParam);
    mixSmooth.setTargetValue (*mixParam);
    lowCutSmooth.setTargetValue (*lowCutParam);
    highCutSmooth.setTargetValue (*highCutParam);
    modSmooth.setTargetValue (*modParam);

    const float lfoInc = 0.6f / (float) sr; // slow wobble, cycles per sample
    const float twoPiOverSr = juce::MathConstants<float>::twoPi / (float) sr;
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float timeMs = timeSmooth.getNextValue();
        const float fb     = feedbackSmooth.getNextValue();
        const float mix    = mixSmooth.getNextValue();
        const float modAmt = modSmooth.getNextValue();
        const float aLo    = 1.0f - std::exp (-twoPiOverSr * lowCutSmooth.getNextValue());
        const float aHi    = 1.0f - std::exp (-twoPiOverSr * highCutSmooth.getNextValue());

        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        const float modMs = std::sin (juce::MathConstants<float>::twoPi * lfoPhase) * modAmt * maxModMs;

        const float delaySamples = juce::jlimit (1.0f, (float) size - 3.0f,
                                                 (timeMs + modMs) * (float) sr / 1000.0f);
        float rp = (float) writePos - delaySamples;
        if (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const int i1 = (i0 + 1) % size;
        const float frac = rp - (float) i0;

        float wet[2] = { 0.0f, 0.0f };
        float in[2]  = { 0.0f, 0.0f };
        float filt[2] = { 0.0f, 0.0f };

        for (int ch = 0; ch < numCh; ++ch)
        {
            in[ch] = buffer.getReadPointer (ch)[i];
            wet[ch] = delayLine[(size_t) ch][(size_t) i0] * (1.0f - frac)
                    + delayLine[(size_t) ch][(size_t) i1] * frac;

            // feedback path: low-pass (high cut), then subtract a slow low-pass (low cut)
            hiState[(size_t) ch] += aHi * (wet[ch] - hiState[(size_t) ch]);
            loState[(size_t) ch] += aLo * (hiState[(size_t) ch] - loState[(size_t) ch]);
            filt[ch] = hiState[(size_t) ch] - loState[(size_t) ch];
        }

        for (int ch = 0; ch < numCh; ++ch)
        {
            // ping-pong: summed input feeds the left line, repeats bounce L -> R -> L
            const float src  = pingPong ? (ch == 0 ? (in[0] + in[1]) * 0.5f : 0.0f) : in[ch];
            const float fbIn = std::tanh (filt[pingPong ? 1 - ch : ch] * fb * 1.2f);
            delayLine[(size_t) ch][(size_t) writePos] = src + fbIn;

            const float out = in[ch] * (1.0f - mix) + wet[ch] * mix;
            buffer.getWritePointer (ch)[i] = out;
            peak = juce::jmax (peak, std::abs (out));
        }

        if (++writePos >= size) writePos = 0;
    }

    // simple ballistic: fast attack, slow release (read by editor for LED meter)
    const float prev = outputLevel.load();
    outputLevel.store (peak > prev ? peak : prev * 0.85f);
}

juce::AudioProcessorEditor* RackDelayProcessor::createEditor() { return new RackDelayEditor (*this); }

void RackDelayProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RackDelayProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackDelayProcessor(); }
