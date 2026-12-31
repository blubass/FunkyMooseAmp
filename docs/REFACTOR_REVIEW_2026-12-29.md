# Verbesserungen nach Release 1.41.2 — 2026-12-29

Geprüfter Stand: `e0e032d4405260f51c036d50efdb395f7f414121`.
Code-Review, gezielte Messproben mit JUCE 8.0.10 und aktuelle Primärquellen;
keine Änderung an Produktionscode, installierten Plugins, Cubase oder Release.
Die Untersuchung findet auf `codex/post-release-audit-1.41.2` statt.

## Ergebnis und Reihenfolge

Die größten nächsten Schritte liegen bei Echtzeitsicherheit, wirksamen Reglern
und reproduzierbarem Klang bei Automation. Ein größeres Amp-Modell ist erst
danach sinnvoll. Vorhandene feste DI-/Bypass-Latenz und die auf Stop aufgeschobene
Modusumschaltung sollten dabei erhalten bleiben.

| Priorität | Befund | Nächster Schritt |
| --- | --- | --- |
| P1 | IR-Wechsel greift vom UI auf laufenden DSP zu | IR-Verwaltung im Prozessor, kontrollierte Übergabe an Audiothread |
| P1 | MIDI kann Systemnachrichten posten und lange Nachrichten kopieren | Nachrichten vor dem Kopieren filtern; DSP-Steuerung vom UI/Host-Feedback trennen |
| P1 | Globales Auto-Gain ist wirkungslos | Definierten, geglätteten Pegelabgleich mit Legacy-Verhalten implementieren |
| P1 | EQ-Automation hängt von Host-Blockgrenzen ab | Einheitliche Sample-/Control-Rate für Parameter und Filterupdates |
| P2 | Letzte Sättigung erzeugt ungefilterte Alias-Komponenten | ADAA/gezieltes Oversampling gegen Referenz und Hörtests vergleichen |
| P2 | Tuner rechnet quadratisch auf dem UI-Thread | Decimierte Analyse auf Worker, UI liest nur Ergebnisse |
| P2 | Octaver-Off spart kaum Analyse-/Synthesearbeit | Warmes Tracking erhalten, teure Stimmen nach Ausblendung schlafen lassen |
| P2 | Framework und CI-Absicherung sind veraltet/unvollständig | JUCE-8-Wartungsstand prüfen; CTest und Sanitizer als echte CI-Jobs |

P1 bezeichnet hier einen vor dem nächsten Funktionsausbau zu bearbeitenden
Fehler oder ein konkretes Risiko, keine Behauptung über bereits reproduzierte
Abstürze oder die historische Cubase-Überlast.

## Konkrete Befunde

### 1. IR-Verwaltung und Thread-Grenzen

