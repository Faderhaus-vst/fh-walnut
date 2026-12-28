# FH Walnut

An analog-style bass synthesizer (VST3 instrument) by Faderhaus, in a walnut case.

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/Z6C22C3YPM)

![FH Walnut](docs/screenshot.png)

Part of [Faderhaus](https://github.com/Faderhaus-vst/faderhaus), the free open-source plugin suite.

## What it does

- **3 oscillators** with 6 waveforms and ranges from sub-audio to 2', drifting slightly against each other like old hardware
- **Transistor ladder filter**, 24 dB per octave, that sings on its own at full emphasis
- **Feedback** from the output back into the mixer for thick overdrive, plus white and pink noise
- **2 contours**, velocity for filter and loudness, glide, legato or retrigger, last, low or high note priority
- **Modulation** from oscillator 3, noise or an LFO that can follow the song tempo
- **Drive, bass compensation and width**. Width only touches what lies above the low end, and the mono sum stays the same
- **104 bass presets** in 10 categories: Classic, Sub, Funk, Acid, Reese, Retro 80s, Pluck, Growl, Wobble and Soft. You can save your own
- **Preset packs**: drop a `.fhpack` file onto the window and its presets show up in a tab of their own. Free packs are in [walnut-presets](https://github.com/Faderhaus-vst/walnut-presets) ([format](docs/preset-packs.md))

English by default, German can be set in the Faderhaus app.

## Build

Requirements: Windows 10/11, Visual Studio 2022 (Desktop development with C++), CMake 3.22 or newer, Git.

```
git clone --recursive https://github.com/Faderhaus-vst/fh-walnut.git
cd fh-walnut
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release
```

`PbWalnutTool shots <folder>` renders the window as PNG, `PbWalnutTool demo <file.wav>` plays a phrase through every preset. On Linux, JUCE needs `linux/patches/juce-9.0.5.patch` from Faderhaus-vst/faderhaus.

## License

FH Walnut is licensed under the [GNU Affero General Public License v3.0](LICENSE).

Third-party code: [JUCE](https://github.com/juce-framework/JUCE) (AGPLv3 / commercial dual licence) as a git submodule in `libs/JUCE`; JUCE bundles the Steinberg VST3 SDK (MIT).
Fonts: Barlow Semi Condensed, Righteous and Source Sans 3 (SIL Open Font License, see `Resources/fonts` and `dsys/fonts`).

**Deutsch:** Bass-Synthesizer im Stil alter Analoggeräte, mit drei Oszillatoren, Leiterfilter und 104 Bass-Presets.
