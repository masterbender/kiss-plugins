# Rack Reverb

Stereo reverb plugin (VST3, AU, Standalone) built with JUCE 8. Same rack-unit look as the sibling `delay` and `compressor` plugins.

DSP: pre-delay → input diffusion (4 allpasses per side) → 8-line feedback delay network (Hadamard mixing, modulated lines, per-line damping) → width → wet low cut → mix.

## Build and run

This plugin is part of the Rack suite and is built from the repository root (see the [top-level README](../README.md)):

```sh
../build-all.sh                                   # build every plugin, including VST3 / AU
cmake --build ../build --target RackReverb_Standalone   # just this one
open "../build/reverb/RackReverb_artefacts/Release/Standalone/Rack Reverb.app"
```

Artefacts end up in `../build/reverb/RackReverb_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack Reverb.app` (macOS) |
| VST3 | `VST3/Rack Reverb.vst3` |
| AU (macOS only) | `AU/Rack Reverb.component` |

In a DAW: copy the VST3 to `~/Library/Audio/Plug-Ins/VST3/` (AU: `~/Library/Audio/Plug-Ins/Components/`) and rescan.
In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## Source files

- `Source/PluginProcessor.*`: parameters and DSP.
- `Source/PluginEditor.*`: describes this plugin's knobs, switches and meters on top of the shared `rack::PanelEditor` (in `../common/`).

## Controls

| Control | Range | Notes |
|---|---|---|
| Pre-Delay | 0–250 ms | |
| Size | 0–100 % | Scales the delay lengths; glides smoothly |
| Decay | 0.1–30 s | RT60 |
| Damping | 1–20 kHz | High-frequency loss in the tail |
| Low Cut | 20–1000 Hz | High-pass on the wet signal |
| Motion | 0–100 % | Delay-line modulation |
| Width | 0–100 % | 0 = mono wet |
| Mix | 0–100 % | |
| Freeze | button | Infinite sustain; input is muted |
| Dry Kill | button | Wet only (for send/aux use) |
