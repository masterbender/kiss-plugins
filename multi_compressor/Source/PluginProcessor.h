// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

#pragma once
#include <RackProcessor.h>
#include <Dynamics.h>
#include <Biquad.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

// 4-band compressor: three Linkwitz-Riley (LR4) crossovers split the signal, every band has its own compressor,
// the bands are summed again. Lower bands pass through all-pass compensation filters so the sum stays flat.
class RackMultiCompressorProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numBands = 4, numCrossovers = numBands - 1;

    RackMultiCompressorProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Rack Multiband"; }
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
    static juce::String crossoverId (int i) { return "xover" + juce::String (i + 1); }

    // Crossover frequencies as the DSP uses them: kept in ascending order and below Nyquist.
    static std::array<float, numCrossovers> orderedCrossovers (std::array<float, numCrossovers> f, double sampleRate);

    juce::AudioProcessorValueTreeState apvts;
    std::array<std::atomic<float>, numBands> bandReductionDb;   // max reduction since the GUI last read it, positive dB (see rack::meterTake)
    std::atomic<float> outputLevel { 0.0f };
    std::atomic<double> sampleRateForGui { 44100.0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // LR4 = two cascaded Butterworth biquads. split() gives the low and high part, allpass() their sum.
    struct Crossover
    {
        eq::Coeffs lpCoeffs, hpCoeffs;
        std::array<std::array<eq::State, 2>, 2> lp, hp;   // [channel][stage]

        void setFrequency (double sampleRate, double hz);
        void split (size_t ch, float x, float& low, float& high);
        float allpass (size_t ch, float x)
        {
            float l, h;
            split (ch, x, l, h);
            return l + h;
        }
        void reset() { lp = {}; hp = {}; }
    };

    struct Band
    {
        std::atomic<float>* threshold = nullptr;
        std::atomic<float>* ratio = nullptr;
        std::atomic<float>* attack = nullptr;
        std::atomic<float>* release = nullptr;
        std::atomic<float>* makeup = nullptr;
        std::atomic<float>* solo = nullptr;
        rack::GainSmoother smoother;
        juce::SmoothedValue<float> makeupSmooth;
    };

    double sr = 44100.0;
    std::atomic<float>* bypassParam = nullptr;
    std::atomic<float>* kneeParam = nullptr;
    std::atomic<float>* outParam = nullptr;
    std::array<std::atomic<float>*, numCrossovers> xoverParams {};
    std::array<float, numCrossovers> currentFreqs { -1.0f, -1.0f, -1.0f };

    std::array<Band, numBands> bands;
    std::array<Crossover, numCrossovers> split;   // low | rest, then low-mid | rest, then high-mid | high
    Crossover ap1x2, ap1x3, ap2x3;                // phase compensation: band 1 needs x2 and x3, band 2 needs x3
    juce::SmoothedValue<float> outSmooth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RackMultiCompressorProcessor)
};
