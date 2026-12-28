# Timing, DI-Blend und Effektblenden

Diese Bestandsaufnahme beschreibt den vorangegangenen Studio-Schritt. Der neue
[Live-Modus mit eigenem Octaver](LIVE_MODE_2026-12-28.md) ergänzt ihn um einen
Pfad mit 18 Samples Latenz; Studio bleibt erhalten.

Entwicklungsstand auf `codex/bassamp-foundation-review`, aufbauend auf
`854471f3e52a2f593810b62f7a6722cb219b071a`.

## Signalführung und Latenz

Die Engine meldet nach `prepareToPlay` konstant **1.036 Samples**:
1.024 Samples FFT-Analyse/Synthese plus je sechs Samples für die beiden
Oversampling-Stufen. Diese verwenden jetzt JUCEs ganzzahlige Latenzkompensation.
Der Octaver verzögert auch bei ausgeschaltetem Effekt. Amp und Mojo blenden auf
passend verzögerten Dry-Durchgang. Ihre Taktung und Historie laufen weiter.
CabSim verwendet die standardmäßige Zero-Latency-Convolution; eine Verzögerung
innerhalb einer geladenen IR gehört zu deren Aufnahme und Klang.

Das sind etwa **23,49 ms bei 44,1 kHz**, **21,58 ms bei 48 kHz**, **10,79 ms bei
96 kHz** und **5,40 ms bei 192 kHz**, zusätzlich zur Audiointerface-Pufferung.
Das ist eine bewusste Entscheidung für stabile Zeitlage und Host-Kompensation.
Ein schneller Live-Modus braucht künftig eine andere Octaver-Architektur oder
einen expliziten Modus ohne FFT-Pfad; die aktuelle Lösung ist kein
Low-Latency-Versprechen. Bypass spart derzeit nicht die Rechenarbeit der Engine.

Die zwei globalen `LatencyMix`-Instanzen erfassen den Eingang in jedem Block:

1. Der DI-Pfad wird um die gesamte Engine-Latenz verzögert.
2. Der globale Mix interpoliert linear zwischen DI und Wet. Die frühere
   Equal-Power-Kurve konnte korrelierte Signale zusätzlich anheben.
3. Gemeinsamer Master-Gain und finaler Sample-Peak-Schutz verarbeiten die Summe.
4. Interner Bypass, Master-Off und `processBlockBypassed` blenden auf den zeitlich
   passenden Originaleingang über. Dadurch bleibt die Zeitlage beim Umschalten
   erhalten. Ein bereits vor dem ersten Callback gesetzter Bypass startet direkt
   im Bypass-Zustand.

Die Kompensation beseitigt die zusätzliche algorithmische Zeitverschiebung.
Sie neutralisiert nicht die klangliche Phasendrehung von Amp-/Cab-Filtern,
IIR-Oversampling oder einer Mikrofonaufnahme. Pitch-Shifting ist außerdem keine
phasenidentische Kopie des Eingangssignals. Ein Nulltest bei neutralem Routing
ist deshalb etwas anderes als eine allgemeine Phasengleichheit aller Sounds.

## Reparierte Fehler

- Die FFT meldete nur ihre FIFO-Vorfüllung von 768 Samples. Der gemessene
  Analyse-/Synthesepfad liegt bei einer vollständigen Frame-Länge von 1.024.
- Die Phase wurde um willkürliche 2.000 Radianten gewickelt. Jetzt erfolgt das
  Wrapping mit ganzen Umdrehungen; der Unity-Pitch-Test erhält Phase und Pegel.
- Die Real-FFT-/Overlap-Add-Verstärkung ist für JUCEs normalisierte inverse FFT
  und überlappende Hann-Fenster korrigiert.
- Chorus-/Phaser-Mix wird einmal pro Audioframe fortgeschaltet; ihre kompletten
  Effektpfade blenden über 20 ms ein/aus. Der äußere Ketten-Bypass unterbricht die
  Blenden nicht mehr. Die parallele Mischung erhält den trockenen Anteil beim
  Ausschalten, statt die ganze Ausgangssumme wegzumultiplizieren.
- Mojo glättet mit der tatsächlich verwendeten vierfachen Abtastrate.
- Amp-EQ-/Slap-Smoother werden nicht doppelt fortgeschaltet. Die EQ-Koeffizienten
  werden weiterhin blockweise aktualisiert; nicht alle Tone-Stack-Automationen
  sind damit samplegenau oder vollständig blockgrößeninvariant.
