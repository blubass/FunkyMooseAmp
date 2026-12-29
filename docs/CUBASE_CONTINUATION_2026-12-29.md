# Cubase continuation — 2026-12-29

Static DI/blend/bypass comparisons now pass for the synthetic 50Hz test case.
The earlier 32-sample overload was not reproduced in three current configurations;
its historical cause remains unproven. Final buffer: **128 samples**, read back
in the CoreAudio dialog after the last 32-sample run. Production code/binary is
unchanged from `6cd8aca540c96fbf9ce2727df74eecfd409e7655`.

This continues [the host-lock report](CUBASE_HOST_LOCK_2026-12-28.md) and preserves
its earlier incomplete-at-the-time findings. This is limited host evidence, not
complete broadband, hardware-latency, transition or multi-host acceptance.

## History reconciliation

The full GitHub tree at `6cd8aca` was freshly retrieved: 143 tracked paths and
blob IDs matched the local tree, as did all 63 known Markdown/history and
verification-text contents. The earlier continuation had also reconciled those
copies before its work. No unique entry was discarded. Separate internal or
other-machine FunkyMoose logbook copies remain unidentified and **UNVERIFIED**.
The adjacent post-push receipt records independent full-tree/content/SHA-256
readback of the known repository copies.

## Project recovery and test configuration

- Cubase was initially unavailable to computer control, then returned its Hub.
  Process identity was a new Cubase PID 97861; the previous process was no longer
  the controlled instance. No process was killed during this continuation.
- Opening `Ohne Titel-01.cpr` offered a newer backup. Cubase restored it as
  `/private/tmp/fm-cubase-check/Ohne Titel-02.cpr`. One missing historical
  `Audio/FM Live Cubase Test_02.wav` was found in the original temporary Audio
  directory. Original project and recorded files are retained.
- Current audio folder remains `~/Music/Cubase Songs/Try/Audio`; changing the CPR
  path did not relocate these recordings. Both raw and post-Amp tracks were
  recorded simultaneously. The mono source feeds mono `FM Print`, captured by
  `FM Capture`; capture monitoring stays off. Stereo Out stays at -infinity.
  System volume/mute were not changed.
- Source is TestGenerator's -18dBFS 50Hz sine, replacing the microphone input.
  Live 0.38ms, Amp gain -6, volume 3, neutral tone controls, Sag 40, Cab 4x10,
  IR mix 100, master output 0. Comp, gate, octave, envelope, phaser, chorus,
  MonoMaker and all three automatic gain corrections remain off for these cases.
  Thickness and MonoMaker frequency retain their existing values; no preset reset.
- An earlier raw/post-Amp DI0 pair was also secured: source `_01`, Capture `_03`,
  about 44 seconds. It measured a constant 0.7071069 group-path gain. This is
  routing gain; do not misreport it as plugin DI attenuation or unity output.
- The previous long Capture `_02` is finalized at 3267.85675 seconds. Its bounded
  window scan found DI first, then Wet near second 31; no 50% plateau was verified.
  That long take is not substituted for the new five-case comparison.

## Static DI/blend/bypass comparison at 128 samples

Each setting was verified while stopped, the editor closed, and a separate
simultaneous raw/post-Amp take recorded. Native transport Stop and Save followed
each case. All files are mono PCM24/48k. Only the raw references determine
alignment; no output-dependent phase or gain fit is used.

| Case | Raw file suffix | Capture suffix | Capture seconds |
| --- | --- | --- | ---: |
| Blend 50% | `_04` | `_06` | 20.5328125 |
| DI 0% | `_05` | `_07` | 18.9959583 |
| Wet 100% | `_06` | `_08` | 20.6001042 |
| Internal Master Off | `_07` | `_09` | 21.0042500 |
| Cubase Insert Bypass | `_08` | `_10` | 20.6663958 |

The raw references align exactly after integer circular shifts modulo 960 samples.
Templates average file seconds 3..8. Peak errors versus the expected output:

| Check | Peak error (linear full scale) | Criterion |
| --- | ---: | ---: |
| Blend50 = 0.5 DI + 0.5 Wet | 9.3722343e-7 | < 2e-6 |
| Internal Master Off = DI | 1.1920929e-7 | < 2e-6 |
| Cubase Insert Bypass = DI | 1.1920929e-7 | < 2e-6 |

`compare_paired_takes.py` completed with exit 0, including raw-reference and
plateau assertions. Bypass error is at most one PCM24 quantization step.
The periodic signal cannot establish absolute delay: an integer multiple of its
20ms period is ambiguous. These static plateaus do not verify switching clicks,
dynamic smoothing, bass-note transients or broadband phase response.

## 32-sample overload investigation

CoreAudio values 128 -> 32 -> 128 were read in the device dialog. After the first
control outage Uwe manually restored/saved 128; computer control recovered, and
that 128 was independently read before a final controlled 32-sample comparison.
The last buffer change returned to 128 and its selected menu value was read back.

