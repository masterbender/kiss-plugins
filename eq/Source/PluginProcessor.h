// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <RackProcessor.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "Biquad.h"

class RackEQProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 4;

    RackEQProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rack EQ"; }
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

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<double> sampleRateForGui { 44100.0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::atomic<float>* bypassParam = nullptr;

    static constexpr int chunk = 16;   // coefficient update interval in samples

    struct Band
    {
        std::atomic<float>* on = nullptr;
        std::atomic<float>* type = nullptr;
        std::atomic<float>* freq = nullptr;
        std::atomic<float>* gain = nullptr;
        std::atomic<float>* q = nullptr;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> freqSmooth, qSmooth;
        juce::SmoothedValue<float> gainSmooth;
        std::array<eq::State, 2> state;
    };

    std::array<Band, numBands> bands;
    std::atomic<float>* outParam = nullptr;
    juce::SmoothedValue<float> outSmooth;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackEQProcessor)
};
