# Rack Compressor

![Rack Compressor](../docs/img/compressor.png)

Stereo compressor plugin (VST3, AU on macOS, Standalone) built with JUCE 8.0.8 and CMake.

## Build and run

This plugin is part of the Rack suite and is built from the repository root (see the [top-level README](../README.md)):

```sh
../build-all.sh                                   # build every plugin, including VST3 / AU
cmake --build ../build --target RackCompressor_Standalone   # just this one
open "../build/compressor/RackCompressor_artefacts/Release/Standalone/Rack Compressor.app"
```

Artefacts end up in `../build/compressor/RackCompressor_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack Compressor.app` (macOS) |
| VST3 | `VST3/Rack Compressor.vst3` |
| AU (macOS only) | `AU/Rack Compressor.component` |

In a DAW: copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (AU: `~/Library/Audio/Plug-Ins/Components/`) and rescan.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## Source files

- `Source/PluginProcessor.*`: parameters and DSP.
- `Source/PluginEditor.*`: describes this plugin's knobs, switches and meters on top of the shared `rack::PanelEditor` (in `../common/`).

## Controls

Threshold, Ratio, Attack, Release, Knee, Makeup, Mix, plus Auto Gain and SC HPF (100 Hz sidechain high-pass) buttons. The GR meter shows gain reduction, OUT shows output level.
