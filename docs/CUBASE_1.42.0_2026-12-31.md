# Cubase 1.42.0 installation and monitoring acceptance — 2026-12-31

Status: installation and Cubase registration verified; new monitoring acceptance
is **PENDING**, not a pass. No source, test, build or release artifact was changed.

## History reconciliation before work

Read the existing repository history and the prior Cubase transition/continuation
records before installation. Independently fetched GitHub main, implementation,
audit and release tag into a fresh HTTPS clone. Compared their complete recursive
trees and every blob's content and SHA-256 with local Git: main 552 paths,
implementation 483, audit 304 and release tag 483; 1,822 comparisons, exit 0.
Receipt: `fm-cubase-1.42.0-20261231/preflight.json` in the local temporary evidence
directory; SHA-256
`310b348c93d65b4c6d4e3d81c26e93e016d09035211d814378a3d8b1f30f38f0`.
The previous release reconciliation receipt was independently read and preserved.
Separate internal/other-machine logbooks remain unidentified and **UNVERIFIED**.
These checks cover the known repository counterparts only.

## Installation and identity

Used the already independently checked official v1.42.0 macOS VST3 ZIP, SHA-256
`dfa518b2ff0abe6914f00bfbdf4a0b6b87e372aad2bf567ae2157b1ee855b168`.
Cubase was not running at installation. Both pre-existing locations were backed
up with file-by-file SHA-256 readback: user VST3 was 1.3.1, system VST3 was 1.41.2.
Both now contain 1.42.0, byte-for-byte identical to the official extracted bundle.
Deep/strict codesign integrity checks return 0 at both paths.

**Signing qualification:** these are ad-hoc signatures, not Apple Developer ID
signatures. `codesign -dv --verbose=4` reports `Signature=adhoc` and
`TeamIdentifier=not set`. No notarization is claimed. The local
`security find-identity -v -p codesigning` check returned 0 valid identities.
Successful codesign integrity validation must not be described as Developer ID
signing or notarization. The user explicitly pointed out this distinction.

Cubase's Settings → Plug-ins → Effects → Funky Moose Amp information panel was
visually read: **version 1.42.0**, **18 samples latency**, user VST3 directory,
**0 instances**. This proves current registration, not a loaded/tested instance.
Verify the concrete loaded instance before any new audio acceptance claim.

## Cubase startup and durable test setup

The initial Cubase accessibility requests timed out during its startup scan.
The scanner log records the first Funky Moose Amp scan OK in 345 ms, a second
Funky Moose Amp entry timing out, and eventually a successful completion of the
166-plugin scan after 385,081 ms. Cubase then became accessible and displayed
its Hub. Duplicate installation is a hypothesis for the slow scan, not a proven
cause of the 32-sample overload or a proven DSP regression. No forced restart,
cache deletion or duplicate removal was performed.

The old `/private/tmp/fm-cubase-check` project is no longer present. Do not silently
substitute the unrelated personal `try1` project. Secured 34 historical FM
engineering WAV prints (697,360,966 bytes) with source/copy SHA-256 verification.
They are historical evidence, not 1.42.0 recordings.

Created and saved a new empty project before testing:
`FunkyMooseAmp-host-tests/2026-12-31-1.42.0/Cubase/FunkyMooseAmp-1.42.0-Monitoring.cpr`
beside this repository. Added the mono track `FM Live 1.42.0`. Stereo Out fader
was reduced to **−∞** and visually read back. Record arm and track monitor were
turned off after a transient-selector click accidentally toggled monitoring;
no recording or transport playback was started. System volume and mute state
were not changed. CoreAudio Device Settings explicitly displayed **128 samples**
at 44.1 kHz. The buffer has not been changed during this session.

The transient Insert selector cannot currently be controlled reliably: AX text
can be entered, but does not filter the displayed list; coordinate clicks dismiss
it and can hit the underlying channel. The dedicated modal Add Audio Track
dialog does work. Stopped experimenting with the transient selector and requested
the smallest manual unblock: insert a 50 Hz/−18 dBFS TestGenerator with input
gain disabled, then Funky Moose Amp, leaving monitoring off and output at −∞.
No instance/audio acceptance claim was made while awaiting this step.

### Follow-up after the user inserted the plugins

The user confirmed the manual insertion. The inserts are on a new mono track
`Audio 01`, not the original empty `FM Live 1.42.0`; use the actual populated
track. Opened its second insert and visually read the editor's **v1.42.0** label,
**SOUND: REFINED**, **LIVE 0.41 ms**. Independently queried Cubase PID 29733's
loaded files: the mapped executable is the **user** VST3 bundle. Re-read all six
bundle files and compared SHA-256 with the official release extraction: identical;
Info.plist version 1.42.0, exit 0. This now verifies the concrete loaded instance.

