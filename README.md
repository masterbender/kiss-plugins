# Rack plugins

A small suite of audio effects (VST3, AU on macOS, Standalone) built with JUCE 8.0.8 and CMake.
All six share the same 90s rack-unit look: brushed-metal faceplate, knurled knobs, amber/red LEDs.

| Folder | Plugin | What it does | Standalone app |
|---|---|---|---|
| [compressor/](compressor) | Rack Compressor | Stereo compressor: threshold, ratio, attack, release, knee, makeup, mix, auto gain, sidechain HPF | `build/compressor/…/Rack*.app` |
| [multi_compressor/](multi_compressor) | Rack Multiband | 4-band compressor: LR4 crossovers (draggable), per-band threshold, ratio, attack, release, makeup, solo | `build/multi_compressor/…/Rack*.app` |
| [eq/](eq) | Rack EQ | 4-band parametric EQ with interactive response display and output gain | `build/eq/…/Rack*.app` |
| [dynamic_eq/](dynamic_eq) | Rack Dynamic EQ | 4-band EQ whose band gains follow the level in each band (threshold, ratio, attack, release, DYN switch) | `build/dynamic_eq/…/Rack*.app` |
| [reverb/](reverb) | Rack Reverb | Digital stereo reverb with freeze and dry-kill | `build/reverb/…/Rack*.app` |
| [delay/](delay) | Rack Delay | Stereo delay: free or tempo-synced time, feedback, filters, wobble, ping-pong | `build/delay/…/Rack*.app` |

Every plugin has a **bypass** switch in the bottom-left corner of the window (also exposed as a host parameter).

## Layout

```
CMakeLists.txt        one project: fetches JUCE once, builds all plugins
cmake/RackPlugin.cmake  rack_add_plugin(): the shared juce_add_plugin settings
common/               header-only code shared by all plugins (target RackCommon)
  RackLookAndFeel.h     knobs, buttons, bypass switch, colours
  PanelEditor.h         base editor: faceplate, brand block, knob row + LED readouts, switches, meters, bypass
  LedMeter.h            32-segment LED meter with dB scale
  RackProcessor.h       bypass parameter / pass-through and peak hand-over to the meters for processors
  Format.h              readout formatting (Hz, ms, dB, %)
  Dynamics.h            soft-knee gain computer and gain-reduction ballistics (compressors, dynamic EQ)
  Biquad.h              RBJ biquads (EQs, multiband crossovers, dynamic EQ detectors)
artifacts/            (gitignored) AU / VST3 plugins copied here by build-all.sh / build-all.ps1
compressor/ multi_compressor/ eq/ dynamic_eq/ reverb/ delay/   per plugin: only DSP, parameters and the list of controls
build-all.sh / .ps1 / .bat  build everything, copy AU (macOS) or VST3 (Windows) plugins to artifacts/;  clean-all.sh  delete build output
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
`rack::meterMax (outputLevel, peak)`.

## Build and run

Requires CMake >= 3.22 and a C++17 compiler (Ninja is used automatically if installed).
JUCE is fetched into `build/_deps` on the first configure, so that one needs internet access.

```sh
./build-all.sh        # every plugin in every format (VST3, AU, Standalone); copies the AU plugins to artifacts/
./clean-all.sh        # delete build output, keep downloaded JUCE (add --all to remove JUCE too)
```

On Windows run `build-all.bat` (or `powershell -ExecutionPolicy Bypass -File .\build-all.ps1`) from a checkout with CMake and
Visual Studio 2022 (C++ desktop workload) installed. It builds every plugin and copies the VST3 plugins (`*.vst3`) into the
gitignored `artifacts\` folder.

On macOS `build-all.sh` builds universal binaries (arm64 + x86_64); use `OSX_ARCHS=arm64 ./build-all.sh` for a
native-only build. Delete `build/` (or run `clean-all.sh`) when switching, since the architecture is cached.

Build a single plugin with `cmake --build build --target RackDelay_Standalone` (or `_VST3`, `_AU`) and start it with
`open "build/delay/RackDelay_artefacts/Release/Standalone/Rack Delay.app"`.

Artefacts end up in `build/<plugin>/<Target>_artefacts/Release/`. `build-all.sh` also copies every AU plugin
(`*.component`) into the gitignored `artifacts/` folder, ready to copy to your DAW machine
(`~/Library/Audio/Plug-Ins/Components/`).
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## LED meters

Every plugin has an LED output meter (the compressor also has a gain-reduction meter, the multiband one per band),
drawn by `rack::drawLedMeter` in `common/LedMeter.h`:

- **Unit: dBFS**, sample peak (0 dB = digital full scale, the same reference as the host's meters; inter-sample
  peaks are not shown). Gain-reduction meters show dB of reduction.
- **32 segments** per meter. Output meters span -48..0 dBFS (1.5 dB per LED) with a tick every 6 dB and labels every
  12 dB; gain-reduction meters span 0..24 dB (0.75 dB per LED) with labels every 6 dB.
- Colours: green / amber (above -18 dB) / red (above -6 dB) for level; yellow / amber / red for gain reduction.
- Ballistics are time-based and independent of the host's buffer size: instant attack, then a fixed fall rate
  (20 dB/s for level, 60 dB/s for gain reduction). The audio thread hands the GUI the highest value since the last
  display refresh (`rack::meterMax` / `rack::meterTake`), so short peaks are never missed.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md): contributions are AGPL-3.0-or-later with a `Signed-off-by` (DCO), no CLA.

## Licence

Copyright (C) 2026 masterbender. Free software under the **GNU Affero General Public License v3.0 or later**
(AGPL-3.0-or-later), see [LICENSE](LICENSE). You may use, study, modify and share it; derived work and
distributed builds must stay under the same licence and come with their source.

The plugins are built with [JUCE](https://juce.com) 8, used under its AGPLv3 option, which includes the
Steinberg VST3 SDK (GPLv3 option) and the Apple AudioUnit SDK (Apache 2.0) that JUCE bundles. This is also why the
whole suite has to be AGPL: binaries link JUCE.

"VST" is a registered trademark of Steinberg Media Technologies GmbH, "Audio Units" is a trademark of Apple Inc.
This project is not affiliated with or endorsed by either.
