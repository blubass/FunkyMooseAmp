# Cubase monitoring transitions — 2026-12-29

This continues the [static plateau investigation](CUBASE_CONTINUATION_2026-12-29.md).
Production DSP and the installed JUCE 8.0.10 VST3 binary are unchanged. These are
actual host observations and engineering-tone measurements, not a new build,
subjective listening acceptance or a claim that the historical overload is fixed.

## History and evidence

Before testing, the complete known local/GitHub tree at `25e3b3a` matched all 159
tracked paths/blob IDs and all 81 history/documentation/verification contents by
SHA-256, including the historical PNG read using base64. Existing records remain
intact. Separate internal/other-machine FunkyMoose logbooks remain unidentified
and **UNVERIFIED**. The final reconciliation receipt lives beside the repository.

[Evidence directory](verification/2026-12-29-cubase-transitions/) contains complete
analysis JSON, host observations, selected UI event intervals, file/copy receipts,
normalized profiler excerpts, CPU observations and a SHA-256 manifest. Thirteen
new WAV/project copies (160,327,631 bytes) were independently read back and matched
their originals under `/private/tmp/fm-cubase-check/prints-transitions-2026-12-29`.
Older and long originals were preserved. Temporary paths are not durable backups.

## Setup and corrected host configuration

Cubase Pro 16.0.10.208 arm64, macOS 27.3.1, built-in Integrated Core Audio at 48kHz.
TestGenerator replaces the microphone with a 50Hz sine at -18dBFS (Input Gain OFF).
Source monitor ON -> Funky Moose -> mono FM Print -> FM Capture, monitor OFF.
The mono/stereo routing's known -3.01dB gain remains accounted for.

