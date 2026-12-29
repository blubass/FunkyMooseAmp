## FunkyMoose Amp v1.41.2

Bass Guitar Amp Simulation für macOS und Windows.

### Highlights in v1.41.2
- Bessere Lesbarkeit: größere Beschriftungen, klare ON/OFF-Schalter und Werteanzeigen mit Einheiten.
- Verfeinerter Metalllook mit dezenteren Leuchtringen und einer aufgeräumten Kopfzeile.
- Sechs neue visuelle Genre-Skins: Funk/Soul, Rock, Metal, Jazz/Blues, Dub/Reggae und Electro/Synth.
- Alle zwölf bisherigen Skins bleiben erhalten; die Genre-Auswahl wird mit der Session gespeichert.
- Klangparameter und DSP bleiben unverändert. Bestehende Sessions behalten ihre bisherigen Skins.
- Geprüft mit JUCE 8.0.10: lokaler macOS-Universal-Build mit sechs bestandenen DSP-/GUI-Tests und VST3-pluginval; Windows-Build und VST3-pluginval in GitHub Actions.
- macOS-Pakete: Version 1.41.2, Apple Silicon + Intel und Signaturen unabhängig geprüft. Sie sind ad-hoc signiert und nicht notarisiert.

### Build-Herkunft und Prüfung

Die macOS-Downloads stammen aus dem lokal geprüften Release-Build desselben Quellstands; die Windows-Downloads aus dem erfolgreichen GitHub-Actions-Job. GitHub beendete den macOS-Actions-Job, weil nach mehreren Versuchen kein Hosted Runner zugeteilt werden konnte; die Job-Meldung nennt Kapazitätsengpässe bei macOS-ARM-Runnern. Eine erneute AU-Validierung in CI für 1.41.2 ist deshalb nicht erfolgt. Alle fünf ZIPs wurden auf Integrität, tatsächliche Versionsangaben, Architektur und SHA-256 geprüft; macOS zusätzlich nach dem Entpacken auf gültige Signaturen.

Prüfsummen stehen in `SHA256SUMS.txt`.

### Downloads
| Datei | Beschreibung |
|-------|-------------|
| `FunkyMooseAmp-macOS-VST3.zip` | VST3 für macOS (Universal: Apple Silicon + Intel) |
| `FunkyMooseAmp-macOS-AU.zip` | Audio Unit für Logic, GarageBand etc. |
| `FunkyMooseAmp-macOS-Standalone.zip` | Standalone App für macOS |
| `FunkyMooseAmp-Windows-VST3.zip` | VST3 für Windows |
| `FunkyMooseAmp-Windows-Standalone.zip` | Standalone App für Windows |

### Installation macOS
- **VST3**: Entpacken → nach `/Library/Audio/Plug-Ins/VST3/`
- **AU**: Entpacken → nach `/Library/Audio/Plug-Ins/Components/`
- **Standalone**: Entpacken → nach `/Applications/`
- Beim ersten Start: *Systemeinstellungen → Datenschutz → App erlauben*

### Installation Windows
- **VST3**: Entpacken → nach `C:\Program Files\Common Files\VST3\`
- **Standalone**: Entpacken → an einen Ort deiner Wahl.
- *Hinweis: Die Windows Standalone-Version nutzt dasselbe Elch-Icon wie die macOS-Version.*

---
*Bei Problemen oder Feedback → Issues Tab nutzen* 🎸
