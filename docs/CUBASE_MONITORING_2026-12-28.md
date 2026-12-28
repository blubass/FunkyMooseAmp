# Cubase-Monitoring: erreichter Prüfstand, noch keine Freigabe

**Historischer Vorlauf.** Der spätere Wiederverbindungsversuch hat das Projekt
gespeichert, Eingangsaufnahmen bei 32/64 Samples ermöglicht und den Puffer auf
128 zurückgestellt. Aktueller Befund und verbleibende Grenzen:
[Fortsetzung](CUBASE_MONITORING_RESUME_2026-12-28.md). Der folgende damalige
Prüfstand bleibt als Historie erhalten.

Basis: `6b8ef7452259b4eef95b682142a877c3fa946d1c`, JUCE 8.0.10.
**Die angeforderte Cubase-Prüfung ist nicht abgeschlossen.** Die native
App-Steuerung fiel nach dem Aufbau des Monitorpfads aus. Es gibt keinen
nachgewiesenen Cubase-Pluginfehler und deshalb keinen spekulativen DSP-Fix.

## Tatsächlich in Cubase beobachtet

- Cubase Pro **16.0.10.208**, macOS arm64, integrierter CoreAudio-Treiber 5.3.0.2;
  kein externes Bassinterface verfügbar. Neues leeres Testprojekt unter
  `/private/tmp/fm-cubase-check`, kein bestehendes Musikprojekt bearbeitet.
- Der aktuelle, signaturgeprüfte VST3 wurde erstmals im Benutzer-Pluginverzeichnis
  bereitgestellt; keine bestehende FunkyMoose-Installation ersetzt. Cubase meldete
  einen neu gefundenen VST-Effekt und lud **Funky Moose Amp** auf der Mono-Testspur.
- Projekt 48 kHz, CoreAudio-Puffer von ursprünglich **128 auf 32 Samples** gestellt
  und zurückgelesen. **64 Samples** sind im Menü verfügbar, aber noch ungeprüft.
- Cubase-TestGenerator auf **Stereo In**: 50-Hz-Sinus, −18 dB, **INPUT GAIN OFF**.
  Dadurch wird ein künstlicher Eingang verwendet. Anschließend Mono-Spur mit Amp,
  Aufnahmebereitschaft aktiv und Monitor-Taste orange. Eingangspegel −18 dB,
  Spurpegel ungefähr −28,1 dB sichtbar. Der Stereo-Out-Fader wurde auf −∞ gestellt;
  die Systemlautstärke wurde nicht verändert.
- Plugin-Editor zeigt **LIVE 0.38 ms**. Dies belegt die Plugin-Anzeige, keine
  unabhängige Cubase-PDC- oder Audiointerface-Roundtrip-Messung.

| Anforderung | Stand |
| --- | --- |
| Aktuellen VST3 in Cubase laden | Beobachtet |
| Synthetisches Eingangssignal durch überwachte Spur bei 32 Samples | Pegel/Monitorzustand beobachtet |
| Tatsächliche Aufnahme und Analyse hinter dem Amp | Offen |
| 64 Samples unter Aufnahme-Monitoring | Offen |
| Live/Studio-Umschaltung, Aufnahme-Deferral, Host-PDC | Offen in Cubase |
| DI-Blend, interner und Cubase-Bypass | Offen in Cubase |
| Aussetzer/Overload-Zähler, längere Laufzeit | Offen |
| Constrain Delay Compensation / ASIO-Guard | Offen |

## Blocker und zurückgelassene Testumgebung

Die Steuerung meldete zunächst `unknown or expired node_repl continuation`,
später `js execution timed out` und schließlich für **alle nativen Apps**
`App discovery timed out`. Die Computersteuerung muss neu verbunden werden;
dies wurde Uwe während der Arbeit angefragt. Das ist kein verweigerter
Berechtigungsantrag und kein belegter Pluginabsturz.

Ein Nur-Lese-Stack-Sample zeigte Cubases Haupt-Runloop und einen laufenden
BAIOS→JUCE-VST3→FunkyMoose-Audiocallback. Ein einzelnes Sample kann weder
Aussetzerfreiheit noch vollständige Deadlockfreiheit beweisen. Deshalb keine
Reparatur aus einem unbestätigten Zusammenhang zwischen Puffer und Toolfehler.

