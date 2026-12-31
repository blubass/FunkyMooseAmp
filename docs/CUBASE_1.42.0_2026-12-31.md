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
No instance/audio acceptance claim is made while awaiting this step.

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

**Was hätte ich besser machen können?** Inspect and state the signature type,
not just codesign's exit code, before describing a package as signed. Also
inventory duplicate VST3 paths before installation and prepare a deliberate
single-location host trial. Future installation receipts should report identity,
signature type, duplicate paths and host-loaded version separately.

The postwork known-copy reconciliation receipt is kept beside the repository as
`FunkyMooseAmp-reconciliation-2026-12-31-cubase-1.42.0.json`. It records the actual
independent GitHub readback, complete trees, file contents and SHA-256 results.
The audio acceptance remains pending regardless of repository synchronization;
separate unidentified mirrors remain UNVERIFIED.
