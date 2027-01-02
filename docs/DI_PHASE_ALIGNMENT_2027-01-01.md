# DI phase alignment — 2027-01-01

## Authorization and preflight

Uwe confirmed: “Ja, die DI soll bei 0 % Amp vollständig unbearbeitet bleiben. Mach weiter mit dem Phasenabgleich und behebe den Bassabfall. Danach testen, bauen und in Cubase prüfen!” Continue on `codex/bass-cab-design`, starting at `53afa7bfda5cbb70fede10fae7c01422b0a3916e`; no merge/tag/release authorized here.

Freshly fetched the five known histories into the independent HTTPS clone, then compared full recursive path lists, every blob byte and SHA-256, and the feature branch against working files: 572 + 558 + 483 + 304 + 483 = 2400 comparisons. Preflight exit 0. Receipt `/private/tmp/fm-cubase-1.42.0-20261231/phase-preflight.json`, SHA-256 `fe94736aed99d7304df7775d82d72078879ac062d43fb9e2ec5de72b17c1f7fd`. Read the existing bass/Cab and Cubase records and reconcile historical changelog content. Unknown separate internal/other-machine mirrors remain **UNVERIFIED**.

## Design and fixed acceptance criteria

Keep raw DI at 0% Amp, and full Wet at 100%, sample-exact against alignment disabled, including active amp/cabinet/low-cut/tube filters. Common existing master gain/safety and fixed delay compensation remain the same. Keep host-reported buffering at Live 18 / Studio 1036 samples. No allocation, locks, I/O or host notification in the new audio path.

For 31/41/50/55/82/110 Hz at 44.1/48/96 kHz, both modes, amp on/off and built-in Cab OFF/4x10/1x15: the 50% blend must stay within 1.5 dB of the coherent weighted endpoint fundamental magnitudes. At 220–7040 Hz the added correction must not reduce the old blend by more than 1 dB in the same grid. Reproduce >15 dB loss in a 50 Hz Cubase-style preset with phase disabled, and <=1.5 dB loss with it enabled. These limits were fixed before reading the regression results.

Use five low-order all-pass sections to approximate the known low-frequency phase of low-cut, amp protection and built-in cabinet filtering. Their fixed-coefficient magnitude is unity; they do not apply the cabinet high-pass amplitude to the DI. A normalized lattice rotation keeps the state update energy bounded even while coefficients move. Fade rotation continuously to identity as the Amp blend approaches zero. Keep the aligned reference warm while fully Wet so a later blend does not read a stale phase history. The kernel adds no buffering, although all-pass filters inherently have frequency-dependent group delay; do not describe them as having zero phase delay.