**Cubase bleibt mit dem Testprojekt offen.** Das Projekt war vor dem Ausfall
noch nicht gespeichert. **32 Samples sind weiterhin eingestellt; die ursprünglichen
128 Samples konnten noch nicht über die Oberfläche wiederhergestellt werden.**
Der Benutzer-VST3 bleibt installiert; Dateihashes sind gesichert. Der Ausgang
steht projektbezogen auf −∞. Keine bestehende Session wurde beendet oder ersetzt.
Die Datei `Audio/FM Live Cubase Test_01.wav` hatte beim Prüfen 0 Bytes; sie ist
kein Nachweis einer erfolgreichen Aufnahme.

## Zusätzlich ausgeführte Prozessortests

Diese Tests ersetzen **keinen Cubase-Hostlauf**:

- Engine-Testmatrix enthält jetzt ausdrücklich 32-Sample-Blöcke für die bisherigen
  Layout-, Latenz-, DI-, Master-, Bypass- und C++-Allocation-Referenzen.
- Ein Playhead mit `isRecording=true` und `isPlaying=false` verhindert weiterhin
  die Modus-Neuinitialisierung. Anschließendes Stoppen erlaubt sie wieder.
- Aktuelle Tests gebaut: Exit 0. CTest **5/5**, Exit 0.
- `FunkyMooseLiveTests --small-buffers`: 10.000 Aufrufe je Live/Studio und
  32/64/128 Samples, Stereo 48 kHz, aktive Amp/Drive/Comp/Punch/Cab/Octaver-Kette,
  50-%-DI-Blend und Aufnahme-Flag. Alle geprüften Samples endlich, Latenz stabil,
  Reconfiguration bei Aufnahme aufgeschoben. Exit 0 betrifft diese Assertions.

Der letzte Lauf erfolgte ohne parallelen CTest-Lauf auf einem **normalen,
nicht echtzeitpriorisierten Testthread**, während Cubase noch lief:

| Live, Samples | P99,9 µs | Max. µs | Rechnerisches Budget µs | Intervalle darüber |
| ---: | ---: | ---: | ---: | ---: |
| 32 | 232,92 | 1.782,83 | 666,67 | 1/10.000 |
| 64 | 423,79 | 4.384,00 | 1.333,33 | 1/10.000 |
| 128 | 608,17 | 1.620,92 | 2.666,67 | 0/10.000 |

Die Ausreißer dürfen nicht als Cubase-Xruns bezeichnet werden: Die Wallclock-Zeit
enthält Scheduling-Unterbrechungen dieses Testthreads. Ebenso wenig darf aus P99,9
oder einem bestandenen Funktionstest eine Echtzeitfreigabe folgen. Die Ursache
der Ausreißer ist ungeklärt. Der erste Lauf überlappte CTest; auch dessen gesamte
Ausgabe bleibt mit eigener Kennzeichnung erhalten.

[Prüfnachweise](verification/2026-12-28-cubase-preflight/). Produktions-DSP und
Plugin-Binärdateien wurden in diesem Schritt nicht geändert.

## Fortsetzen nach Wiederverbindung

1. Aktuellen Cubase-Zustand lesen und das neue Testprojekt speichern. Den
   TestGenerator mit Input Gain OFF und den abgesenkten Stereo-Out kontrollieren.
2. Einen Mono-Gruppenbus hinter die überwachte Amp-Spur routen und eine zweite
   Mono-Audiospur aus diesem Bus aufnehmen. So wird tatsächlich das bearbeitete
   Monitorsignal erfasst. Cubase unterstützt
   [Aufnahmen aus Gruppen-/Ausgangsbussen](https://www.steinberg.help/r/cubase-pro/16.0/en/cubase_nuendo/topics/recording/recording_audio_recording_a_mix_of_separate_tracks_t.html).
3. Bei 32 und 64 Samples Aufnahme/Monitor aktiv testen: Live/Studio-Anforderung,
   Pending während Aufnahme, Host-Latenz nach Stopp; danach erst DI und beide
   Bypass-Arten mit Referenzaufnahmen prüfen. Automationszustände je Fall resetten.
4. Cubases Performance-/Overload-Anzeige und aufgenommene Aussetzer korrelieren.
   Einen Fehler reproduzieren und klein reparieren, bevor Sound-/CPU-Umbauten folgen.
5. Den ursprünglichen 128-Sample-Puffer wiederherstellen und die gewollte
   weitere Nutzung der Testinstallation festhalten.