[Editor:1598](../Source/PluginEditor.cpp#L1598) ruft `CabSim::loadCustomIr()`
direkt aus dem Dateidialog auf. [CabSim:17](../Source/dsp/CabSim.h#L17) enthält
einen gewöhnlichen, vom Audiothread gelesenen booleschen Ladezustand. Beim
Presetwechsel wird zusätzlich `convolver.reset()` außerhalb des Audiothreads
aufgerufen ([Prozessor:811](../Source/PluginProcessor.cpp#L811)). Das ist keine
synchronisierte Übergabe. Die aktuelle JUCE-Dokumentation verlangt, dass Aufrufe
am selben Convolution-Objekt nicht nebenläufig mit `process()` erfolgen.
[JUCE Convolution](https://docs.juce.com/master/classjuce_1_1dsp_1_1Convolution.html).

Die neue Probe meldet für eine existierende Datei mit bewusst ungültigem
WAV-Inhalt `accepted=1`, `loaded_flag=1`: bisher wird nur Dateiexistenz geprüft,
nicht erfolgreiches Decodieren. Ein Absturz wurde nicht provoziert; ein
ThreadSanitizer-Lauf fand nicht statt.

Empfehlung: Datei auf einem Worker decodieren und Größe/Format begrenzen,
fertige IR über eine begrenzte Queue an den Audiothread übergeben und dort den
dokumentierten wait-free Ladeweg benutzen. Alte Daten außerhalb des Audiothreads
freigeben; Presets, Session-State und Dateidialog verwenden dieselbe Schnittstelle.
UI-Zustände zwischen Laden, Bereit und Fehler unterscheiden. Die letzte gültige IR
bei einem Fehler erhalten; Profile und IR-/Bypass-Wechsel weich überblenden.

### 2. MIDI ist noch nicht durchgehend echtzeitsicher

[Prozessor:408](../Source/PluginProcessor.cpp#L408) erzeugt für jede Nachricht
zunächst eine besitzende `MidiMessage`. In der geprüften JUCE-Version führt das
bei hinreichend langen SysEx-Daten über `allocateSpace()` zu `malloc`/`free`,
obwohl der Amp diese Nachricht anschließend ignoriert. Belegt durch den lokalen
JUCE-8.0.10-Quellpfad `juce_MidiBuffer.h`/`juce_MidiMessage.cpp:349`; keine neue
Laufzeit-Allokationsmessung des vollständigen Prozessors.

[MIDI-Learn:435](../Source/PluginProcessor.cpp#L435) und
[Parameterqueue:1787](../Source/PluginProcessor.cpp#L1787) rufen außerdem
`triggerAsyncUpdate()` aus dem Audiopfad auf. JUCE beschreibt dieses Posten in die
Systemqueue ausdrücklich als potenziell blockierend.
[AsyncUpdater-Dokumentation](https://docs.juce.com/master/classjuce_1_1AsyncUpdater.html).

Die heutigen gemappten CC-Werte werden erst im Message-Thread an die Parameter
übergeben. Ihre Wirkung hängt damit auch von UI-Auslastung ab; Samplepositionen
der MIDI-Ereignisse werden nicht für eine samplegenaue Steuerung benutzt.

Empfehlung: Status/Größe direkt aus `MidiMessageMetadata` prüfen, irrelevante Daten
ohne Besitzkopie überspringen, unterstützte Ereignisse zeitlich geordnet im DSP
anwenden. Host-Benachrichtigung und Mapping-Speicherung getrennt über eine begrenzte
Queue bzw. den vorhandenen UI-Timer abholen. Das öffentliche APVTS nicht einfach
durch direkte, inkonsistente Schreibzugriffe umgehen.

### 3. Globales Auto-Gain tut nichts

[OutputModule:61](../Source/dsp/OutputModule.h#L61) speichert `autoGainEnabled`;
`autoGainComp` wird initialisiert/zurückgesetzt, aber im Signalweg nicht benutzt.
Die separate EQ-Kompensation im Amp sowie Compressor-Auto-Makeup sind davon zu
unterscheiden.

Frische Probe: identischer 48-kHz-Eingang, Thickness 1,3, eine Sekunde durch
`OutputModule::process()` und `processMaster()`; Auto-Gain EIN/AUS ergibt eine
maximale Sample-Differenz von **0** bei geprüftem, endlichem Nichtnull-Signal.

Empfehlung: zunächst festlegen, welche Pegeländerungen ausgeglichen werden sollen.
Ein begrenzter, langsamer Pegelabgleich darf weder Stille hochziehen noch den
Punch durch schnelle Gegenregelung entfernen. Alte Sessions und die vielen
Presets mit bisher wirkungslosem `autoGain=true` benötigen eine ausdrücklich
versionierte Kompatibilitätsstrategie; nicht stillschweigend ihre Pegel ändern.

### 4. EQ-Glättung ist blockabhängig

[AmpToneModule:158](../Source/dsp/AmpToneModule.h#L158) springt mit `skip(n)` an
das Ende der Parameterrampe und wendet die daraus abgeleiteten Filterkoeffizienten
auf den gesamten Block an. Eine vorhandene Zeitrampe allein beseitigt diese
Blockquantisierung nicht. Mojo-/Crossover-Werte werden ebenfalls sprunghaft
blockweise gesetzt; Cab-Profil und Low-Cut haben keine eigene Übergangsblende.

Frische Probe durch den tatsächlichen 4x-oversampleten `AmpBlock`: gleicher
55/131-Hz-Testeingang, gleiche +12-dB-Bassänderung bei Sample 6144, Verarbeitung
mit 32 bzw. 512 Samples. Danach beträgt der maximale Unterschied **0,028352**,
der RMS-Unterschied **0,00308436**. Das belegt unterschiedliche automatisierte
Verläufe, keinen universellen hörbaren Knackser.

Empfehlung: feste kleine Control-Intervalle unabhängig vom Hostblock, geglättete
Parameter und stabile Filterupdates. Tests vergleichen dieselbe zeitlich definierte
Automation mit unterschiedlichen Blockpartitionen. Bei Topologiewechseln beide
Zustände kontrolliert überblenden; Koeffizienten nicht ungeprüft interpolieren.

### 5. Alias-Unterdrückung muss die letzte Stufe einschließen

Amp, Mojo und Live-Octaver besitzen Oversampling. Die Sättigung
`v / (1 + abs(v))` in [OutputModule:132](../Source/dsp/OutputModule.h#L132)
arbeitet jedoch danach bei Basisrate; zusätzlich folgt eine harte Peakbegrenzung.
Damit können nach den oversampleten Stufen neue Alias-Anteile entstehen.

Frische isolierte Stressprobe: 9-kHz-Sinus, 48 kHz, Peak 0,5, Thickness 1.
Am Ausgang des Output-Charakterblocks erscheint eine gefaltete 3-kHz-Komponente
mit Amplitude **0,00471646 / −46,53 dBFS**. Kein Bass-Hörtest und keine Messung
der gesamten Amp-Kette; die Filter davor können diese Anregung abschwächen.

Empfehlung: diese Stufe zuerst gegen eine hoch abgetastete Referenz messen;
ADAA oder lokales Oversampling als Varianten prüfen. Gemeinsame Oversampling-
Abschnitte von Amp/Mojo sind ein weiterer CPU-Versuch, verändern aber Filterphase
und möglicherweise Klang. Keine kostenlose Latenz-/CPU-Verbesserung versprechen.
Jede Variante braucht DI-Ausrichtung, Transienten-, Alias- und Pegeltests sowie
einen fair abgeglichenen Hörvergleich.

### 6. Tuner und Octaver gezielt optimieren

[Tuner:135](../Source/ui/TunerComponent.h#L135) ruft die direkte quadratische
YIN-Analyse auf dem Message-Thread auf. 8192 Samples ergeben **33.550.336**
Differenzpaare pro Analyse. Frische Release-Probe: Median **48,90 ms**, Maximum
**55,72 ms** über sieben Berechnungen. Der Timer läuft mit 25 Hz, rechnet aber
nur bei einem vollen Fenster; die effektive Analyserate ist daher nicht konstant
25 Hz. Erst decimieren und sinnvoll bandbegrenzen, dann auf einem Worker
analysieren; nur Frequenz/Konfidenz atomar an die Oberfläche geben.

Beim Live-Tracker lag die erste korrekte Konfidenz aus Stille für 30,87/55/164,81 Hz
jeweils bei **76 ms**. Der Frequenzteiler kann schon davor Ton ausgeben. Diese
Anlaufzeit ist ausdrücklich nicht die Plugin-Pufferlatenz von 18 Samples.
Adaptive Fenster und konsistente Konfidenz-/Transientenbehandlung sind sinnvoller
als ein bloß niedriger angezeigter Latenzwert. Dafür fehlen noch autorisierte
echte DI-Spielproben mit Slides, Dead Notes, Low B und verschiedenen Pickups.

[OctEnv:126](../Source/dsp/OctEnvModule.h#L126) erzeugt Stimmen/Analyse auch bei
Octaver-Off. Drei gewöhnliche Thread-Messläufe zeigen bei 64 Samples nahezu
gleiche Mediane: aus **18,58 µs**, ein **18,54 µs** (Median der drei Mediane).
Die Ausreißer schwanken stark; das ist weder ein Echtzeit-Deadline-Benchmark noch
eine Ursache der alten Cubase-Überlast. Warmes Tracking und Delay beibehalten,
aber teure Stimmenerzeugung nach der Ausblendung separat stilllegen und den
Wiedereinstieg am Originalsignal prüfen.

## Weitere Refactorings

- `PluginProcessor.cpp` hat 1946 Zeilen, davon einen großen Block wiederholter
  Factory-Preset-Zuweisungen. Presets als versionierte Datentabellen auslagern;
  getrennte Verantwortlichkeiten für MIDI, Session-Migration, IR und Moduswechsel.
  Parameter-IDs, Reihenfolge und Legacy-Verhalten durch Tests festhalten.
- Die DSP-Objekte und viele interne Zustände sind öffentlich zugänglich. Ein
  kleiner Prozessor-API mit klarer Thread-Zuständigkeit verhindert neue direkte
  Editorzugriffe auf den DSP.
- DSP-Header ziehen über `JuceIncludes.h` auch die komplette GUI-Abhängigkeit ein.
  Das zeigte sich sogar im isolierten Messprogramm am nötigen Graphics-Link.
  Schmale Audio-/DSP-Includes und getrennte UI-Includes reduzieren diese Kopplung
  und erleichtern kleine plattformübergreifende DSP-Testprogramme.
- `getTailLengthSeconds()` meldet immer 0, obwohl Custom IRs und Filter nachklingen
  können. Reale Tail-Metadaten vorhalten und Offline-Bounce/Host-Silence prüfen.
- Der Editor fordert weiter 30-mal pro Sekunde `content.repaint()` an und setzt
  Meterwerte teilweise zweimal pro Tick. Statische Flächen bleiben gecacht;
  zusätzlich nur geänderte Meter/Animationen neu zeichnen und Analyse auslagern.
  Ein kausaler Nachweis für die historische 32-Sample-Überlast fehlt weiterhin.
- Der CPU-HUD misst nur `dspChain.process()`, nicht die komplette Callback-Arbeit.
  Selten abgegriffene, begrenzte Telemetrie für komplette Callback-Zeiten und
  Verteilungen ist für Diagnose hilfreicher als nur ein geglätteter Mittelwert.

## Aktueller Wissensstand und Tests

Am 29.12.2026 liefert die offizielle Release-API **JUCE 9.0.7** vom 07.12.2026
als aktuellstes Release. Für JUCE 8 gibt es **8.0.18-security** vom selben Tag.
Beide enthalten zusätzliche Absicherungen für externe Eingaben. Zunächst den
gepflegten 8er-Stand isoliert prüfen; JUCE 9 mit eigener Migrations-/Regressionsmatrix
bewerten. Ein Framework-Update allein verspricht keinen besseren Klang.
[JUCE 8 Wartungsrelease](https://github.com/juce-framework/JUCE/releases/tag/8.0.18-security),
[JUCE 9 Release](https://github.com/juce-framework/JUCE/releases/tag/9.0.7).

Die aktuelle CI konfiguriert `FUNKY_BUILD_TESTS` nicht; der Default ist OFF.
Pluginval ist wertvoll, ersetzt aber unsere DSP-/GUI-/Zustandstests nicht.
Zuerst die vorhandenen sechs Suiten in CI aktivieren, dann genau die hier
gefundenen fehlenden Fälle abdecken: IR-Wechsel während Verarbeitung, fehlerhafte
IRs, MIDI/SysEx unter UI-Last, EQ-Partitionierung und tatsächliche Auto-Gain-Wirkung.

LLVMs aktueller RealtimeSanitizer kann unter anderem `malloc/free` und blockierende
Bibliotheksaufrufe in markierten Echtzeitfunktionen erkennen. Mit der Function
Effect Analysis ergänzt er die bisherige Zählung nur von C++-`new`. Auf der
vorhandenen Apple-Clang-Toolchain ist `-fsanitize=realtime` **nicht unterstützt**
(tatsächlich geprüft, Exit 1); dafür einen passenden separaten LLVM-CI-Compiler
vorsehen. ASan/UBSan und gezielte ThreadSanitizer-Tests ergänzen dies.
[LLVM RTSan](https://clang.llvm.org/docs/RealtimeSanitizer.html).

Für spätere Klangforschung sind antialiasende dynamische Modelle interessant:
DAFx 2025 behandelt effiziente LRU-Modelle mit ADAA. Der Abstract war zugänglich,
das vollständige PDF hier nicht; noch keine Projektvalidierung oder Integration.
Eine DAFx-2026-Demo untersucht stark ausgedünnte WaveNet-Amp-Modelle; ihr gezeigter
iPhone-Echtzeitbetrieb benötigt 256er-Blöcke und ist kein Nachweis für unser
32-Sample-Ziel. Solche Ansätze bleiben getrennte Versuche mit eigenen freigegebenen
Messdaten, klarer Rechenzeitgrenze und hörbarem Vorteil gegenüber unserem Modell.
[DAFx 2025](https://dafx.de/paper-archive/details/ZCW-eJ6Y6-TVr3g8w53JXg),
[DAFx-2026-Demonstration, Volltext](https://arxiv.org/html/2607.10086v1).

## Prüfgrenzen, Abgleich und Reflexion

Alle Messungen sind frische isolierte Release-Modulproben mit JUCE 8.0.10,
arm64, `-O3`, ohne Fast-Math oder Audiogerät. Der erste Probe-Link scheiterte
an fehlendem `juce_graphics`; das temporäre Ziel wurde korrigiert und erfolgreich
gebaut. Vorherige `/private/tmp`-Testbinaries waren nicht mehr vorhanden. Der
historische vollständige Plugin-Build/CTest/Pluginval wird nicht als neu ausgeführt
ausgegeben. Es gab keinen neuen Cubase-, Race-Sanitizer- oder echten Bass-Hörtest.
Probe-Exit 0 bedeutet erfolgreiche Messausführung, keine Behebung der Befunde.

Vorab wurden 285 bekannte lokale/GitHub-Pfade und 204 komplette Dokumentations-/
Logbuch-/Nachweisinhalte erneut gelesen bzw. anhand Git-Blob und SHA-256 abgeglichen.
Ein einzelner transienter Dateiabruffehler war beim vollständigen Wiederholen
nicht mehr vorhanden. Separate interne/andere Rechner-Logbücher bleiben unbekannt
und UNVERIFIED. Der Review-Branch ergänzt die Historie; main und der Release-Tag
behalten ihren bisherigen Stand. Der abschließende Branch-Abgleich wird nach dem
Push im benachbarten Audit-Reconciliation-Receipt festgehalten.

Anforderungsreview: konkrete Verbesserungen und Reihenfolge aus aktuellen Quellen
und realem Code abgeleitet; zentrale Funktions-/Automationsbefunde reproduziert.
Keine unbestätigte Reparatur und keine Änderung bestehender Sessions.

Qualitätsreview: Messquellen und Kommandos liegen getrennt vom Produktionscode;
CPU-Messungen und synthetische Alias-/Trackingproben werden nicht als DAW- oder
Klangfreigabe interpretiert. Reproduktionsquellen enthalten die tatsächlichen
Workspace-Pfade; zum Ausführen auf einem anderen Rechner müssen diese angepasst
und JUCE 8.0.10 im Probeverzeichnis bereitgestellt werden.

Was hätte ich besser machen können? Die bisherigen Prüfungen kontrollieren viele
technische Eigenschaften, aber nicht die Wirkung jedes sichtbaren Reglers. Für
neue Funktionen zuerst eine messbare Verhaltensanforderung formulieren und dieselbe
Automation bei mehreren Blockpartitionen prüfen; so fällt ein wirkungsloser
Schalter oder blockabhängiger Klang früher auf.

Nachweise: [Messungen und Quellstände](verification/2026-12-29-post-release-audit/).