Opened the first insert and visually confirmed **SINE**, **50.0 Hz**,
**−18.00 dB**, **INPUT GAIN OFF**. Closed both editors and saved the project.
Requested the remaining manual routing unblock: `Audio 01` monitor on/record arm
off → mono group `FM Print` → mono `FM Capture` with input `FM Print`, output
`Stereo Out`, monitor off/record arm on. Stereo Out stays at −∞. This is required
for a post-amp print; the source track's ordinary audio recording would capture
its input before the amp. No new audio capture has been started yet.

## Remaining acceptance and safe end state

- Confirm the loaded 1.42.0 instance and path; save the populated project.
- Build an internal post-amp print path with capture monitoring off. Disable
  Constrain Delay Compensation so Cubase does not deactivate the monitored amp.
- Capture DI blend 0/50/100%, internal bypass and actual Cubase insert bypass;
  inspect transitions for impulses/dropouts and compare aligned levels.
- Check deferred Live/Studio requests while running and application at Stop.
  A stopped internal print cannot establish an acoustically gapless stop-time
  latency handoff; report that limitation unless loopback is actually captured.
- At 32 samples, first run clean baselines without a profiler, with editor closed
  and open. Earlier 1.41.2 evidence only correlated one overload with native
  profiler startup; it did not prove the cause. Do not import that as a 1.42 pass.
- End stopped, record arms off, capture monitor off, safe output level, and
  explicitly read back **128 samples** before saving. So far 128 is confirmed
  and has never been changed; this is not a completed 32→128 test cycle.

## Review and reflection

Requirement review: installation/registration and durable project preparation are
complete. DI/bypass/mode/32-sample monitoring checks remain pending.
Quality review: no speculative DSP changes, security bypasses or release asset
replacements; historical audio and existing plugin versions are preserved.

## Continuation — 2027-01-01

The session resumed the following morning. Cubase unexpectedly returned to the
Hub during the remaining Capture-track setup; the process changed from 29733 to
34116. A diagnostic arrived later: capture time 08:45:35.7195 CET, EXC_BAD_ACCESS /
SIGSEGV, KERN_PROTECTION_FAILURE, main thread. Its leading frames are unresolved
`libcpsrt.dylib`, signal handling and Cubase timer frames, not a symbolicated
Funky Moose Amp fault. The plugin being loaded does not establish responsibility.
The report is preserved locally; root cause remains open.

Preserved the original project and autosave. Copied the 269,573-byte autosave to
`FunkyMooseAmp-1.42.0-Recovered.cpr` in the same durable project folder, verified
byte identity, and opened it through Cubase. Autosave/copy SHA-256 before further
work: `a4f7e939af99e5bbe0a6a37ff30cd19d7f14c91dd9093d379344d82150799dee`.
The recovered project has the two populated inserts on `Audio 01` and its output
visibly routed to the existing `FM Print` group. `FM Capture` is still absent.
The request was narrowed to creating that one mono audio track with group input,
monitor off and arm on. No private microphone recording or new audio take ran.

### Profiler-free host monitoring at 32 samples

Cubase Pro 16.0.10.208, macOS 27.3.1, MacBookAir10,1, integrated CoreAudio 5.3.0.2,
44.1 kHz, built-in devices. Audio 01 monitor on, record arm off; generated sine
through the amp/group, Stereo Out at −∞. This is monitoring under running transport,
**not a recording-load acceptance test**. No native profiler or CPU polling was
started during the runs; Cubase's own Audio Performance Monitor was observed.

| Observed interval | Editor | Live Octaver | Buffer | Cubase result |
| --- | --- | --- | --- | --- |
| ≥129.295 s from 07:48:40.045 UTC | Closed | Off | 32 | No audio dropouts detected; overload indicator dark |
| ≥138.415 s from 07:51:22.596 UTC | Open | On, 40/40, Mix 50 | 32 | No audio dropouts detected; overload indicator dark |

These are two different scenarios; editor and Octaver both differ, so no isolated
causal comparison is inferred. The earlier overload did not reproduce. Neither
the short clean runs nor the host counter prove inaudibility, long-term reliability
or real-interface/bass performance. There is no post-amp WAV from these runs.

After the second run, stopped transport, opened the driver dialog, selected
**128 samples**, and independently read back **128** in both AX text and screenshot.
The prior interim statement that the buffer was never changed is now superseded
by this completed 128→32→128 cycle.

