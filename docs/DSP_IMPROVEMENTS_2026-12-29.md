# Echtzeitsicherheit und DSP-Verbesserungen — 2026-12-29

Auftrag: Empfehlungen aus `REFACTOR_REVIEW_2026-12-29.md` in ihrer Reihenfolge
umsetzen, prüfen, bauen und auf GitHub pushen. Entwicklungsstand 1.42.0 auf
`codex/realtime-and-dsp-improvements`; kein Merge, Tag oder neues Release.
Veröffentlichtes 1.41.2 und installierte Plugins bleiben Referenzbestände.

## Herkunft und Logbuchabgleich vor der Arbeit

Vor Änderungen wurden main `e0e032d4405260f51c036d50efdb395f7f414121` und der
Audit-Branch `ecc956d9174a395f0894ac2546f13956ddd5dffe` vollständig inventarisiert:
285/304 Pfade und sämtliche 204/223 Dokumentations-/Historien-/Beleginhalte.
Git-Blobs, Inhalte und SHA-256 stimmen jeweils mit den lokalen Beständen überein.
Audit-eigene Einträge bleiben mit ihrer Herkunft erhalten; sie sind Ergänzungen
zur Main-Historie. Die vorherige externe Abgleichsquittung wurde unverändert
zurückgelesen. Separate interne oder andere Rechner-Logbücher sind weiterhin
nicht identifiziert und **UNGEPRÜFT**. Kein globaler Vollständigkeitsanspruch.

## Umsetzung in der vereinbarten Reihenfolge

1. **IR-Eigentum und Übergabe.** Prozessor-eigener Worker decodiert, validiert und
   bereitet eine vollständige Convolution vor. Akzeptiert werden endliche,
   nichtstumme Mono-/Stereo-WAV/AIFF-Dateien, maximal 64 MB und zwei Sekunden,
   Sampleraten 8–384 kHz. UI/Session/Presets senden Pfade an dieselbe Schnittstelle.
   Das Audio übernimmt atomar; eine begrenzte SPSC-Rückgabe gibt alte Engines nur
   auf dem Worker frei. Bei voller Queue wartet das Audio nicht, sondern behält
   die aktuelle Engine. IR-, Profil- und Mixwechsel blenden 20 ms über. Ungültige
   Ersatzdateien erhalten die letzte gültige IR und liefern einen Fehlerstatus.
   Vorbereitung kann außerhalb des Audiothreads bis fünf Sekunden auf eine
   restaurierte IR warten; das verhindert einen gewöhnlichen trockenen Start
   beim Offline-Rendern. Die IR bleibt bei einem Timeout als Ladezustand sichtbar.
2. **MIDI.** Status und Länge werden vor einer besitzenden Nachrichtenkopie
   geprüft; lange/irrelevante SysEx werden übersprungen. Unterstützte Ereignisse
   wirken an ihrer Sampleposition, auch in größeren Hostblöcken. DSP-Cache und
   Host-Parameterwert sind sofort konsistent, Listener/UI-/Host-Benachrichtigungen
   und Mapping-Speicherung werden vom vorhandenen Kontrolltimer abgeholt.
   Kein AsyncUpdater-Posting im Audio. Session-Snapshots enthalten auch noch
   unpublizierte MIDI-Werte. Direkte Parameterlistener erkennen echte Hoständerungen
   selbst beim Zurückstellen auf den Wert vor MIDI. Der Echo-Guard nutzt atomare
   Thread-Identität statt dynamischer Thread-Local-Erstinitialisierung.
3. **Globales Auto-Gain und Kompatibilität.** Langsamer RMS-Abgleich des Wet-Pfads
   gegen die um die volle Pluginlatenz verzögerte Eingangsreferenz; maximal ±12 dB,
   100 ms aktive Anlaufzeit, geglättete Regelung und Schutz gegen Anheben von Stille.
   DI bleibt davon unabhängig, der gemeinsame Master folgt weiterhin dem Blend.
   Neue Instanzen verwenden REFINED. Alte Sessions ohne `processingRevision`
   verwenden ORIGINAL einschließlich des früher wirkungslosen globalen Auto-Gain.
   `SOUND: REFINED / ORIGINAL` ist eine gespeicherte Sessionoption. Parameter-IDs
   und deren Reihenfolge sind unverändert; Session-Schema jetzt 133.
