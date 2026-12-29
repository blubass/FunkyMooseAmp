# Cubase: Lock-Konflikt bei der Modus-Latenzmeldung

Basis: `f2e1a61312d6cd5df8f6f357abde80098b8bf00b`, JUCE 8.0.10.
Der Moduswechsel erhielt einen gezielten Fix. Die gesamte Cubase-Abnahme ist
weiterhin offen; insbesondere erklärt dieser Befund nicht automatisch die
frühere rote Überlastanzeige bei 32 Samples.

## Fehlerbefund und gezielte Reparatur

Der App-Zugriff auf die alte Cubase-Testinstanz lief erneut in einen Timeout.
Zwei unabhängige Nur-Lese-Samples zeigten denselben Zustand:

- Hauptthread: JUCE Timer → `applyPendingProcessingMode()` →
  `AudioProcessor::setLatencySamples()` → Cubase → Semaphore-Warten.
- BAIOS-Audiothread: JUCE VST3 `processAudio<float>()` → Callback-Lock →
  `__psynch_mutexwait`.

Der Processor hielt den Callback-Lock über die synchrone Hostbenachrichtigung
hinweg. JUCE 8.0.10 meldet die Latenz synchron über AudioProcessorListener;
der VST3-Wrapper leitet sie als Host-Neustartmeldung weiter. Ein Host, der dabei
auf seine Audioverarbeitung wartet, kann den Callback nicht abschließen, solange
unser Nachrichtenthread den dafür nötigen Lock hält. Source und beide Samples
stützen diese Lock-Inversion. Die vollständigen Maschinen-Stacks bleiben lokal;
Aufgaben-Auszüge und SHA-256 der Quellen liegen im Nachweisverzeichnis.

`applyPendingProcessingMode()` schützt weiterhin Octaver-, DI- und Bypass-
Neuinitialisierung mit demselben Callback-Lock. Der vorbereitete Modus und seine
Millisekundenanzeige werden dabei veröffentlicht und der vorherige Suspend-Zustand
wiederhergestellt. **Danach wird der Lock freigegeben, erst dann wird
`setLatencySamples()` aufgerufen.** Kein zusätzlicher Lock, Thread, Timer oder
Hostaufruf wurde im Audiocallback eingeführt. DSP-Rechenweg und Latenzwerte
18/1.036 Samples bleiben unverändert.

## Regression und Build

Ein synchroner Test-Hostlistener prüft bei beiden Moduswechseln, ob ein anderer
Thread den Callback-Lock betreten kann und ob vorbereiteter Modus und gemeldete
Latenz zusammenpassen. Das Kreuzthread-TryEnter verhindert einen Test-Hänger;
ein rekursiver Locktest auf demselben Thread hätte den Fehler übersehen.

| Prüfung | Ergebnis |
| --- | --- |
| Neuer Test gegen alten Processor | 2 gezielte Assertions fehlgeschlagen, Exit 1 |
| Derselbe Test nach Fix | alle Assertions bestanden, Exit 0 |
| JUCE-8.0.10-Release-Build aller macOS-Targets | Exit 0 |
| Aktuelles CTest | 5/5 bestanden, Exit 0 |
| VST3 pluginval 1.0.4, Level 5, ohne GUI, Seed `0x384f10` | SUCCESS, Exit 0 |
| Signaturprüfung gebauter und installierter Test-VST3 | Exit 0 |

Runtime-Tests betreffen arm64; Intel-Laufzeit bleibt ungeprüft. Die kleinen
funktionalen Listenerproben ersetzen keinen vollständigen Cubase-Graph-Test und
keine Echtzeitmessung. [Vollständige Nachweise](verification/2026-12-28-cubase-host-lock/).

## Wiederherstellung und tatsächlich beobachtetes Cubase-Verhalten

Vor Beenden der blockierten, von uns gestarteten Testinstanz wurden ihr separates
Projekt und alle Testdateien nach
`/private/tmp/fm-cubase-recovery-before-host-lock-fix` kopiert und jede Datei
unabhängig per SHA-256 verglichen. Anschließend wurde nur diese Instanz beendet.
Der bisher von uns installierte Benutzer-VST3 wurde gegen seinen alten
Installationsbeleg geprüft, als Bundle gesichert und durch den neuen Build ersetzt;
Quell-/Zielbytes und Signatur wurden geprüft. Keine fremde Installation ersetzt.

Cubase wartete beim Neustart in einem modalen Startdialog. Uwe bestätigte den
normalen Start; danach war der Editor erreichbar. Über das Transportmenü wurde
ausdrücklich Stop ausgeführt. Der Editor wechselte ohne beobachteten Stillstand:
**LIVE 0.38 ms → STUDIO 21.58 ms → LIVE 0.38 ms**. Das belegt diese zwei
gestoppten UI-Wechsel, nicht samplegenau gemessene Host-PDC oder Aufnahme-Deferral.

