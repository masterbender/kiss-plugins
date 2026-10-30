// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <RackProcessor.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>

class RackDelayProcessor : public juce::AudioProcessor
{
public:
    RackDelayProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rack Delay"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<float> effectiveDelayMs { 350.0f };   // actual delay time, free or synced (for the GUI)

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::atomic<float>* bypassParam = nullptr;

    static constexpr float maxDelayMs = 4000.0f;
    static constexpr float maxModMs = 6.0f;

    std::array<std::vector<float>, 2> delayLine;
    std::array<float, 2> hiState { 0.0f, 0.0f };   // high-cut one-pole state
    std::array<float, 2> loState { 0.0f, 0.0f };   // low-cut one-pole state
    int writePos = 0;
    float lfoPhase = 0.0f;
    double sr = 44100.0;
    double lastBpm = 120.0;

    juce::SmoothedValue<float> timeSmooth, feedbackSmooth, mixSmooth, lowCutSmooth, highCutSmooth, modSmooth;

    std::atomic<float>* timeParam = nullptr;
    std::atomic<float>* syncParam = nullptr;
    std::atomic<float>* divisionParam = nullptr;
    std::atomic<float>* feedbackParam = nullptr;
    std::atomic<float>* lowCutParam = nullptr;
    std::atomic<float>* highCutParam = nullptr;
    std::atomic<float>* modParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* pingPongParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackDelayProcessor)
};
