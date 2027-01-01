# Bass blend, cabinet controls and depth concept — 2027-01-01

## Scope and preflight

User request: fix the loss of bass notes, repair cabinet selection and first show a visual mockup with more depth and character. Work is isolated on `codex/bass-cab-design`, based on `413cc790ded5d9bd62c221f08cc6bb0086518418`. No release tag or installed Cubase plugin is changed.

Before changes, independently fetched the known GitHub histories into the existing separate HTTPS clone and compared complete recursive file lists and every blob's content and SHA-256: main 558 files, implementation 483, audit 304 and v1.42.0 483 (1828 comparisons). Receipt: `/private/tmp/fm-cubase-1.42.0-20261231/repair-mockup-preflight.json`, SHA-256 `bb5663764a2955bdac727b9dd8ad268fa6154c942a1f3bf73dbcac562d40437f`. Read the existing Cubase and changelog records. Historical unique entries remain in their originating histories. Separate internal/other-machine copies are unidentified and **UNVERIFIED**; this is not a claim that every possible logbook agrees.

## Bass: diagnosis, not a completed repair

The prior real Cubase prints establish ~20.93 dB cancellation at 50 Hz and ~169.7 degrees DI/Wet phase separation. Buffer alignment alone does not align the tone filters' phase. Added reproducible `BassBlendCharacterisation`: 44.1 kHz Live, 64-sample blocks, engineering sine at -18 dBFS, effects disabled, amp on/off and cabinet OFF / 4x10 / 1x15, at low B / E / 50 / A / 110 Hz. It measures stationary RMS and fundamental phase after settling. The exact settings and computation are in `tests/BassBlendTests.cpp`; report in `docs/verification/2027-01-01-bass-cab/bass-ablation.txt`.

This is an ablation with controlled settings, not an exact replay of the saved Cubase preset. It isolates phase contributions from both the amp and cabinet. The equal-fundamental-level column is a calculation from measured phase, not an output gain applied to the audio. The executable's success means valid finite measurements, **not** acceptable bass blending. No threshold was relaxed and no DSP correction has been committed.

A required user choice is pending: retain completely unprocessed DI at 0% and develop a separate phase-alignment design, or allow cabinet coloration on DI through a shared cabinet path. A common cabinet alone does not resolve the amp's own phase rotation. Do not silently change existing DI semantics or apply a blanket polarity flip / compensating gain.

## Cabinet repair

Replaced the transient popup with four always-visible controls: OFF, 4x10, 1x15, CUSTOM IR. LOAD IR is a separate button. Existing `cabType` indices and parameter ID remain unchanged; gestures use the parameter's own range conversion. A loaded custom IR can now be reselected without reopening a file chooser. Host automation and restored parameters update the selected state without another host notification. Selected controls receive an actual cyan highlight in the LookAndFeel, with smaller type for the narrow labels. Selection and response screen occupy separate regions; no overlay component is added.

Confirmed in source: old CUSTOM selection always launched the file chooser, and the popup callback captured a raw editor pointer. Removing the popup removes that callback lifetime risk and dependence on host popup interaction. The user's complete inability to select cabinets in the released Cubase instance has **not** been reproduced directly in that host during this work; do not claim a proven host-specific root cause. Existing safe file-chooser lifetime handling is retained. An empty custom-IR slot still passes through until a file is loaded; selection does not invent an IR.

Editor tests exercise all four selections via JUCE button dispatch, hit testing under the real scaling transform, host parameter readback and selection-state feedback for 18 skins at both 1024 and 1440 widths. Initial test failure exposed an invisible test editor and a timer observation taken too early; the harness now mimics the host's visible editor and services the message loop. It was not a production Cab hit-test failure. These are GUI integration checks, not a new Cubase acceptance recording.

## Approved design and native implementation

Generated with built-in Imagegen using the existing classic UI as reference. [Mockup and exact prompt](design/2027-01-01/PROMPT.md). Direction: machined dark metal, recessed displays, tactile knurled knobs, restrained fasteners and moose identity; cyan and amber retained. The source image is a concept, not a screenshot. User subsequently approved: “ok mach weiter , und ja so soll der amp aussehen!!”. Implemented its material direction in native JUCE controls: deterministic brushed-metal panel texture, nested milled bevels, inset glass lips, fasteners, amber hardware switches, a larger wordmark and larger tactile knobs. Retained existing host/preset/skin controls that the concept simplifies. Cab selectors now sit below the display as in the mockup. No new processors or claimed phase fix are shown.

