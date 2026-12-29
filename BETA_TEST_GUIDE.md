# 🦌 Funky Moose Bass Strategy - Beta Test Guide

Willkommen zur Beta-Phase von **Funky Moose Bass Strategy**! Vielen Dank, dass du uns hilfst, den ultimativen Bass-Sound zu perfektionieren.

## 🎛 Übersicht der Module

### 1. Pre-Stage & Smart Gate
*   **AUTO GATE:** Ein intelligentes Noisegate, das Rauschen in Spielpausen eliminiert. Hält deinen Sound sauber, auch wenn der Gitarrist neben dir mal wieder sein Volume-Poti nicht findet.
*   **TUNER:** Ein hochpräziser chromatischer Tuner. Klicke auf den "TUNER" Button beim Input-Meter. Zeigt dir gnadenlos die Wahrheit, aber du kannst es ja immer noch auf die Luftfeuchtigkeit schieben.

### 2. Compressor (The Glue)
*   **PUNCH:** Verleiht dem Einschwingverhalten mehr Definition – perfekt für Slap-Bass oder aggressive Picks.
*   **AUTO GAIN:** Gleicht Lautstärkeverluste durch die Kompression automatisch aus.
*   **RATIO:** Wähle zwischen 4:1 (soft) bis 20:1 (Limiting).

### 3. Amp & Tone (The Soul)
*   **TUBE SAT:** Aktiviert eine Röhrensättigung für harmonische Obertöne. Vorsicht: Kann dazu führen, dass du dich plötzlich wie eine Legende fühlst. 
*   **SLAP 8k:** Ein spezieller EQ-Boost bei 8kHz. Macht deinen Slap-Sound so knackig, dass sogar der Drummer kurz aufschaut.
*   **LOW CUT:** Schneidet störendes Rumpeln unter 40Hz ab. Deine Boxen (und dein Mischer) werden es dir danken.
*   **AUTO GAIN:** Hält die Lautstärke konstant, egal wie viel Gain du am Amp einstellst.

### 4. FX-Sektion (The Character)
*   **OCTAVER:** Von klassischem Sub-Bass (Oct 1) bis zu synthi-artigen Sounds (Oct 2). Verfolge deine Noten bis in den Keller – tiefer als die Witze des Bassisten von der Vorband.
*   **ENVELOPE FILTER:** Der klassische "Quack". Verwandelt deinen Bass in einen funky sprechenden Elch.
*   **PHASER & CHORUS:** Für räumliche Tiefe und Bewegung im Sound. Der Chorus hat einen **XOVER**-Regler: Frequenzen darunter bleiben trocken/stabil, darüber arbeitet der Chorus.
*   **PARALLEL MODE:** Mischt die Effekte parallel zum Dry-Signal, um das Bass-Fundament nie zu verlieren.

### 5. Master Sektion
*   **CABINET:** Eine Auswahl aus 4 handverlesenen Box-Simulationen. Die anderen 20 waren uns einfach zu schwer zum Schleppen.
*   **MONO MAKER:** Sorgt dafür, dass tiefe Frequenzen immer in der Mitte bleiben. Denn dort gehört der Bass hin – direkt ins Gesicht.
*   **MIX (Dry/Wet):** Regle das Verhältnis zwischen unverarbeitetem und prozessiertem Signal.

---

## 🛠 Installation (macOS)

In der DMG findest du Verknüpfungen zu deinen Plugin-Ordnern.
1.  Ziehe die Datei `Funky Moose Amp.component` in den Ordner **Components**.
2.  Ziehe die Datei `Funky Moose Amp.vst3` in den Ordner **VST3**.
3.  Die Standalone-App kannst du einfach in deinen **Programme** (Applications) Ordner ziehen.

## Cubase: Aufnahme-Monitoring und Live/Studio

Wenn der Amp beim Scharfschalten deaktiviert wird, prüfe **Verzögerungsausgleich
einschränken (CDC)**. Im Testprojekt musste CDC ausgeschaltet werden, damit der
Insert beim Monitoring aktiv bleibt. Alternativ die zugehörige Aufnahmeschwelle
prüfen; die lokale Schwelle wurde im Test nicht geändert. Kontrolliere den
aktiven Insert und den bearbeiteten Pegel vor dem Vergleich mit DI oder Bypass.

Live/Studio zwischen den Performances bei gestopptem Transport umschalten.
Während Wiedergabe oder Aufnahme bleibt die Auswahl als „pending“ vorgemerkt;
Stop übernimmt sie und startet die Verzögerungspfade kurz neu. Live zeigt bei48kHz
0,38ms Plugin-Latenz, Studio21,58ms; Interface- und Host-Latenz kommen hinzu.
Ein lückenloser Moduswechsel ist nicht zugesichert.32 Samples sind mit dieser
Messreihe noch nicht als dauerhaft zuverlässig freigegeben; nach Tests128 wählen.
Die [Cubase-Prüfung vom29.12.2026](docs/CUBASE_TRANSITIONS_2026-12-29.md) enthält
Messwerte und Grenzen der bisherigen Tests.

## 📝 Feedback
Bitte achte besonders auf:
- Das Tracking des Octavers bei tiefen Saiten (B-Saite).
- Die Lesbarkeit des Tuners bei schlechtem Licht.
- Das Verhalten des Smart Gates bei sehr leisem Spiel.
- Windows VST3 in Reaper/Waveform: UI größer ziehen, schließen und wieder öffnen. Die Größe sollte erhalten bleiben.
- Chorus XOVER: Bei aktivem Chorus sollte der Low-End-Bereich stabil bleiben. Gute Startwerte sind 180-250 Hz.

Viel Spaß beim Testen!
**Funky Moose Audio Team**
