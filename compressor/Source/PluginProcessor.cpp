#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float scHighPassHz = 100.0f;
    constexpr float floorDb = -120.0f;
}

RackCompressorProcessor::RackCompressorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = apvts.getRawParameterValue ("bypass");
    thresholdParam = apvts.getRawParameterValue ("threshold");
    ratioParam     = apvts.getRawParameterValue ("ratio");
    attackParam    = apvts.getRawParameterValue ("attack");
    releaseParam   = apvts.getRawParameterValue ("release");
    kneeParam      = apvts.getRawParameterValue ("knee");
    makeupParam    = apvts.getRawParameterValue ("makeup");
    mixParam       = apvts.getRawParameterValue ("mix");
    autoParam      = apvts.getRawParameterValue ("auto");
    scParam        = apvts.getRawParameterValue ("schpf");
}

juce::AudioProcessorValueTreeState::ParameterLayout RackCompressorProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "threshold", 1 }, "Threshold",
           NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f,
           AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "ratio", 1 }, "Ratio",
           NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), 4.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack",
           NormalisableRange<float> (0.1f, 100.0f, 0.1f, 0.4f), 10.0f,
           AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release",
           NormalisableRange<float> (10.0f, 2000.0f, 1.0f, 0.4f), 150.0f,
           AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "knee", 1 }, "Knee",
           NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f,
           AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "makeup", 1 }, "Makeup",
           NormalisableRange<float> (0.0f, 24.0f, 0.1f), 0.0f,
           AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "auto", 1 }, "Auto Gain", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "schpf", 1 }, "SC HPF", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

float RackCompressorProcessor::autoMakeupDb (float thresholdDb, float ratio)
{
    // half of the gain lost by a 0 dBFS signal: restores loudness without over-compensating
    return -0.5f * thresholdDb * (1.0f - 1.0f / ratio);
}

void RackCompressorProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    grState = 0.0f;
    scState = { 0.0f, 0.0f };

    for (auto* s : { &thresholdSmooth, &ratioSmooth, &kneeSmooth, &makeupSmooth, &mixSmooth })
        s->reset (sr, 0.03);

    thresholdSmooth.setCurrentAndTargetValue (*thresholdParam);
    ratioSmooth.setCurrentAndTargetValue (*ratioParam);
    kneeSmooth.setCurrentAndTargetValue (*kneeParam);
    makeupSmooth.setCurrentAndTargetValue (*makeupParam);
    mixSmooth.setCurrentAndTargetValue (*mixParam);
}

bool RackCompressorProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void RackCompressorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (bypassParam->load() > 0.5f)
    {
        // pass the input through untouched; the meter keeps showing the signal
        const float peak = buffer.getMagnitude (0, buffer.getNumSamples());
        const float prev = outputLevel.load();
        outputLevel.store (peak > prev ? peak : prev * 0.85f);
    gainReductionDb.store (0.0f);
        return;
    }

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    const bool useHpf = scParam->load() > 0.5f;
    const bool autoGain = autoParam->load() > 0.5f;

    const float ratioTarget = *ratioParam;
    thresholdSmooth.setTargetValue (*thresholdParam);
    ratioSmooth.setTargetValue (ratioTarget);
    kneeSmooth.setTargetValue (*kneeParam);
    makeupSmooth.setTargetValue (autoGain ? autoMakeupDb (*thresholdParam, ratioTarget) : makeupParam->load());
    mixSmooth.setTargetValue (*mixParam);

    const float attackCoef  = std::exp (-1.0f / (0.001f * attackParam->load()  * (float) sr));
    const float releaseCoef = std::exp (-1.0f / (0.001f * releaseParam->load() * (float) sr));
    const float hpfCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * scHighPassHz / (float) sr);

    float maxReduction = 0.0f, peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float thresh = thresholdSmooth.getNextValue();
        const float ratio  = ratioSmooth.getNextValue();
        const float knee   = kneeSmooth.getNextValue();
        const float makeup = juce::Decibels::decibelsToGain (makeupSmooth.getNextValue());
        const float mix    = mixSmooth.getNextValue();

        // stereo-linked detector: loudest channel (after optional sidechain high-pass) drives both
        float detect = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            float x = buffer.getReadPointer (ch)[i];
            if (useHpf)
            {
                scState[(size_t) ch] += hpfCoef * (x - scState[(size_t) ch]);
                x -= scState[(size_t) ch];
            }
            detect = juce::jmax (detect, std::abs (x));
        }
        const float levelDb = juce::jmax (floorDb, juce::Decibels::gainToDecibels (detect, floorDb));

        // soft-knee gain computer (dB domain): output level for a given input level
        const float over = levelDb - thresh;
        float outDb;
        if (2.0f * over < -knee)
            outDb = levelDb;
        else if (2.0f * std::abs (over) <= knee)
            outDb = levelDb + (1.0f / ratio - 1.0f) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
        else
            outDb = thresh + over / ratio;

        // ballistics on the gain reduction: attack while reduction grows, release while it falls
        const float targetGr = outDb - levelDb;   // <= 0
        const float coef = targetGr < grState ? attackCoef : releaseCoef;
        grState = targetGr + coef * (grState - targetGr);
        maxReduction = juce::jmax (maxReduction, -grState);

        const float gain = juce::Decibels::decibelsToGain (grState) * makeup;

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const float dry = data[i];
            const float out = dry * (1.0f - mix) + dry * gain * mix;
            data[i] = out;
            peak = juce::jmax (peak, std::abs (out));
        }
    }

    gainReductionDb.store (maxReduction);
    const float prev = outputLevel.load();
    outputLevel.store (peak > prev ? peak : prev * 0.85f);
}

juce::AudioProcessorEditor* RackCompressorProcessor::createEditor() { return new RackCompressorEditor (*this); }

void RackCompressorProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RackCompressorProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackCompressorProcessor(); }