4. **Glättung.** REFINED-EQ verwendet feste 32-Sample-Controlintervalle im
   oversampleten Pfad und sampleweise Rampen unabhängig von Hostblöcken. Mojo-,
   Chorus- und Mono-Maker-Crossover werden ebenfalls geglättet; Low-Cut und Amp
   blenden mit warmem Filterzustand. ORIGINAL erhält das vorherige Verhalten,
   soweit dies nicht die erforderliche sichere Ressourcenübergabe betrifft.
5. **Ausgangssättigung.** Antiderivative Averaging erster Ordnung des nichtlinearen
   Residuums bei unverändertem linearem Durchgriff, ohne weitere Pufferlatenz.
   Kleine Argumente verwenden eine stabile Reihe/Mittelpunktgrenze. Das ist keine
   ideale Bandbegrenzung und kein Nachweis besseren Klangs der gesamten Amp-Kette.
6. **Tuner/Octaver.** Bandbegrenzte, decimierte 512-Sample-YIN-Analyse auf eigenem
   Worker statt quadratischer 8192-Sample-Analyse im GUI-Timer. UI liest nur ein
   atomares Ergebnis. Neupräparation stoppt den Worker vor FIFO-Änderungen.
   Live-Tracking kann bei sehr hoher Korrelation früher gültige Lags benutzen;
   der strengere Anfangsschwellwert schützt kurze Fenster. Unsichtbare obere
   Synthesestimmen schlafen erst nach Ausblendung, Tracking und Delay bleiben warm.
7. **Framework/CI/Struktur.** JUCE 8.0.10 bleibt Mindestversion; 8.0.18-security wird
   auf den zuvor geprüften exakten Commit `e929d107f59a7d14d826236bbe66fcc4ee46fdc8`
   gepinnt. Optionaler Source-Checkout und Sanitizer-Konfiguration in CMake.
   Produktions-DSP wird vor direkten Editorzugriffen geschützt, schmale DSP-Includes
   ersetzen GUI-Includes. 15 Factory-Presets mit 810 Zuweisungen unverändert in
   typisierte Tabellen ausgelagert. CPU-HUD umfasst jetzt den kompletten Callback.
   GUI zeichnet geänderte Bereiche statt pauschal die ganze Oberfläche neu.
   Tail-Metadaten berücksichtigen IR-Dauer plus eine konservative Filterreserve.

## Zusätzlicher reproduzierter Numerikfehler

Eine eigene Probe injiziert NaN, Inf und FLT_MAX, anschließend wieder normalen
55-Hz-Eingang. Vor der Reparatur: endliche Ausgabewerte, aber dauerhaft stumme
Filter, sowohl im Output-Modul als auch im gesamten Prozessor; Testexit 1.
Ungültige Eingänge werden jetzt vor zustandsbehafteten Filtern entfernt.
Nur der nichtlineare Wet-Eingang wird auf ±16 begrenzt; die Analyse-Referenz
separat ebenso. Die direkte Output-Modul-Schnittstelle begrenzt auf ±1e12 vor
dem Mono-Maker. Damit wird kein bereits vergifteter Filterzustand bloß am Ausgang
versteckt. Normale Signalpegel sind von diesen Grenzwerten nicht betroffen.

## Verifikation und ihre Grenzen

Die Ergebnisse des finalen Stands und GitHub-Läufe werden nach ihrem tatsächlichen
Abschluss im folgenden Nachtrag und im bestehenden CHANGELOG dokumentiert.
Bereits geprüft: Universal-Build und neun CTest-Suiten mit JUCE 8.0.18-security,
Pluginval 1.0.4 Stufe 5, sowie Universal-Build und acht Suiten mit JUCE 8.0.10
vor der letzten Numerikregression. Finale Prüfungen schließen diese Regression ein.

- EQ-Automation mit identischen Samplepositionen bei Blockgrößen 1/32/64/127/512:
  maximaler Unterschied 0 im geprüften REFINED-AmpBlock.
- Isolierter 9-kHz-Sättigungsstress bei 48 kHz: gefaltete 3-kHz-Amplitude von
  0.00471646 auf 0.000278414, Verbesserung 24.58 dB. Kein komplettes THD-/Aliasbild.
- Auto-Gain: RMS nach Einschwingen 0.0708419 bei Eingangsreferenz 0.0707107;
  erste zehn Millisekunden gegenüber deaktiviertem Abgleich identisch.
