// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <RackProcessor.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>

class RackReverbProcessor : public juce::AudioProcessor
{
public:
    RackReverbProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rack Reverb"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outputLevel { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    std::atomic<float>* bypassParam = nullptr;

    static constexpr int numLines = 8;
    static constexpr int numDiffusers = 4;
    static constexpr float maxPreDelayMs = 250.0f;

    // Schroeder allpass used for input diffusion
    struct Allpass
    {
        std::vector<float> buf;
        int pos = 0;

        void prepare (int length) { buf.assign ((size_t) juce::jmax (1, length), 0.0f); pos = 0; }
        float process (float x, float g)
        {
            const float d = buf[(size_t) pos];
            const float y = d - g * x;
            buf[(size_t) pos] = x + g * y;
            if (++pos >= (int) buf.size()) pos = 0;
            return y;
        }
    };

    // feedback delay network: 8 modulated lines, Hadamard mixing, per-line damping
    std::array<std::vector<float>, numLines> lines;
    std::array<float, numLines> dampState {};
    std::array<float, numLines> lineGain {};
    std::array<float, numLines> lfoPhase {};
    std::array<float, numLines> lfoInc {};
    std::array<float, numLines> baseLen {};      // samples at size scale 1.0
    int lineMask = 0;
    int writePos = 0;

    std::array<std::array<Allpass, numDiffusers>, 2> diffusers;
    std::array<std::vector<float>, 2> preDelay;
    int preWrite = 0;

    std::array<float, 2> lowCutState {};
    double sr = 44100.0;

    juce::SmoothedValue<float> preSmooth, sizeSmooth, dampSmooth, lowCutSmooth, modSmooth,
                               widthSmooth, mixSmooth, freezeSmooth, dryKillSmooth;
    float decaySeconds = 2.5f;

    std::atomic<float>* preParam = nullptr;
    std::atomic<float>* sizeParam = nullptr;
    std::atomic<float>* decayParam = nullptr;
    std::atomic<float>* dampParam = nullptr;
    std::atomic<float>* lowCutParam = nullptr;
    std::atomic<float>* modParam = nullptr;
    std::atomic<float>* widthParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* freezeParam = nullptr;
    std::atomic<float>* dryKillParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackReverbProcessor)
};
