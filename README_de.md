# Funky Moose Amp

**Ein Bassamp für klare Grooves, kernigen Drive und bewegte Sounds.**

[English](README.md) · [Download](https://github.com/blubass/FunkyMooseAmp/releases/latest) · [Beta-Leitfaden](BETA_TEST_GUIDE.md)

Funky Moose Amp verbindet Verstärker, Kompressor, Cabinet-Sounds und Basseffekte
in einem Plugin. Mische dein DI-Signal mit dem bearbeiteten Sound, ergänze Octaver
oder Modulation und forme deinen Bass über eine übersichtliche Oberfläche.

![Funky Moose Amp — Metal-Skin mit plastischen Reglern und Studiolicht](docs/images/funky-moose-1.43.0-metal.png)

*Version 1.43.0 · Metal-Skin mit plastischen Reglern, Studiolicht und tieferen Schatten.*

## Neu in 1.43.0

- **Mehr Tiefe:** gewölbte Regler, gefräste Kanten, Lichtreflexe und gecachte Schatten in allen 18 Skins.
- **Cabinet direkt wählen:** OFF, 4x10, 1x15 oder CUSTOM IR; LOAD IR öffnet separat die Dateiauswahl.
- **PHASE für den DI-Blend:** Phasenabgleich reduziert Bassauslöschungen bei eingebauten Amp-/Cabinet-Pfaden. Bei 0% Amp bleibt die DI vollständig unbearbeitet, bei 100% der Amp-Ausgang erhalten. Keine zusätzliche Pufferlatenz.
- Neue Instanzen starten mit PHASE ON. Alte Sessions und Presets behalten PHASE OFF; aktiviere es bei Bedarf. SOUND: ORIGINAL bleibt unangeglichen.

[Release-Prüfungen und bekannte Grenzen](docs/RELEASE_1.43.0_2027-01-02.md): Custom-IRs und Modulation sind nicht universell phasenkorrigiert. Die frühere 32-Sample-Überlast ist zuletzt nicht reproduziert, ihre eindeutige Ursache bleibt offen.

## Neu in 1.42.0

- Cabinet-IRs werden im Hintergrund geprüft und vorbereitet; Wechsel werden überblendet, Ladezustand und Fehler angezeigt.
- MIDI-Steuerung folgt den Samplepositionen der Ereignisse. REFINED ergänzt wirksamen langsamen Ausgangs-Pegelabgleich, gleichmäßigere EQ-Automation und eine aliasreduzierte Ausgangssättigung.
- Die Tuner-Analyse läuft im Hintergrund. Der Live-Octaver erkennt reine Basstöne früher und hält sein Tracking bei ausgeblendeten Stimmen warm.
- Neue Instanzen verwenden **SOUND: REFINED**. Frühere Sessions öffnen **SOUND: ORIGINAL**, um die bisherige Verarbeitung zu erhalten. Diese Klangeinstellung wird mit der Session gespeichert.

[Release-Prüfungen und bekannte Grenzen](docs/RELEASE_1.42.0_2026-12-31.md).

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

Die Oberfläche behält den Metalllook mit Cyan und Bernstein.
Größere Beschriftungen, klar erkennbare ON/OFF-Schalter und Werteanzeigen mit
Einheiten verbessern die Bedienung auch in kleineren Fenstern.

Die Sammlung umfasst zwölf Original-Skins und sechs Genre-Varianten:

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
ist **v1.43.0**. Lade das passende Paket für dein System:

| Plattform | Formate |
| --- | --- |
| macOS | VST3, AU und Standalone; Universal-Builds für Apple Silicon und Intel |
| Windows | VST3 und Standalone |

[Release-Notizen und alle fünf Downloads](https://github.com/blubass/FunkyMooseAmp/releases/tag/v1.43.0).

macOS-Pakete sind **ad-hoc signiert**, nicht mit Apple Developer ID signiert oder notarisiert.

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

Der Release verwendet **JUCE 8.0.18-security**; JUCE 8.0.10 ist ebenfalls geprüft. Benötigt werden C++17 und CMake ab 3.22. Beispiel für macOS mit
installiertem JUCE-Paket:

```bash
git clone https://github.com/blubass/FunkyMooseAmp.git
cd FunkyMooseAmp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/JUCE-8.0.18/install" -DFUNKY_BUILD_TESTS=ON -DFUNKY_COPY_PLUGIN_AFTER_BUILD=OFF
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Der Release besteht zwölf macOS- und elf Windows-Regressionssuiten, VST3-pluginval auf Stufe 5 und die macOS-AU-Validierung. Zusätzliche Sanitizer-Prüfungen erfassen Ressourcenübergabe und markierte Echtzeit-Callbacks. Ergänzend gelten die
[dokumentierten DAW-Prüfungen und offenen Grenzen](docs/CUBASE_TRANSITIONS_2026-12-29.md).

## Autor und Lizenz

Entwickelt von **Uwe Arthur Felchle**, Musiker, Komponist und Entwickler.
[uwefelchle.at](https://uwefelchle.at) · MIT-Lizenz