- Sag folgt der maximalen Stereo-Energie pro Sample. Negative Halbwellen und
  andere Hostblockgrößen erhalten dieselbe Dynamik.
- Der Kompressor blendet seinen ganzen Ausgang einschließlich Punch und
  Pegelabgleich aus, nicht allein den Anteil der Gain Reduction. Preset-Schalter
  werden vor der Vorbereitung als Ausgangszustand übernommen.
- `envAttack` wird jetzt an das Envelope-Modul weitergegeben.
- Größere Hostblöcke werden in vorbereitete Teilblöcke zerlegt; der Audiocallback
  ruft nicht mehr `prepareToPlay` auf. Unvorbereitete/ungültige Layouts werden
  stumm behandelt, bis der Host korrekt vorbereitet. Standalone unterstützt
  ausdrücklich Mono/Stereo und deaktivierten Eingang, keine beliebigen
  Mehrkanal-Layouts.

## Hörbare Änderungen und Grenzen

Parameter-IDs, Plugin-ID und Presetdaten bleiben erhalten. Die Reparaturen sind
jedoch **nicht klangneutral**: Octaver-Normalisierung, Sag-Zeitverhalten, parallele
Effektmischung, Kompressorblenden und der globale Mix ändern das Ergebnis.
Die alte JUCE-Limiter-Stufe brachte auch unterhalb des Peak-Limits eigene
Kompression und Pegelanhebung mit. Sie wurde durch einen transparenten
Sample-Peak-Guard nach dem gemeinsamen Master ersetzt; der Wet-Pfad behält seine
Thickness-Sättigung. Presets können dadurch leiser wirken. Der Guard ist kein
Lookahead- oder True-Peak-Limiter und greift bei Überschreitung hart ein.

Noch offen sind insbesondere sichere IR-Zustandsübergabe zwischen Threads,
Output-Auto-Gain, Gain-Reglerbereich, Gate-/Low-Cut-/Routing-Umschaltung unter
Automation, vollständiges MIDI-Realtime-Verhalten sowie hörbare Qualität und
CPU-Ausreißer unter realer DAW-Last. Der Moduswechsel Serial/Parallel selbst
bekommt hier keine eigene Crossfade-Engine. Kein vollständiger Safety-Audit.

## Überprüfung

JUCE **8.0.10**, Tag-Commit `3af3ce009f6a02f6fa651008fffb5b41743a9fab`, lokal
installiert in einem isolierten temporären Verzeichnis. Der frühere Durchlauf
mit 8.0.6 bleibt als historischer Nachweis erhalten.

Der neue Regressionstest reproduzierte zunächst sechs Timing-/Glättungsfehler.
Zusätzlich deckte der Wet-zu-DI-Übergangstest den falschen Kompressor-Startzustand
und die unvollständige Kompressorblende auf. Die ursprünglichen Fehlerbilder
werden mit den gleichen Tests erneut geprüft.

`tests/README.md` beschreibt die Befehle und Abdeckung. Vollständige finale
Testausgaben stehen in `docs/verification/2026-12-28-timing/` und die Entscheidungen
einschließlich Reflexion im bestehenden `CHANGELOG.md`.

Prüfperspektiven:

- **Anforderungen:** Impulsverzögerung gegen Hostangabe, Referenz-DI mit Master,
  internes/Host-Bypass/Master-Off, vollständiger Wet-zu-DI-Übergang, Blend-Endpunkte,
  Effektblenden, FFT-Unity, Sag und wiederholtes Prepare werden separat geprüft.
- **Codequalität:** Feste Delay-Speicher in `prepare`, lineare Blenden mit exakten
  Endpunkten, konstante Modulpfade, keine Latenz-Neuberechnung im Parameterlistener,
  Regressionen für den ersten Callback und größere Hostblöcke. Der C++-Zähler
  deckt weiterhin nicht C-Allokationen, Locks oder fremde Threads ab.

Offizielle Erläuterungen zum API-Verhalten:
[JUCE Oversampling](https://docs.juce.com/master/classjuce_1_1dsp_1_1Oversampling.html)
und [AudioProcessor-Bypass](https://docs.juce.com/master/classjuce_1_1AudioProcessor.html).
Maßgeblich für diese Änderung sind der tatsächlich verwendete 8.0.10-Quellstand
und die lokalen Messungen.