Das wiederhergestellte Projekt wurde als
`/private/tmp/fm-cubase-check/Ohne Titel-01.cpr` gespeichert; das ursprüngliche
`Ohne Titel.cpr` bleibt erhalten. Der frühere temporäre Kanal-Kurzbefehl war nach
der Wiederherstellung im Tastaturdialog unbelegt. Der Treiberdialog wurde erneut
geöffnet und **128 Samples** unabhängig zurückgelesen. Danach kein Pufferwechsel.

## Noch offene Anforderungen

Klicks in Projekt/MixConsole und wiederhergestellte Kanalfenster scheitern weiter
mit `noWindowsAvailable`, während native Menüs, Einstellungen und Plugin-AX-Regler
teilweise funktionieren. Ein zusätzlicher Versuch, die macOS-Fensterübersicht
zu lesen, blieb trotz kurzer angeforderter Tool-Frist lange hängen und endete
mit `unknown or expired node_repl continuation`. Das ist ein eigener Toolblocker;
aus ihm folgt kein neuer DSP-Defekt. Kein Umgehen über fremde UI-Skripte.

Uwe stellte den Post-Amp-Signalweg manuell her: Amp-Ausgang → vorhandene
Mono-Gruppe FM Print → neue Mono-Spur FM Capture. Deren Eingang FM Print,
Monitor aus und Aufnahmebereitschaft an wurden im Kanalzug zurückgelesen;
der Amp-Monitor wurde für den weiteren Lauf eingeschaltet. Der Stereo-Out-Fader
bleibt −∞, die Systemlautstärke unverändert.

**Erster Post-Amp-Print gesichert:** `FM Capture_01.wav`, 18,3950208 Sekunden,
Mono PCM24/48 kHz, nicht stumm. Spektrale Komponenten bei 50/150/250 Hz und
verringerter Pegel unterscheiden ihn vom reinen Eingangston. Hash und Messwerte
im Nachweisverzeichnis; eine zurückgelesene Kopie liegt im Testordner. Die aktuelle
Cubase-Audioablage ist `Music/Cubase Songs/Try/Audio`, während die CPR im temporären
Testordner gespeichert ist. Das ursprüngliche Projekt wurde nicht überschrieben.

Für einen durchgehenden Referenzlauf wurden Amp-/Master-Autogain, Kompressor,
Gate und MonoMaker ausgeschaltet, Master auf 0 dB belassen. Aufnahmebereitschaft
und tatsächlich rote Capture-Aufnahme sowie Amp-Monitor wurden visuell bestätigt.
DI 0 und danach Wet 100 wurden per Plugin-AX gesetzt und zurückgelesen. Beim
folgenden 50-%-Aufruf lief die Steuerung erneut in einen Timeout; sein angewandter
Zustand und die vollständige Aufnahme sind noch nicht verifiziert. Ein neues
Nur-Lese-Sample zeigte laufende GUI-Paint-/CoreGraphics-Arbeit, nicht den vorherigen
Latenz-Lock-Wartepfad. Uwe wurde zum Stoppen/Speichern/Schließen des Editors
aufgefordert. Daraus wird kein weiterer DSP-Defekt abgeleitet.

DI-Blend-Assertions, interne/Host-Bypassübergänge und samplegenaue Cubase-PDC
bleiben bis zu vollständigen Referenzen offen. Dasselbe gilt für den 32-Sample-
Vergleich mit vollständig deaktiviertem Plugin. Wrapper-Bypass allein ist keine
CPU-Kontrollkette, da unser Bypass die DSP-Historien weiterlaufen lässt.

## Anforderungs- und Qualitätsreview

Anforderungen: Ein reproduzierter Moduswechsel-Blockierpfad ist gezielt repariert,
mit rot/grünem Regressionstest und anschließendem Cubase-UI-Wechsel überprüft.
Eine vollständige Aufnahme-/DI-/Bypass-Abnahme oder erklärte 32-Sample-Überlast
wird nicht behauptet.

Qualität: Zustandsänderungen bleiben unter dem existierenden Lock; der fremde
synchrone Hostaufruf liegt außerhalb. Keine Änderung der Audioarithmetik oder
Parameter-IDs. Bestehende Numerik-, Allokations-, Timing-, Zustands- und Tracking-
Tests bestehen. Eine gestoppte Modusänderung bleibt eine Neuinitialisierung mit
möglicher kurzer Unterbrechung; keine allgemeine Echtzeit-/Multihost-Garantie.
