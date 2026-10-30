# Rack plugins

A small suite of audio effects (VST3, AU on macOS, Standalone) built with JUCE 8.0.8 and CMake.
All four share the same 90s rack-unit look: brushed-metal faceplate, knurled knobs, amber/red LEDs.

| Folder | Plugin | What it does | Standalone script |
|---|---|---|---|
| [compressor/](compressor) | Rack Compressor | Stereo compressor: threshold, ratio, attack, release, knee, makeup, mix, auto gain, sidechain HPF | `./run-compressor.sh` |
| [eq/](eq) | Rack EQ | 4-band parametric EQ with interactive response display and output gain | `./run-eq.sh` |
| [reverb/](reverb) | Rack Reverb | Digital stereo reverb with freeze and dry-kill | `./run-reverb.sh` |
| [delay/](delay) | Rack Delay | Stereo delay: free or tempo-synced time, feedback, filters, wobble, ping-pong | `./run-delay.sh` |

Every plugin has a **bypass** switch in the bottom-left corner of the window (also exposed as a host parameter).

## Layout

```
CMakeLists.txt        one project: fetches JUCE once, builds all plugins
cmake/RackPlugin.cmake  rack_add_plugin(): the shared juce_add_plugin settings
common/               header-only code shared by all plugins (target RackCommon)
  RackLookAndFeel.h     knobs, buttons, bypass switch, colours
  PanelEditor.h         base editor: faceplate, brand block, knob row + LED readouts, switches, meters, bypass
  LedMeter.h            32-segment LED meter with dB scale
  RackProcessor.h       bypass parameter / pass-through and meter ballistics for processors
  Format.h              readout formatting (Hz, ms, dB, %)
compressor/ eq/ reverb/ delay/   per plugin: only DSP, parameters and the list of controls
run-<plugin>.sh       build + launch one standalone app;  build-all.sh builds everything;  clean-all.sh cleans
```

A plugin editor derives from `rack::PanelEditor`, describes its controls and calls `finishSetup()`:

```cpp
addKnob ("feedback", "FEEDBACK", [this] { return formatPercent (raw ("feedback")); });
syncButton = &addSwitch ("sync", "TEMPO", "SYNC");
addMeter ("OUT", MeterKind::level, 48.0f, [this] { return proc.outputLevel.load(); });
finishSetup();
```

A processor adds `rack::addBypassParameter (layout)` to its layout, and at the top of `processBlock` does
`if (rack::processBypassed (bypassParam, buffer, outputLevel)) return;` and ends with
`rack::updateLevelMeter (outputLevel, peak)`.

## Build and run

Requires CMake >= 3.22 and a C++17 compiler (Ninja is used automatically if installed).
JUCE is fetched into `build/_deps` on the first configure, so that one needs internet access.

```sh
./run-compressor.sh   # configure + build (Release) + launch the standalone app
./run-eq.sh
./run-reverb.sh
./run-delay.sh

./build-all.sh        # every plugin in every format (VST3, AU, Standalone)
./clean-all.sh        # delete build output, keep downloaded JUCE (add --all to remove JUCE too)
```

Artefacts end up in `build/<plugin>/<Target>_artefacts/Release/`, e.g.
`build/delay/RackDelay_artefacts/Release/Standalone/Rack Delay.app`.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## LED meters

Every plugin has an LED output meter (the compressor also has a gain-reduction meter), drawn by
`rack::drawLedMeter` in `common/LedMeter.h`:

- **32 segments** per meter, the same resolution everywhere.
- **Logarithmic dB scale** next to the bar: output meters span -48..0 dB (1.5 dB per LED) with a tick every 6 dB
  and labels every 12 dB; the gain-reduction meter spans 0..24 dB (0.75 dB per LED) with labels every 6 dB.
- Colours: green / amber (above -18 dB) / red (above -6 dB) for level; yellow / amber / red for gain reduction.
- Ballistics: fast attack, slow release.
