# FunkyMooseAmp: Marktvergleich und erste Überarbeitung

Fortsetzung am 28.12.2026: Die folgende Bestandsaufnahme bleibt historisch erhalten.
Den aktuellen Timing-/Blend-Schritt mit JUCE 8.0.10 beschreibt
[ENGINE_TIMING_2026-12-28.md](ENGINE_TIMING_2026-12-28.md).

Stand: 28.12.2026. Untersuchte Codebasis: `d16f2d15c18a96a8ada105e5e9eba3eb2d89473a`.

Ziel: Ein eigenständiger Bassamp mit schnellem Zugang zu überzeugenden Clean-,
Funk-, Slap-, Vintage- und Drive-Sounds. „Bester Bassamp der Welt“ ist eine
Ambition; ein belastbarer Qualitätsvergleich braucht pegelgleiche Hörtests und
Messungen. Die folgende Recherche vergleicht öffentlich dokumentierte Funktionen,
keine selbst gehörten oder gemessenen Konkurrenten. Sie deckt wichtige
Produktfamilien ab, erhebt aber keinen Anspruch auf sämtliche existierenden VSTs.
Es wurden keine fremden Plugin-Binaries, Audiodemos, IRs oder Captures übernommen.

## Marktvergleich

| Produktfamilie / Herstellerquelle | Dokumentierter Ansatz | Konsequenz für FunkyMoose |
| --- | --- | --- |
| [Neural DSP Parallax X](https://neuraldsp.com/plugins/parallax) | Getrennte Bearbeitung von tiefem Fundament und verzerrtem oberen Spektrum | Fundament und Charakter gezielt trennen; ihre Mischung und Zeitlage messbar machen |
| [Neural DSP Darkglass Ultimate](https://neuraldsp.com/plugins/darkglass-ultimate) | B7K/Vintage-Voicings, Effekte, Cabinets und Spielhilfen | Zwei bis drei deutlich unterschiedliche eigene Klangcharaktere statt immer mehr ähnlicher Presets |
| [Ampeg SVT Suite](https://ampeg.com/svt-suite/) | Mehrere SVT-Modelle, Dual-Cab, Effekte und parallele DI | DI und Box mit getrennten Pegeln und nachvollziehbarem Routing anbieten |
| [IK AmpliTube SVX](https://www.ikmultimedia.com/products/svx?pkey=ampeg-svx) | Bass-Verstärker, Boxen und bassspezifische Pedale als vollständiges Rig | Eine funktionierende komplette Kette und brauchbare Ausgangspegel sind wichtiger als die Modellzahl |
| [IK TONEX Bass Signature Collection](https://ikmultimedia.com/en-us/products/tonex-bass-collection) | 150 erfasste Hardware-Klangzustände für Software und Hardware | Captures später optional prüfen; eigener Kernklang und konsistente Pegel haben Vorrang |
| [Softube Amp Room Bass Suite](https://www.softube.com/us/products/plug-ins/amp-room-bass-suite) | Amps, DI, Cabinets, Pedale und Studioeffekte in modularer Umgebung | Eine klar sichtbare Kette mit getrennten Aufgaben pro Modul |
| [Softube Eden WT800](https://www.softube.com/eu/plug-ins/eden-wt800) | Bi-Amping, Kompression, EQ und schneller Enhance-Zugriff | Clean/Punch als gleichwertiges Hauptziel zu High-Gain behandeln |
| [Plugin Alliance Ampeg SVT-3PRO](https://www.plugin-alliance.com/products/svt-3pro) | Grafik-EQ, Gate, Recording Chains, schaltbare HP-/LP-Filter | Filter und Recording-Klang dürfen das Bassfundament nicht unbemerkt aushöhlen |
| [Brainworx Gallien-Krueger 800RB, Herstellerhandbuch](https://files.plugin-alliance.com/products/gallien_krueger_800rb/gallien_krueger_800rb_manual.pdf) | Bi-Amp-Architektur mit separaten Pegeln für Frequenzbereiche | Bandweise Pegel und charaktervolle Mitten als sinnvolles späteres Ausbauziel |
| [Audified GK Amplification 3, Herstellerhandbuch](https://audified.com/wp-content/uploads/2023/04/GK-Amplification-3-Pro-User-Manual.pdf) | Amp/Cab/Mic-Wahl, Kompressor und lernendes Gate | Eingangspegel und Gate-Kalibrierung verständlich machen |
| [Overloud Mark Studio 2](https://www.overloud.com/products/mark-studio-2) | Sechs Heads, neun Cabinets, mehrere Mikrofone und Direct/Line/Mic-Mischung | Direkt- und Boxenklang als musikalische Regler mit klarer Wirkung |
| [Aurora DSP Mammoth](https://auroradsp.com/plugins/mammoth-the-monumental-bass-plugin) | Parallelbearbeitung mit Crossover, mehreren Amp-Voicings und IR-Loader | Drive darf die Grundtonkontrolle nicht kosten |
| [Aurora DSP Gorilla, Herstellerhandbuch](https://auroradsp.com/files/manuals/Aurora_DSP_Gorilla_Manual.pdf) | Mehrbandbearbeitung, Dynamik und Cab/IR in einer Kette | Erweiterte Bearbeitung hinter einer einfachen Hauptansicht verbergen |
| [Nembrini Blackice Beta Gamma](https://www.nembriniaudio.com/products/blackice-beta-gamma-bass-amplifier) | Zwei Drive-Charaktere, Cabinets, Mikrofone und parallele DI | Eigenständige Drive-Mischung und belastbarer DI-Blend |
| [Bogren BassKnob STD](https://bogrendigital.com/products/bassknob-std) | Stark reduzierte Bedienung mit Clean/Dirt und abgestimmter Aufnahmekette | Ein schneller Modus mit wenigen musikalischen Makros; Detailansicht bleibt verfügbar |
| [JST Bassforge / Bonecrusher](https://joeysturgistones.com/blogs/news/bassforge-bonecrusher-now-available) | Aufeinander abgestimmte Bass-Signalkette für Rock/Metal; ersetzt Rex Brown | Aktuelle Produkte berücksichtigen; eine alte Modellliste reicht nicht |
| [TSE BOD](https://tseaudio.com/software/tseBOD) | Kompakter kostenloser Bass-Preamp/Overdrive | Einfache freie Alternativen gehören in einen späteren Hörvergleich |
| [Ignite Amps SHB-1](https://www.igniteamps.com/?lang=th) | Röhrenstufen, Mono/Stereo und wählbares Oversampling | Aliasing und CPU gemeinsam messen, keine Qualitätsstufe allein nach Faktor benennen |
| [Positive Grid BIAS-Familie](https://help.positivegrid.com/hc/en-us/articles/360051089451-BIAS-FX-2-vs-BIAS-AMP-2-What-s-the-Difference) | Tiefe Amp-Anpassung bzw. umfassende Effektumgebung | Erweiterbarkeit erhalten, Bedienung auf Bassisten ausrichten |
| [Line 6 Helix Stadium Native](https://line6.com/helix-stadium-native/) | Breite Amp-/Effektplattform als weiterer Vergleichskandidat | Vollständigen Rig-Workflow und Host-Bedienung später praktisch vergleichen |
| [Neural Amp Modeler](https://www.neuralampmodeler.com/) | Offene Technologie für neuronale Amp-/Pedalmodelle | Als spätere Erweiterung evaluieren; Code, einzelne Modelle und deren Rechte separat prüfen |

Übernommen werden allgemeine Konzepte und Anforderungen, eigenständig umgesetzt.
Fremder Code setzt eine geprüfte passende Lizenz voraus; Modelle, IRs, Presets,
Markennamen und Grafiken haben jeweils eigene Rechte. Der README-Hinweis auf MIT
ersetzt keine Prüfung der tatsächlich enthaltenen Lizenztexte und Abhängigkeiten.

## Codebefunde vor Änderungen

Diese Befunde stammen aus statischer Prüfung; wo keine Laufzeitreproduktion
vorliegt, sind Auswirkungen als Risiko zu verstehen. Der Auditbericht vom
01.03.2026 bleibt als historisches Dokument erhalten und ist kein aktueller
Nachweis allgemeiner Echtzeitsicherheit.

| Priorität | Fundstelle im Ausgangsstand | Befund / nächste Prüfung |
| --- | --- | --- |
| P0 | `PluginProcessor.cpp:390` | `prepareToPlay` kann aus `processBlock` aufgerufen werden und Speicher anfordern. Bei übergroßen Hostblöcken begrenzt in vorbereiteten Teilblöcken verarbeiten; Layoutfehler gesondert behandeln. |
| P0 | `AmpToneModule.h:updateFilters`, `CabSim.h:updateFilters`, `CompressorModule.h:updatePunchFilters` | `IIR::Coefficients::make…` erzeugt Heapobjekte bei EQ-/Cab-/Punch-Änderungen. Erster begrenzter Refactoring-Schritt: gleiche Koeffizienten mit `ArrayCoefficients` in vorhandenen Speicher schreiben. |
| P0 | `PluginProcessor.cpp:636–675`, `MooseDSPChain.h:getLatency` | Globaler Dry/Wet-Mix hat keinen Dry-Delay. Ein 50%-Blend kann je nach aktiver Kette kammfiltern. Hostlatenz wird auch für umgangene Octaver-/Mojo-Module addiert; tatsächliche Impulsantwort und Hostangabe getrennt messen. |
| P0 | `CabSim.h`, `PluginProcessor.cpp:setStateInformation/loadPreset`, Editor-IR-Callback | IR-Pfad, geladenes Flag und Convolution-Reset werden außerhalb der Audiokette verändert. Threadpfade und JUCE-Convolution-Vertrag prüfen, dann kohärente Übergabe und klickfreie Umschaltung. |
| P1 | `ModFxModule.h:process/updateParams` | 20-/50-ms-Smoother werden einmal pro Block fortgeschaltet. Bei 48 kHz und 512 Samples dauert eine nominelle 20-ms-Rampe ungefähr 10,24 Sekunden. Der äußere Ketten-Bypass kann die Ausschaltblende zusätzlich überspringen. |
| P1 | `SagModule.h:process` | Hüllkurve wird einmal pro Block mit einem Sample-Koeffizienten aktualisiert; Peakdetektor sucht das positive Maximum. Dynamik ist dadurch von Blockgröße und Signalpolarität abhängig. |
| P1 | `PluginProcessor.cpp:createParams/processBlock`, `AmpToneModule.h:setInputGainDb` | UI-Gain reicht von −24 bis +24 dB; Amp begrenzt auf −6 bis +12 dB. Mojo nutzt den größeren Bereich. Erwartetes Verhalten und Presetmigration vor Änderung festlegen. |
| P1 | `PluginProcessor.cpp:envAttack`, `OctEnvModule.h:setEnvAttack` | Parameter existiert, wird im Audioparameter-Update nicht an das Modul übergeben. |
| P1 | `OutputModule.h:process`, `PluginProcessor.cpp:669` | Output-Auto-Gain ist ein leerer Zweig; Master-Gain und Limiter liegen vor dem globalen Dry-Blend. Bei Dry-Anteil ist Master deshalb kein vollständiger Ausgangsregler. |
| P1 | `AmpToneModule.h:process` | Slap-Smoother wird vor und während Verarbeitung weitergeschaltet; inaktiv werden EQ-Smoother doppelt übersprungen. Blockgrößenvergleich und Nullsample-Verhalten testen. |
| P1 | `PluginProcessor.cpp:queueMidiParameterChange/parameterChanged` | `triggerAsyncUpdate` kann aus dem Audio-/Automationspfad laufen; „realtime-safe“ nicht allein aus Atomics ableiten. Audioseitige Anwendung und UI-Persistierung trennen. |
| P2 | `PluginProcessor.cpp:loadPreset`, `PluginEditor.cpp`, Root-Hilfsskripte | Große Preset- und Editordateien sowie mehrere Generatoren bergen Drift. Ein versioniertes Presetformat als Quelle, Migrationstests und UI-Teilkomponenten vorbereiten. |

## Reihenfolge der weiteren Entwicklung

1. **Verlässliche Engine:** Allokationen, Blockverarbeitung, Zeitlage, Bypass,
   Zustandsübernahme und Parameterwirkung korrigieren. Vorher/Nachher je Fehlerbild
   prüfen. Parameternamen, Plugin-ID und bestehende Sessions erhalten.
2. **Basskern:** DI/Low/Character/Cab klar trennen, Übergangsbereiche und Phasenlage
   messen. Zuerst drei eigene Voicings entwickeln: Clean/Punch, Warm/Vintage,
   Modern/Drive. Den bisherigen Klang als Legacy erhalten, wenn Änderungen hörbar
   werden. Kein blindes Aneinanderreihen weiterer Saturatoren.
3. **Boxen:** Bestehende zwei Filterprofile ehrlich als solche dokumentieren.
   Eigene oder passend lizenzierte IRs, sicherer Lader und verlässlicher Bypass;
   Dual-Cab erst nach geklärter Mischung und Latenz.
4. **Bedienung:** Schnelle Ansicht mit Input, Character, Body, Drive, Blend und
   Output; Detailansicht für Crossover, Dynamik, Boxen und Effekte. A/B,
   Undo/Redo, echte Meter am Ein- und Ausgang und erklärbare Pegelkalibrierung.
5. **Hör- und Hostvergleich:** Dieselben eigenen DI-Aufnahmen durch alle
   autorisiert verfügbaren Vergleichsplugins. Lautheit angleichen, Namen im
   Blindtest verbergen, Solo und Mix bewerten. Kein Sieger aus Herstellertexten.

## Abnahmekriterien für die nächsten Schritte

- 44,1/48/88,2/96/192 kHz; Mono, Mono→Stereo und Stereo; variable Blöcke inklusive
  0/1/32/64/127/512/2048 Samples; wiederholtes Prepare/Reset.
- Tatsächliche Verzögerung per Impuls gegen gemeldete Hostlatenz; Dry/Wet bei
  0/25/50/75/100 %, mit und ohne Octaver/Mojo/Cab; Mono-Kompatibilität.
- Leise B-/E-Saite, harte Slap-Transienten, Silence/Tails, DC und übersteuerte
  Eingaben; kein nichtendliches Ausgangssignal und keine hängenbleibenden Zustände.
- Automation, Modulumschaltung, Presetwechsel und IR-Laden unter Last; C/C++-
  Allokationsinstrumentierung und Callback-Ausreißer messen.
- Aliasing/THD/Spektrum und CPU pro Qualitätsstufe; CPU-Budgets erst auf definierter
  Referenzhardware und mit einem festgelegten Callback-Perzentil zusagen.
- Cubase und Reaper VST3, Logic AU, Standalone; Windows separat; pluginval,
  AU-Validierung und alte Session-/Preset-Roundtrips.

Die Kriterien sind geplante Abnahmen, keine bereits bestandenen Tests.
Aktuell ausgeführte Prüfungen und offene Logbuchzuordnung stehen im bestehenden
`CHANGELOG.md` und im Testnachweis bei `tests/README.md`.