- ORIGINAL-Nullvergleich mit vorherigem Code/JUCE 8.0.10: nach Einschwingen maximal
  1.301e-18 in einer Stereo-Drive/Kompressor/Punch/Cab-Konfiguration. Keine pauschale
  Gleichheitsgarantie für jede Automation oder jede IR-Umschaltung.
- Erste gültige Konfidenz sauberer Low-B-/55-/164.81-Hz-Proben bei 68/52/40 ms
  statt zuvor 76 ms. Diese Tracker-Anlaufzeit ist nicht die feste Pufferlatenz:
  Live weiterhin 18 Samples, Studio 1036 Samples bei 48 kHz.
- Worker-Stresstest: 24 nebenläufige IR-Wechsel, Clear und Crossfades; Low-B-Tuner
  bei 44.1/48/96/192 kHz; Wiedereinstieg schlafender Stimmen; endlich und bestanden.
- C++-Allokationszähler prüfen MIDI/SysEx sowie IR-Adoption/Überblendung im Audio.
  Diese Zähler allein decken kein direktes malloc und keine OS-Sperre vollständig ab;
  daher zusätzliche Sanitizer-Jobs statt einer unbelegten umfassenden RT-Garantie.

Kein neuer Cubase-, Interface-, Aufnahme-Monitoring- oder autorisierter echter
DI-Spieltest. Keine nachgewiesene Ursache der historischen 32-Sample-Überlast,
keine Freigabe für verlässlichen Hardwarebetrieb bei 32 Samples und kein
subjektiver Qualitäts-/Weltbesten-Nachweis. Lokale Builds installieren keine
Plugins und ändern keine Audioeinstellungen. Hörabnahme mit realen DI-Aufnahmen
und Host-Wechseltests bleiben erforderlich.

## Review in zwei Perspektiven

**Anforderungen:** Die konkreten Auditpunkte sind implementiert; feste DI-/Bypass-
Ausrichtung, Stop-Umschaltung und alte Sessionklänge werden gezielt geprüft.
Die Hardware-/Hörabnahme ist ausdrücklich offen und wird nicht aus Testgrün
abgeleitet. Neue Version wird als Entwicklungsstand gebaut, nicht veröffentlicht.

**Codequalität:** Ressourcen besitzen klare Thread-Zuständigkeit, begrenzte
Übergaben und Backpressure. Schmale Includes/typisierte Presets reduzieren
Kopplung. Kontrollraten sind samplegetrieben. Ausdrückliche Pegel-/Dateilimits,
Kompatibilitätsmodus und Fehlerstatus sind Teil des Verhaltens. Sanitizer- und
plattformübergreifende CI-Ergebnisse sind gesondert nachzuweisen.

## Was hätte ich besser machen können?

Den Wiederanlauf nach ungültigen Eingangswerten schon bei der ersten Numerikprüfung
prüfen: Endliche Ausgangswerte allein übersehen dauerhaft vergiftete Filterzustände.
Künftig enthält die Numerikregression nach jedem Fehlerimpuls eine gültige
Signalphase und prüft sowohl Endlichkeit als auch die Rückkehr messbarer Energie.

## Lokaler Abschluss der Funktionsprüfung

Finaler Universal-Release-Build mit JUCE 8.0.18-security: Exit 0. Alle drei
Bundles melden 1.42.0, enthalten arm64/x86_64 und bestehen codesign --verify
--deep --strict. CTest: 10/10 bestanden, Exit 0, 32.16 s. Pluginval 1.0.4
Stufe 5 ohne GUI, Seed 0x384f10: SUCCESS/Exit 0. Auch der neue Wiederanlauftest
und der latenzbereinigte Auto-Gain-/DI-Vergleich Live/Studio bestehen.
37 Editor-Renders und Header-Geometrieprüfungen bestanden. Rohbelege in
`verification/2026-12-29-dsp-improvements/`. Sanitizer/Remote-CI folgen separat.

## Nachprüfung und CI-Korrekturen — 2026-12-31