Initially **Constrain Delay Compensation / Verzögerungsausgleich einschränken
(CDC)** was ON. Arming the audio track deactivated the Amp insert and produced DI
instead. Turning CDC OFF kept the armed insert active and restored processed
output. CDC intentionally remains OFF in this test project; no preference
threshold was changed or inspected. Steinberg documents a default 0ms record
threshold; that documented default is not a measurement of this machine's value.
See [Cubase transport preferences](https://www.steinberg.help/r/cubase-pro/16.0/en/cubase_nuendo/topics/settings_dialog/settings_dialog_transport_general_tab_r.html).

A short finalized preflight established a working automatic Punch-Out cap before
the longer runs. Twenty-second events include about one second of recorded
pre-event buffer. Later 120-second events generally produced about121-second WAVs.
Capture13 was a CDC-on/deactivated-Amp preflight, not an Amp acceptance result.

## DI blend and bypass transitions

`tests/host/analyze_cubase_transitions.py` ran to completion with exit0. It uses
fixed DI/Wet phase templates from the same continuous PCM24/48k mono recording,
bounded sample buffers and 1ms weighted least-squares crossfade estimates. No
output gain/phase fit is used. It is specific to these dated 50Hz captures.

| Capture | Buffer/mode | Changes | Measured 10–90% fade | Blend50 error peak |
| --- | --- | --- | --- | --- |
| 14 | 128 / Live | DI0/50/100, Master Off/On, actual Cubase Insert Bypass On/Off | All seven16ms | 6.965e-7 |
| 15 | 32 / Studio | DI0/50/100 | All three16ms | 8.009e-7 |

All ten transitions satisfy the diagnostic limits. Full scans from second2 to
0.1s before file end have maximum adjacent sample step0.000582695, longest
near-zero run1 sample and convex DI/Wet envelope error below6.34e-5. The16ms
10–90% ramps agree with the intended20ms linear fades; no abrupt step or flat
1ms gap was detected by these criteria. This is not a universal audibility test,
broadband null test, hardware xrun detector or real-bass attack/tracking verdict.
A first click on the plugin header did not bypass the insert; it was rejected as
a test action. Actual bypass was verified through the channel insert's grey/blue
state and its bypass indicator.

## Live/Studio changes

- Live -> Studio during playback after Punch-Out stayed pending until Stop.
- Studio -> Live during active recording stayed pending through the DI changes;
  Stop applied Live and displayed0.38ms.
- Live -> Studio during active recording with Octaver ON stayed pending; Stop
  applied Studio and displayed21.58ms. Both directions remained responsive.
- Live was restored while stopped. These are UI/host deferral checks, not an
  independent sample-accurate PDC or acoustic handoff measurement.

Global Stop also stops the internal print, so it does not capture the actual
delay-path restart. An attempted system-loopback recording was rejected before
starting: **“Computer audio recording requires a model that supports audio input.”**
No additional mode change or loopback audio occurred. The short restart remains
acoustically UNVERIFIED; the editor explicitly instructs switching between
performances. No gapless stopped-mode change is claimed.

While preparing that attempt, a double-click unexpectedly reset Stereo Out to
0dB. Numeric editing/dragging did not reliably respond. The output was muted,
reduced using the wheel to -34.9dB, then unmuted for the attempted capture. Finally
Stereo Out was restored to -infinity and visually verified, mute OFF. System
volume and mute were never changed. No successful system capture was produced.

## 32-sample overload investigation

Live, Octaver ON, levels40/40, Mix50; all three runs used32 samples (0.667ms buffer).
Performance Monitor partially obscured the Amp in the open-editor runs.

| Capture | Editor / profiler | Host observation |
| --- | --- | --- |
| 16 | Open / top + native sample | One dropout at1:28.897 and overload latch |
| 17 | Closed / no profiler | Full120-second recording: reset latch stayed dark; no logged dropouts |
| 18 | Open / no profiler | Full120-second recording; reset at about17s and subsequent checks showed no dropouts or overload |

The first recording's estimated xrun wall interval is
1798528936129..1798528936645ms; the native sample header is1798528936263ms, inside
that interval. Thus the sampling start coincides with the event. Sampling may
itself perturb a0.667ms audio deadline. This is temporal evidence, not proof of
causality or an explanation of the earlier historical overload.

Whole-Cubase CPU observations were88.2..99.8% of one core (initial top sample
discarded). The main-thread sample contains substantial AppKit/Quartz drawing and
100 sample hits in JUCE plugin view drawing. `PluginEditor.cpp` still has a30Hz
timer and full `content.repaint()`. Rendering is a candidate cost, not a proven
audio deadline failure. No speculative DSP/rendering repair was applied.

The stress prints' maximum1920-sample cycle differences stay below6.18e-5;
simultaneous raw references are exactly960-sample periodic. Capture16 is about
0.93s shorter than the usual121s file. Neither perfect periodicity nor file length
can establish an exact hardware gap: sample streams need not encode wall-clock
scheduling pauses. The two clean control runs do not establish32-sample reliability.

## Final state, review and open work

Buffer128 was selected and read back after the32-sample runs and remained unchanged
during the blocked loopback attempt. Transport stopped; both record arms OFF;
source monitor ON, capture monitor OFF; Amp Live0.38ms, MasterON, Wet100, OctOff/Mix0;
CDC OFF; Punch-Out OFF; both locators1.1.1.0; Stereo Out -infinity, mute OFF;
editor closed; project saved as `/private/tmp/fm-cubase-check/Ohne Titel-02.cpr`.

Requirement review: dynamic DI/bypass evidence, both recording-mode deferrals,
longer32-sample controls, post-Amp preservation and128 restoration are covered.
Actual stopped handoff audio, real bass/interface monitoring, broadband behavior,
independent PDC and the original overload cause remain open.

Quality review: analysis is limited to declared synthetic files and reports
explicit diagnostic criteria. It preserves originals, uses bounded sample
buffers and avoids fitting away phase/gain errors. No production binary changed;
previous CTest/pluginval results were not relabeled as newly run. A separate
unprofiled baseline is necessary before attributing an xrun to plugin processing.

## Was hätte ich besser machen können?

Check CDC and a processed-output level before every armed monitoring test; an
apparently loaded insert can be host-deactivated. Establish a profiler-free
realtime baseline before native sampling to avoid diagnosing a measurement-induced
xrun. For the output fader, use the proven wheel control and verify the resulting
value before unmuting; the double-click edit attempt changed the level unexpectedly.
