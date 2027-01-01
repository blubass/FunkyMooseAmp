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