- Eine neue Polaritätsprobe reproduzierte einen trockenen Anteil beim allerersten
  Sample trotz vollständig vorbereiteter IR (Exit 1). Erste Übernahme vor dem
  Renderstart ist jetzt unmittelbar; spätere Wechsel blenden weiterhin 20 ms.
  Erneuter Universal-Build Exit 0, CTest 10/10 Exit 0 (31.69 s), gezielte lokale
  ASan/UBSan-Suiten 4/4 Exit 0 (5.72 s), Pluginval Stufe 5 SUCCESS/Exit 0.
- GitHub PR #4 angelegt. Erste Plattformjobs scheiterten bei find_package: JUCEs
  SamePatchVersion-Export weist 8.0.10...<9 trotz installierter 8.0.18 zurück.
  Paket jetzt ohne Versionsanforderung laden und ermitteltes JUCE_VERSION
  ausdrücklich auf >=8.0.10/<9 prüfen. Der gleiche installierte 8.0.18-Paketweg
  konfiguriert lokal erfolgreich (Exit 0); Source-Checkout bleibt zusätzlich möglich.
- Erster RTSan-CI-Job erfolgreich. TSan scheiterte beim Linken unbenutzter
  Allokationszähler-Tests: eigene new/delete-Definitionen kollidieren mit TSan.
  Jeder Sanitizer baut jetzt seine tatsächlich ausgeführten Ziele: TSan die
  nebenläufige Ressourcen-/Tuner-Suite ohne Allokatorersatz, RTSan die annotierte
  Callback-Suite, ASan/UBSan alle Suiten. Kein Fehler wird unterdrückt.
- Ein doppelter Push-Lauf desselben Anfangscommits wurde zugunsten des identischen
  PR-Laufs abgebrochen. Frühere Rohbelege bleiben erhalten; korrigierte CI-Läufe
  werden nach Abschluss getrennt erfasst. Der GitHub-Zeitstempel dieser Nachprüfung
  ist 31.12.2026 UTC; der Dateiname bezeichnet den Beginn der Arbeitsserie.

## Weitere lokale Belege — 2026-12-31

Auch der finale IR-Stand baut mit exaktem JUCE 8.0.10 universal (Exit 0);
CTest 10/10, Exit 0, 29.62 s. Der simulierte Aufnahme-/Puffercheck bei 48 kHz
und 32/64/128 Samples (je 10.000 Blöcke, Live und Studio) besteht sämtliche
Endlichkeits-/Latenz-/Aufschubprüfungen, Exit 0. Bei Live/32: Median 32.54 µs,
p99 44.04 µs; Live/64 hatte einen Ausreißer 2232.33 µs über dem nominalen
1333.33-µs-Budget. Dies sind gewöhnliche Thread-Zeitmessungen ohne Echtzeitpriorität
oder DAW/Interface; kein Beleg behobener Hardwareaussetzer und keine kausale
Zuordnung des Ausreißers. Originale Messausgabe bleibt vollständig erhalten.

Classic und Ampeg bei 1024 px zusätzlich visuell gelesen: Sound-Modusschalter,
Header, Knöpfe und Meter lesbar ohne Überdeckung. Alle 37 generierten Varianten
werden separat geometrisch geprüft; dies ersetzt keine reale GPU-/DAW-Prüfung.

## Intel-Filterpfad — 2026-12-31

Windows und Intel-macOS reproduzierten im gleichen Partitionstest bei einem
Sample max. 0.00315329 Unterschied. JUCEs blockweises IIR-State-Snap-to-zero
setzt auf Intel bei jedem Aufruf Zustände unter 1e-8 auf null; auf ARM ist
diese Bereinigung leer. Die Aufruffrequenz war damit trotz festen Parametertakts
weiter hostblockabhängig. Eine lokale Probe mit ausdrücklich nachgebildeter
Intel-Snap-Bedingung reproduzierte 0.00197075 bei einem Sample und 2.5034e-5
bei 127 Samples. Das ist eine Ursachenprobe auf ARM, kein vorgetäuschter Intel-Lauf;
Rosetta ist hier nicht verfügbar (arch-Aufruf: Bad CPU type).

