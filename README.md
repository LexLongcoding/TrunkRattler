# Trunk Rattler

An audio plug-in that makes any track sound like it is coming out of a car with an
outrageous subwoofer installation, heard from the outside: deep sub-bass pressure, an overloaded amp, speaker breakup,
loose trunk panels, chattering trim and a license plate buzzing on its last bolt.

The core idea: **the environment rattles in response to the audio.** A low-frequency envelope follower and the sub
waveform itself excite banks of tuned resonators, so the rattles pulse and chatter with every bass hit instead of
sitting on top as static noise. The sedan on screen does the same: it squats with the sub, the trunk lid jumps and the
plate swings.

![Trunk Rattler](docs/images/editor.png)

**[Download the latest release](https://github.com/LexLongcoding/TrunkRattler/releases/latest)** (Windows, macOS, Linux) -
**[User Manual (PDF)](docs/TrunkRattler-User-Manual.pdf)**

## Controls

| Control | What it does |
|---|---|
| **WOOF** | Subwoofer intensity: low-frequency weight and pressure |
| **CLIP** | Amplifier overload, clipping and speaker breakup |
| **RATTLE** | Panel vibration and loose-object movement |
| **BUZZ** | Metallic sympathetic resonance and gritty vibration (license plate, grille) |
| **FLEX** | How much the rattle reacts to the signal, cycle by cycle |
| **DISTANCE** | From right beside the car to down the street |
| **TRUNK SIZE** | Resonant character and size of the enclosure (coupe to full size) |
| **MIX / WIDTH / OUTPUT** | Dry/wet, stereo image, output trim |

Signal flow: **input -> sub pressure -> amp -> trunk rattle -> cabin vibration -> distance -> output mixer -> safety limiter**.

| Region | Simulated source |
|---|---|
| 45-70 Hz | Trunk panels and large body cavities |
| 80-120 Hz | License plate and loose metal hardware |
| 150-250 Hz | Interior plastic trim and smaller panels |
| 0.5-2.5 kHz | Plate ring, speaker buzz, grille rattle and fine mechanical chatter (no hiss: the car body filters the top end) |

**10 presets:** Factory Bump, Parking Lot Party, Cruise By, Blown Twelves, License To Rattle, Rattlin',
Next Lane Over, Subtle Thump (mix-bus friendly), Two-Door Tin Can, SPL Competition.
Save your own with the **SAVE** button; click the preset name on the display to load, delete or find them.

**Level safety:** loudness compensation keeps the presets near the input level, an infrasonic filter keeps useless
low end out, and a 1.5 ms look-ahead limiter (reported as latency) keeps every output sample at or below -1 dBFS.

## Install

| System | Copy |
|---|---|
| Windows | `Trunk Rattler.vst3` to `C:\Program Files\Common Files\VST3` (the `.exe` is the standalone app) |
| macOS | `Trunk Rattler.vst3` to `~/Library/Audio/Plug-Ins/VST3`, `Trunk Rattler.component` to `~/Library/Audio/Plug-Ins/Components`. Not notarized: run `xattr -dr com.apple.quarantine` on them if macOS blocks them |
| Linux | `Trunk Rattler.vst3` to `~/.vst3` |

## Build

Needs CMake 3.22+ and a C++17 compiler. JUCE 8.0.9 is downloaded automatically.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Tests: `g++ -O2 -std=c++17 -I Source tests/dsp_test.cpp -o dsp_test && ./dsp_test out` (DSP only), or configure with
`-DTR_BUILD_TESTS=ON` and run `TrunkRattlerTests out` (plugin, presets, state, safety, editor screenshots, paint cost).
The manual is generated with `python3 docs/manual/make_manual.py` (needs `reportlab` and `pillow`).

Releases are built by GitHub Actions: push a tag like `v1.0.1`, or put `[release]` in a commit message on main (the version comes from `CMakeLists.txt`).

## License

GNU AGPL v3 - see `LICENSE` and `THIRD-PARTY-NOTICES.md`.