| 32-sample case | Capture | Duration | Observed peak, approximate | Overload at checkpoint |
| --- | --- | ---: | ---: | --- |
| Amp active, editor closed | `_05` | 20.73408s | 21% | dark |
| Amp fully deactivated, editor closed | `_11` | 28.03358s | 15% | dark |
| Amp active, editor open | `_12` | 27.74938s | 19% | dark |

Fully deactivate/reactivate via Alt/Option-click on the insert's left button;
normal click is bypass. Both visually distinct states were checked. This matches
[Steinberg's Cubase 16 instructions](https://www.steinberg.help/r/cubase-pro/16.0/en/cubase_nuendo/topics/mixconsole/mixconsole_bypassing_insert_effects_c.html).
The performance monitor subsequently came to the foreground, partially occluding
the still-open editor. The last two cases displayed `Keine Audio-Aussetzer erkannt`.
The collection interval was not rigorously reset as a complete-run xrun counter;
these screenshots are checkpoints, not a universal no-dropout guarantee.

Independent bounded-memory audio inspection of seconds 2..18 found exact 960-sample
periodicity in all raw references and in the fully-deactivated print. The largest
cycle difference was 8.41618e-5 for the active/closed print, 8.23736e-5 for active/open;
neither window had a difference above 1e-4. These are descriptive values, not an
audibility standard, and do not detect every possible dropout (e.g. whole periods).

Whole-Cubase CPU samples at 32 were 44.2/63.4/64.1% with the editor open, and
24.4/35.8/36.4% later with it closed (first `top` samples discarded). Timing,
background load and UI activity differ; these are not isolated DSP costs or a
controlled causal proof. Source inspection confirms the editor's 30Hz timer
requests a full content repaint. That is a profiling candidate, not an established
cause of the historical overload. No speculative repaint/DSP patch was applied.

A later native-transport control timeout was sampled immediately. The main thread
was predominantly in its normal event wait (268/294 samples), with some host
graphics work; BAIOS continued processing. It did not show the earlier latency
notification/callback-lock inversion. Repeated computer-control timeouts therefore
remain distinct from the repaired host-lock defect and the unreproduced overload.

## Final state, evidence and remaining work

- Transport Stop highlighted; Play/Record unhighlighted. Editor/channel windows
  closed. Both track record arms off; source monitor on, capture monitor off.
  Amp and internal master active, host bypass off, Live, Wet100.
- Both locators restored to 1.1.1.0. The mistaken right locator 111 had first been
  corrected to 11, but an automatic punch-out stop was never established. Short
  subsequent captures were explicitly stopped. Punch controls appeared unlit in
  the final transport view; no automated duration-cap guarantee is claimed.
- Audio auto-arm-on-selection is already ON, its original value. The temporary
  `Kanaleinstellungen bearbeiten` key binding is already unassigned after the
  restart; both were visually read, so no additional toggle/delete was needed.
- Project saved after cleanup. Seventeen current short WAV/project copies were
  secured under `/private/tmp/fm-cubase-check/prints-2026-12-29`, each independently
  read and SHA-256 compared with its original. Long/older originals remain intact.
- Evidence: [verification directory](verification/2026-12-29-cubase-continuation/).
  Analysis scripts, complete JSON results, file/copy receipts, CPU observations,
  sampled thread excerpts and explicit host-state limits are retained there.
  New profiler text/excerpts have trailing whitespace removed; source hashes and
  paths to unmodified local originals are recorded in `source-evidence.json`.
- No production code, test, build or binary changed; previous CTest/pluginval
  results are not presented as newly executed. New checks are actual host
  recordings, numerical plateau assertions (exit 0), and independent copy hashes.
- Open: historical 32-sample overload cause; repeatable long-duration counters,
  real bass/interface monitoring, broadband and transition tests, independent
  sample-accurate Cubase PDC/mode-change acceptance. The earlier stopped UI
  Live -> Studio -> Live check remains the evidence in the host-lock report.

Requirement review: static DI and both bypass plateaus now have host evidence;
128 restoration and project cleanup are verified. Complete overload diagnosis
and all dynamic monitoring cases remain incomplete.

Quality review: analysis uses only simultaneous raw references for alignment,
bounded memory for long-file inspection, and preserves originals/history. Timing
and waveform limitations are explicit; no unsupported causality or global logbook
synchronization is claimed.

## Was hätte ich besser machen können?

The right locator accumulated digits and allowed an unexpectedly long recording.
Before a future multi-case run, verify the displayed locator AND a finalized
short capture's actual length, then establish a working automatic duration cap.
Prefer fresh AX indices and a deliberate single click on edit buttons; short
default clicks/double-clicks and stale window focus proved unreliable here.
