## Funky Moose Amp 1.43.0

Neuer Look, direkter Cabinet-Zugriff und ein Phasenabgleich für den DI-Blend.

### Neuerungen

- **Plastische Metalloberfläche:** gewölbte Regler, gefräste Kanten, Studiolicht-Reflexe und gecachte Schatten. Alle 18 Skins bleiben verfügbar.
- **Cabinet direkt auswählen:** OFF, 4x10, 1x15 oder CUSTOM IR. LOAD IR öffnet separat die Dateiauswahl.
- **PHASE:** gleicht die Bassphase des zugemischten DI-Signals an die eingebauten Amp-/Cabinet-Pfade an. 0% Amp bleibt rohe DI; 100% bleibt der Amp-Ausgang. Keine zusätzliche Pufferlatenz.
- **Kompatibilität:** neue Instanzen starten mit PHASE ON. Alte Sessions und Presets behalten PHASE OFF, bis du es aktivierst. SOUND: ORIGINAL bleibt unangeglichen.
- **Live/Studio:** schnelle Live-Verarbeitung; während Wiedergabe/Aufnahme angeforderte Moduswechsel werden erst nach Stop übernommen.

### Downloads

| Paket | Format |
|---|---|
| FunkyMooseAmp-macOS-VST3.zip | macOS VST3, Apple Silicon + Intel |
| FunkyMooseAmp-macOS-AU.zip | macOS Audio Unit, Apple Silicon + Intel |
| FunkyMooseAmp-macOS-Standalone.zip | macOS App, Apple Silicon + Intel |
| FunkyMooseAmp-Windows-VST3.zip | Windows VST3, x64 |
| FunkyMooseAmp-Windows-Standalone.zip | Windows App, x64 |

SHA256SUMS.txt enthält die Prüfsummen aller fünf ZIP-Pakete.

### Installation

macOS: VST3 nach `~/Library/Audio/Plug-Ins/VST3/`, AU nach `~/Library/Audio/Plug-Ins/Components/`, App nach `/Applications/` kopieren. Windows: VST3 nach `C:\Program Files\Common Files\VST3\`, Standalone in einen Ordner deiner Wahl entpacken.

### Grenzen und Signierung

- Die Phasenkorrektur ist nicht universell für beliebige Custom-IRs oder Modulation. Im erweiterten Offline-Sweep bleibt nahe 10% Amp bis zu 1,49 dB Pegelverlust. Beim getesteten 50%-Blend/50 Hz liegt der Verlust mit PHASE bei rund 0,073 dB statt rund 20,9 dB ohne PHASE.
- Cubase-Tests mit Messsignal bei 32/64 Samples ergänzen die Regressionen. Die frühere 32-Sample-Überlast wurde zuletzt nicht reproduziert; ihre eindeutige Ursache bleibt offen. Ein Spiel-/Hörtest mit echtem Bass und Hardware-Roundtrip-Messungen sind eigenständige Prüfungen.
- macOS-Pakete sind **ad-hoc signiert**, nicht mit Apple Developer ID signiert oder notarisiert.

### Release-Prüfung

Frischer Tag-Build: macOS 12/12 und Windows 11/11 Tests, VST3-pluginval Stufe 5 auf beiden Plattformen und macOS-AU-Validierung bestanden. ASan/UBSan, TSan und RTSan bestanden auf dem finalen PR-Stand. Alle ZIPs vor Veröffentlichung auf CRC, echte Binärversion und Architektur geprüft.
