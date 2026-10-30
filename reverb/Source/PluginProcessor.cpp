#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // mutually-prime-ish line lengths in samples at 44.1 kHz (size scale 1.0)
    constexpr float lineLengths[] = { 1087.0f, 1283.0f, 1481.0f, 1669.0f, 1877.0f, 2063.0f, 2251.0f, 2473.0f };
    // input diffuser lengths at 44.1 kHz, left / right
    constexpr int diffLengths[2][4] = { { 142, 107, 379, 277 }, { 151, 113, 401, 293 } };

    // decorrelated stereo tap / injection patterns (orthogonal sign sets)
    constexpr float signL[] = { 1, -1, 1, -1, 1, -1, 1, -1 };
    constexpr float signR[] = { 1, 1, -1, -1, 1, 1, -1, -1 };

    constexpr float minScale = 0.4f, maxScale = 2.0f;   // SIZE 0..1 maps onto this range
    constexpr float maxModDepthMs = 0.9f;
    constexpr float diffuserGain = 0.6f;
    constexpr int gainUpdateInterval = 32;

    float sizeToScale (float size) { return minScale + size * (maxScale - minScale); }
}

RackReverbProcessor::RackReverbProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    bypassParam = apvts.getRawParameterValue ("bypass");
    preParam     = apvts.getRawParameterValue ("predelay");
    sizeParam    = apvts.getRawParameterValue ("size");
    decayParam   = apvts.getRawParameterValue ("decay");
    dampParam    = apvts.getRawParameterValue ("damp");
    lowCutParam  = apvts.getRawParameterValue ("lowcut");
    modParam     = apvts.getRawParameterValue ("mod");
    widthParam   = apvts.getRawParameterValue ("width");
    mixParam     = apvts.getRawParameterValue ("mix");
    freezeParam  = apvts.getRawParameterValue ("freeze");
    dryKillParam = apvts.getRawParameterValue ("drykill");
}

juce::AudioProcessorValueTreeState::ParameterLayout RackReverbProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "predelay", 1 }, "Pre-Delay",
           NormalisableRange<float> (0.0f, maxPreDelayMs, 0.1f, 0.5f), 12.0f,
           AudioParameterFloatAttributes().withLabel ("ms")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "size", 1 }, "Size",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay",
           NormalisableRange<float> (0.1f, 30.0f, 0.01f, 0.4f), 2.5f,
           AudioParameterFloatAttributes().withLabel ("s")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "damp", 1 }, "Damping",
           NormalisableRange<float> (1000.0f, 20000.0f, 1.0f, 0.4f), 7000.0f,
           AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "lowcut", 1 }, "Low Cut",
           NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.4f), 80.0f,
           AudioParameterFloatAttributes().withLabel ("Hz")));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mod", 1 }, "Motion",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
           NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "freeze", 1 }, "Freeze", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "drykill", 1 }, "Dry Kill", false));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return l;
}

void RackReverbProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const float rateRatio = (float) (sr / 44100.0);

    const float longest = lineLengths[numLines - 1] * rateRatio * maxScale
                          + maxModDepthMs * 0.001f * (float) sr + 8.0f;
    const int size = juce::nextPowerOfTwo ((int) std::ceil (longest));
    lineMask = size - 1;

    for (int i = 0; i < numLines; ++i)
    {
        lines[(size_t) i].assign ((size_t) size, 0.0f);
        baseLen[(size_t) i] = lineLengths[i] * rateRatio;
        lfoPhase[(size_t) i] = (float) i / (float) numLines;
        lfoInc[(size_t) i] = (0.11f + 0.043f * (float) i) / (float) sr;   // 0.11 .. 0.41 Hz
        dampState[(size_t) i] = 0.0f;
        lineGain[(size_t) i] = 0.0f;
    }
    writePos = 0;

    for (int ch = 0; ch < 2; ++ch)
    {
        for (int d = 0; d < numDiffusers; ++d)
            diffusers[(size_t) ch][(size_t) d].prepare ((int) std::round ((float) diffLengths[ch][d] * rateRatio));

        preDelay[(size_t) ch].assign ((size_t) (sr * maxPreDelayMs / 1000.0) + 4, 0.0f);
    }
    preWrite = 0;
    lowCutState = { 0.0f, 0.0f };

    preSmooth.reset (sr, 0.05);
    sizeSmooth.reset (sr, 0.4);      // slow glide = smooth pitch sweep instead of clicks
    dampSmooth.reset (sr, 0.03);
    lowCutSmooth.reset (sr, 0.03);
    modSmooth.reset (sr, 0.05);
    widthSmooth.reset (sr, 0.03);
    mixSmooth.reset (sr, 0.03);
    freezeSmooth.reset (sr, 0.05);
    dryKillSmooth.reset (sr, 0.03);

    preSmooth.setCurrentAndTargetValue (*preParam);
    sizeSmooth.setCurrentAndTargetValue (sizeToScale (*sizeParam));
    dampSmooth.setCurrentAndTargetValue (*dampParam);
    lowCutSmooth.setCurrentAndTargetValue (*lowCutParam);
    modSmooth.setCurrentAndTargetValue (*modParam);
    widthSmooth.setCurrentAndTargetValue (*widthParam);
    mixSmooth.setCurrentAndTargetValue (*mixParam);
    freezeSmooth.setCurrentAndTargetValue (*freezeParam > 0.5f ? 1.0f : 0.0f);
    dryKillSmooth.setCurrentAndTargetValue (*dryKillParam > 0.5f ? 1.0f : 0.0f);
}

bool RackReverbProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono())
           && l.getMainInputChannelSet() == out;
}

void RackReverbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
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
    const int preSize = (int) preDelay[0].size();
    const float twoPiOverSr = juce::MathConstants<float>::twoPi / (float) sr;
    constexpr float hadamardNorm = 0.35355339f;   // 1 / sqrt (8)

    decaySeconds = juce::jmax (0.05f, decayParam->load());

    preSmooth.setTargetValue (*preParam);
    sizeSmooth.setTargetValue (sizeToScale (*sizeParam));
    dampSmooth.setTargetValue (*dampParam);
    lowCutSmooth.setTargetValue (*lowCutParam);
    modSmooth.setTargetValue (*modParam);
    widthSmooth.setTargetValue (*widthParam);
    mixSmooth.setTargetValue (*mixParam);
    freezeSmooth.setTargetValue (*freezeParam > 0.5f ? 1.0f : 0.0f);
    dryKillSmooth.setTargetValue (*dryKillParam > 0.5f ? 1.0f : 0.0f);

    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float scale   = sizeSmooth.getNextValue();
        const float preMs   = preSmooth.getNextValue();
        const float modAmt  = modSmooth.getNextValue();
        const float width   = widthSmooth.getNextValue();
        const float mix     = mixSmooth.getNextValue();
        const float freeze  = freezeSmooth.getNextValue();
        const float dryKill = dryKillSmooth.getNextValue();
        const float aDamp   = 1.0f - std::exp (-twoPiOverSr * dampSmooth.getNextValue());
        const float aLow    = 1.0f - std::exp (-twoPiOverSr * lowCutSmooth.getNextValue());

        // RT60 -> per-line loop gain; recomputed every few samples as SIZE glides
        if (i % gainUpdateInterval == 0)
            for (int n = 0; n < numLines; ++n)
            {
                const float len = baseLen[(size_t) n] * scale;
                const float g = std::pow (10.0f, -3.0f * len / ((float) sr * decaySeconds));
                lineGain[(size_t) n] = g + freeze * (1.0f - g);
            }

        // ---- input: pre-delay -> diffusion ----
        float in[2] = { 0.0f, 0.0f };
        for (int ch = 0; ch < 2; ++ch)
            in[ch] = buffer.getReadPointer (juce::jmin (ch, numCh - 1))[i];

        float diffused[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            auto& pd = preDelay[(size_t) ch];
            pd[(size_t) preWrite] = in[ch];

            float rp = (float) preWrite - preMs * (float) sr / 1000.0f;
            if (rp < 0.0f) rp += (float) preSize;
            const int p0 = (int) rp;
            const int p1 = p0 + 1 >= preSize ? 0 : p0 + 1;
            const float pf = rp - (float) p0;
            float x = pd[(size_t) p0] * (1.0f - pf) + pd[(size_t) p1] * pf;

            for (auto& ap : diffusers[(size_t) ch])
                x = ap.process (x, diffuserGain);
            diffused[ch] = x * (1.0f - freeze);   // frozen tank stops accepting input
        }
        if (++preWrite >= preSize) preWrite = 0;

        // ---- feedback delay network ----
        float out[numLines];
        float fb[numLines];
        const float modDepth = modAmt * maxModDepthMs * 0.001f * (float) sr;

        for (int n = 0; n < numLines; ++n)
        {
            auto& ph = lfoPhase[(size_t) n];
            ph += lfoInc[(size_t) n];
            if (ph >= 1.0f) ph -= 1.0f;

            const float d = baseLen[(size_t) n] * scale
                            + std::sin (juce::MathConstants<float>::twoPi * ph) * modDepth;
            float rp = (float) writePos - d;
            if (rp < 0.0f) rp += (float) (lineMask + 1);
            const int r0 = (int) rp & lineMask;
            const int r1 = (r0 + 1) & lineMask;
            const float fr = rp - std::floor (rp);
            const auto& line = lines[(size_t) n];
            out[n] = line[(size_t) r0] * (1.0f - fr) + line[(size_t) r1] * fr;

            // high damping; bypassed while frozen so the tail doesn't darken
            auto& lp = dampState[(size_t) n];
            lp += aDamp * (out[n] - lp);
            fb[n] = (lp + freeze * (out[n] - lp)) * lineGain[(size_t) n];
        }

        // fast Walsh-Hadamard transform (orthogonal, energy preserving)
        for (int len = 1; len < numLines; len <<= 1)
            for (int a = 0; a < numLines; a += len << 1)
                for (int b = a; b < a + len; ++b)
                {
                    const float u = fb[b], v = fb[b + len];
                    fb[b] = u + v;
                    fb[b + len] = u - v;
                }

        float wet[2] = { 0.0f, 0.0f };
        for (int n = 0; n < numLines; ++n)
        {
            const float inject = 0.35f * (signL[n] * diffused[0] + signR[n] * diffused[1]);
            const float v = fb[n] * hadamardNorm + inject;
            lines[(size_t) n][(size_t) writePos] = std::abs (v) < 1.0e-20f ? 0.0f : v;

            wet[0] += signL[n] * out[n];
            wet[1] += signR[n] * out[n];
        }
        writePos = (writePos + 1) & lineMask;
        wet[0] *= 0.5f;
        wet[1] *= 0.5f;

        // width (mid/side) and wet low cut
        const float mid  = 0.5f * (wet[0] + wet[1]);
        const float side = 0.5f * (wet[0] - wet[1]) * width;
        wet[0] = mid + side;
        wet[1] = mid - side;

        for (int ch = 0; ch < 2; ++ch)
        {
            lowCutState[(size_t) ch] += aLow * (wet[ch] - lowCutState[(size_t) ch]);
            wet[ch] -= lowCutState[(size_t) ch];
        }

        if (numCh == 1)
        {
            const float w = 0.5f * (wet[0] + wet[1]);
            const float o = in[0] * (1.0f - mix) * (1.0f - dryKill) + w * mix;
            buffer.getWritePointer (0)[i] = o;
            peak = juce::jmax (peak, std::abs (o));
        }
        else
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                const float o = in[ch] * (1.0f - mix) * (1.0f - dryKill) + wet[ch] * mix;
                buffer.getWritePointer (ch)[i] = o;
                peak = juce::jmax (peak, std::abs (o));
            }
        }
    }

    // fast attack, slow release (read by editor for LED meter)
    const float prev = outputLevel.load();
    outputLevel.store (peak > prev ? peak : prev * 0.85f);
}

juce::AudioProcessorEditor* RackReverbProcessor::createEditor() { return new RackReverbEditor (*this); }

void RackReverbProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void RackReverbProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RackReverbProcessor(); }
