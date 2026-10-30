# Rack Reverb

Stereo reverb plugin (VST3, AU, Standalone) built with JUCE 8. Same rack-unit look as the sibling `delay` and `compressor` plugins.

DSP: pre-delay → input diffusion (4 allpasses per side) → 8-line feedback delay network (Hadamard mixing, modulated lines, per-line damping) → width → wet low cut → mix.

## Build

Requires CMake ≥ 3.22 and a C++17 compiler (Xcode command line tools on macOS). JUCE 8.0.8 is fetched automatically on first configure, so that needs network access.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 8
```

To reuse an existing JUCE checkout instead of downloading:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
```

## Run

Standalone app:

```sh
open "build/RackReverb_artefacts/Release/Standalone/Rack Reverb.app"
```

Plugins are written to `build/RackReverb_artefacts/Release/`. Copy them where your host looks:

```sh
cp -R "build/RackReverb_artefacts/Release/VST3/Rack Reverb.vst3"        ~/Library/Audio/Plug-Ins/VST3/
cp -R "build/RackReverb_artefacts/Release/AU/Rack Reverb.component"     ~/Library/Audio/Plug-Ins/Components/
```

Then rescan plugins in your DAW. The standalone app may need microphone permission and headphones, to avoid feedback.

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
