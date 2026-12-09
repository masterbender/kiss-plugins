# Rack Delay

![Rack Delay](../docs/img/delay.png)

A stereo delay plugin (VST3, AU, Standalone) built with JUCE.

Controls: time (free or tempo-synced note values), feedback, low cut, high cut, wobble, mix, ping-pong.

## Build and run

This plugin is part of the Rack suite and is built from the repository root (see the [top-level README](../README.md)):

```sh
../build-all.sh                                   # build every plugin, including VST3 / AU
cmake --build ../build --target RackDelay_Standalone   # just this one
open "../build/delay/RackDelay_artefacts/Release/Standalone/Rack Delay.app"
```

Artefacts end up in `../build/delay/RackDelay_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack Delay.app` (macOS) |
| VST3 | `VST3/Rack Delay.vst3` |
| AU (macOS only) | `AU/Rack Delay.component` |

In a DAW: copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (AU: `~/Library/Audio/Plug-Ins/Components/`) and rescan.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## Source files

- `Source/PluginProcessor.*`: parameters and DSP.
- `Source/PluginEditor.*`: describes this plugin's knobs, switches and meters on top of the shared `rack::PanelEditor` (in `../common/`).

## Tips

- Drag a knob to change it, double-click to reset.
- If a DAW doesn't pick up a rebuilt AU, run `killall -9 AudioComponentRegistrar` and rescan.
