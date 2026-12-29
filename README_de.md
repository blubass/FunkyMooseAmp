# Funky Moose Amp

**Ein Bassamp für klare Grooves, kernigen Drive und bewegte Sounds.**

[English](README.md) · [Download](https://github.com/blubass/FunkyMooseAmp/releases/latest) · [Beta-Leitfaden](BETA_TEST_GUIDE.md)

Funky Moose Amp verbindet Verstärker, Kompressor, Cabinet-Sounds und Basseffekte
in einem Plugin. Mische dein DI-Signal mit dem bearbeiteten Sound, ergänze Octaver
oder Modulation und forme deinen Bass über eine übersichtliche Oberfläche.

![Funky Moose Amp — Vorschau der Entwicklungsoberfläche](docs/verification/2026-12-29-ui-polish/classic-1440.png)

*Vorschau der Entwicklungsversion: Die bessere Lesbarkeit und die sechs neuen
Genre-Skins gehören zu [PR #2](https://github.com/blubass/FunkyMooseAmp/pull/2).
Der veröffentlichte Download v1.41.1 enthält diese Erweiterungen noch nicht.*

## Deinen Sound formen

- **Amp und Klangregelung:** Gain, Bass/Mid/Treble, Tube, Slap, Low Cut und Sag.
- **Kompression:** Threshold, Attack, Release, Makeup, wählbare Ratios, Punch
  und ein Dry/Wet-Regler für parallele Kompression.
- **Basseffekte:** Monophoner Octaver mit tiefer und hoher Oktave,
  anschlagdynamischer Envelope-Filter, Phaser und Chorus. Der Chorus-Crossover
  lässt den unteren Frequenzbereich stabiler stehen.
- **Cabinet und Ausgang:** 4x10- und 1x15-Sounds, eigene Impulsantworten,
  Mischung aus DI und bearbeitetem Signal sowie Mono Maker.
- **Für den Alltag:** Chromatischer Tuner, Ein-/Ausgangs- und Gain-Reduction-Meter,
  Werkspresets, eigene Presets und MIDI Learn.

## Live oder Studio

| Modus | Plugin-Latenz bei 48 kHz | Octaver |
| --- | --- | --- |
| Live | 18 Samples / 0,375 ms | Schnelles monophones Tracking |
| Studio | 1.036 Samples / 21,58 ms | FFT-Verarbeitung |

Das sind die internen Verzögerungen des Plugins. Interface, Host und Audiopuffer
kommen beim Monitoring hinzu. Wähle den Modus zwischen den Durchgängen.
Eine Auswahl während Wiedergabe oder Aufnahme wird erst nach Stop übernommen.
[Messwerte und Grenzen](docs/LIVE_MODE_2026-12-28.md).

## Ein Look für deine Musik

Die Entwicklungsoberfläche behält den Metalllook mit Cyan und Bernstein.
Größere Beschriftungen, klar erkennbare ON/OFF-Schalter und Werteanzeigen mit
Einheiten verbessern die Bedienung auch in kleineren Fenstern.

Zu den zwölf bisherigen Skins kommen sechs neue visuelle Varianten:

| Skin | Farbstimmung |
| --- | --- |
| Funk / Soul | Türkis und Honig-Bernstein |
| Rock | Kupfer und kühles Stahlblau |
| Metal | Dunkles Gunmetal und helles Cyan |
| Jazz / Blues | Warmes Anthrazit und Champagner |
| Dub / Reggae | Dunkelgrünes Metall, Mint und Gold |
| Electro / Synth | Tiefes Marineblau und kräftiges Cyan |

Wähle einen Genre-Skin im Skin-Menü oder öffne **Original skins** für die bisherigen
Varianten. Die Auswahl verändert die Optik und wird mit der Session gespeichert;
Klangparameter bleiben davon unberührt.
[Galerie und UI-Prüfung](docs/UI_POLISH_2026-12-29.md).

## Downloads und Formate

Die [aktuell veröffentlichte Version](https://github.com/blubass/FunkyMooseAmp/releases/latest)
ist **v1.41.1**. Lade das passende Paket für dein System:

| Plattform | Formate |
| --- | --- |
| macOS | VST3, AU und Standalone; Universal-Builds für Apple Silicon und Intel |
| Windows | VST3 und Standalone |

Den neuen UI-/Genre-Build findest du unter den Artefakten des erfolgreichen
[Entwicklungsbuilds](https://github.com/blubass/FunkyMooseAmp/actions/runs/52605144773).
Er ist vom veröffentlichten Release getrennt.

## Installation

Entpacke das Paket und kopiere das Plugin in den passenden Ordner:

- macOS VST3: `~/Library/Audio/Plug-Ins/VST3/`
- macOS AU: `~/Library/Audio/Plug-Ins/Components/`
- macOS Standalone: `/Applications/`
- Windows VST3: `C:\Program Files\Common Files\VST3\`
- Windows Standalone: Entpacke die Anwendung in einen Ordner deiner Wahl.

Weitere Hinweise stehen in der [deutschen](INSTALL_GUIDE_DE.txt) und
[englischen](INSTALL_GUIDE_EN.txt) Installationsanleitung.

## Selbst bauen und testen

Benötigt werden **JUCE 8.0.10**, C++17 und CMake ab 3.22. Beispiel für macOS mit
installiertem JUCE-Paket. Für diese UI-Vorschau nach dem Klonen und vor der
Konfiguration den Branch `codex/ui-polish-1.41.1` auswählen:

```bash
git clone https://github.com/blubass/FunkyMooseAmp.git
cd FunkyMooseAmp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/JUCE-8.0.10/install" -DFUNKY_BUILD_TESTS=ON -DFUNKY_COPY_PLUGIN_AFTER_BUILD=OFF
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Der UI-Entwicklungsbuild besteht sechs lokale Tests einschließlich Editor-Rendering
und Session-Kompatibilität sowie VST3-pluginval auf Stufe 5. Ergänzend gelten die
[dokumentierten DAW-Prüfungen und offenen Grenzen](docs/CUBASE_TRANSITIONS_2026-12-29.md).

## Autor und Lizenz

Entwickelt von **Uwe Arthur Felchle**, Musiker, Komponist und Entwickler.
[uwefelchle.at](https://uwefelchle.at) · MIT-Lizenz
