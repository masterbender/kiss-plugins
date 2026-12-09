# Contributing

Thanks for helping out. Bug reports, fixes, new plugins and documentation are all welcome.

## Licence of contributions

This project is licensed under the [AGPL-3.0-or-later](LICENSE) (JUCE, which every plugin links, requires it).
By submitting a contribution you agree that it is licensed under the same terms, and that you have the right to
submit it. There is no CLA: you keep the copyright on your contribution, and everyone, including the maintainer,
receives it under the AGPL only. Consequently the project cannot be relicensed (for example under a commercial JUCE
licence) without the agreement of every contributor.

Please sign off each commit to confirm the [Developer Certificate of Origin](https://developercertificate.org/):

```sh
git commit -s -m "Fix attack coefficient in the compressor"
```

New source files start with:

```cpp
// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) <year> <your name>
```

(use `#` instead of `//` in CMake files and shell scripts). Do not add code under an AGPL-incompatible licence, and
do not copy code from closed-source or differently licensed projects.

## Building

See the [README](README.md): `./build-all.sh` builds every plugin (VST3, AU on macOS, Standalone) into `build/`;
`cmake --build build --target RackEQ_Standalone` builds a single one. CMake >= 3.22 and a C++17 compiler are needed,
JUCE 8.0.8 is fetched automatically. Please make sure everything builds without new warnings before opening a pull
request.

## Project layout

```
CMakeLists.txt          one project: fetches JUCE once, builds all plugins and tests/
cmake/RackPlugin.cmake  rack_add_plugin(): the shared juce_add_plugin settings
common/                 header-only code shared by all plugins (target RackCommon)
  RackLookAndFeel.h       knobs, buttons, bypass switch, colours
  PanelEditor.h           base editor: faceplate, brand block, knob row + LED readouts, switches, meters, bypass
  LedMeter.h              32-segment LED meter with dB scale
  RackProcessor.h         bypass parameter / pass-through and peak hand-over to the meters
  Format.h                readout formatting (Hz, ms, dB, %)
  Dynamics.h              soft-knee gain computer and gain-reduction ballistics (compressors, dynamic EQ)
  Biquad.h                RBJ biquads (EQs, multiband crossovers, dynamic EQ detectors)
compressor/ multi_compressor/ eq/ dynamic_eq/ reverb/ delay/   per plugin: only DSP, parameters and the list of controls
tests/                  DSP unit tests for common/ (ctest)
tools/Screenshot.cpp    renders an editor to PNG (-DRACK_BUILD_SCREENSHOTS=ON, driven by scripts/screenshots.sh)
scripts/                screenshots.sh (README images in docs/img/), package.sh (release archives, used by CI)
.github/workflows/      ci.yml (build, test, pluginval, archives on Linux/macOS/Windows), release.yml (on v* tags)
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
`rack::meterMax (outputLevel, peak)`. The audio thread hands the GUI the highest value since the last display refresh
(`rack::meterMax` / `rack::meterTake`), and `PanelEditor` applies time-based ballistics (instant attack, 20 dB/s fall
for level, 60 dB/s for gain reduction), so meters do not depend on the host's buffer size.

## Conventions

- **Shared code goes in `common/`** (header-only): look and feel, `PanelEditor`, LED meters, formatting, bypass,
  `Dynamics.h`, `Biquad.h`. A plugin folder should contain only its DSP, its parameters and the list of controls.
  If two plugins need the same thing, move it to `common/` instead of copying it.
- **Adding a plugin:** create a folder with `CMakeLists.txt` calling `rack_add_plugin(...)` (unique 4-character
  `PLUGIN_CODE`), add it with `add_subdirectory` in the top-level `CMakeLists.txt`, add it to `clean-all.sh`, and
  give it a README like the others, and add a `shoot` line to `scripts/screenshots.sh`. Derive the editor from
  `rack::PanelEditor`.
- **Parameters:** parameter IDs are part of saved projects and presets. Do not rename or remove them, and do not
  change ranges in a way that alters existing settings. Add new parameters with a higher version hint instead.
- **Audio thread:** no allocation, locking, file or network access in `processBlock`. Hand values to the GUI through
  atomics (see `rack::meterMax` / `rack::meterTake` for meters).
- **Style:** follow the surrounding code (JUCE naming, spacing before parentheses, comments only where the code
  is not self-explanatory).
- **Meters:** level meters read dBFS sample peak with the time-based ballistics in `PanelEditor`; keep new meters
  consistent with that.

## Pull requests

- Keep a pull request focused on one change and describe what it does and why.
- For DSP changes, say how you checked them (a test signal, pink noise, a null test against the old behaviour).
- For GUI changes, include a screenshot (`scripts/screenshots.sh` renders all of them into `docs/img/`).
- Larger changes (new plugin, reworking `common/`): open an issue first so the direction can be agreed.

## Reporting bugs

Please include the plugin and format (VST3 / AU / Standalone), host and version, OS, the sample rate and buffer size,
and steps to reproduce. For audio issues a short description of the signal and settings helps a lot.
