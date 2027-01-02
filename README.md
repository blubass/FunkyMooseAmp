# Funky Moose Amp

**A bass amp for clear grooves, punchy drive and expressive effects.**

[Deutsch](README_de.md) · [Download](https://github.com/blubass/FunkyMooseAmp/releases/latest) · [Beta guide](BETA_TEST_GUIDE.md)

Funky Moose Amp brings amp tone shaping, compression, cabinet voices and bass
effects into one plugin. Blend your DI with the processed signal, add movement
with the octaver or modulation effects, and keep the controls within reach.

![Funky Moose Amp — Metal skin with sculpted controls and studio lighting](docs/images/funky-moose-1.43.0-metal.png)

*Version 1.43.0 · Metal skin with sculpted controls, studio lighting and deeper shadows.*

## New in 1.43.0

- **More depth:** convex knobs, machined edges, light reflections and cached shadows across all 18 skins.
- **Direct Cabinet selection:** OFF, 4x10, 1x15 or CUSTOM IR; LOAD IR opens the file picker separately.
- **PHASE for DI blending:** phase alignment reduces bass cancellation with built-in amp/cabinet paths. At 0% Amp the DI stays completely unprocessed; at 100% the amp output is preserved. No additional buffer latency.
- New instances start with PHASE ON. Earlier sessions and presets retain PHASE OFF; enable it when needed. SOUND: ORIGINAL remains unaligned.

[Release checks and known limits](docs/RELEASE_1.43.0_2027-01-02.md): arbitrary custom IRs and modulation are not universally phase-corrected. The earlier 32-sample overload was not reproduced in recent checks; its unique cause remains unresolved.

## New in 1.42.0

- Cabinet IR files are validated and prepared in the background, with smooth changes and clear loading/error states.
- MIDI control follows event sample positions. REFINED adds working slow output Auto-Gain, smoother EQ automation and alias-reduced output saturation.
- Tuner analysis runs in the background, and the Live octaver improves clean-tone acquisition while keeping its tracking warm when voices are faded out.
- New instances use **SOUND: REFINED**. Earlier sessions open in **SOUND: ORIGINAL** to preserve their previous processing. This sound setting is saved with the session.

[Release checks and known limits](docs/RELEASE_1.42.0_2026-12-31.md).

## Shape your sound

- **Amp and tone:** Gain, three-band tone controls, Tube, Slap, Low Cut and Sag.
- **Compression:** Threshold, attack, release, makeup, selectable ratios, Punch
  and a dry/wet blend.
- **Bass effects:** A monophonic octaver with lower and upper voices, envelope
  filter, phaser and chorus. Chorus crossover helps keep the lower range stable.
- **Cabinet and output:** Built-in 4x10 and 1x15 voices, custom IR loading,
  DI/processed blend and Mono Maker.
- **Practical controls:** Chromatic tuner, input/output and gain-reduction meters,
  factory/user presets and MIDI Learn.

## Live or Studio

| Mode | Plugin delay at 48 kHz | Octaver |
| --- | --- | --- |
| Live | 18 samples / 0.375 ms | Fast monophonic tracking |
| Studio | 1,036 samples / 21.58 ms | FFT processing |

These figures are internal plugin delay; your interface, host and audio buffer
add to the monitoring roundtrip. Select the mode between performances. Changes
requested during playback or recording wait until the transport stops.
[Measurements and limits](docs/LIVE_MODE_2026-12-28.md).

## A look for your music

The interface keeps its machined-metal finish, cyan/amber accents and
consistent control layout. Larger labels, explicit ON/OFF switches and value
badges with units make it easier to work at smaller window sizes.

The collection includes twelve original skins and six music-style themes:

| Theme | Visual character |
| --- | --- |
| Funk / Soul | Teal and honey amber |
| Rock | Copper and cool steel blue |
| Metal | Cold gunmetal and pale cyan |
| Jazz / Blues | Warm charcoal and champagne |
| Dub / Reggae | Deep green metal, mint teal and gold |
| Electro / Synth | Deep navy and electric cyan |

Choose a genre in the Skin menu or open **Original skins** for the existing
collection. Skins change the appearance, not your sound; genre selection is saved
with the session. [View the gallery and UI checks](docs/UI_POLISH_2026-12-29.md).

## Downloads and formats

The [latest release](https://github.com/blubass/FunkyMooseAmp/releases/latest)
is **v1.43.0**. Choose the file for your platform and plugin format:

| Platform | Formats |
| --- | --- |
| macOS | VST3, AU and Standalone; universal Apple Silicon + Intel builds |
| Windows | VST3 and Standalone |

[Release notes and all five downloads](https://github.com/blubass/FunkyMooseAmp/releases/tag/v1.43.0).

macOS packages are **ad-hoc signed**, without Apple Developer ID signing or notarization.

## Installation

Unzip the package and copy the plugin bundle to the appropriate folder:

- macOS VST3: `~/Library/Audio/Plug-Ins/VST3/`
- macOS AU: `~/Library/Audio/Plug-Ins/Components/`
- macOS Standalone: `/Applications/`
- Windows VST3: `C:\Program Files\Common Files\VST3\`
- Windows Standalone: extract the application into a folder of your choice.

See the [English](INSTALL_GUIDE_EN.txt) or [German](INSTALL_GUIDE_DE.txt) installation guide.

## Build and test

The release uses **JUCE 8.0.18-security**; JUCE 8.0.10 is also verified. Builds require C++17 and CMake 3.22 or newer. Example for macOS with an
installed JUCE package:

```bash
git clone https://github.com/blubass/FunkyMooseAmp.git
cd FunkyMooseAmp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/JUCE-8.0.18/install" -DFUNKY_BUILD_TESTS=ON -DFUNKY_COPY_PLUGIN_AFTER_BUILD=OFF
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

The release passes twelve macOS and eleven Windows regression suites, VST3 pluginval level 5 and macOS AU validation. Additional sanitizer checks cover resource ownership and marked realtime callbacks. These checks complement the
[documented DAW tests and open limits](docs/CUBASE_TRANSITIONS_2026-12-29.md).

## Author and license

Created by **Uwe Arthur Felchle**, musician, composer and developer.
[uwefelchle.at](https://uwefelchle.at) · MIT License
