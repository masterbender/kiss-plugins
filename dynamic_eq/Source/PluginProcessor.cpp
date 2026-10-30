// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int controlInterval = 32;   // samples between filter coefficient updates
    constexpr double butterworthQ = 0.70710678118654752;

    struct BandDefault { int type; float freq, q; };
    constexpr BandDefault defaults[RackDynamicEQProcessor::numBands] = {
        { eq::LowShelf,  100.0f, 0.71f },
        { eq::Bell,      400.0f, 1.0f  },
        { eq::Bell,     2500.0f, 1.0f  },
        { eq::HighShelf, 8000.0f, 0.71f },
    };
}

RackDynamicEQProcessor::RackDynamicEQProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = apvts.getRawParameterValue ("bypass");
    outParam    = apvts.getRawParameterValue ("out");

    for (int b = 0; b < numBands; ++b)
    {
        auto& band = bands[(size_t) b];
        band.on        = apvts.getRawParameterValue (bandId (b, "on"));
        band.type      = apvts.getRawParameterValue (bandId (b, "type"));
        band.dyn       = apvts.getRawParameterValue (bandId (b, "dyn"));
        band.freq      = apvts.getRawParameterValue (bandId (b, "freq"));
        band.gain      = apvts.getRawParameterValue (bandId (b, "gain"));
        band.q         = apvts.getRawParameterValue (bandId (b, "q"));
        band.threshold = apvts.getRawParameterValue (bandId (b, "thr"));
        band.ratio     = apvts.getRawParameterValue (bandId (b, "ratio"));
        band.attack    = apvts.getRawParameterValue (bandId (b, "att"));
        band.release   = apvts.getRawParameterValue (bandId (b, "rel"));
        appliedGainDb[(size_t) b].store (0.0f);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout RackDynamicEQProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    StringArray typeNames;
    for (int t = 0; t < numTypes; ++t) typeNames.add (eq::typeName (t));

    for (int b = 0; b < numBands; ++b)
    {
        const auto& d = defaults[b];
        const auto n = "Band " + String (b + 1) + " ";

        NormalisableRange<float> freqRange (20.0f, 20000.0f, 0.01f);
        freqRange.setSkewForCentre (1000.0f);
        NormalisableRange<float> qRange (0.1f, 18.0f, 0.01f);
        qRange.setSkewForCentre (1.0f);

        l.add (std::make_unique<AudioParameterBool>   (ParameterID { bandId (b, "on"), 1 },   n + "On", true));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { bandId (b, "type"), 1 }, n + "Type", typeNames, d.type));
        l.add (std::make_unique<AudioParameterBool>   (ParameterID { bandId (b, "dyn"), 1 },  n + "Dynamic", true));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "freq"), 1 }, n + "Freq", freqRange, d.freq,
                                                       AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "gain"), 1 }, n + "Gain",
                                                       NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "q"), 1 },    n + "Q", qRange, d.q));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "thr"), 1 },  n + "Threshold",
                                                       NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -24.0f,
                                                       AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "ratio"), 1 }, n + "Ratio",
                                                       NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), 4.0f));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "att"), 1 },  n + "Attack",
                                                       NormalisableRange<float> (0.1f, 100.0f, 0.1f, 0.4f), 10.0f,
                                                       AudioParameterFloatAttributes().withLabel ("ms")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "rel"), 1 },  n + "Release",
                                                       NormalisableRange<float> (10.0f, 2000.0f, 1.0f, 0.4f), 150.0f,
                                                       AudioParameterFloatAttributes().withLabel ("ms")));
    }

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output",
           NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    rack::addBypassParameter (l);
    return l;
}

void RackDynamicEQProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    sampleRateForGui.store (sr);

    for (auto& band : bands)
    {
        band.reset();
        band.appliedGain = 0.0f;
    }

    outSmooth.reset (sr, 0.03);
    outSmooth.setCurrentAndTargetValue (*outParam);
}

bool RackDynamicEQProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void RackDynamicEQProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (rack::processBypassed (bypassParam, buffer, outputLevel))
    {
        for (auto& g : appliedGainDb)
            g.store (0.0f);
        return;
    }

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    // the bands run in series, one after the other over the whole block
    for (size_t b = 0; b < (size_t) numBands; ++b)
    {
        auto& band = bands[b];
        const float gainTarget = band.gain->load();

        if (band.on->load() <= 0.5f || std::abs (gainTarget) < 0.005f)
        {
            band.reset();
            band.appliedGain = 0.0f;
            appliedGainDb[b].store (0.0f);
            continue;
        }

        const int type = juce::jlimit (0, numTypes - 1, (int) band.type->load());
        const bool dynamic = band.dyn->load() > 0.5f;
        const double freq = band.freq->load(), q = band.q->load();
        const float threshold = band.threshold->load(), ratio = band.ratio->load();
        const float attackCoef = rack::ballisticsCoef (band.attack->load(), sr);
        const float releaseCoef = rack::ballisticsCoef (band.release->load(), sr);

        // the detector listens to the part of the spectrum the band acts on
        band.detCoeffs = type == eq::LowShelf  ? eq::Coeffs::make (eq::LowPass,  sr, freq, 0.0, butterworthQ)
                       : type == eq::HighShelf ? eq::Coeffs::make (eq::HighPass, sr, freq, 0.0, butterworthQ)
                                               : eq::Coeffs::makeBandPass (sr, freq, q);

        for (int i = 0; i < numSamples; ++i)
        {
            if (dynamic)
            {
                float detect = 0.0f;
                for (int ch = 0; ch < numCh; ++ch)
                    detect = juce::jmax (detect, std::abs (band.detector[(size_t) ch].process (buffer.getReadPointer (ch)[i], band.detCoeffs)));

                const float coef = detect > band.envelope ? attackCoef : releaseCoef;
                band.envelope = detect + coef * (band.envelope - detect);
            }

            if (i % controlInterval == 0)
            {
                const float amount = dynamic ? dynamicAmount (rack::levelToDb (band.envelope), threshold, ratio) : 1.0f;
                band.appliedGain = gainTarget * amount;
                band.coeffs = eq::Coeffs::make (type, sr, freq, band.appliedGain, q);
            }

            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* data = buffer.getWritePointer (ch);
                data[i] = band.filter[(size_t) ch].process (data[i], band.coeffs);
            }
        }

        appliedGainDb[b].store (band.appliedGain);
    }

    outSmooth.setTargetValue (outParam->load());
    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = juce::Decibels::decibelsToGain (outSmooth.getNextValue());
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            data[i] *= g;
            peak = juce::jmax (peak, std::abs (data[i]));
        }
    }

    rack::meterMax (outputLevel, peak);
}

juce::AudioProcessorEditor* RackDynamicEQProcessor::createEditor() { return new RackDynamicEQEditor (*this); }

void RackDynamicEQProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RackDynamicEQProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackDynamicEQProcessor(); }