Gezielte Korrektur: vorbereitete kanalweise SampleClockedIIR-Instanzen benutzen
im REFINED-Amp den JUCE-Samplepfad unter vorhandenem ScopedNoDenormals statt
hostblockabhängiger State-Bereinigung. ORIGINAL benutzt weiterhin den bisherigen
JUCE-Blockpfad. Danach misst die gleiche erzwungene Snap-Probe für 1/64/127/512
Samples jeweils Unterschied 0. Universal-Build, lokale zehn Suiten, Pluginval
Stufe 5 und vier gezielte ASan/UBSan-Suiten bestehen erneut (je Exit 0).
Die tatsächlichen Intel-/Windows-/Linux-Prüfungen werden erneut ausgeführt;
die frühere Linux-Suite hatte zusätzlich kleine Live/Studio-Abweichungen, deren
Beseitigung nicht aus dieser isolierten Ursachenprobe abgeleitet wird.

## Plattformmatrix und AU-Discovery — 2026-12-31

DSP-/Testquellstand `77def7766673b9c991f28ea5bb58318f865dd7ee`:

- [Windows-Lauf](https://github.com/blubass/FunkyMooseAmp/actions/runs/52966719463):
  Build, neun CTest-Suiten und Pluginval Stufe 5 erfolgreich. Heruntergeladene
  vollständige Testlogs/XML unabhängig gelesen: EQ-Partitionen und Auto-Gain-/
  DI-Vergleich Live/Studio jeweils Unterschied 0.
- [Sanitizer-Lauf](https://github.com/blubass/FunkyMooseAmp/actions/runs/52966719626):
  ASan/UBSan neun Suiten, TSan Ressourcen-/Tuner-Stress, RTSan markierte Callbacks
  jeweils erfolgreich. Alle drei vollständigen LastTest-Logs heruntergeladen und
  auf Fehler-/Laufzeitdiagnosen geprüft: keine Befunde. Leak-Prüfung bleibt mit
  detect_leaks=0 ausdrücklich deaktiviert. Kein vollständiger Beweis aller RT-Pfade.
- Lokale finale 8.0.10-Suiten erneut 10/10, Exit 0, 31.02 s. ORIGINAL-Nullvergleich
  nach dem neuen IIR-Wrapper unverändert 1.301e-18; sogar der Hash der geprüften
  Ausgabedatei ist gegenüber der vorherigen Variante gleich. Gleiche begrenzte
  Konfiguration, keine universelle Bitgleichheitsbehauptung.
- Finaler gewöhnlicher Pufferprobe-Thread: je 10.000 Blöcke bei 32/64/128 Samples
  für Live/Studio, Exit 0. Live-Mediane 43.17/90.50/182.21 µs; kein Block in diesem
  Lauf über dem nominalen Budget. Frühere Ausreißer bleiben dokumentiert. Keine
  DAW-/Treiber-Deadline-Garantie und keine bewiesene Cubase-Überlastursache.
- UBSan wurde anschließend explizit auf halt_on_error=1:print_stacktrace=1 gestellt,
  damit zukünftige Diagnosen den Job abbrechen. Actionlint 1.7.12 besteht; vier
  lokale instrumentierte Suiten unter der strengeren Option 4/4, Exit 0, 3.52 s.
  Dies ist eine nachgelagerte CI-Einstellung, kein geänderter DSP-Quellstand.

Intel-macOS baute den gleichen Stand universal, bestand alle zehn Suiten und
die Bundle-Signaturprüfung. Danach scheiterte auval vor jeder Instanzprüfung:
Error -50 / didn't find the component, Exit 2. Die Buildlogs belegen eine AU-Kopie
im Benutzerordner vor dem abschließenden Signaturschritt; deren Signatur und
Registry-Eintrag waren im alten Ablauf nicht separat geprüft. Das belegt einen
Discovery-Fehler, nicht dessen genaue Ursache und keinen DSP-Fehler.

Gezielte CI-Korrektur: automatisches Frühkopieren ausschalten, endgültig signiertes
Bundle mit ditto installieren, installierte Kopie verifizieren, Components-Zeitstempel
aktualisieren und AudioComponentRegistrar ausschließlich auf dem kurzlebigen
GitHub-Runner neu starten. Die Registrierung wird mit auval -a geprüft, bevor
auval -v die AU validiert. Listen-/Validatorausgaben werden als Artefakte erhalten.
[Apple beschreibt die Registry-Aktualisierung bei geändertem Components-Zeitstempel](https://developer.apple.com/library/archive/documentation/MusicAudio/Conceptual/AudioUnitProgrammingGuide/AudioUnitDevelopmentFundamentals/AudioUnitDevelopmentFundamentals.html);
[JUCE-Anwender dokumentieren den Registrar-Neustart auch für GitHub-CI](https://forum.juce.com/t/solved-logic-pluginval-not-passed/40673).

Manuelle Dispatch-Auswahl erlaubt nun gezielte Plattformwiederholung; macOS baut
mit zwei parallelen Jobs. Actionlint besteht. Ausschließlich der korrigierte
[macOS-Lauf](https://github.com/blubass/FunkyMooseAmp/actions/runs/52968666937) wurde
neu gestartet. Sein Ergebnis folgt nach tatsächlichem Abschluss. Kein Registrar-
Neustart, keine Plugininstallation und keine Audioeinstellungsänderung am Nutzer-Mac.

## Zusätzliche Reflexion

Was hätte ich besser machen können? Die Architekturmatrix vor der Aussage über
Blockunabhängigkeit ausführen: ARM allein übersah Intels abweichende State-Bereinigung.
Künftig gehört die identische Ein-Sample-Automation auf Intel/Windows in die
obligatorische CI-Matrix; außerdem wird bei AU die tatsächlich installierte,
signierte Kopie samt Registry-Eintrag vor dem Validatortest geprüft.

## Abschlussnachtrag — 2026-12-31

Der gezielte macOS-Lauf 52968666937 ist erfolgreich: Universal-Build, zehn
Suiten, Prüfung der installierten AU, AU VALIDATION SUCCEEDED und Pluginval
Stufe 5 SUCCESS. Windows war am gleichen unveränderten DSP-Quellstand bereits
erfolgreich; alle drei Sanitizer-Jobs ebenfalls. Der neue Installations-/Registry-
Ablauf behebt das beobachtete Discovery-Fehlerbild; ob vorher Signaturzeitpunkt
oder Cache ausschlaggebend war, ist damit nicht isoliert bewiesen. Vollständige
Ausgaben und vorheriger Fehler bleiben erhalten.

Alle fünf CI-ZIP-Pakete unabhängig heruntergeladen: CRC und Pfadsicherheit
bestanden, reale Binärversion überall 1.42.0; Windows-PE x86_64 samt numerischer
FILEVERSION/ProductVersion 1.42.0.0, macOS arm64/x86_64 und alle extrahierten
Signaturen gültig. SHA-256-Liste und Paketprüfer sind beigefügt. Entwicklungs-
Downloads: [macOS](https://github.com/blubass/FunkyMooseAmp/actions/runs/52968666937/artifacts/18332016703),
[Windows](https://github.com/blubass/FunkyMooseAmp/actions/runs/52966719463/artifacts/18330477660).
Dies sind CI-Artefakte, kein neues veröffentlichtes Release; macOS ist ad hoc
signiert, nicht notarisiert. Latest bleibt nach API-Zurücklesen v1.41.2.

**Anforderungserfüllung:** Alle vereinbarten Auditprioritäten sind umgesetzt
und die Software-/Plattformprüfung bestanden. DAW-/Interface-/Hörabnahme und
die kausale Erklärung der alten 32-Sample-Überlast bleiben ausdrücklich offen.
**Codequalität:** Eigentum, begrenzte Übergaben, Wiederanlauf nach Fehlern,
Kompatibilitätsmodus und architekturabhängiges Filterverhalten wurden gesondert
geprüft; Testerfolg wird nicht als Beweis aller denkbaren Nebenläufigkeiten oder
Hardwarebedingungen gewertet.

Vor dem Abschluss werden Quellstand und Belege als überprüfbarer PR #4 gepusht.
Die abschließende unabhängige HTTPS-GitHub-Kopie vergleicht vollständige Bäume,
jeden Blob/Inhalt und SHA-256 für Main, Audit und Implementierungsbranch mit den
lokalen Gegenstücken. Die Quittung liegt zur Vermeidung einer Selbstreferenz
neben dem Repository unter `FunkyMooseAmp-reconciliation-2026-12-31-dsp-improvements.json`.
Main und das bestehende Release-Tag werden zusätzlich gegen die bekannten
Referenzen geprüft. Die vorherige Abgleichsquittung bleibt unverändert. Separate
interne/andere Rechner-Logbücher bleiben nicht identifiziert und UNGEPRÜFT;
keine Aussage vollständiger globaler Spiegelübereinstimmung. Historische und
branch-eigene Einträge bleiben erhalten.
