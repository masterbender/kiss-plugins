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

## Project layout and conventions

- **Shared code goes in `common/`** (header-only): look and feel, `PanelEditor`, LED meters, formatting, bypass,
  `Dynamics.h`, `Biquad.h`. A plugin folder should contain only its DSP, its parameters and the list of controls.
  If two plugins need the same thing, move it to `common/` instead of copying it.
- **Adding a plugin:** create a folder with `CMakeLists.txt` calling `rack_add_plugin(...)` (unique 4-character
  `PLUGIN_CODE`), add it with `add_subdirectory` in the top-level `CMakeLists.txt`, add it to `clean-all.sh`, and
  give it a README like the others. Derive the editor from `rack::PanelEditor`.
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
- For GUI changes, include a screenshot.
- Larger changes (new plugin, reworking `common/`): open an issue first so the direction can be agreed.

## Reporting bugs

Please include the plugin and format (VST3 / AU / Standalone), host and version, OS, the sample rate and buffer size,
and steps to reproduce. For audio issues a short description of the signal and settings helps a lot.