The full background, including grain and screws, remains cached. Static knob caps and their two blurred shadows are rendered once per fixed control size at 2x and reused across controls; only pointer/tick/arc work changes during automation. Toggle shadows use a crisp offset shape instead of a per-paint blur. Added a cache-build counter check: after warming the real editor, a parameter change and repaint must not rebuild any cap/shadow. This is a deterministic implementation check, not a measured cure for Cubase's 32-sample overload. Native screenshots are recorded separately from the concept.

## Review and verification

Requirement review: cabinet selection and loading are separated, parameter compatibility retained, visual concept delivered first and, after explicit approval, its material direction implemented in the native editor. Bass repair remains open pending DI semantics; no false completed-bass claim. Cubase validation and listening acceptance of a future DSP repair remain open.

Code-quality review: UI-only production changes; no audio callback changes, extra latency or audio-thread allocation added. Removed asynchronous raw-pointer popup callback. Existing IR worker and SafePointer file chooser remain intact. Development build metadata still reads 1.42.0; this is not a new numbered release. Universal macOS artifacts are ad-hoc signed local builds, not Developer ID signed/notarized; Windows and installed-host acceptance are not part of this verification.

Final build/test and reconciliation evidence is recorded below after readback.

## Verification receipts

JUCE 8.0.10 CMake configuration: Release, macOS `arm64;x86_64`. Universal VST3, AU and Standalone build completed with exit 0. `lipo` independently reports both architectures for the VST3. Strict deep codesign verification passed for this **ad-hoc** development VST3; no Developer ID/notarization claim.

The first approved-native-UI full suite passed 11/11, exit 0 (`full-suite.log`, 80.19 s). After final paint/compositing polish, reran the final editor suite: exit 0, 67.70 s (`final-editor-tests.log`), including 18-skin/two-size checks, visible cabinet hit targets, automation, cap opacity and cache reuse. BassBlendCharacterisation is measurement-only, not a passed bass repair. The other ten final-state tests also passed, exit 0, 51.62 s (`final-other-tests.log`): nine regressions plus one measurement-only bass characterisation. Together the two final commands cover all eleven registered checks at the current source, not a claimed completed DI repair. Native screenshots at 1024/1440 and exact source/binary hash manifests are preserved under `docs/verification/2027-01-01-bass-cab/` after the visual polish readback. No Windows run or new installed-Cubase test is claimed. Cubase's buffer and saved project were not touched in this work (previously confirmed at 128).

Final reconciliation method: commit and push the isolated branch, fetch it and the known main/implementation/audit/tag histories into the independent HTTPS clone, compare complete recursive file lists and every blob byte/SHA-256 against local Git, and compare the current branch to working files. The external receipt is `../FunkyMooseAmp-reconciliation-2027-01-01-bass-cab-design.json`. Historical branches/tags are preserved at their own revisions; their unique records are not overwritten or claimed identical to the new branch. Unknown other-machine mirrors remain UNVERIFIED. Publishing a release or merging into main is not part of this change.

## Was hätte ich besser machen können?

The original DI blend tests used neutral paths and therefore verified delay alignment without exercising the amp/cabinet phase. Add bass-frequency, level-matched endpoint cases with the actual tone filters before calling a blend musically safe; also make test editors visible before asserting their mouse hit targets. Keep the known failing musical requirement distinct from a passing measurement executable. Inspect actual rendered snapshots as well: cache-reuse assertions cannot detect a well painted over a cap or a translucent drawing opacity inherited by a bitmap. Visual readback caught both, the drawing order and explicit opaque bitmap compositing were corrected, and a pixel-brightness regression now protects the cap.

## Continuation: DI decision confirmed — 2027-01-01

Uwe chose fully unprocessed DI at 0% Amp and authorized phase repair, tests, build and Cubase verification. The earlier pending-choice record above is historical. Implementation and current proof status are recorded in [DI_PHASE_ALIGNMENT_2027-01-01.md](DI_PHASE_ALIGNMENT_2027-01-01.md); the bass repair is not declared host-accepted by the earlier design checks.
