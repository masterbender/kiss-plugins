#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    struct BandDefault { int type; float freq, gain, q; };

    constexpr BandDefault defaults[RackEQProcessor::numBands] = {
        { eq::LowShelf,  80.0f,   0.0f, 0.71f },
        { eq::Bell,     400.0f,   0.0f, 1.0f  },
        { eq::Bell,    2500.0f,   0.0f, 1.0f  },
        { eq::HighShelf, 8000.0f, 0.0f, 0.71f },
    };
}

RackEQProcessor::RackEQProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = apvts.getRawParameterValue ("bypass");
    for (int b = 0; b < numBands; ++b)
    {
        bands[(size_t) b].on   = apvts.getRawParameterValue (bandId (b, "on"));
        bands[(size_t) b].type = apvts.getRawParameterValue (bandId (b, "type"));
        bands[(size_t) b].freq = apvts.getRawParameterValue (bandId (b, "freq"));
        bands[(size_t) b].gain = apvts.getRawParameterValue (bandId (b, "gain"));
        bands[(size_t) b].q    = apvts.getRawParameterValue (bandId (b, "q"));
    }
    outParam = apvts.getRawParameterValue ("out");
}

juce::AudioProcessorValueTreeState::ParameterLayout RackEQProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    StringArray typeNames;
    for (int t = 0; t < eq::numTypes; ++t) typeNames.add (eq::typeName (t));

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
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "freq"), 1 }, n + "Freq", freqRange, d.freq,
               AudioParameterFloatAttributes().withLabel ("Hz")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "gain"), 1 }, n + "Gain",
               NormalisableRange<float> (-18.0f, 18.0f, 0.01f), d.gain,
               AudioParameterFloatAttributes().withLabel ("dB")));
        l.add (std::make_unique<AudioParameterFloat>  (ParameterID { bandId (b, "q"), 1 },    n + "Q", qRange, d.q));
    }

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output",
           NormalisableRange<float> (-18.0f, 18.0f, 0.01f), 0.0f,
           AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

void RackEQProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    sampleRateForGui.store (sr);

    for (auto& band : bands)
    {
        band.freqSmooth.reset (sr, 0.03);
        band.qSmooth.reset (sr, 0.03);
        band.gainSmooth.reset (sr, 0.03);
        band.freqSmooth.setCurrentAndTargetValue (*band.freq);
        band.qSmooth.setCurrentAndTargetValue (*band.q);
        band.gainSmooth.setCurrentAndTargetValue (*band.gain);
        band.state = {};
    }
    outSmooth.reset (sr, 0.03);
    outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outParam->load()));
}

bool RackEQProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void RackEQProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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

    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (outParam->load()));

    for (auto& band : bands)
    {
        band.freqSmooth.setTargetValue (*band.freq);
        band.qSmooth.setTargetValue (*band.q);
        band.gainSmooth.setTargetValue (*band.gain);
    }

    for (int start = 0; start < numSamples; start += chunk)
    {
        const int n = juce::jmin (chunk, numSamples - start);

        for (auto& band : bands)
        {
            const bool on = band.on->load() > 0.5f;
            band.freqSmooth.skip (n - 1);  band.qSmooth.skip (n - 1);  band.gainSmooth.skip (n - 1);
            const float f = band.freqSmooth.getNextValue();
            const float q = band.qSmooth.getNextValue();
            const float g = band.gainSmooth.getNextValue();

            if (! on)
            {
                band.state = {};
                continue;
            }

            const int type = juce::jlimit (0, eq::numTypes - 1, (int) band.type->load());
            const auto c = eq::Coeffs::make (type, sr, f, g, q);
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* data = buffer.getWritePointer (ch) + start;
                auto& st = band.state[(size_t) ch];
                for (int i = 0; i < n; ++i)
                    data[i] = st.process (data[i], c);
            }
        }

        outSmooth.skip (n - 1);
        const float gain = outSmooth.getNextValue();
        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer (ch) + start;
            for (int i = 0; i < n; ++i)
                data[i] *= gain;
        }
    }

    float peak = 0.0f;
    for (int ch = 0; ch < numCh; ++ch)
        peak = juce::jmax (peak, buffer.getMagnitude (ch, 0, numSamples));

    const float prev = outputLevel.load();
    outputLevel.store (peak > prev ? peak : prev * 0.85f);
}

juce::AudioProcessorEditor* RackEQProcessor::createEditor() { return new RackEQEditor (*this); }

void RackEQProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RackEQProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackEQProcessor(); }
