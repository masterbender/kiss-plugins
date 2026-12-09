# Rack Multiband

![Rack Multiband](../docs/img/multi_compressor.png)

4-band compressor plugin (VST3, AU on macOS, Standalone) built with JUCE 8.0.8 and CMake.

## Build and run

This plugin is part of the Rack suite and is built from the repository root (see the [top-level README](../README.md)):

```sh
../build-all.sh                                   # build every plugin, including VST3 / AU
cmake --build ../build --target RackMultiCompressor_Standalone   # just this one
open "../build/multi_compressor/RackMultiCompressor_artefacts/Release/Standalone/Rack Multiband.app"
```

Artefacts end up in `../build/multi_compressor/RackMultiCompressor_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack Multiband.app` (macOS) |
| VST3 | `VST3/Rack Multiband.vst3` |
| AU (macOS only) | `AU/Rack Multiband.component` |

In a DAW: copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (AU: `~/Library/Audio/Plug-Ins/Components/`) and rescan.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## Source files

- `Source/PluginProcessor.*`: parameters and DSP.
- `Source/MultibandDisplay.h`: the band split view with draggable crossovers.
- `Source/PluginEditor.*`: lays out the band rows on top of the shared `rack::PanelEditor` and its knobs/meters on top of the shared `rack::PanelEditor` (in `../common/`).

## Signal flow

Three Linkwitz-Riley (LR4, 24 dB/oct) crossovers split the input into Low / Low-Mid / High-Mid / High. The lower bands
pass through all-pass compensation filters, so the bands sum back to a flat response when nothing is compressed.
Each band has its own stereo-linked compressor (soft knee); the bands are summed and sent through the output gain.

## Controls

- Per band: Threshold, Ratio, Attack, Release, Makeup (-12..+24 dB) and a Solo LED button.
- Global: three crossover frequencies (kept in ascending order), Knee (shared by all bands), Output.
- Display: band responses with live gain reduction hanging from the top; drag the numbered handles to move the
  crossovers, double-click one to reset it.
- Meters: gain reduction per band and the output level.
