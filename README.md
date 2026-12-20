# Lump Sander

**Compression. Your Way.**

<p align="center">
  <img alt="Lump Sander" title="Lump Sander" src="docs/LumpSander.png">
</p>

No vintage hype. No attempt to recreate an iconic piece of hardware. Just a compressor, built to give you control over your sound.

With eight operating modes across two detection families (Peak and RMS), and four compression characteristics (Linear, Logarithmic, L.A. and Mu), Lump Sander offers a wide range of dynamic responses to suit your needs.

Threshold, Ratio, Attack, Release, Level and Gain put all the essential controls at your fingertips, while a 3-position Knee switch lets you fine-tune the compression character.

Deep under the hood, straightforward on the surface. A powerful compression toolkit for those who know what they want from a compressor.

**Explore. Craft. Find. Enjoy your own sound!**

This plugin models a real analog pedal that we developed.

---

Distributed as a free **Windows VST3 & CLAP and macOS VST3, CLAP & AU** plugin by [FMR Labs](https://github.com/FMR-Labs). Built with **iPlug2**.

> [!WARNING]
> The **macOS build is untested**: it has only been compiled (GitHub Actions), never run on a real Mac or in a DAW. It is a **universal build (Apple Silicon and Intel), macOS 13 or later**, and neither architecture has been run yet. **Beta testers wanted**: if you have a Mac, please report your results (macOS version, Mac type Intel or Apple Silicon, DAW) by opening an issue or writing to FMRLabsVST@gmail.com.

---

## Features

* Compressor controls: **Level**, **Attack**, **Release**, **Ratio**, **Gain**, **Knee**, **Off/Dry**, **Type**
* Noisegate controls: **Gate**, **Mode**
* Mono or stereo (`1-1`, `2-2`), independent processing per channel
* Star-shaped activation LEDs
* Runs at any host sample rate: the engine works at 48 kHz, with automatic resampling when the host runs at another rate. The resampler latency is reported to the host.
* Lightweight: small algorithmic tasks, no allocation or lock on the audio thread

## How it works

### Compressor

| Control | Function |
|---|---|
| Type | Choose the reponse type. Lin: linear. Log: Logarithmic. Mu: Variation of the ratio. L.A.: Look Ahead. |
| Detection | RMS or Peak, depend of the position of Type. |
| Level | Level at which compression begins. |
| Attack | Adjust the time to start compression, from 1 to 50ms. |
| Release | Adjust the time to stop compression, from 50 to 500ms. |
| Ratio | Intensity of the reduction above the threshold, from 1/2 to 1/20.|
| Gain | Adjust the output volume. |
| Knee | Choose between 3 knees. |
| Off/Dry | Select Dry to add dry input signal to output. |

| LED | Function |
|---|---|
| Comp | Green: No reduction. Orange: In knee. Red: compression. |
| Sat | Green: -6dB. Orange: -3dB. Red: Saturation. |

### Noise Gate

| Control | Function |
|---|---|
| Gate | Level at which Noise gate is active. |
| Mode | Off: Deactivated. In: Measures the input. Out: Measures the output. |

| LED | Function |
|---|---|
| Gate | Green: Pass through. Red: Output signal cutoff. |

## Signal chain

```
Host (any fs, 1-2 ch)
 → [fs ≠ 48 kHz] resampling → 48 kHz
 → Compressor
 → [fs ≠ 48 kHz] resampling → host fs
```

## Download

Download the latest `.zip` for your system from the **[Releases](../../releases)** page.

## About this repository (source code notice)

This repository contains the **iPlug2 wrapper and UI** of Neural Preamp: plugin class, parameters, UI layout, resources and CMake project.

* **The DSP engine is closed source and not included.** `CMakeLists.txt`, `LumpSander.cpp`, `LumpSanderDSP.cpp` and `LumpSanderGUI.cpp` reference it through `../FMR_Library/` (neural network inference, weights, EQ, resampler, pot curves, filters, and a custom UI control). **The project cannot be compiled from this repository alone.**
* **Images are not included** (the knob and background bitmaps). See [THIRD_PARTY.md](THIRD_PARTY.md) for their origin and licenses.
* It is published to share iPlug2 UI and parameter patterns, track issues and host documentation. Pre-compiled binaries will be distributed through GitHub Releases.

### Layout

| File | Role |
|---|---|
| `LumpSander.h / .cpp` | Plugin class, parameters |
| `LumpSanderDSP.h / .cpp` | Plugin audio callback |
| `LumpSanderGUI.h / .cpp` | Plugin UI |
| `config.h` | iPlug2 plugin configuration (IDs, channels, UI size, resources) |
| `CMakeLists.txt` | iPlug2 CMake project (VST3, CLAP and AU target) |
| `resources/` | Windows resources (`main.rc`, `resource.h`); images are not included |

### Building the wrapper structure (reference only)

Requires [iPlug2](https://github.com/iPlug2/iPlug2), CMake ≥ 3.14, a C++20 compiler, and the engine sources placed in `../FMR_Library/`:

```
cmake -B build -DIPLUG2_DIR=<path to iPlug2>
cmake --build build --config Release
```

---

## License

* **Source code in this repository** (iPlug2 UI and wrapper): [MIT License](LICENSE). The MIT license covers the code only. Fonts and images are not part of this repository and keep their own terms, see [THIRD_PARTY.md](THIRD_PARTY.md).
* **Compiled binaries (`.vst3`, `.clap`, `.component`)**: **Freeware**. Free to use in both personal and commercial music productions. You may redistribute the original, unmodified archive, free of charge. Reverse engineering, decompiling, reselling, or redistributing modified binaries is prohibited.

*VST is a trademark of Steinberg Media Technologies GmbH.*

*Audio Unit is a trademark of Apple, Inc.*

> **Note:** FMR Labs is an independent personal project and is not affiliated with FMR Audio.