macOS independently produced a CPU resource report for 08:51:35.635–08:53:51.889
CET: 90 seconds CPU over 136 seconds, 66% of one CPU average, action taken **none**.
This overlaps the open-editor run. Its heaviest sampled stack is main-thread
AppKit/Quartz drawing: 15 hits reach JUCE view/component painting, 5 reach
`FunkyMooseLookAndFeel::drawRotarySlider` → `juce::DropShadow::drawForPath`, 4 reach
the single-channel box blur. This supports investigating/caching expensive rotary
shadows and paint invalidation. It is an aggregate host CPU report, not a DSP
callback overrun or proof of the historical 32-sample fault. No speculative code
patch was made. Raw reports remain outside Git in the durable host-test evidence.

### Functional transitions at restored 128 samples

With generated input and running transport, read back Wet 0%, 50%, 100%, then
internal Master off/on. Actual channel insert changed grey/blue for host bypass
and reactivation; the amp was left active. These checks establish controllability
and restored state, **not acoustic transition quality**.

Live→Studio displayed `STUDIO (pending)` while running, then `STUDIO 23.49 ms`
after Stop. Studio→Live likewise displayed `LIVE (pending)`, then `LIVE 0.41 ms`
after Stop. These are 1036/18 samples at 44.1 kHz. The intended deferred state
machine is observed in both directions. No waveform or loopback captured the
stopped latency handoff; no gapless claim is made.

Saved the recovered project with Live active, Master on, Wet 100%, Octaver off /
Mix 0, record arms off, source monitoring on and Stereo Out at −∞. Buffer was
last visibly confirmed at 128 and no later buffer changes were made. Capture
creation/routing and the DI/bypass click/dropout recordings remain open.

Continuation reflection — **Was hätte ich besser machen können?** Treat reliable
post-amp capture routing as a prerequisite before spending time on acoustic
acceptance. Keep the recovered project and the exact missing manual step explicit;
separate GUI/host observations from recordings and from OS aggregate CPU reports.

**Was hätte ich besser machen können?** Inspect and state the signature type,
not just codesign's exit code, before describing a package as signed. Also
inventory duplicate VST3 paths before installation and prepare a deliberate
single-location host trial. Future installation receipts should report identity,
signature type, duplicate paths and host-loaded version separately.

The initial postwork known-copy reconciliation receipt is preserved beside the
repository as `FunkyMooseAmp-reconciliation-2026-12-31-cubase-1.42.0.json`. The
continuation uses `FunkyMooseAmp-reconciliation-2027-01-01-cubase-1.42.0.json`,
without overwriting the earlier record. The receipts record the actual
independent GitHub readback, complete trees, file contents and SHA-256 results.
The audio acceptance remains pending regardless of repository synchronization;
separate unidentified mirrors remain UNVERIFIED.

## Capture acceptance continuation — 2027-01-01, 09:25–09:32 UTC

The user confirmed Capture ready and authorised the remaining DI/bypass/mode
click tests, return to 128 and save. Fresh preflight independently read all
known GitHub trees and complete contents again: 554/483/304/483 paths, 1,824
content/SHA-256 comparisons, exit 0. Receipt SHA-256
`5af03d2afa53ad46406d787b752ec5cbe9b9d3156d429416b4203187aa5cc024`.
Separate unidentified mirrors remain UNVERIFIED.

Despite that confirmation, Capture was absent from both observed project and
mixer inventories. Created the missing mono `FM Capture`, initially disarmed.
Found a reliable native-UI routing method: enter `FM Print` in the input popup's
AX search field, then **Return**. The mixer and project inspector then visibly
read `FM Print` input / `Stereo Out` output. This supersedes the earlier routing
blocker. Capture monitor stayed off, only Capture was armed, source Audio 01
monitor on and arm off. Stereo Out remained −∞; system volume/mute untouched.
No microphone audio was recorded. No further manual routing was needed.

### Actual prints and measured transitions

The same generated 50 Hz/−18 dBFS sine, input gain off, passed through the loaded
v1.42.0 REFINED amp, mono Print group and Capture. A control print proves that
the amp was actually in the recorded path: amp-active THD about −40.3 dB versus
about −140.1 dB with Master bypassed, returning to −40.3 dB after reactivation.
Nearly equal RMS alone would have missed this because Auto-Gain is active.

| File | Mode / buffer | Frames at 44.1 kHz | Duration | Purpose |
| --- | --- | --- | --- | --- |
| FM Capture_02.wav | Live / 128 | 2,127,533 | 48.243 s | Post-amp control, Master off/on |
| FM Capture_03.wav | Live / 128 | 3,604,645 | 81.738 s | Wet 100→0→50→100, Master off/on, actual host insert bypass on/off, Studio request |
| FM Capture_04.wav | Studio / 32 | 3,211,867 | 72.831 s | Same transition sequence, Live request, real recording load |

