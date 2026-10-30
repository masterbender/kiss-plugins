// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <RackProcessor.h>
#include <Dynamics.h>
#include <Biquad.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

// 4-band dynamic EQ. Every band is a bell / shelf whose gain follows the level in its own frequency range:
// the band gain parameter is the maximum boost (+) or cut (-); it is reached once the band level is more than
// 24 dB / ratio above the threshold. With DYN off the band is a plain static EQ band.
class RackDynamicEQProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 4;
    static constexpr int numTypes = 3;   // eq::Bell, eq::LowShelf, eq::HighShelf

    RackDynamicEQProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rack Dynamic EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::String bandId (int band, const char* what) { return "b" + juce::String (band + 1) + "_" + what; }

    // Fraction (0..1) of the band gain that is applied for a given band level.
    static float dynamicAmount (float levelDb, float thresholdDb, float ratio)
    {
        return juce::jlimit (0.0f, 1.0f, (levelDb - thresholdDb) * ratio / 24.0f);
    }

    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>, numBands> appliedGainDb;   // gain the band applied at the end of the last block (GUI)
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<double> sampleRateForGui { 44100.0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    struct Band
    {
        std::atomic<float>* on = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* dyn = nullptr;
        std::atomic<float>* freq = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        std::atomic<float>* threshold = nullptr;
        std::atomic<float>* ratio = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* release = nullptr;

        eq::Coeffs coeffs, detCoeffs;
        std::array<eq::State, 2> filter, detector;
        float envelope = 0.0f;   // linear detector level
        float appliedGain = 0.0f;
        void reset() { filter = {}; detector = {}; envelope = 0.0f; }
    };

    std::atomic<float>* bypassParam = nullptr;
    std::atomic<float>* outParam = nullptr;
    std::array<Band, numBands> bands;
    juce::SmoothedValue<float> outSmooth;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackDynamicEQProcessor)
};
