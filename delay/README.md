# Rack Delay

A stereo delay plugin (VST3, AU, Standalone) built with JUCE, with a 90s rack-unit GUI.

Controls: time (free or tempo-synced note values), feedback, low cut, high cut, wobble, mix, ping-pong.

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

Output is in `build/RackDelay_artefacts/Release/`:

| Format | Path |
|---|---|
| Standalone | `Standalone/Rack Delay.app` (macOS), `Standalone/Rack Delay.exe` (Windows), `Standalone/Rack Delay` (Linux) |
| VST3 | `VST3/Rack Delay.vst3` |
| AU (macOS only) | `AU/Rack Delay.component` |

## Run

**Standalone:** launch the app, open **Settings...** and pick your audio devices, then unmute the input. Use headphones to avoid feedback. The standalone has no host tempo, so sync mode assumes 120 BPM.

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
  PluginEditor.*      faceplate, knobs, readouts, meter
  RackLookAndFeel.h   knob and button drawing, colors
```

## Tips

- Drag a knob to change it, double-click to reset.
- If a DAW doesn't pick up a rebuilt AU, run `killall -9 AudioComponentRegistrar` and rescan.
