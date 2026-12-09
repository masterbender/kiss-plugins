# Rack EQ

![Rack EQ](../docs/img/eq.png)

A 4-band fully parametric EQ plugin (VST3, AU, Standalone) built with JUCE.

Per band: on/off, type (bell, low/high shelf, high/low pass, notch), frequency, gain, Q. Plus output gain.

## Build and run

This plugin is part of the Rack suite and is built from the repository root (see the [top-level README](../README.md)):

```sh
../build-all.sh                                   # build every plugin, including VST3 / AU
cmake --build ../build --target RackEQ_Standalone   # just this one
open "../build/eq/RackEQ_artefacts/Release/Standalone/Rack EQ.app"
```

Artefacts end up in `../build/eq/RackEQ_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack EQ.app` (macOS) |
| VST3 | `VST3/Rack EQ.vst3` |
| AU (macOS only) | `AU/Rack EQ.component` |

In a DAW: copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (AU: `~/Library/Audio/Plug-Ins/Components/`) and rescan.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## Source files

- `Source/PluginProcessor.*`: parameters and DSP.
- `Source/PluginEditor.*`: describes this plugin's knobs, switches and meters on top of the shared `rack::PanelEditor` (in `../common/`).

## Tips

- Drag a knob to change it, double-click to reset.
- Response display: drag a node for freq/gain, mouse wheel over a node for Q, double-click a node to toggle the band.
- Click the type button under the display to cycle filter types.
