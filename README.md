# Funky Moose Amp

**A bass amp for clear grooves, punchy drive and expressive effects.**

[Deutsch](README_de.md) · [Download](https://github.com/blubass/FunkyMooseAmp/releases/latest) · [Beta guide](BETA_TEST_GUIDE.md)

Funky Moose Amp brings amp tone shaping, compression, cabinet voices and bass
effects into one plugin. Blend your DI with the processed signal, add movement
with the octaver or modulation effects, and keep the controls within reach.

![Funky Moose Amp — development UI preview](docs/verification/2026-12-29-ui-polish/classic-1440.png)

*Development UI preview. The readability refinements and six music-style skins
shown here are in [PR #2](https://github.com/blubass/FunkyMooseAmp/pull/2); they are
not included in the currently published v1.41.1 download.*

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

The development UI keeps its machined-metal finish, cyan/amber accents and
consistent control layout. Larger labels, explicit ON/OFF switches and value
badges with units make it easier to work at smaller window sizes.

Six new visual themes join the twelve original skins:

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

The [latest published release](https://github.com/blubass/FunkyMooseAmp/releases/latest)
is **v1.41.1**. Choose the file for your platform and plugin format:

| Platform | Formats |
| --- | --- |
| macOS | VST3, AU and Standalone; universal Apple Silicon + Intel builds |
| Windows | VST3 and Standalone |

The new UI/genre build is available through the artifacts of the successful
[development build](https://github.com/blubass/FunkyMooseAmp/actions/runs/52605144773).
It is separate from the published release.

## Installation

Unzip the package and copy the plugin bundle to the appropriate folder:

- macOS VST3: `~/Library/Audio/Plug-Ins/VST3/`
- macOS AU: `~/Library/Audio/Plug-Ins/Components/`
- macOS Standalone: `/Applications/`
- Windows VST3: `C:\Program Files\Common Files\VST3\`
- Windows Standalone: extract the application into a folder of your choice.

See the [English](INSTALL_GUIDE_EN.txt) or [German](INSTALL_GUIDE_DE.txt) installation guide.

## Build and test

Uses **JUCE 8.0.10**, C++17 and CMake 3.22 or newer. Example for macOS with an
installed JUCE package. For this UI preview, check out
`codex/ui-polish-1.41.1` after cloning and before configuring:

```bash
git clone https://github.com/blubass/FunkyMooseAmp.git
cd FunkyMooseAmp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/JUCE-8.0.10/install" -DFUNKY_BUILD_TESTS=ON -DFUNKY_COPY_PLUGIN_AFTER_BUILD=OFF
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

The UI development build passes six local tests, including editor rendering and
session compatibility, plus VST3 pluginval level 5. These checks complement the
[documented DAW tests and open limits](docs/CUBASE_TRANSITIONS_2026-12-29.md).

## Author and license

Created by **Uwe Arthur Felchle**, musician, composer and developer.
[uwefelchle.at](https://uwefelchle.at) · MIT License
