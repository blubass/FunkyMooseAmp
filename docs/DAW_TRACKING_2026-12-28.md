# DAW-Prüfung und besseres Live-Tracking

Aufbauend auf `8bdb40962b53423c70258668ca21a2abcd2c7513`, JUCE 8.0.10.
Die Plugin-Latenz bleibt **18 Samples Live / 1.036 Samples Studio**.

## Ergebnisse im tatsächlichen Host

REAPER **7.86/macOS-arm64**, separate Testkonfiguration und VST3-Suchpfad zum
Entwicklungsbuild. Keine globale Installation. Projekt 48 kHz, Mono-Prüfsignal in
Stereo-VST3; die Hardwareausgabe der Testspur war getrennt. Bestehende Musikprojekte
wurden nicht bearbeitet. Cubase ist vorhanden, wurde hier noch nicht geprüft.

- Beim gestoppten Wechsel übernimmt die Host-Anzeige 18 → 1.036 Samples.
- Eine Live-Anforderung bei laufendem Transport zeigt **LIVE (pending)**;
  REAPER bleibt bei 1.036. Nach Stopp melden Editor und Host wieder 18.
- Der neu gebaute VST3 wurde frisch geladen; beide Modi wurden mit REAPERs
  nativer Aktion **Apply track/take FX to items as new take** gerendert.
- **26 endgültige Renders**: je Modus Effekt-aus-Timingprobe, DI, Wet,
  25/50/75-%-Blend, interner Bypass, VST3-Wrapper-Bypass, REAPER-FX-Bypass,
  Master-Off sowie automatisierter interner Bypass, Wrapper-Bypass und Blend.
- In beiden Modi liegen DI und alle stationären Bypass-/Master-Off-Referenzen
  höchstens **1,1920929e-07** vom 24-Bit-Eingang entfernt. Der kompensierte Impuls
  liegt wieder bei Sample 48.000. Das belegt den getesteten Render-/PDC-Pfad,
  keine gemessene Audiointerface-Gesamtlatenz.
- Die linearen Mischungen weichen maximal **1,1920929e-07** von der Mischung der
  separat gerenderten DI-/Wet-Referenzen ab, etwa ein 24-Bit-Schritt.
- Automationssprünge bei 1,45/1,70 s erreichen ihre Dry-/Wet-Endzustände in den
  geprüften Zeitfenstern exakt. Größter benachbarter Sample-Schritt im Prüfbereich:
  **0,00172389**, unter der Testgrenze 0,006. Das ist eine gezielte technische
  Prüfung mit stationären Prüftönen, keine allgemeine Hörfreigabe „klickfrei“.
- Der Effekt-aus-Wet-Pfad behält bestehende Pegelformung; dort wurde die
  Impulsposition geprüft, keine vollständige Unity-Gain-Transparenz behauptet.

Ein erster Studio-Durchlauf war durch aktive Restautomation im **Prüfskript**
ungültig. Der korrigierte Ablauf deaktiviert vorherige Kurven zwischen Fällen.
Ein späterer Ausfall der nativen App-Steuerung ließ einen Modusklick ungeprüft;
eine zu frühe Studio-Testanforderung löste daraufhin die Wrong-Mode-Assertion des
Skripts aus. Das Stack-Sample zeigte einen modalen ReaScript-Fehlerdialog.
Der isolierte Testprozess wurde beendet und die finalen Studio-Renders in einer
frischen Instanz mit dem zuvor vom Host gespeicherten Studio-Zustand wiederholt.
Das ist kein nachgewiesener Plugin-Deadlock und auch kein bestandener UI-Klick.

## Reproduzierter Octaver-Fehler und Änderung

Der bisherige Schmitt-Trigger teilte bei starken zweiten Obertönen oft deren
Frequenz statt der Grundfrequenz. **36 von 60** Kombinationen aus fünf Tönen,
vier Abtastraten und drei Obertonpegeln verfehlten die gewünschte Suboktave.
Reine Sinustests hatten diesen Fehler verdeckt.