All three were independently copied to the durable local `secured-prints-2027-01-01`
folder and SHA-256 compared with their sources. Raw audio remains outside Git.
Hashes, format, project save hash and UI end state:
[manifest](verification/2027-01-01-cubase-captures/manifest.json).
The analyzer, observed action timestamps and full numerical results are retained
in that same verification directory. Analyzer execution completed with exit 0;
its diagnostic check results, including the false flag, are not hidden.

Both full prints contain seven measured transitions. All fourteen show
**15.964 ms 10–90% ramps**, consistent with the intended 20 ms full fade. Maximum
adjacent sample step is 0.0006825 Live / 0.0006672 Studio; longest near-zero run
is one sample in each analyzed interior (first 2 s and last 0.1 s excluded).
These observations support smooth recorded transitions for this stationary input,
not a blanket claim of subjective inaudibility or hardware/dropout immunity.
Cubase's Performance Monitor showed no detected audio dropouts during the
Studio/32 recording; no native profiler ran.

One diagnostic remains flagged: Studio exceeds the fixed-template convex-envelope
criterion of 0.0002, reaching 0.00024616 at 70.1029 s, **25.250 s from the nearest
transition**. This occurs in stationary wet audio, not the switch window; the
result is retained rather than changing the threshold to manufacture a pass.
The precise source of this small steady variation is not established.

### Reproduced sound issue: DI/Wet phase cancellation

The requested 50% blend reproduces a substantial bass loss in **both** modes:

| Measurement at 50 Hz | Live / 128 | Studio / 32 |
| --- | --- | --- |
| DI plateau RMS | −24.0206 dBFS | −24.0206 dBFS |
| Wet plateau RMS | −24.0220 dBFS | −24.0234 dBFS |
| 50% plateau RMS | −44.9483 dBFS | −44.9531 dBFS |
| Loss relative to DI | **−20.9277 dB** | **−20.9325 dB** |
| Wet/DI fundamental phase difference | 169.703° | 169.706° |

The blend matches the measured linear dry/wet sum within 1.97e−6 / 5.11e−6.
Thus the large loss is destructive interference, not a missing parameter update
or dropout. Algorithmic latency alignment alone does not align the tone filters'
frequency-dependent phase. Source inspection confirms the dry reference is
captured before the DSP chain and delayed for algorithmic latency, then linearly
blended after the filtered wet chain. The 4x10 model includes high-pass/mid/low-pass
filters; their individual contribution has **not** been isolated in a bypass
ablation. Do not prescribe a universal polarity inversion from one test frequency.
This finding is open for a deliberate phase/DI design change and broadband,
real-bass validation. The installed/released binary was not patched during tests.

### Live/Studio and final save

The recorded requests remain pending during recording. Studio becomes 23.49 ms
at Stop; the reverse request becomes Live 0.41 ms at Stop, independently read back.
No large sample jump or flat gap appears while the request is pending. The actual
stopped reconfiguration is outside the internal print: **its acoustic handoff is
still unmeasured**. No loopback/gapless claim is made.

Returned the driver from 32 to **128 samples**, read back in AX and screenshot.
Disarmed Capture; selecting Audio 01 automatically armed it, so explicitly
disarmed Audio 01 too. Final source monitor on, Capture monitor off, Live 0.41 ms,
REFINED, Wet100, Master on, Octaver off/Mix0, host insert active, Stereo Out −∞.
Closed the editor and saved `FunkyMooseAmp-1.42.0-Recovered.cpr`. Independently
read the saved file (332,910 bytes, SHA-256 in manifest). Historical projects,
prints and prior reconciliation receipts are preserved.

Requirement review: real post-amp DI/internal/host-bypass recordings and mode
request tests now performed, including 32-sample recording load and restored 128.
Listening with real bass/interface and the stopped handoff remain outside the
evidence. Quality review: no speculative DSP fix or release replacement; phase
cancellation and the stationary diagnostic deviation are reported explicitly.

**Was hätte ich besser machen können?** Test popup search plus Return before
repeating mouse selection/manual handoffs. Also evaluate bass amplitude and phase,
not just click ramps: a smooth crossfade can still cancel nearly all of a bass
fundamental. Use both transition and frequency-response criteria in future DI work.

Postwork known-copy receipt for this continuation:
`FunkyMooseAmp-reconciliation-2027-01-01-cubase-captures.json` beside the repository.
It supplements, never replaces, the earlier receipts; unidentified mirrors remain
UNVERIFIED.
