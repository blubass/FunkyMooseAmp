# Cubase: gespeicherte Aufnahmeläufe und wiederhergestellte 128 Samples

Basis: `de7c9e7c265eaabe4eb143dc7fc99ab0726ff397`, unveränderter JUCE-8.0.10-
Produktionsbuild. Die vollständige Cubase-Abnahme bleibt offen.

## Beobachteter Fortschritt

Das separate Testprojekt wurde zuerst gespeichert und die Datei unabhängig
gelesen: `/private/tmp/fm-cubase-check/Ohne Titel.cpr`. Weitere Speicherpunkte
folgten nach Aufbau und Aufnahmeläufen. Letzter unabhängig gelesener Speicherstand:
219.698 Bytes, SHA-256 im [Dateibefund](verification/2026-12-28-cubase-monitoring/recording-file-inspection.json).
Spätere Modus-/Tastaturänderungen sind darin nicht als gespeichert bestätigt.

Cubase Pro 16.0.10.208 arm64, 48 kHz, integrierter CoreAudio-Treiber 5.3.0.2.
Der bisherige TestGenerator (50 Hz, −18 dB, Input Gain OFF) blieb die Quelle.
Die Amp-Spur blieb überwacht, Stereo Out auf −∞; Systemlautstärke unverändert.

| Lauf | Puffer im Treiberdialog bestätigt | Gespeicherter Eingang | Anzeige im Performance-Monitor |
| --- | ---: | --- | --- |
| 1 | 32 Samples | `_01.wav`, 35,4635625 s | Rote Überlastanzeige ging nach Reset erneut an |
| 2 | 64 Samples | `_02.wav`, 20,5198542 s | Überlastanzeige an beobachteten Punkten dunkel |

In beiden Fällen zeigte die geöffnete Aussetzerliste „Keine Audio-Aussetzer
erkannt“. Ihre vollständige Erfassungsdauer und -konfiguration wurden nicht
unabhängig validiert. Deshalb weder die leere Liste noch die wenigen
Last-Schnappschüsse als allgemeine Aussetzerfreiheit werten. Ursache der roten
32-Sample-Anzeige ist ungeklärt; noch kein reproduzierter FunkyMoose-DSP-Defekt.

Die WAVs wurden als PCM24/Mono/48 kHz unabhängig gelesen. Ihr Inneres enthält
den erwarteten 50-Hz-Sinus, Amplitude 0,12589255 (−18 dBFS), maximale Abweichung
vom angepassten Sinus etwa 6,55e−8. Das sind **Eingangsaufnahmen vor dem Amp**:
Sie belegen nicht die Kontinuität oder das Timing des bearbeiteten Monitorwegs.
Eine weitere abgeschlossene Eingangsdatei `_03.wav` hat 17,6790208 s; ein späterer
Versuch `_04.wav` blieb beim Dateizugriff leer und zählt nicht als Aufnahmebeleg.

Anschließend wurde der Treiberdialog nochmals mit **64** gelesen und **128**
ausgewählt; Accessibility gab ausdrücklich `Einblendmenü 128` zurück. Danach
wurde die Puffergröße nicht mehr geändert. Unabhängiges Wiederöffnen nach dem
letzten Steuerungsausfall bleibt offen.

## Modus, DI und Bypass: konkrete Grenzen

Ein temporärer, vorher unbelegter Kurzbefehl **Control+Option+Umschalt+E** für
`Bearbeiten / Kanaleinstellungen bearbeiten` öffnete den Kanal. Darüber wurde
der Amp-Editor erreichbar. Er zeigte `LIVE 0.38 ms`; eine Studio-Anforderung
führte zu `STUDIO (pending)`. Der Transportstatus zum Anforderungszeitpunkt
wurde nicht unabhängig eindeutig als Aufnahme bestätigt. Das ist kein bestandener
Aufnahme-Deferral-Test und keine gemessene Cubase-PDC-Umschaltung. Rückkehr zu
angewandtem Live/Studio nach eindeutigem Stop ist noch ungeprüft.

Die Mono-Gruppe `FM Print` wurde hinzugefügt. Das Routing der Amp-Spur blieb
jedoch sichtbar auf Stereo Out; der Gruppen-Print wurde nicht fertig verbunden.
Deshalb sind DI 0/50/100 %, interne/Host-Bypasses, samplegenaue Phasenlage und
Übergänge in Cubase weiterhin offen. Frühere REAPER-/Prozessortests ersetzen
diese Cubase-Prüfung nicht. Keine spekulative Änderung am Produktions-DSP.

## Steuerungsblocker und aufzuräumender Zustand

Koordinatenklicks in Projekt/MixConsole scheiterten mit
`Computer Use server error -10005: noWindowsAvailable`, während native Menüs,
einige Dialoge und zeitweise Tastaturbefehle funktionierten. Routing-Popups ließen
sich nicht zuverlässig übernehmen. Später liefen AX-Zugriff und erneutes
`getApp` in `js execution timed out; kernel reset`. App-Inventar nannte Cubase
weiterhin laufend; daraus folgt weder ein bestätigter App-Absturz noch eine
Diagnose des Audiozustands. Native GUI wurde nicht mit fremden UI-Skripten umgangen.

Noch nötig bei wieder erreichbarer Oberfläche:

1. Transport ausdrücklich stoppen, angewandten Live-Modus kontrollieren und speichern.
2. Den temporären Kanal-Kurzbefehl entfernen; der Befehl war vorher unbelegt.
   Entfernung wurde vor dem Verbindungsfehler nicht erreicht.
3. 128 Samples im erneut geöffneten Treiberdialog kontrollieren. Zuletzt bestätigt: 128.
4. Vor längeren Läufen zuerst einen kurzen Post-Amp-Gruppenprint erfolgreich
   aufnehmen und dessen Signal prüfen. Erst dann DI/Bypass/PDC bei 32/64 testen.
5. 32-Sample-Überlast mit Kontrollkette ohne FunkyMoose und kurzen passenden
   Print-Aufnahmen vergleichen; erst bei reproduzierbarer Zuordnung reparieren.

Die Benutzer-VST3-Testinstallation bleibt bestehen; keine alte Installation
wurde ersetzt. Keine vorhandene Musiksession verändert. Alle historischen
Prüfberichte bleiben erhalten. Separate interne/andere Maschinen betreffende
Logbücher bleiben unbekannt bzw. ungeprüft.