Background references: [Julius O. Smith, Allpass Filters](https://www.dsprelated.com/freebooks/pasp/Allpass_Filters.html) and [Universal Audio, Allpass Filters](https://www.uaudio.com/blogs/ua/allpass-filters). This is an approximate bass-band alignment, not an exact inverse of nonlinear distortion, chorus/phaser, or an arbitrary custom IR. That limit is also in the control tooltip.

Append the automatable `diPhaseAlign` Boolean after every existing parameter. New instances default ON; old saved sessions missing it explicitly restore OFF, preserving earlier Refined sound until user opt-in. ORIGINAL sound does not apply the correction. The visible PHASE ON/OFF switch is linked to the parameter and disabled in ORIGINAL. No old parameter indices or release tags are changed.

## Initial numerical evidence

The same regression executable run with `--legacy` reproduces the failure and exits 1; corrected mode exits 0. All 216 bass points pass, worst -0.291331 dB versus coherent magnitude; 220–7040 Hz worst additional reduction -0.294475 dB. The steady 50 Hz Cubase-style setup reproduces -20.9246 / -20.928 dB loss with correction OFF. ON gives -0.0713337 / -0.0713703 dB in Live / Studio. These are offline numerical results, not a new Cubase print yet.

The lattice fast-coefficient automation probe has output/input energy 0.998636; no gain-compensation or polarity decision was fitted from a live note. Session migrations and parameter append checks pass. Logs and exact final build/host evidence will be retained in `verification/2027-01-01-di-phase/`.

## Review and outstanding checks

Requirement review: raw-DI and Wet endpoint/bypass verification, coefficient/mix transitions, small blocks, final builds and actual loaded Cubase binary/prints still pending at this entry. Custom IR/modulation universal phase matching is not claimed.

Code-quality review: all-pass state storage allocated only in prepare; bounded five-section per-channel loops and precomputed frequency constants; cached atomic parameter pointers; no audio-thread notification or resource handoff added. Generic module/hard-bypass LatencyMix uses the unchanged identity transform. Final transitive review and full test results remain to be recorded.

## Was hätte ich besser machen können?

A delay-only DI test misses phase rotation by the real tone filters. Protect exact endpoints separately from musically useful partial blends, and make the former failing 50 Hz preset plus a broadband/multi-rate grid mandatory before host acceptance. Preserve the failing baseline instead of raising a tolerance after seeing results.

## Extended knob coverage and targeted refinement

Before host installation, expanded the unchanged 1.5 dB criterion from the midpoint to 10/25/50/75/90% Amp. Both modes exposed a remaining -1.7735 dB dip at 10%; full logs retained in `extended-knob-failure.log`. Tube/Low Cut and partial Cab mix variants already passed, worst -0.550276 dB. Hypothesis: the transition from pure raw DI to the aligned DI reference established the phase rotation too late, at 25% Amp. Changed only that smooth activation curve to reach its existing phase target by 20%, retaining exact zero and all section coefficients. Expanded probes further to 5/8/10/12/15/20/25/50/75/90/95%; do not relax the acceptance limit. Rerun pending.

Cubase pre-installation preparation encountered a newly locked Mac. Asked Uwe to unlock manually while continuing independent tests/build. No Cubase project/driver or installed bundle was changed at that point.

## Final local verification (supersedes the initial pending local checks)

- Full JUCE 8.0.10 Release universal build: exit 0. VST3, AU and Standalone each independently report `arm64` and `x86_64`; strict deep codesign verification exits 0 for each. Signatures are **ad hoc**, not Developer ID/notarized. Version metadata remains 1.42.0; identify this development binary by its new PHASE control and exact SHA-256, never by the version string alone.
- Final CTest: **12/12**, exit 0, 115.70 s. This includes the new assertion-based DIPhaseAlignment suite and the older measurement-only characterisation. All acceptance thresholds were retained. Bass matrix worst -0.291331 dB; Tube/Low Cut and partial Cab mix variants worst -0.550276 dB. The expanded control sweep now passes 5/8/10/12/15/20/25/50/75/90/95%, worst -1.48610 dB near 10%; do not present that residual dip as perfectly flat. At 50% the Cubase-style preset is -0.07133 / -0.07137 dB versus -20.9246 / -20.928 dB with alignment OFF.
- ProcessorTiming: 0% Amp and 100% Amp are **sample-exact** with alignment ON versus OFF while amp/cabinet/low-cut/tube/comp filters are active. Zero counted C++ allocations in the exercised endpoint and partial-blend automation callbacks. Bass multitone plus DC, phase-toggle and 0→50→100→0 automation at 32/64 samples in both modes: max adjacent step 0.00209243 (pre-set limit 0.004); finite throughout. Existing hard/host bypass, raw DI/master gain and reported 18/1036 sample timing checks pass. These bounded engineering tests are not a subjective “inaudible” guarantee.
- EditorPresentation: all 18 skins at both 1024/1440 pass; new PHASE switch is reachable and host-bound, including the existing Cab checks. Preserved native render screenshots are **unit-host editor renders, not Cubase screenshots**.
- pluginval strictness 5 with GUI tests skipped: **SUCCESS**, exit 0, all 16 executed sections complete, including processing/automation/state/buses. The separate optional Steinberg validator is explicitly skipped because no validator path is configured. GUI is covered separately above. macOS LaunchServices/XPC -50/connection diagnostics from the locked desktop are retained in the complete log and are not represented as a plugin crash. The archived vendor binary lacked execute permission; used a separate executable/ad-hoc-signed private CLI copy without changing the original.
- Final source and binary SHA-256 manifests, full build/test/validator logs, baseline failures and screenshots are retained under `verification/2027-01-01-di-phase/`. Source hash manifest and copied receipts are independently read back. The durable VST3/AU/Standalone development copies at `../FunkyMooseAmp-host-tests/2027-01-01-di-phase-build/` match every source bundle file hash and pass strict signature verification.

Final requirement review: raw-DI semantics and full-Wet/bypass behavior retained; known sustained bass cancellation corrected in the tested built-in paths; no added buffering latency. New automation parameter is appended, new instances ON, old sessions **and old user presets** without it OFF. ORIGINAL bypasses alignment. Arbitrary IR/modulation/nonlinear broadband phase matching and listening with a real bass are not claimed.

Final code-quality review: transitive new callback work is cached atomic parameter loads, fixed five-section/channel arithmetic, finite-state recovery and sample-clocked smoothing. State vector allocation is confined to prepare/reconfiguration. No new callback locks, containers growing, I/O, resource destruction or host notifications. Identity-transform module/hard-bypass code is verified by existing regressions, not inferred from template substitution alone.

## Cubase acceptance: blocked, not completed

First read the currently running pre-installation editor (its earlier official 1.42.0 binary identity is historical evidence, not freshly re-proven in this turn): Live 0.41 ms, REFINED, 4x10, neutral tone, Gain -6 dB / Volume +3 dB, Comp ON / 8:1 / Punch / auto makeup, Auto-Gain ON, Wet100, Oct OFF/Mix0; used these settings for the numerical 50 Hz regression. No new test recording or host installation occurred.

Before saving a separate phase-test project and closing Cubase for installation, the Mac locked. The computer tool explicitly reported that automatic unlock failed and requires manual unlock; asked Uwe asynchronously to unlock and reply “entsperrt”. **No installed VST3/AU, driver buffer, source/capture routing, output fader or system volume/mute was changed.** The previous log's 128-sample end state is historical; it was not newly confirmed after lock.

Pending after unlock: secure a separate project, close Cubase normally, back up both known VST3 locations before a reversible installation, verify the host-mapped binary against this build's SHA-256 and the new PHASE control, explicitly enable PHASE for the old project, then record OFF/ON and 0/50/100% DI/Wet comparisons with bypass and stopped Live/Studio changes. Include 32/64-sample monitoring checks where safe; finish at a visibly confirmed 128 and save. Preserve all earlier project/print history. No Cubase acceptance, Windows run, merge or new release is claimed here.

## Postwork log reconciliation

Push the isolated development branch with these records and independently fetch the known GitHub histories again. Compare every recursive path, blob byte and SHA-256 against local Git, plus current working files. The final external receipt is `../FunkyMooseAmp-reconciliation-2027-01-01-di-phase.json`. Original main/implementation/audit/tag records retain their own revisions and unique history. Other unidentified internal mirrors remain UNVERIFIED. The pending Mac unlock and host acceptance remain open across turns.

Additional reflection: the midpoint result alone looked excellent but missed a 10% blend dip. Expand the knob sweep before installation, fix its activation curve rather than relaxing the limit, and report the remaining 1.49 dB honestly. Keep numerical acceptance, packaging integrity and actual DAW acceptance as separate claims.

## Cubase installation continuation — 2027-01-01 (checkpoint)

Uwe unlocked the Mac and expressly authorized installation plus DI-Blend, PHASE OFF/ON, bypass and Live/Studio tests at 32/64 samples, finishing at 128 and saving. Before project work, freshly fetched all five known histories and compared all 2415 complete paths/blob contents/SHA-256. Preflight exit 0; receipt `/private/tmp/fm-cubase-1.42.0-20261231/phase-host-preflight.json`, SHA-256 `88ae815cc539282391ed74dc66fc70103d32a4586406c09a6bbc366f7f1566b5`. Other unidentified mirrors remain UNVERIFIED.

Saved the existing project, then saved a separate **FunkyMooseAmp-DI-Phase-Test-2027-01-01.cpr** in the existing Cubase test directory. Independently read the new file: 332917 bytes, SHA-256 `93dac9512c713c513bd6d21c7c06d33199978a8859d68f8ad370b684280c8329`. A byte-identical pre-install copy is secured under the new durable host-test directory. Cubase quit normally; an elevated targeted process lookup confirmed no Cubase/scanner process before bundle replacement.

Both old VST3 binaries initially had SHA-256 `0d0dcddb10c68ecfdf63900c4c68c12da9fe1438995104aef7aa464d285f0f70`. Secured full old user/system bundles under `../FunkyMooseAmp-host-tests/2027-01-01-di-phase-host/pre-install-backups/`, independently comparing every file. Atomically replaced the **user VST3** with the verified development build and checked every file hash plus strict deep codesign. The **system VST3 remains unchanged**: creating a staged replacement under `/Library/Audio/Plug-Ins/VST3` failed with OS PermissionError, and `sudo -n true` reports an admin password is required. This was an OS permission restriction, not an automatic approval-review rejection. No password was requested/read and no security setting was changed. Do not claim both locations were updated.

Restarted Cubase, opened the new test project, and inspected the actual Audio 01 insert editor: direct Cab selectors and the new DI Phase Alignment toggle are present; the old session correctly restores PHASE OFF, LIVE 0.41 ms, REFINED. Independently targeted Cubase PID 44968 with `lsof`: its mapped Funky Moose executable is **the user VST3**, not the old system binary. Read that mapped file and confirmed SHA-256 `5f7bb2921fa5dab0b31f6f1a4b734ccca9465222d43c738b0ba3977c81d69f48`, exactly matching the tested PHASE build. Saved full installation and loaded-identity receipts under `verification/2027-01-01-di-phase-host/` and in the durable host-test directory.

Opened TestGenerator and visually reconfirmed sine 50.0 Hz, -18.00 dB, INPUT GAIN OFF. Stereo Out remained at minus infinity in the mixer; source monitor ON and Capture monitor/arm OFF were observed. Before any buffer change or new recording, the computer tool again reported a locked Mac and failed automatic unlock. Asked Uwe to unlock manually and reply “bereit”. The attempted generator-window close is unverified. No 32/64 driver change, new recording, PHASE toggle or bypass/mode test has occurred in this continuation. No microphone audio was recorded. No system volume/mute or routing changes were made.

Pending: complete the authorized recording/monitoring sequence, verify 128 in the actual driver UI, disarm capture and save the test project. The installed-build identity is proven; **host audio acceptance remains open**. The earlier saved 128-buffer state is historical and was not freshly re-confirmed after this lock. Current machine-readable checkpoint is `progress.json`; later work must preserve this installation/identity evidence and earlier prints.

**Was hätte ich besser machen können?** Inspect system-folder ownership and admin availability before promising a two-location replacement. Verify the actual host-mapped binary independently when an old duplicate must remain, and keep the installation checkpoint separate from unperformed audio tests.

## Cubase phase prints and safe end state — continuation 2027-01-01

Before further work, independently fetched the five known repository histories again and compared all **2418** complete recursive paths, blob contents and SHA-256 values. Preflight exit 0; receipt `/private/tmp/fm-cubase-1.42.0-20261231/phase-host-resume-preflight.json`, SHA-256 `0a3e8253fe365148f5240482976ed03dac6e5c51fac9dc98223c2743e762cfc2`. Other unidentified internal mirrors remain UNVERIFIED. Earlier blocked/checkpoint entries above remain historical; this continuation supersedes only their pending host actions actually performed below.

Read back native CoreAudio **128**, selected/read back **32**, and recorded two post-amp mono PCM24/44.1k 50 Hz prints with the independently identified PHASE development binary. TestGenerator Input Gain OFF; no microphone audio enters these prints. Source monitor ON, source arm OFF; Capture monitor OFF and armed only for the print; Stereo Out minus infinity. No system volume/mute changes.

- Live32: `FM Capture_05.wav`, 152.838639 s, SHA-256 `638478d578ed60a62b4e090fdd2fb69041243e24de9cb5d628411a4dcd812a5d`. Raw DI, 50% PHASE OFF, 50% PHASE ON, 100% Amp, internal Master bypass OFF/ON. Requested Studio during recording: UI explicitly **STUDIO (pending)**; after Stop, **STUDIO 23.49 ms**. Host insert bypass was not tested in this Live32 print.
- Studio32: `FM Capture_06.wav`, 75.800748 s, SHA-256 `e622c3f52ad6469f72495c44a1d42d39452542256e33b4507605fd0c314701c2`. Same DI/PHASE/Wet and Master tests, plus actual host insert bypass/reactivation (gray/blue insert field read back). Requested Live while recording: **LIVE (pending)**; after Stop, **LIVE 0.41 ms**. Recorded prints end before stopped reconfiguration, so those UI observations do not prove an inaudible hardware-output handoff.

Both prints are independently hash-compared to secured full copies in `../FunkyMooseAmp-host-tests/2027-01-01-di-phase-host/secured-phase-prints/`. Initial full scan and reproducible refined plateau analysis are retained in `verification/2027-01-01-di-phase-captures/`. A CUA kernel reset lost unexported event timestamps; the surviving start timestamps are approximate (Live 16:05:04.293Z, Studio 16:07:51.515Z), not reconstructed transition times. The analysis explicitly uses conservative waveform-inferred plateau ranges plus observed action order. It does not apply the obsolete linear DI/Wet-envelope criterion to the new phase-morph transition.

Measured 50% Amp loss relative to the raw DI: Live **-20.925669 dB OFF / -0.072475 dB ON**, Studio **-20.926152 dB OFF / -0.072605 dB ON**. Internal Master bypass and Studio host bypass return the raw DI RMS within 0.000003 dB in their measured plateaus; level agreement alone is not sample-exact host-bypass proof. Max adjacent step in the scanned interior: **0.000745296** Live, **0.000787258** Studio, below the existing diagnostic 0.003 criterion. Longest near-zero run: **1 sample** each, below a 1 ms flat-gap criterion. Excludes the initial 2 s/final 100 ms. These stationary engineering checks are not a real-bass listening acceptance or a universal click-free guarantee.

Early Live32 Performance monitor reported “Keine Audio-Aussetzer erkannt” and low bars with Octaver OFF; this is one observation, not whole-session telemetry. The earlier 32-sample overload was not reproduced in these prints. Its root cause remains unresolved; neither duplicate-plugin scanning nor cached graphics is claimed as its cause/cure.

Selected/read back **64** in native driver settings, but subsequent MixConsole coordinate actions repeatedly returned `-10005 noWindowsAvailable`, including after fresh app selection and a CUA reset. No 64-sample print was recorded. Restored/read back **128** in the actual native CoreAudio popup. Uwe manually disarmed Capture and opened the editor; actual AX readback confirmed Live 0.41 ms / PHASE ON / Wet100 / Master ON. A later attempted driver-dialog access failed before any setting changed; 128 remained in force. Final mixer screenshot confirmed source/Capture arms OFF, Capture monitor OFF, source monitor ON and Stereo Out minus infinity. Issued Cmd+S after that readback. Independently reread project: **335454 bytes**, SHA-256 `8dfb0c759d511213928e79cc588524be26d02f8c01f1a71d19da9c307688bb23`. Preserved original installation checkpoint as `progress-installation-checkpoint.json`; updated `progress.json` and compared its durable local host-test copy byte-for-byte.

Open: new 64-sample host print; real-bass listening/hardware-loopback acceptance; original overload cause. Subsequent rack-depth UI build is a separate development artifact, **not installed over the running, identified test binary**. No release/merge or Windows execution is claimed.

**Was hätte ich besser machen können?** Export each transport/control event to a durable record immediately. An in-memory array can disappear during a necessary CUA reset; future captures will emit/store every event as it happens, and inferred timing will remain explicitly separate from measured timing.

Postwork continuation reconciliation uses the same complete-file/content/SHA method across the five known repository histories; external final receipt `../FunkyMooseAmp-reconciliation-2027-01-01-rack-depth-captures.json`. Preserve the previous installation and phase-host receipts as dated history. Unknown other-machine mirrors remain UNVERIFIED; the 64-sample/overload/listening limitations above remain open regardless of log synchronization.

## Rack-look build installed and Cubase64 acceptance prints — 2027-01-01

Uwe expressly authorized installing the new look, DI/PHASE/bypass/mode testing at 64, investigating the previous 32-sample overload and finishing at 128/save. Before work, freshly fetched all five known histories and independently compared **2428** complete paths, blob contents and SHA-256 values. Preflight exit 0; `/private/tmp/fm-cubase-1.42.0-20261231/rack-host-preflight.json`, SHA-256 `adc9580e5a2f174f03d7b8e712135d129646c6b286ce870d1838081e65648ea0`. Unknown other-machine/internal mirrors remain UNVERIFIED. Earlier pending host/installation statements above are historical; this continuation supersedes the completed actions only.

Saved and quit Cubase normally (the first save UI observation timed out, so do not claim that first command alone proved persistence). Independently verified no Cubase/scanner process before installation. Secured and fully hash-compared the previous user VST3 (PHASE binary `5f7bb292...`) and pre-install project. Created a separate test copy **FunkyMooseAmp-Rack-Look-Test-2027-01-01.cpr** beside its existing Audio folder. Installed the previously tested rack-depth VST3 into the user plugin folder with a staged reversible rename; every installed file matches the build manifest, strict deep codesign exits 0. **Ad hoc**, not Developer ID/notarized. System duplicate remains unchanged under the previously documented admin restriction.

Restarted Cubase, opened that exact new test copy and inspected the native amp editor with deeper knobs/sidewalls/shadows. Independently targeted PID **48309** with `lsof` before recording and again after the tests: mapped executable is the **user VST3**, SHA-256 **508b8e2a62617df13633aa3662e10eec553965748f8eeee265a6fcaec51407bd**, matching the new look build. This matters because metadata still reads 1.42.0 and the old system duplicate remains. Installation, mapping/final-state and analysis records are under `verification/2027-01-01-rack-depth-host/`, with durable host copies under `../FunkyMooseAmp-host-tests/2027-01-01-rack-depth-host/`.

Read back native CoreAudio **128**, selected/read back **64**, and recorded Live and Studio cases with the new binary. Reconfirmed TestGenerator sine **50.0 Hz / -18.00 dB / INPUT GAIN OFF**. Source monitor ON/arm OFF, Capture monitor OFF/arm ON during prints; output Stereo Out remained minus infinity. No microphone audio was recorded and no system volume/mute or routing changed.

Both 64-sample cases exercise raw DI0, Amp50 PHASE OFF then ON, Wet100, internal Master bypass/reactivation and actual Cubase insert bypass/reactivation. All accessible control values were read back; gray insert bypass was visually confirmed in Live. Requested the opposite mode during each recording: **STUDIO (pending)** / **LIVE (pending)**. After Stop, actual readbacks **STUDIO 23.49 ms** and **LIVE 0.41 ms**. These are plugin-reported latency readings, not hardware roundtrip measurements. The stopped delay-path restart is outside the prints; do not claim an inaudible hardware-output handoff.

| New print | Duration | 50% PHASE OFF relative to DI | 50% PHASE ON relative to DI | Max adjacent step (scanned interior) |
|---|---:|---:|---:|---:|
| Live64 `FM Capture_07.wav` | 58.501905 s | -20.929416 dB | -0.072669 dB | 0.000693202 |
| Studio64 `FM Capture_08.wav` | 51.709637 s | -20.921866 dB | -0.073126 dB | 0.000740767 |

Both scans: longest near-zero run **1 sample**, no flat gap >=1 ms; adjacent steps below the retained 0.003 engineering criterion. Both internal and host bypass plateaus match raw-DI RMS within 0.000003 dB; that is level agreement, not sample-exact host-bypass proof. Scans exclude first 2 s and last 100 ms. Approximate action UTC timestamps are emitted immediately in tool results and retained in `events.json`; plateau ranges are conservatively verified against the waveform/action order, not treated as exact sample synchronization. No obsolete linear convex-envelope criterion applied to phase morphing. Reproducible script and full per-second nonstationarity measurements retained in `analysis.json`. Every original print was independently SHA-compared with its secured full copy. Existing zero-byte next-take placeholders are Cubase bookkeeping, not additional recordings.

### Controlled 32-sample investigation

Selected/read back native **32**; recorded **78.201429 s Live32** (`FM Capture_09.wav`) and **55.385397 s Studio32** (`FM Capture_10.wav`). Live compares editor open/Oct OFF, editor closed/Oct OFF, then editor open/Oct ON at 40% Mix (-1/+1 Oct both 40%). Studio compares active FFT-Octaver/Mix40 with editor open then closed. All other tone settings retained. Cubase Performance monitor was inspected after each condition: **“Keine Audio-Aussetzer erkannt”** in all five observed conditions, low Real Time/Peak; Studio FFT Peak visibly higher than Live but well below overload. One Live32 plugin UI snapshot read CPU 4.5%; this is a point observation, not a worst-case callback benchmark. All four new prints have longest near-zero run 1 sample; Live/Studio32 max adjacent steps 0.001209140 / 0.000916600. Active octave waveforms use a 1764-sample comparison period; intended octave spectral changes are not counted as dropouts. The previous overload was **not reproduced**, and these short engineering cases do not prove absence of intermittent xruns or cover real-bass playing.

Read the full previously secured OS CPU diagnostic and separate crash report. The CPU report covers 08:51:35–08:53:51 local, process average 66% (90 CPU seconds/136 wall seconds), **35 sparse samples**, action “none”. Its heaviest path includes the main/UI thread, `drawRotarySlider → DropShadow::drawForPath → applySingleChannelBoxBlurEffectInArea` (nested 5/5/4 samples, not additive percentages). Released v1.42.0 source performs rotary shadow drawing without the later cap/shadow cache; current source puts construction inside `cap.isNull()` and the existing GUI regression verifies reuse on repaint. Thus an older **UI shadow/blur cost is evidenced** and caching addresses that repeated work; this OS power diagnostic is not an xrun log and does not establish a unique cause of the earlier 32-sample deadline failure. The separate earlier SIGSEGV's first fault frames are in SynchroArts `libcpsrt.dylib` on the main thread; why that component faulted, and any relation to audio overload, remain unproven. No third-party component or security setting was changed. Raw reports remain local; technical excerpts/hashes/limits are retained in `performance-investigation.json`.

Restored Octaver OFF/Mix0, Live0.41ms, PHASE ON, Amp100, Master ON; stopped transport and disarmed Capture. Selected/read back **128** in the actual native CoreAudio popup, closed settings, inspected final mixer (source/Capture arms OFF, Capture monitor OFF, source monitor ON, Stereo Out minus infinity), then Cmd+S. Independently read and secured byte-identical post-test project: **344880 bytes**, SHA-256 **1346d652a1ab9e8f7f3d96284e0d58452a5d8fa31f98d2e989123655a118d35c**. No further driver change occurred.

Requirement review: requested new-look build is installed and independently proven loaded; 64-sample control/recording cases and five 32-sample comparisons performed; final128/disarm/save verified. Engineering acceptance limits above pass. Real-bass listening/hardware-output acceptance and a unique historical overload root cause remain open. No speculative DSP change, third-party change, merge, numbered release or Windows run. Code-quality review: production code/binary unchanged in this continuation; new work is reproducible bounded PCM analysis, verified receipts and append-only journal history. Previous build/12-test receipts continue to describe the installed binary; no redundant rebuild claimed.

**Was hätte ich besser machen können?** Inspect existing OS diagnostics earlier instead of repeatedly treating all historical failures as one audio problem. Keep main-thread rendering cost, third-party crash location and actual audio deadline failures separate, then run one-variable comparisons before proposing another DSP patch. Preserve approximate event times immediately and keep their uncertainty explicit.

Postwork reconciliation: commit/push this continuation's records on the existing development branch, independently fetch all five known histories, and compare complete paths/every blob byte/SHA-256 plus working files. The new external receipt is `../FunkyMooseAmp-reconciliation-2027-01-01-rack-depth-host.json`; earlier receipts remain intact. Independently compare all verification-record files to the durable internal host-test copy as well. Unknown internal/other-machine mirrors remain UNVERIFIED; method description does not substitute for the receipt's execution result.


## Official 1.43.0 installation / host acceptance checkpoint — 2027-01-02

User authorized official1.43.0 installation and DI/PHASE/internal+host bypass/
Live-Studio monitoring checks at32/64, investigation of historical32 overload,
and final128/save. Before work, freshly fetched explicit source/destination refs
into the independent HTTPS clone and reconciled all eight known histories:
4357 complete paths/every blob byte/SHA-256, current worktrees and release evidence
mirror, exit0. Receipt ../FunkyMooseAmp-reconciliation-2027-01-02-cubase-1.43.0-preflight.json,
SHA256 6d9fd45da027e82cd48bb0365346f7eede68a080b1e936027025599195e22af2.
Unidentified other-machine/internal mirrors remain UNVERIFIED.

Saved the user's latest Light-Depth project and quit Cubase normally. Independent
process check confirmed no Cubase/scanner before plugin replacement. Preserved
latest project/user changes (including the ASR-10 instrument track) and the
previous user VST3 with complete SHA256 readback. Created a separate test copy
FunkyMooseAmp-1.43.0-Monitoring-2027-01-02.cpr beside the existing Audio folder.
Official VST3 ZIP SHA256 9fc09d43ce1043d91a3b1eb837db238630e23dd12c6722e0648a56a614ed3715.
Installed by reversible staged rename; all six files match the checked release;
strict/deep codesign exit0, ad hoc NOT DeveloperID/notarized. System duplicate
remains byte-unchanged. No release/source/DSP change.

Restarted Cubase and opened the exact new test copy. Native editor visibly reads
v1.43.0 / Metal / REFINED / Live0.41ms / 1x15 / PHASE ON / Amp100 / MasterON /
OctOFF Mix0 / TunerON. PID58448 independently maps the USER VST3 executable,
SHA256 d626a0d8fc61ba6bfb384e456eba965801c21ad0444eb2e44926794d34b4f964,
matching the official release. Registry/version text alone was not substituted
for actual loaded-binary identity.

Driver readback128, then selected/read back64 in native CoreAudio settings.
TestGenerator confirmed SINE50Hz/-18dBFS, InputGainOFF. Source Audio01 monitorON/
armOFF -> FMPrint -> Capture inputFMPrint, monitorOFF/armON. ASR track disarmed;
StereoOut minus infinity; system volume/mute unchanged. No play/record command
was issued. Insert clicks then stopped opening the editor; alternate channel
access timed out and reset CUA. Fresh getApp explicitly reported locked Mac and
failed automatic unlock. Requested manual unlock; no attempt to bypass the lock.

At this checkpoint: installation/identity complete, new32/64 acceptance NOT
STARTED, no new captured audio or overload conclusion. Last buffer64, Capture
armed, transport stopped; final128/disarm/save NOT YET DONE because Mac locked.
Durable checkpoint/installation/identity/events in
verification/2027-01-02-cubase-1.43.0 and the matching host-test folder.
On unlock: recheck routing, capture both modes at64/32, compare editor open/closed
holding tuner/Oct fixed, then separately change tuner/Oct, observe host counters
without profiler first; end128/disarm/save. Old reports evidence expensive old
UI shadow blur, not a proven unique audio-overload cause.

Was hätte ich besser machen können? Export each confirmed driver/routing state
immediately; a CUA reset can lose in-memory event arrays. This checkpoint preserves
the emitted event times and explicitly distinguishes installed/loaded from tested,
and requested128 restoration from verified128 restoration.


## Official 1.43.0 Cubase32/64 prints completed — 2027-01-02

User confirmed unlocked Mac and authorized continuation of all32/64 tests,
final128/save. Fresh preflight read/compared all eight known histories, **4367**
complete paths/blob contents/SHA256 plus current worktrees and internal technical
copies, exit0. Receipt ../FunkyMooseAmp-reconciliation-2027-01-02-cubase-1.43.0-resume-preflight.json,
SHA256 1437e5afc44ba1eab8b0846c3c94cb7f9bbe19cf6c50ccda17acf2c2746f1e7f.
Unknown internal/other-machine mirrors remain UNVERIFIED. Earlier locked/pending
checkpoint above is preserved as history and superseded only for completed work.

Tested the actual installed OFFICIAL1.43.0 VST3 in the same dedicated project.
Final independent lsof readback remains PID58448/user VST3, executable SHA256
**d626a0d8fc61ba6bfb384e456eba965801c21ad0444eb2e44926794d34b4f964**.
No reinstall, DSP/source/test/release change. Native CoreAudio confirmed64 after
both64 prints, selected/read back32 before32 prints and confirmed32 before the
final128 restoration. Cubase16.0.10.208/built-in CoreAudio5.3.0.2 at44.1kHz.

Preserved the user's Metal / **1x15** preset, TunerON and ASR-10 instrument track;
the latter stayed disarmed. Do not compare this directly with older4x10's20.9dB
cancellation as though it were the same preset. TestGenerator SINE50Hz/-18dBFS,
InputGainOFF, Audio01 monitorON/armOFF -> FMPrint -> Capture inputFMPrint,
monitorOFF/armON only while recording; StereoOut minus infinity throughout.
No microphone recording, system volume/mute or third-party configuration change.

Every new print covers DI0 with PHASE ON then OFF, Amp50 PHASE OFF then ON,
Amp100, internal Master bypass/reactivation and actual Cubase insert bypass/
reactivation (grey/blue slot visually checked). Opposite-mode requests display
STUDIO/LIVE pending during recording and apply only after Stop:23.49/0.41ms.
Stopped mode reconfiguration is outside these internal prints: hardware-output
handoff and hardware roundtrip remain unmeasured, no gapless claim.

| Actual post-amp print | Seconds | 50% PHASE OFF / ON loss* | Max adjacent step |
|---|---:|---:|---:|
| Live64 FM Capture_11.wav |80.997823|−17.4950 / −0.05387dB|0.000748754|
| Studio64 FM Capture_12.wav |47.998503|−17.4999 / −0.05385dB|0.000757337|
| Live32 FM Capture_13.wav |234.789138|−17.4949 / −0.05397dB|0.001123548|
| Studio32 FM Capture_14.wav |174.229524|−17.5015 / −0.05364dB|0.001138568|

*Fundamental loss relative to coherent half-sum of measured DI/Wet endpoint
magnitudes. Relative to raw DI, PHASE-ON RMS is about−0.0547 to−0.0549dB.
Raw-DI PHASE-toggle RMS difference <=0.000021dB; both internal/host bypass RMS
within0.000020dB of DI. These host level checks are NOT a sample-exact bypass
proof or universal raw-DI transfer measurement; earlier offline endpoint tests
remain separate evidence.

All four full interior scans: longest near-zero run **1sample**, no flat gap>=1ms;
max adjacent steps below retained0.003 diagnostic criterion. Bass midpoint within
retained1.5dB coherent criterion. No obsolete convex DI/Wet-envelope assertion
applied to phase morphing. Script/analyzer exit0 and complete results preserved.
Scans exclude first2s and final100ms; actual file durations include all frames.
Original captures were secured byte-identically and SHA256 compared. Raw WAVs
remain outside Git in host-tests/2027-01-02-1.43.0/secured-prints; technical
manifests/events/full per-second diagnostics are in verification/2027-01-02-cubase-1.43.0.
Event times were emitted immediately, exported after64 and finally after32; labels
normalized for analysis. UTC times are UI completion observations, not exact sample
markers. A duration-derived~0.92s offset only locates conservative cycle-aligned
plateaus; it is NOT measured plugin latency. Plateau windows and their measured
stationarity are recorded explicitly. Small steady wet-cycle variations are
retained, not silently called switching impulses or deleted.

### Historical32-sample overload investigation

Real recording load, no profiler/build/test runner/CPU polling during the intervals.
Cubase Audio-Performance-Monitor was freshly observed in seven conditions:
Live32 editorOPEN/TunerON/OctOFF; editorCLOSED with same Tuner/Oct; editorOPEN/
TunerOFF/OctOFF; same with OctON voices40/40 Mix40; Studio32 editorOPEN/TunerON/
OctOFF; same with OctON40/40 Mix40; editorCLOSED with same active FFT-Octaver.
Five explicit dwell intervals are>=30s; other observations are snapshots, no
invented duration/CPU percentage. Every condition: **Keine Audio-Aussetzer erkannt**,
overload indicator dark and bars below overload. Retained ASR instrument/other
running applications mean this is not an isolated machine benchmark. Mode-vs-mode
Oct cases also differ in tuner; isolated causal comparison is not inferred.

The earlier overload was NOT reproduced. No concrete hot callback exists from
this run to profile, so no profiler perturbation or speculative patch was added.
Old OS evidence still supports expensive uncached shadow/blur painting in1.42;
current cached graphics removes repeated work, but neither proves the historical
xrun cause. Real-bass/listening/interface acceptance, longer reliability runs and
the unique intermittent-overload cause remain open. No all-scenarios inaudibility,
zero-dropout or unique-cause claim follows from these stationary engineering tests.

### Verified end state / review

Restored OctOFF/Mix0, TunerON, Live0.41ms, PHASEON, Amp100, MasterON, 1x15/Metal,
host insert active. Stopped, disarmed Capture; final mixer screenshot confirms ALL
record armsOFF, Capture monitorOFF, Audio01 monitorON, StereoOut minus infinity.
Native CoreAudio AX+ screenshot **128** at16:17:14.775Z, no later driver change.
Returned to exact test project and Cmd+S at16:17:26.938Z. Independently reread and
secured byte-identical actual project: **2831863bytes**, SHA256
**37dad8b5de652d166a22931df063c99a0a73b582599fdc0fdb07d02d0f2c94c6**.
Updated progress.json; preserved pending record as progress-before-resume.json.

Requirement review: requested32/64 engineering captures/control checks complete,
actual release identity and final128/disarm/save verified; limits above explicit.
Code-quality review: no production changes; bounded scalar PCM scan reuses existing
analyzer. New wrapper reads only named generated-tone files, checks expected format,
uses conservative whole-cycle windows and writes full diagnostics before asserting.
No threshold raised after results; no failed evidence discarded or build rerun claimed.

Was hätte ich besser machen können? Raise the native Cubase window explicitly
when coordinate input stops taking effect, before repeating clicks or requesting
manual editor setup. Also keep transport/control timestamps and waveform plateau
locations separate; export checkpoints immediately rather than relying on one
in-memory event array. These measures retain reproducibility across CUA resets.

Postwork sync: append existing journals, publish only these documentation/evidence
changes to known main/development copies, fast-forward separate main worktree,
independently fetch/read complete trees/every blob byte/SHA256 across known histories
and compare the complete technical-record mirror. Actual receipt is external:
../FunkyMooseAmp-reconciliation-2027-01-02-cubase-1.43.0-completed.json.
Its actual execution/exit0, not this procedural description, establishes the check;
unidentified copies remain UNVERIFIED. Tags/ZIPs and installed binary remain unchanged.
