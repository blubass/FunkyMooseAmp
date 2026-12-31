# Funky Moose Amp 1.42.0

IR loading and MIDI control now respect the audio-thread boundary. This release adds REFINED processing while preserving ORIGINAL behavior for earlier sessions.

## Changes

- Validated background loading of mono/stereo WAV/AIFF cabinet IRs, smooth replacement and deferred engine destruction. Invalid replacements retain the last valid IR. IR limits: two seconds, 64 MB.
- Supported MIDI events act at their sample positions; UI/host notifications and mapping persistence are handled separately.
- Bounded slow output Auto-Gain, host-block-independent EQ/control smoothing and residual ADAA in the final character stage. New instances use SOUND: REFINED; older sessions load SOUND: ORIGINAL. The sound mode is saved with the session.
- Background tuner analysis, earlier confident tracking on clean monophonic bass tones, and reduced work for fully faded octave voices.
- JUCE 8.0.18-security, fixed invalid-input filter recovery, preserved parameter IDs and factory presets.

## Downloads

| Package | Platform |
| --- | --- |
| FunkyMooseAmp-macOS-VST3.zip | macOS VST3, Apple Silicon + Intel |
| FunkyMooseAmp-macOS-AU.zip | macOS Audio Unit, Apple Silicon + Intel |
| FunkyMooseAmp-macOS-Standalone.zip | macOS application, Apple Silicon + Intel |
| FunkyMooseAmp-Windows-VST3.zip | Windows VST3, x86_64 |
| FunkyMooseAmp-Windows-Standalone.zip | Windows application, x86_64 |

SHA256SUMS.txt contains the checksums of the five archives. Unzip the packages and follow the repository installation guides.

Live processing remains 18 samples (0.375 ms at 48 kHz); Studio remains 1036 samples. These figures exclude interface and host roundtrip latency. Switch Live/Studio with transport stopped.

macOS builds are ad hoc signed, not Developer ID signed/notarized. Host/interface/real-DI listening acceptance and a proven cause of the historical 32-sample Cubase overload remain open; the automated checks do not replace these.

## Verification

Built from merged PR #4 at 24f0812ef7dcd3e546b581ef6236d8af8c18daad. The tag workflow passes ten macOS and nine Windows test suites, macOS AU validation, and VST3 pluginval strictness 5 on both platforms. All five downloaded archives were independently checked for CRC, actual binary version 1.42.0, architecture and extracted macOS signatures. Earlier ASan/UBSan, TSan and RTSan checks cover the same unchanged DSP source.

[Tag build and validation](https://github.com/blubass/FunkyMooseAmp/actions/runs/52985160093) · [Full change history](https://github.com/blubass/FunkyMooseAmp/blob/main/CHANGELOG.md).
