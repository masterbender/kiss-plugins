// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <RackProcessor.h>
#include <Dynamics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class RackCompressorProcessor : public juce::AudioProcessor
{
public:
    RackCompressorProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rack Compressor"; }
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

    // static so the editor can show the same makeup the DSP applies
    static float autoMakeupDb (float thresholdDb, float ratio);

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> gainReductionDb { 0.0f };   // max reduction since the GUI last read it, positive dB (see rack::meterTake)
    std::atomic<float> outputLevel { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::atomic<float>* bypassParam = nullptr;

    double sr = 44100.0;
    rack::GainSmoother smoother;
    std::array<float, 2> scState { 0.0f, 0.0f }; // sidechain high-pass one-pole (low-pass state)

    juce::SmoothedValue<float> thresholdSmooth, ratioSmooth, kneeSmooth, makeupSmooth, mixSmooth;

    std::atomic<float>* thresholdParam = nullptr;
    std::atomic<float>* ratioParam = nullptr;
    std::atomic<float>* attackParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* kneeParam = nullptr;
    std::atomic<float>* makeupParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* autoParam = nullptr;
    std::atomic<float>* scParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackCompressorProcessor)
};
