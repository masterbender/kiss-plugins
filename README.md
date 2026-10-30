# Rack plugins

A small collection of audio effects (VST3, AU on macOS, Standalone) built with JUCE 8.0.8 and CMake.
All four share the same 90s rack-unit look: brushed-metal faceplate, knurled knobs, amber/red LEDs.

| Folder | Plugin | What it does | Standalone script |
|---|---|---|---|
| [compressor/](compressor) | Rack Compressor | Stereo compressor: threshold, ratio, attack, release, knee, makeup, mix, auto gain, sidechain HPF | `./run-compressor.sh` |
| [eq/](eq) | Rack EQ | 4-band parametric EQ with interactive response display and output gain | `./run-eq.sh` |
| [reverb/](reverb) | Rack Reverb | Digital stereo reverb with freeze and dry-kill | `./run-reverb.sh` |
| [delay/](delay) | Rack Delay | Stereo delay: free or tempo-synced time, feedback, filters, wobble, ping-pong | `./run-delay.sh` |

Each folder is an independent CMake project with its own README, `CMakeLists.txt` and `Source/`.

## Build and run

Requires CMake >= 3.22 and a C++17 compiler (Ninja is used automatically if installed).
JUCE is fetched on the first configure, so that one needs internet access.

```sh
./run-compressor.sh   # configure + build (Release) + launch the standalone app
./run-eq.sh
./run-reverb.sh
./run-delay.sh
```

The scripts delegate to `_build_and_run.sh`, which builds only the `*_Standalone` target. To build the VST3/AU
formats too, run `cmake --build <folder>/build` directly. Artefacts end up in
`<folder>/build/<Target>_artefacts/Release/`.

In the standalone app, open **Options** to pick audio devices and use headphones to avoid feedback.

## LED meters

Every plugin has an LED output meter (the compressor also has a gain-reduction meter). They all use the shared
component in `Source/LedMeter.h` (`rack::drawLedMeter`):

- **32 segments** per meter, the same resolution everywhere (was 8).
- **Logarithmic dB scale** next to the bar: output meters span -48..0 dB (1.5 dB per LED) with a tick every 6 dB
  and labels every 12 dB; the gain-reduction meter spans 0..24 dB (0.75 dB per LED) with labels every 6 dB.
- Colours: green / amber (above -18 dB) / red (above -6 dB) for level; yellow / amber / red for gain reduction.
- Ballistics are unchanged: fast attack, slow release.

`LedMeter.h` is duplicated in each plugin's `Source/` folder so the projects stay independent. If you change one,
copy it to the others:

```sh
for d in eq reverb delay; do cp compressor/Source/LedMeter.h $d/Source/; done
```
