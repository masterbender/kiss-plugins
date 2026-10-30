# Rack EQ

A 4-band fully parametric EQ plugin (VST3, AU, Standalone) built with JUCE, with a 90s rack-unit GUI.

Per band: on/off, type (bell, low/high shelf, high/low pass, notch), frequency, gain, Q. Plus output gain.

## Requirements

- CMake 3.22+
- A C++17 compiler
  - **macOS:** Xcode or Command Line Tools
  - **Windows:** Visual Studio 2022
  - **Linux:** GCC or Clang, plus dev packages:
    `sudo apt install libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev`
- Internet on the first configure (JUCE 8.0.8 is fetched automatically)

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Add `-G Ninja` for faster builds if you have Ninja installed.

Output is in `build/RackEQ_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack EQ.app` (macOS), `Standalone/Rack EQ.exe` (Windows), `Standalone/Rack EQ` (Linux) |
| VST3 | `VST3/Rack EQ.vst3` |
| AU (macOS only) | `AU/Rack EQ.component` |

## Run

**Standalone:** launch the app, open **Settings...** and pick your audio devices, then unmute the input.

**In a DAW:** copy the plugin to your plugin folder and rescan.

| Format | Location |
|---|---|
| VST3 macOS | `~/Library/Audio/Plug-Ins/VST3` |
| VST3 Windows | `C:\Program Files\Common Files\VST3` |
| VST3 Linux | `~/.vst3` |
| AU macOS | `~/Library/Audio/Plug-Ins/Components` |

Setting `COPY_PLUGIN_AFTER_BUILD TRUE` in `CMakeLists.txt` does this copy automatically after each build.

## Project layout

```
CMakeLists.txt
Source/
  PluginProcessor.*   parameters and DSP
  Biquad.h            RBJ filter coefficients + response math
  EqDisplay.h         response curve with draggable nodes
  PluginEditor.*      faceplate, knobs, readouts, meter
  RackLookAndFeel.h   knob and button drawing, colors
```

## Tips

- Drag a knob to change it, double-click to reset.
- Response display: drag a node for freq/gain, mouse wheel over a node for Q, double-click a node to toggle the band.
- Click the type button under the display to cycle filter types.
