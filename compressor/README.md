# Rack Compressor

Stereo compressor plugin (VST3, AU on macOS, Standalone) built with JUCE 8.0.8 and CMake.

## Build

Requires CMake ≥ 3.22, a C++17 compiler and (optionally) Ninja. JUCE is fetched automatically on the first configure.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

To reuse an existing JUCE checkout instead of downloading it:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
```

Build a single format with `--target RackCompressor_Standalone`, `RackCompressor_VST3` or `RackCompressor_AU`.

Artefacts end up in `build/RackCompressor_artefacts/Release/`.

## Run

- **Standalone:** `open "build/RackCompressor_artefacts/Release/Standalone/Rack Compressor.app"`
- **VST3:** copy `Rack Compressor.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
- **AU:** copy `Rack Compressor.component` to `~/Library/Audio/Plug-Ins/Components/`

Then rescan plugins in your DAW.

## Controls

Threshold, Ratio, Attack, Release, Knee, Makeup, Mix, plus Auto Gain and SC HPF (100 Hz sidechain high-pass) buttons. The GR meter shows gain reduction, OUT shows output level.