`LivePitchTracker.h` ergänzt eine kausale, normalisierte Periodizitätsschätzung:

1. Tiefpass und Dezimation auf ungefähr 2 kHz für den Kontrollpfad.
2. Fester Ringpuffer und begrenzte Korrelationssuche alle acht Analyse-Samples.
3. Frühester starker periodischer Peak nahe dem besten Peak; interpolierte
   Peak-Höhen verhindern Fehler durch das grobe Analyseraster.
4. Die geschätzte Grundperiode sperrt zu frühe zweite Trigger des vorhandenen
   Teilers. Der geglättete Tonhöhenwert führt weiterhin dessen Klangfilter.

Die Audiospur erhält kein neues Analysefenster-Delay. Vierfaches Voice-Oversampling,
Amp/Mojo, globale DI-Ausrichtung und Studio-Verfahren bleiben erhalten.
Die obere Oktavkennlinie wurde in diesem Schritt nicht umgebaut.

Jetzt bestehen die ursprünglichen **60/60** Spektralfälle. Zusätzlich bestehen
**20/20** Tests des tatsächlichen oversampleten Moduls mit leisem Eingang,
dominanter zweiter Harmonischer, dritter Harmonischer und deterministischem Rauschen.
Weitere 16 Notenwechsel und vier Stille-Prüfungen bestehen. Die getestete stabile
Tonhöhenschätzung liegt nach **35,98–75,99 ms** vor (erste Initialisierung bei
44,1 kHz 75,81 ms). Das misst Kontrollpfad-Konfidenz, nicht die vollständige
akustische Einschwingzeit der gefilterten Substimme.

Der Charakter bleibt monophon. Am Anfang einer Note kann der schnelle
Nulldurchgangs-Fallback noch falsch triggern. Fehlende Grundtöne, Doppelgriffe,
Slides, Anschlaggeräusche und sehr leise Signale bleiben wichtige Hörtestfälle.
Die interne Periodensuche reicht etwa 25–600 Hz; die belegten Fälle decken
30,87–164,81 Hz ab. Keine universelle Tracking-Garantie.

## Nachweise und Grenzen

[Komplette Nachweise](verification/2026-12-28-daw-tracking/): ursprüngliche
Tracking-Fehler, neue Messungen, CTest, Build, pluginval und Host-Auswertung mit
SHA-256 der endgültigen Render-Dateien. Die Roh-WAVs/Hostzustände liegen lokal im
isolierten Testordner und werden nicht als Musikmaterial ins Repository übernommen.

- CTest **5/5**, Exit 0; bisherige Timing-/DI-/Bypass-/Block-/Allocation-Prüfungen
  bleiben erhalten. Die C++-Heap-Zählung umfasst weiterhin nicht alle C-/System-
  Allokationen oder Threads.
- Universal VST3/AU/Standalone gebaut und streng signaturgeprüft, Exit 0.
  VST3 pluginval 1.0.4 Stufe 5 ohne GUI: **SUCCESS**, Exit 0.
- Gleiche optionale Stereo-48-kHz-/64-Sample-Laufzeitprobe: Live **81,16 µs**,
  Studio **86,63 µs**, Median dreier mittlerer Blockzeiten. Keine Worst-Case-
  Deadline- oder direkt gepaarte Vorher/Nachher-CPU-Aussage.
- Echte DI-Hörtests, Cubase/weitere Hosts, Aufnahme/Record-Arm-Monitoring,
  Hardware-Roundtrip, längerfristige Last-/Threadtests, AU-Laufzeit, Windows und
  Intel-Ausführung bleiben offen. Die bisherige CI-Vorlage bleibt inaktiv.

Reproduktion: [Host-Skript](../tests/host/ReaperHostChecks.lua),
[Signalgenerator und auswertende Assertions](../tests/host/analyze_reaper.py).
Die dafür verwendeten API-Funktionen sind in der
[offiziellen REAPER-ReaScript-Referenz](https://www.reaper.fm/sdk/reascript/reascripthelp.html)
beschrieben. Für den nächsten Hörvergleich werden eigene echte Bass-DIs benötigt.
