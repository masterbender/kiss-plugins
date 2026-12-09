# KISS Plugins

**Six free, open-source audio plugins that just work: EQ, dynamic EQ, compressor, multiband compressor, delay and
reverb. VST3 and AU, plus standalone apps, for macOS, Windows and Linux. No account, no licence key, no installer.**

[![CI](https://github.com/masterbender/kiss-plugins/actions/workflows/ci.yml/badge.svg)](https://github.com/masterbender/kiss-plugins/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/masterbender/kiss-plugins?include_prereleases)](https://github.com/masterbender/kiss-plugins/releases)
[![Licence: AGPL-3.0-or-later](https://img.shields.io/badge/licence-AGPL--3.0--or--later-blue)](LICENSE)

![Rack EQ, Rack Compressor, Rack Delay and Rack Reverb stacked like rack units, meters running](docs/img/rack.png)

<sub>Four of the six, with a drum loop running. All screenshots are rendered from the plugin code itself
(`scripts/screenshots.sh`).</sub>

| Plugin | What it does |
|---|---|
| [**Rack EQ**](#rack-eq) | 4-band parametric EQ: bell, shelves, high/low pass, notch; drag the bands on the curve |
| [**Rack Dynamic EQ**](#rack-dynamic-eq) | 4-band EQ whose band gains follow the level in each band: de-essing, taming resonances |
| [**Rack Compressor**](#rack-compressor) | Stereo compressor with soft knee, parallel mix, auto gain and sidechain high-pass |
| [**Rack Multiband**](#rack-multiband) | 4-band compressor with phase-compensated LR4 crossovers you drag on the display |
| [**Rack Delay**](#rack-delay) | Stereo delay, free or tempo-synced, with filters, wobble and ping-pong |
| [**Rack Reverb**](#rack-reverb) | Stereo FDN reverb from small rooms to 30 s tails, with freeze |

**In every plugin:** one console look, a bypass switch (also a host parameter), an LED output meter in dBFS, and
double-click on any knob to reset it.

## Download

Get the archive for your system from the [**Releases page**](https://github.com/masterbender/kiss-plugins/releases):

| System | Archive | Contains |
|---|---|---|
| macOS 11+ (Apple Silicon and Intel) | `kiss-plugins-<version>-macos-universal.zip` | VST3, AU, standalone apps |
| Windows 10/11 (64-bit) | `kiss-plugins-<version>-windows-x64.zip` | VST3, standalone apps |
| Linux (x86-64) | `kiss-plugins-<version>-linux-x64.tar.gz` | VST3, standalone apps |

### Install

Unpack the archive, copy the plugins and rescan in your DAW:

| System | VST3 | AU |
|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` |
| Windows | `C:\Program Files\Common Files\VST3\` | – |
| Linux | `~/.vst3/` | – |

- **macOS:** the builds are not notarized, so macOS blocks them at first. Remove the quarantine flag once in Terminal:
  ```sh
  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Rack*.vst3 ~/Library/Audio/Plug-Ins/Components/Rack*.component
  ```
  If Logic doesn't list an AU, run `killall -9 AudioComponentRegistrar` and restart Logic.
- **Windows:** SmartScreen may warn about the unsigned standalone apps: *More info → Run anyway*.
- **Standalone apps** run without a DAW. Pick your audio device under **Options**, and use headphones when the input
  is a microphone, to avoid feedback.

Every archive has an `INSTALL.txt` with the same steps. Development builds of every commit are attached to the
[CI runs](https://github.com/masterbender/kiss-plugins/actions/workflows/ci.yml) (requires a GitHub login).

## The plugins

### Rack EQ
![Rack EQ](docs/img/eq.png)

Four fully parametric bands (bell, low/high shelf, high/low pass, notch) and an output gain. Drag a node on the curve
for frequency and gain, use the mouse wheel over it for Q, and double-click it to switch the band off. The button
under the display cycles a band's type. [Details](eq/README.md)

### Rack Dynamic EQ
![Rack Dynamic EQ](docs/img/dynamic_eq.png)

Four bands whose gain moves with the level in their own frequency range: a negative gain cuts only when the band gets
loud (de-essing, harsh resonances, boomy notes), a positive gain lifts it. Each band has threshold, ratio, attack and
release. A white dot shows the gain applied right now. With **DYN** off a band is a plain static EQ band.
[Details](dynamic_eq/README.md)

### Rack Compressor
![Rack Compressor](docs/img/compressor.png)

Stereo-linked compressor: threshold, ratio, attack, release, soft knee, makeup and a dry/wet **mix** for parallel
compression. **Auto gain** sets the makeup from threshold and ratio, **SC HPF** (100 Hz) keeps the bass from pumping the
whole mix. Gain-reduction and output meters. [Details](compressor/README.md)

### Rack Multiband
![Rack Multiband](docs/img/multi_compressor.png)

Three Linkwitz-Riley crossovers (24 dB/oct) split the signal into four bands that sum back flat when nothing is
compressed. Each band has its own threshold, ratio, attack, release, makeup and solo. Drag the numbered handles to
move the crossovers; gain reduction hangs from the top of each band. [Details](multi_compressor/README.md)

### Rack Delay
![Rack Delay](docs/img/delay.png)

Stereo delay up to 2 s, or synced to the host tempo in note values. Feedback, low and high cut in the feedback path, so every
repeat gets darker or thinner, **wobble** for tape-like pitch drift, **ping-pong** between left and right, and a mix knob.
[Details](delay/README.md)

### Rack Reverb
![Rack Reverb](docs/img/reverb.png)

An 8-line feedback delay network with input diffusion and modulated lines: pre-delay, size, decay (0.1–30 s),
damping, low cut on the wet signal, motion, stereo width and mix. **Freeze** holds the tail forever, **Dry Kill**
outputs only the reverb for use on an aux send. [Details](reverb/README.md)

## Meters

Output meters show **dBFS sample peak** (the same reference as your DAW's meters), from -48 to 0 dB in 32 LEDs:
green, amber above -18 dB, red above -6 dB. Gain-reduction meters span 0–24 dB. Peaks are caught however short they are
and fall at a fixed rate, independent of the buffer size.

## Build from source

You need CMake 3.22+ and a C++17 compiler (Xcode command line tools, Visual Studio 2022 with the *Desktop development
with C++* workload, or GCC/Clang). JUCE 8.0.8 is downloaded on the first configure.

```sh
./build-all.sh        # macOS/Linux: every plugin, every format; macOS AU plugins are copied to artifacts/
build-all.bat         # Windows: same, VST3 plugins are copied to artifacts\
ctest --test-dir build -C Release      # DSP unit tests
./clean-all.sh        # delete build output, keep the downloaded JUCE (--all removes it too)
```

On Linux install the JUCE dependencies first, e.g. on Debian/Ubuntu:
`sudo apt install ninja-build libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev libx11-dev
libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev`.

Build outputs land in `build/<plugin>/<Target>_artefacts/Release/{VST3,AU,Standalone}/`. To build and start a single
plugin: `cmake --build build --target RackDelay_Standalone`, then
`open "build/delay/RackDelay_artefacts/Release/Standalone/Rack Delay.app"`. On macOS `build-all.sh` builds universal
binaries; `OSX_ARCHS=arm64 ./build-all.sh` builds native only (delete `build/` when switching).

## Releases

CI builds, tests and validates (with [pluginval](https://github.com/Tracktion/pluginval)) every push and pull request
on all three systems. Pushing a version tag publishes a release with the archives above and `SHA256SUMS`:

```sh
git tag -a v0.2.0 -m "v0.2.0" && git push origin v0.2.0     # v0.2.0-beta1 makes a pre-release
```

The tag sets the version the hosts show. To refresh the README screenshots run `scripts/screenshots.sh`.

## Contributing

Bug reports, fixes and new plugins are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for the code layout and
conventions; contributions are AGPL-3.0-or-later with a `Signed-off-by` line (DCO), no CLA.

## Licence

Copyright (C) 2026 masterbender. Free software under the **GNU Affero General Public License v3.0 or later**
(AGPL-3.0-or-later), see [LICENSE](LICENSE). You may use, study, modify and share it; derived work and distributed
builds must stay under the same licence and come with their source. Using the plugins in your music puts no
conditions on that music.

The plugins are built with [JUCE](https://juce.com) 8 under its AGPLv3 option, which includes the Steinberg VST3 SDK
and the Apple AudioUnit SDK that JUCE bundles.

"VST" is a registered trademark of Steinberg Media Technologies GmbH, "Audio Units" is a trademark of Apple Inc.
This project is not affiliated with or endorsed by either.
