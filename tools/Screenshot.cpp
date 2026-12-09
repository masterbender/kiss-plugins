// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 masterbender

// Renders one plugin's editor to a PNG without a host, a window or screen-recording permission.
// Built per plugin as <Target>_Screenshot when configured with -DRACK_BUILD_SCREENSHOTS=ON (see scripts/screenshots.sh).
//
//   RackEQ_Screenshot out.png [paramId=value ...]
//
// Parameter values are in real units (Hz, dB, ms, 0/1 for switches, index for choices). While the editor is open
// a drum-like test signal runs through the processor in real time, so the meters and gain reduction show activity.
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <cmath>
#include <thread>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 256;
    constexpr double beatSeconds = 0.5;          // one hit every 500 ms (120 BPM quarter notes)
    constexpr double snapshotAt = 3.0 + 0.06;    // just after a kick, once reverb/delay tails have built up

    // Kick on every beat, noise snare on every other off-beat, a quiet bass note underneath. Peaks around -6 dBFS.
    struct TestSignal
    {
        juce::Random rng { 1234 };
        double t = 0.0;
        float lp = 0.0f;

        void render (juce::AudioBuffer<float>& buffer)
        {
            constexpr double twoPi = juce::MathConstants<double>::twoPi;
            for (int i = 0; i < buffer.getNumSamples(); ++i, t += 1.0 / sampleRate)
            {
                const double beat = std::fmod (t, beatSeconds);
                const double half = std::fmod (t + beatSeconds * 0.5, beatSeconds);
                const double kick = std::sin (twoPi * (50.0 + 120.0 * std::exp (-beat * 30.0)) * beat) * std::exp (-beat * 9.0);
                const float noise = rng.nextFloat() * 2.0f - 1.0f;
                lp += 0.35f * (noise - lp);
                const bool snareBeat = (int) ((t + beatSeconds * 0.5) / beatSeconds) % 2 == 0;
                const double snare = snareBeat ? (noise - lp) * std::exp (-half * 22.0) : 0.0;
                const double bass = 0.12 * std::sin (twoPi * 55.0 * t);
                const auto s = (float) (0.42 * kick + 0.38 * snare + bass);
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                    buffer.setSample (ch, i, s);
            }
        }
    };

    bool setParameter (juce::AudioProcessor& proc, const juce::String& id, float value)
    {
        for (auto* p : proc.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p); ranged != nullptr && ranged->getParameterID() == id)
            {
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
                return true;
            }
        return false;
    }

    // A windowless JUCE application: starting through JUCEApplicationBase::main sets up the message loop (on macOS, NSApp) for the timers.
    class ScreenshotApp final : public juce::JUCEApplicationBase, private juce::Timer
    {
    public:
        const juce::String getApplicationName() override    { return "Rack Screenshot"; }
        const juce::String getApplicationVersion() override { return "1.0"; }
        bool moreThanOneInstanceAllowed() override          { return true; }
        void anotherInstanceStarted (const juce::String&) override {}
        void suspended() override {}
        void resumed() override {}
        void systemRequestedQuit() override { quit(); }
        void unhandledException (const std::exception*, const juce::String&, int) override {}

        void initialise (const juce::String&) override
        {
            const auto args = getCommandLineParameterArray();
            if (args.isEmpty())
                return fail ("usage: <Target>_Screenshot out.png [paramId=value ...]");

            file = juce::File::getCurrentWorkingDirectory().getChildFile (args[0]);
            proc.reset (createPluginFilter());

            for (int i = 1; i < args.size(); ++i)
                if (! setParameter (*proc, args[i].upToFirstOccurrenceOf ("=", false, false),
                                    args[i].fromFirstOccurrenceOf ("=", false, false).getFloatValue()))
                    return fail ("unknown parameter: " + args[i]);

            proc->setPlayConfigDetails (2, 2, sampleRate, blockSize);
            proc->prepareToPlay (sampleRate, blockSize);
            editor.reset (proc->createEditorIfNeeded());

            audio = std::thread ([this] { runAudio(); });
            startTimer (5);
        }

        void shutdown() override
        {
            stopTimer();
            running = false;
            if (audio.joinable())
                audio.join();
            editor.reset();
            if (proc != nullptr)
                proc->releaseResources();
            proc.reset();
        }

    private:
        void fail (const juce::String& message)
        {
            std::fprintf (stderr, "%s\n", message.toRawUTF8());
            setApplicationReturnValue (2);
            quit();
        }

        void runAudio()
        {
            juce::AudioBuffer<float> buffer (juce::jmax (proc->getTotalNumInputChannels(), proc->getTotalNumOutputChannels()), blockSize);
            juce::MidiBuffer midi;
            const auto start = juce::Time::getMillisecondCounterHiRes();
            while (running)
            {
                signal.render (buffer);
                proc->processBlock (buffer, midi);
                samples += blockSize;
                // pace in real time: the meter ballistics are time-based
                const double due = start + 1000.0 * (double) samples.load() / sampleRate;
                while (running && juce::Time::getMillisecondCounterHiRes() < due)
                    std::this_thread::sleep_for (std::chrono::milliseconds (1));
            }
        }

        void timerCallback() override
        {
            if ((double) samples.load() < snapshotAt * sampleRate)
                return;

            stopTimer();
            juce::Timer::callAfterDelay (40, [this]   // let the editor's 30 Hz meter refresh pick up the hit
            {
                const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
                file.deleteFile();
                juce::FileOutputStream stream (file);
                juce::PNGImageFormat png;
                const bool ok = stream.openedOk() && png.writeImageToStream (image, stream);
                stream.flush();
                if (! ok)
                    return fail ("could not write " + file.getFullPathName());
                setApplicationReturnValue (0);
                quit();
            });
        }

        std::unique_ptr<juce::AudioProcessor> proc;
        std::unique_ptr<juce::AudioProcessorEditor> editor;
        juce::File file;
        TestSignal signal;
        std::atomic<bool> running { true };
        std::atomic<int64_t> samples { 0 };
        std::thread audio;
    };
}

// START_JUCE_APPLICATION refuses to expand inside a plugin's shared code (and would not define main()), so spell it out.
JUCE_CREATE_APPLICATION_DEFINE (ScreenshotApp)
JUCE_MAIN_FUNCTION_DEFINITION
