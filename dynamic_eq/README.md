# Rack Dynamic EQ

![Rack Dynamic EQ](../docs/img/dynamic_eq.png)

A 4-band dynamic EQ plugin (VST3, AU, Standalone) built with JUCE.

Every band is a bell or shelf whose gain follows the level in its own frequency range.

Per band: on/off, type (bell, low shelf, high shelf), DYN on/off, frequency, gain, Q, threshold, ratio, attack, release.
Plus output gain.

- **Gain** is the maximum boost (+) or cut (-). Negative gain acts like a compressor on that band (de-essing,
  taming resonances), positive gain like an expander.
- A **detector** listens to the band's own range (band-pass at the band frequency and Q; low-pass / high-pass for shelves).
  Once its level passes **threshold**, the applied gain moves from 0 dB towards the full gain; it is reached
  24 dB / ratio above the threshold. Attack and release set how fast the level follows.
- With **DYN** off the band is a plain static EQ band at the set gain.

## Build and run

This plugin is part of the Rack suite and is built from the repository root (see the [top-level README](../README.md)):

```sh
../build-all.sh                                   # build every plugin, including VST3 / AU
cmake --build ../build --target RackDynamicEQ_Standalone   # just this one
open "../build/dynamic_eq/RackDynamicEQ_artefacts/Release/Standalone/Rack Dynamic EQ.app"
```

Artefacts end up in `../build/dynamic_eq/RackDynamicEQ_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack Dynamic EQ.app` (macOS) |
| VST3 | `VST3/Rack Dynamic EQ.vst3` |
| AU (macOS only) | `AU/Rack Dynamic EQ.component` |

In a DAW: copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (AU: `~/Library/Audio/Plug-Ins/Components/`) and rescan.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## Source files

- `Source/PluginProcessor.*`: parameters and DSP.
- `Source/DynEqDisplay.h`: response display with nodes; a white dot shows the gain a band applies right now.
- `Source/PluginEditor.*`: describes this plugin's knobs, switches and meters on top of the shared `rack::PanelEditor` (in `../common/`).

## Tips

- Drag a knob to change it, double-click to reset.
- Response display: drag a node for freq/gain, mouse wheel over a node for Q, double-click a node to toggle the band.
- Click the type button next to a band to cycle filter types.
