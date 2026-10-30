// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr double butterworthQ = 0.70710678118654752;
    constexpr float minGapRatio = 1.25f;   // crossovers keep at least this frequency ratio between each other

    struct BandDefaults { float threshold, ratio, attack, release; };
    // low bands: slower and gentler, high bands: faster
    constexpr BandDefaults defaults[4] { { -20.0f, 3.0f, 30.0f, 200.0f }, { -20.0f, 3.0f, 20.0f, 150.0f },
                                         { -20.0f, 3.0f, 10.0f, 120.0f }, { -20.0f, 3.0f,  5.0f, 100.0f } };
    constexpr float defaultCrossovers[3] { 120.0f, 1000.0f, 6000.0f };
}

RackMultiCompressorProcessor::RackMultiCompressorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = apvts.getRawParameterValue ("bypass");
    kneeParam   = apvts.getRawParameterValue ("knee");
    outParam    = apvts.getRawParameterValue ("out");

    for (int i = 0; i < numCrossovers; ++i)
        xoverParams[(size_t) i] = apvts.getRawParameterValue (crossoverId (i));

    for (int b = 0; b < numBands; ++b)
    {
        auto& band = bands[(size_t) b];
        band.threshold = apvts.getRawParameterValue (bandId (b, "thr"));
        band.ratio     = apvts.getRawParameterValue (bandId (b, "ratio"));
        band.attack    = apvts.getRawParameterValue (bandId (b, "att"));
        band.release   = apvts.getRawParameterValue (bandId (b, "rel"));
        band.makeup    = apvts.getRawParameterValue (bandId (b, "gain"));
        band.solo      = apvts.getRawParameterValue (bandId (b, "solo"));
        bandReductionDb[(size_t) b].store (0.0f);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout RackMultiCompressorProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    const char* names[] = { "Low", "Low-Mid", "High-Mid", "High" };

    for (int i = 0; i < numCrossovers; ++i)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { crossoverId (i), 1 }, "Crossover " + String (i + 1),
               NormalisableRange<float> (30.0f, 16000.0f, 1.0f, 0.3f), defaultCrossovers[i],
               AudioParameterFloatAttributes().withLabel ("Hz")));

    for (int b = 0; b < numBands; ++b)
    {
        const String n = String (names[b]) + " ";
        const auto& d = defaults[b];
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { bandId (b, "thr"), 1 }, n + "Threshold",
               NormalisableRange<float> (-60.0f, 0.0f, 0.1f), d.threshold, AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { bandId (b, "ratio"), 1 }, n + "Ratio",
               NormalisableRange<float> (1.0f, 20.0f, 0.1f, 0.5f), d.ratio));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { bandId (b, "att"), 1 }, n + "Attack",
               NormalisableRange<float> (0.1f, 100.0f, 0.1f, 0.4f), d.attack, AudioParameterFloatAttributes().withLabel ("ms")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { bandId (b, "rel"), 1 }, n + "Release",
               NormalisableRange<float> (10.0f, 2000.0f, 1.0f, 0.4f), d.release, AudioParameterFloatAttributes().withLabel ("ms")));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { bandId (b, "gain"), 1 }, n + "Makeup",
               NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterBool> (ParameterID { bandId (b, "solo"), 1 }, n + "Solo", false));
    }

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "knee", 1 }, "Knee",
           NormalisableRange<float> (0.0f, 24.0f, 0.1f), 6.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output",
           NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    rack::addBypassParameter (l);
    return l;
}

std::array<float, RackMultiCompressorProcessor::numCrossovers>
RackMultiCompressorProcessor::orderedCrossovers (std::array<float, numCrossovers> f, double sampleRate)
{
    const float maxHz = (float) (sampleRate * 0.45);
    // reserve room above each crossover for the ones that follow it
    for (int i = 0; i < numCrossovers; ++i)
    {
        const float lo = i == 0 ? 20.0f : f[(size_t) i - 1] * minGapRatio;
        const float hi = maxHz / std::pow (minGapRatio, (float) (numCrossovers - 1 - i));
        f[(size_t) i] = juce::jlimit (lo, juce::jmax (lo, hi), f[(size_t) i]);
    }
    return f;
}

void RackMultiCompressorProcessor::Crossover::setFrequency (double sampleRate, double hz)
{
    lpCoeffs = eq::Coeffs::make (eq::LowPass,  sampleRate, hz, 0.0, butterworthQ);
    hpCoeffs = eq::Coeffs::make (eq::HighPass, sampleRate, hz, 0.0, butterworthQ);
}

void RackMultiCompressorProcessor::Crossover::split (size_t ch, float x, float& low, float& high)
{
    low  = lp[ch][1].process (lp[ch][0].process (x, lpCoeffs), lpCoeffs);
    high = hp[ch][1].process (hp[ch][0].process (x, hpCoeffs), hpCoeffs);
}

void RackMultiCompressorProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    sampleRateForGui.store (sr);
    currentFreqs.fill (-1.0f);

    for (auto* c : { &split[0], &split[1], &split[2], &ap1x2, &ap1x3, &ap2x3 })
        c->reset();

    for (auto& band : bands)
    {
        band.smoother.grDb = 0.0f;
        band.makeupSmooth.reset (sr, 0.03);
        band.makeupSmooth.setCurrentAndTargetValue (*band.makeup);
    }

    outSmooth.reset (sr, 0.03);
    outSmooth.setCurrentAndTargetValue (*outParam);
}

bool RackMultiCompressorProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void RackMultiCompressorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (rack::processBypassed (bypassParam, buffer, outputLevel))
    {
        for (auto& r : bandReductionDb)
            r.store (0.0f);
        return;
    }

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    // crossovers: recompute the filters only when a frequency moved
    const auto freqs = orderedCrossovers ({ xoverParams[0]->load(), xoverParams[1]->load(), xoverParams[2]->load() }, sr);
    if (freqs != currentFreqs)
    {
        currentFreqs = freqs;
        for (size_t i = 0; i < (size_t) numCrossovers; ++i)
            split[i].setFrequency (sr, freqs[i]);
        ap1x2.setFrequency (sr, freqs[1]);
        ap1x3.setFrequency (sr, freqs[2]);
        ap2x3.setFrequency (sr, freqs[2]);
    }

    bool anySolo = false;
    for (auto& band : bands)
        anySolo = anySolo || band.solo->load() > 0.5f;

    const float knee = kneeParam->load();
    std::array<float, numBands> attackCoef, releaseCoef, threshold, ratio;
    std::array<bool, numBands> audible;
    for (size_t b = 0; b < (size_t) numBands; ++b)
    {
        auto& band = bands[b];
        attackCoef[b]  = rack::ballisticsCoef (band.attack->load(), sr);
        releaseCoef[b] = rack::ballisticsCoef (band.release->load(), sr);
        threshold[b]   = band.threshold->load();
        ratio[b]       = band.ratio->load();
        audible[b]     = ! anySolo || band.solo->load() > 0.5f;
        band.makeupSmooth.setTargetValue (band.makeup->load());
    }
    outSmooth.setTargetValue (outParam->load());

    std::array<float, numBands> maxReduction {};
    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        // split every channel into 4 phase-aligned bands
        std::array<std::array<float, 2>, numBands> sig {};
        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto c = (size_t) ch;
            float low, rest, lowMid, rest2, highMid, high;
            split[0].split (c, buffer.getReadPointer (ch)[i], low, rest);
            split[1].split (c, rest, lowMid, rest2);
            split[2].split (c, rest2, highMid, high);

            sig[0][c] = ap1x3.allpass (c, ap1x2.allpass (c, low));
            sig[1][c] = ap2x3.allpass (c, lowMid);
            sig[2][c] = highMid;
            sig[3][c] = high;
        }

        const float outGain = juce::Decibels::decibelsToGain (outSmooth.getNextValue());
        std::array<float, 2> sum {};

        for (size_t b = 0; b < (size_t) numBands; ++b)
        {
            auto& band = bands[b];

            // stereo-linked detector: the loudest channel drives both
            float detect = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                detect = juce::jmax (detect, std::abs (sig[b][(size_t) ch]));

            const float levelDb = rack::levelToDb (detect);
            const float targetGr = rack::compressorOutDb (levelDb, threshold[b], ratio[b], knee) - levelDb;
            band.smoother.process (targetGr, attackCoef[b], releaseCoef[b]);
            maxReduction[b] = juce::jmax (maxReduction[b], -band.smoother.grDb);

            const float gain = juce::Decibels::decibelsToGain (band.smoother.grDb + band.makeupSmooth.getNextValue());
            if (audible[b])
                for (int ch = 0; ch < numCh; ++ch)
                    sum[(size_t) ch] += sig[b][(size_t) ch] * gain;
        }

        for (int ch = 0; ch < numCh; ++ch)
        {
            const float out = sum[(size_t) ch] * outGain;
            buffer.getWritePointer (ch)[i] = out;
            peak = juce::jmax (peak, std::abs (out));
        }
    }

    for (size_t b = 0; b < (size_t) numBands; ++b)
        rack::meterMax (bandReductionDb[b], maxReduction[b]);
    rack::meterMax (outputLevel, peak);
}

juce::AudioProcessorEditor* RackMultiCompressorProcessor::createEditor() { return new RackMultiCompressorEditor (*this); }

void RackMultiCompressorProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RackMultiCompressorProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackMultiCompressorProcessor(); }
