# Changelog

All notable changes to this project will be documented in this file.

---

## Official 1.43.0 Cubase32/64 acceptance — 2027-01-02

- Completed four actual post-amp generated50Hz recordings in both Live/Studio at
  32/64 samples with DI0/50/100, PHASEOFF/ON, internal/actual host bypass and
  deferred mode requests. Actual official VST3 mapped-file SHA256 reverified.
- Preserved user's1x15 preset: half-blend loss~17.5dB OFF/~0.054dB ON versus
  coherent endpoint magnitudes. All scans maxstep<0.003, longest nearzero1sample;
  seven host performance observations show no detected dropouts. Historical32
  overload not reproduced; unique cause and real-bass/hardware acceptance open.
- Confirmed native128, all armsOFF, Capture monitorOFF, Live/PHASEON, then saved
  and independently secured actual project (SHA256 in final-state.json). Previous
  blocked checkpoint retained; full numerical/event/identity/manifests archived.
- No DSP/source/build/release replacement. Existing phase journal records exact
  case durations, retained criteria, limits, review and complete known-copy sync.
- Was hätte ich besser machen können? Raise native windows before repeated clicks;
  export event checkpoints and distinguish approximate UI timing from waveform time.

## Official 1.43.0 Cubase installation checkpoint — 2027-01-02

- Installed the checked official VST3 reversibly; previous bundle/latest user
  project retained. New dedicated test copy; Cubase's actual mapped binary SHA256
  matches1.43.0. macOS remains ad hoc, not DeveloperID/notarized.
- Native buffer128→64 confirmed, signal/routing ready. Before any new recording,
  CUA timed out and then explicitly reported Mac locked; manual unlock requested.
  New32/64 acceptance NOT STARTED; last buffer64, Capturearmed, transport stopped.
  Final128/disarm/save remains pending; no new overload/click result claimed.
- Complete preflight4357 paths/contents/SHA256 across eight known histories passed;
  unidentified mirrors UNVERIFIED. Technical receipts in
  docs/verification/2027-01-02-cubase-1.43.0; existing phase journal appended.
- Was hätte ich besser machen können? Export driver/event checkpoints immediately,
  and keep installation evidence distinct from pending host acceptance.

## 1.43.0 — Published — 2027-01-02

- PR#5 merged into main; v1.43.0 tagged at6a455a7 and published with all five
  macOS/Windows ZIPs and SHA256SUMS.txt. New sculpted/lighted UI, direct Cab
  controls and DI bass-phase alignment included; compatibility/limits retained.
- Fresh tag CI: macOS12/12, Windows11/11, VST3 pluginval5 and AU validation passed.
  Final PR ASan/UBSan11, TSan and RTSan passed. All draft ZIPs inspected, all six
  public downloads independently rechecked without authentication (HTTP200,
  SHA-256, CRC, embedded1.43.0 version/architectures; strict macOS signature check).
- Both READMEs use the real tag-built1.43.0 Metal render; old preview preserved.
  macOS remains ad-hoc signed, not DeveloperID/notarized; historic32-sample cause
  and real-bass listening remain open. No Cubase/driver settings changed here.
- Selected evidence and original failures preserved under
  docs/verification/2027-01-02-release-1.43.0; known-copy complete reconciliation
  follows the procedure in docs/RELEASE_1.43.0_2027-01-02.md and external receipt.
  Unidentified mirrors remain UNVERIFIED; original rejected local workflow commit
  retained as raw object/patch, not a falsely claimed GitHub backup ref.
- Was hätte ich besser machen können? Check OAuth scope before workflow edits;
  use state-driven GUI waits and verify the actual public binaries before claims.

## 1.43.0 — Release preparation — 2027-01-02

- User authorized merging the current look/bass-fix branch into main and publishing
  a new release with all macOS/Windows downloads. Chose the next minor 1.43.0;
  CMake remains the single binary-version source. Existing tags/assets preserved.
- Includes smoothed DI bass-phase alignment with raw0/Wet100 endpoints and appended
  PHASE control; old sessions/presets opt in explicitly. Direct Cab choices and
  the cached, sculpted metal/light UI are included. Known low-blend/custom-IR,
  listening and historical overload limitations are retained in release notes.
- Preflight fully read/reconciled six known histories, 3008 complete paths/blob
  contents/SHA-256; receipt /private/tmp/fm-release-1.43.0-preflight.json,
  SHA-256 45f5b29f8c19ac8ec05ac3ce28253f93887d79cdd5173354bd7272884f7e65ac.
  Unknown internal/other-machine mirrors remain UNVERIFIED.
- Merged main's README publication history into the development branch. The sole
  CHANGELOG conflict was resolved only after proving the shared entry occurs once
  and the entire older historical tail is byte-identical; unique records retained.
- Release workflow retains gated cross-platform validation and a draft-only
  publisher; updated its notes to the actual new look/DI changes and limits.
  Fresh head/merge/tag validation, package inspection and publication remain pending.
- Was hätte ich besser machen können? Keep version, tagged binary provenance and
  visible release state synchronized; do not treat prior local development tests
  as fresh cross-platform release evidence.

- Release CI integration: the fixed ASan/UBSan target list predated the new bass/
  phase executables. Added sanitizer-only build dependencies so the full registered
  suite actually runs them; no test removed and no audio calculation changed.

- First macOS release CI exposed a Cabinet highlight test race: parameters/hit
  targets and all audio tests passed, but fixed CFRunLoop waits did not guarantee
  timer refresh. The GUI harness now waits for the actual state with a 1 s bound;
  every original assertion remains. No production UI/DSP change or test skipped.

## README presentation — 2027-01-02

- Uwe requested the new plugin image on the public GitHub README. Replaced the
  old release screenshot in English and German with the current native Metal
  editor render (1440x810, SHA-256 `761139eeb49d7de287640e4da05430d6bc44371989eb9419ca49d6f2cc366655`).
- Captions explicitly identify a development preview. Published downloads and
  release tags are unchanged; this documentation-only main update does not merge
  the pending UI/DSP development branch. Image, relative links and dimensions
  independently checked locally; final GitHub render/content checks and complete
  logbook reconciliation recorded in the external README receipt.
- Preflight: five known histories, 2448 complete paths/blob contents/SHA-256;
  receipt `/private/tmp/fm-cubase-1.42.0-20261231/readme-light-preflight.json`,
  SHA-256 `985a446d3b6d2e9c121328aa7a5a1a536a5c048ccfe7472b2ebf7c4011260418`.
  Unknown internal/other-machine mirrors remain UNVERIFIED.
- Was hätte ich besser machen können? Update the public README image alongside
  visible design milestones, and label previews so visitors can distinguish the
  current development appearance from the existing release downloads.

## Unreleased — Stronger lighting and convex hardware — 2027-01-02

- Added broad studio reflections, cyan/amber spill and deeper panel/glass bevels.
  Knobs now have a convex lit face, strip-light reflection, machined chamfer and
  taller visible sidewall; all static lighting/shadows remain cached.
- JUCE 8.0.10 universal macOS builds pass; EditorPresentation passes 18 skins at
  two sizes, including cache reuse and Cab/PHASE/control access. UI-only change.
- Installed the verified user VST3 after backup and independently confirmed the
  exact new binary loaded in Cubase. Preserved the user's Metal/1x15 settings;
  saved a distinct design project and left the editor open. No driver changes.
- Full evidence, limits and reflection: docs/BASS_CAB_DESIGN_2027-01-01.md.

## Unreleased — New-look Cubase64 verification — 2027-01-01

- Installed the verified rack-depth user VST3 after full backup; independently
  confirmed Cubase's mapped executable hash, not merely version metadata.
- Recorded Live/Studio64 DI0/50/100, PHASE OFF/ON, internal/host bypass and pending
  mode-change cases. Measured midpoint loss with PHASE ON ~0.073 dB; no interior
  flat gap >=1 ms. Stopped hardware-output handoff and listening are not captured.
- Ran five editor/Octaver comparisons at32; Cubase reported no detected dropouts.
  Historical CPU evidence identifies UI shadow/blur work; current caching avoids
  repeated construction. Prior overload not reproduced; unique cause unresolved.
- Returned/read back128, Capture disarmed, distinct test project saved and secured.
  Full evidence, limitations and concrete reflection: docs/DI_PHASE_ALIGNMENT_2027-01-01.md.

## Unreleased — Rack depth and Cubase phase prints — 2027-01-01

- Adapted the supplied black-rack reference: deeper knurled knobs, directional
  contact/cast shadows, darker Classic metal and pressed switch displacement.
  Shared static cap/shadow cache retained; actual native previews preserved.
- Recorded Live/Studio32 DI/PHASE/bypass prints. At 50% Amp, PHASE improves the
  measured 50 Hz cancellation from ~20.93 dB to ~0.073 dB in both modes.
  No interior flat gap >=1 ms; stopped mode pending/readback observed separately.
- Driver restored/read back at 128; source/Capture disarmed, project saved and
  independently hashed. 64-sample print remains blocked by computer-control
  coordinate errors. Original 32-sample overload cause remains unresolved.
- JUCE 8.0.10 universal VST3/AU/Standalone build and 12/12 CTest pass.
  Strict ad-hoc signature/file-integrity checks pass; new UI build not installed.
- Full current evidence/limits/reflection: docs/DI_PHASE_ALIGNMENT_2027-01-01.md
  and docs/BASS_CAB_DESIGN_2027-01-01.md. Historical pending entries below retained.

## Unreleased — Raw-DI phase alignment — 2027-01-01

- User confirmed fully unprocessed DI at 0% Amp. Added smoothed, unity-magnitude
  lattice phase alignment for the partial DI blend's built-in amp/cabinet paths;
  raw 0% and Wet100 remain sample-exact, with no added buffering latency.
- Added append-only PHASE automation/control. New instances ON; old saved sessions
  and user presets retain OFF until explicit opt-in; ORIGINAL stays unaligned.
- JUCE 8.0.10 universal VST3/AU/Standalone builds, 12/12 tests and pluginval 5 pass.
  The 50 Hz Cubase-style offline case improves from ~20.9 dB loss to ~0.07 dB;
  expanded low-blend probes retain up to 1.49 dB loss. Full evidence and limits:
  docs/DI_PHASE_ALIGNMENT_2027-01-01.md.
- Cubase installation/print acceptance is blocked by the locked Mac; asked for
  manual unlock. Installed plugins and buffer were not changed. No host-pass claim.
- Was hätte ich besser machen können? Test the entire blend sweep, not just its
  midpoint; retain failing baselines and verify raw endpoints separately.

- Cubase continuation: saved a separate test copy, installed and fully verified
  the user VST3, and independently confirmed Cubase maps its exact new binary.
  Old system copy is backed up but unchanged (admin password required). TestGenerator
  settings confirmed; another Mac lock blocked the 32/64 recordings before any
  buffer change. Driver-128 confirmation and final project save remain pending.

## Unreleased — Bass/Cab repair and design concept — 2027-01-01

- Replaced cabinet popup with direct OFF / 4x10 / 1x15 / CUSTOM IR selectors
  and a separate LOAD IR button; retained host parameter IDs/indices, added
  selection highlighting and scaled hit-target/automation checks.
- Added a bass-frequency amp/cabinet ablation; it documents the DI cancellation,
  **does not fix it or count its measurement success as musical acceptance**.
  DI semantics choice and a verified DSP repair remain open.
- Added a depth/character mockup with its exact Imagegen prompt, then implemented
  the explicitly approved direction in the native UI: brushed-metal bays, machined
  bevels, screws, inset glass and larger tactile knobs, retaining cyan and amber.
  Cached static knob caps/shadows and eliminated per-paint toggle blur; verified
  cache reuse under parameter repaint. Cubase CPU/32-sample acceptance remains open.
- Details, limits, verification and reflection: docs/BASS_CAB_DESIGN_2027-01-01.md.

## 1.42.0 Cubase acceptance — 2026-12-31 — In progress

- Installed official 1.42.0 VST3 at both existing user/system paths after verified
  backups; full installed file hashes and codesign integrity checks pass. These
  signatures are **ad hoc**, not Apple Developer ID or notarized.
- Cubase registry reports 1.42.0, user VST3 path and 18 samples. After manual insert
  setup, the loaded editor visibly shows v1.42.0/REFINED; Cubase's mapped user VST3
  executable and all six file hashes independently match the official release.
  Saved a durable new test project and secured historical prints.
- Startup scan eventually completed after a duplicate-entry timeout. Duplicate
  scan is a hypothesis, not a proven cause of the 32-sample overload.
- Buffer visually confirmed at 128; no buffer change or new audio test yet.
  Insert setup is complete; post-amp routing needs a manual unblock. DI/bypass/mode/32-sample
  acceptance remains pending; details in docs/CUBASE_1.42.0_2026-12-31.md.
- Was hätte ich besser machen können? Distinguish ad-hoc integrity from Developer
  ID signing up front, inventory duplicate paths and verify the host-loaded instance.
- Continuation 2027-01-01: recovered autosave after a main-thread Cubase crash;
  diagnostic preserved, plugin causality unproven. At 44.1 kHz/32 samples,
  ≥129 s closed-editor/Oct-off and ≥138 s open-editor/Oct-on monitoring show no
  host-reported dropouts. Recording load/acoustic acceptance remains open.
  Restored and visibly confirmed 128. DI/internal/host bypass controls and both
  deferred Live/Studio state transitions read back correctly. OS aggregate CPU
  report identifies main-thread rotary-shadow painting as an optimisation lead,
  not a proven audio-overrun cause. Capture routing still needs a manual unblock.
- Capture follow-up 2027-01-01: solved native routing via popup search + Return;
  secured actual post-amp control and Live128/Studio32 recordings. All fourteen
  measured DI/internal/host-bypass transitions have ~15.964ms 10–90% ramps, bounded
  sample steps and no flat gap ≥1ms in the analyzed signal. Host reports no
  Studio32 audio dropouts; restored/read back 128 and saved the project.
  Found reproducible **~20.93dB loss at 50Hz in the 50% DI/Wet blend**, with ~169.7°
  phase separation. Smooth fades do not establish bass/punch preservation.
  A small stationary Studio envelope deviation is retained as a flagged diagnostic;
  the stopped mode handoff remains acoustically uncaptured. No DSP binary change.
  Full evidence, limits and reflection: docs/CUBASE_1.42.0_2026-12-31.md and
  docs/verification/2027-01-01-cubase-captures/.

## 1.42.0 — 2026-12-31 — Published

- Merged PR #4 with history preserved at 24f0812; annotated v1.42.0 targets that
  exact merge, whose complete tree equals reviewed head 6002710.
- Fresh tag CI 52985160093 passes both platforms: macOS universal build, 10 suites,
  AU validation and pluginval 5; Windows x86_64 build, 9 suites and pluginval 5.
  Automatic draft creation/upload succeeds. Redundant identical main CI cancelled.
- Published at 15:07:49 UTC, public/non-prerelease/latest v1.42.0 independently
  confirmed via API. Five ZIPs and SHA256SUMS.txt available. All six public files
  downloaded again: HTTP 200, exact sizes/SHA-256/GitHub digests; ZIP CRC, real
  binary versions/architectures and extracted macOS signatures pass, exit 0.
- English/German homepage release links, 1.42.0 screenshot, framework and test
  descriptions updated; Source/tests/CMake remain unchanged from the release tag.
- Full release record and prior timing/lookup issues retained in
  docs/RELEASE_1.42.0_2026-12-31.md. Final known-copy tree/content/SHA-256 receipt
  is beside the repository. Separate unidentified internal mirrors remain UNVERIFIED.
- Was hätte ich besser machen können? Read the full completed reconciliation
  result before merge; keep the success gate and mutation sequential.

## 1.42.0 release preparation — 2026-12-31

- User authorised merge/publication. PR #4 merged with full history at 24f0812;
  its complete tree equals verified head 6002710. Annotated v1.42.0 targets merge.
- Fresh full preflight: 285/304/483 files across main/audit/implementation, all
  1072 contents and SHA-256 match. Separate internal/other-machine logs remain
  unidentified and UNVERIFIED. Full exit-0 output was collected after the merge;
  the late-read sequencing mistake is recorded, not represented as a prior gate.
- Release record and subsequent actual outcomes: docs/RELEASE_1.42.0_2026-12-31.md.
  Tag builds and package/publication checks are pending; no public release claimed.
- Was hätte ich besser machen können? Wait for and read the complete successful
  reconciliation result before merge; enforce this as a sequential dependency.

## 1.42.0 development — 2026-12-29 — Realtime and DSP improvements

- Implemented the authorised audit priorities on codex/realtime-and-dsp-improvements:
  worker-owned validated IR/convolution handoff and bounded deferred reclamation;
  sample-position MIDI without audio-thread notification posting or long-message
  ownership copies; effective bounded slow Auto-Gain with aligned input reference;
  fixed control-rate EQ/crossover smoothing; residual ADAA output saturation;
  decimated background tuner and faded octave-voice sleep.
- Old sessions select ORIGINAL; new sessions select REFINED, with a saved explicit
  sound-mode switch. Parameter IDs/order and all 15 factory presets are retained.
  Added numerical recovery guards after reproducing permanently silent filters
  following NaN/Inf input. Kept DI/bypass alignment and stopped mode reconfiguration.
- Extracted typed preset tables and narrow DSP includes, protected chain ownership,
  reduced whole-editor repaints, corrected tail metadata and whole-callback CPU scope.
- Complete preflight readback of main/audit: 285/304 paths, 204/223 complete history
  contents, local/GitHub SHA-256 match. Separate internal/other-machine logs remain
  unidentified and UNVERIFIED. Existing unique history is preserved.
- Implementation, current proof status, separate requirement/code-quality review,
  limitations and reflection: docs/DSP_IMPROVEMENTS_2026-12-29.md. Final checks and
  remote readback will be appended after execution; no main merge/tag/release here.
- Follow-up 2026-12-31: reproduced/fixed a dry first-sample fade despite a ready
  restored IR; repeated universal build, 10/10 suites, pluginval and 4/4 local
  ASan/UBSan suites pass. Corrected JUCE package discovery after both CI platforms
  rejected a supported maintenance version via SamePatchVersion; installed-package
  configuration now passes locally. RTSan first CI passes. TSan initially failed
  to link unrelated tests overriding new/delete; now build its actual concurrent
  ownership target. Remote reruns remain separately recorded, never assumed green.
- Intel follow-up: Windows/macOS uncovered host-partition-dependent JUCE IIR
  state snapping, max EQ difference 0.00315329 at one sample. An isolated forced
  Intel-snap probe on ARM reproduced it; sample-clocked REFINED IIR processing
  removes that dependency, while ORIGINAL retains JUCE's old block path. Local
  build/10 suites/pluginval/4 ASan-UBSan suites pass again; remote reruns pending.
- Platform readback: Windows build, 9 suites and pluginval 5 pass; full Linux
  ASan/UBSan 9 suites plus TSan/RTSan jobs pass at 77def77. Complete downloaded
  sanitizer logs contain no runtime diagnostics. Explicit fatal UBSan option added
  afterward and checked locally (4/4) plus actionlint; DSP source is unchanged.
- Intel macOS universal build, all 10 suites and signatures pass. AU validation
  initially cannot discover the component (-50/exit 2), before DSP testing. CI now
  installs/verifies the final signed AU, refreshes the ephemeral runner registry,
  checks discovery, and retains auval logs. Targeted macOS dispatch is running.
- Additional reflection: run architecture-dependent automation probes before
  asserting block independence; the same one-sample case now runs in Intel/Windows
  CI, and AU validation checks the installed signed copy and registration first.
- Final macOS dispatch 52968666937 succeeds: universal build, 10/10 CTest,
  installed AU validation and pluginval 5. All five downloaded CI packages pass
  CRC, real 1.42.0 version/architecture checks and extracted macOS signatures;
  SHA-256 and full raw validation output retained. These are development artifacts,
  no main merge/tag/release; latest remains v1.41.2 by API readback.
- Complete post-push tree/content/SHA-256 reconciliation is recorded beside the
  repository using a fresh independent HTTPS clone, covering the known main,
  audit and implementation copies. Historical entries and prior receipts retained.
  Separate internal/other-machine logs remain unidentified and UNVERIFIED.
- Was hätte ich besser machen können? Test valid-signal recovery after invalid
  input, since a finite-output check alone missed poisoned, permanently silent
  filters. The new regression checks both finite output and recovered signal energy.

## Post-release review — 2026-12-29 — Refactoring and current research

- Reviewed released source at e0e032d without changing production code, installed
  plugins, Cubase or release assets. Work is on codex/post-release-audit-1.41.2.
  Preflight freshly read all 204 known GitHub history/docs/evidence contents and
  compared the complete 285-path tree plus local SHA-256/Git blobs. One transient
  fetch failure succeeded on full retry. Separate internal/other-machine logs
  remain unidentified and UNVERIFIED; prior history is retained.
- Concrete static findings: unsynchronised editor/preset IR access to the running
  Convolution and its ordinary loaded flag; MIDI AsyncUpdater posting plus owning
  long-message copies; global output Auto-Gain state unused; blockwise EQ ramps;
  base-rate final waveshaping; quadratic GUI-thread tuner; permanently active
  octave synthesis; zero tail metadata; public DSP ownership and large preset code.
- Built a fresh isolated Release/arm64 module probe with exact JUCE 8.0.10 commit
  3af3ce0. Initial probe link exit 2 was resolved by linking juce_graphics required
  by the existing broad include header. Corrected build and all three probe runs
  exit 0. Production source remained unchanged; historical missing temporary test
  binaries were not reused, and no new full plugin/CTest/pluginval pass is claimed.
- Reproduced global output Auto-Gain ON/OFF difference 0; identical EQ automation
  through the real 4x AmpBlock at 32/512 samples differs by max 0.028352, RMS
  0.00308436; an invalid existing WAV is accepted/marked loaded. Tuner 8192-frame
  median 48.90 ms on the ordinary test thread; initial pitch confidence 76 ms for
  three synthetic tones, distinct from plugin buffer latency. Isolated output
  waveshaper stress produces a folded 3 kHz component at -46.53 dBFS from a 9 kHz
  input. Octaver-Off still performs its full analysis/voice work. These are bounded
  diagnostic observations, not listening acceptance or a Cubase overload cause.
- Checked current official releases: JUCE 9.0.7 and maintained 8.0.18-security,
  both dated 2026-12-07. Recommend a separately validated 8er maintenance upgrade,
  explicit CI CTest activation and broader RT instrumentation. Apple Clang here
  rejects -fsanitize=realtime (exit 1); upstream LLVM RTSan is a future CI option.
  Reviewed current ADAA/LRU and pruned neural-amp research as experiments, without
  importing external music/models or claiming project-specific quality gains.
- Detailed priorities, source references, separate requirement/quality review and
  limits: docs/REFACTOR_REVIEW_2026-12-29.md; fresh proof under
  docs/verification/2026-12-29-post-release-audit/. Final review-branch content/SHA
  readback is recorded beside the repository; main/release remain unchanged.
- Was hätte ich besser machen können? Test the audible/function-level effect of
  each visible control and compare identical timed automation across block sizes,
  rather than relying only on technical invariant and smoke-test passes.

## 1.41.2 — 2026-12-29 — Published

- Merged PR #2 with history preserved at `65687793ba3c2f78a1649cfa5902f49d0c640797`.
  The annotated `v1.41.2` tag points to that exact merge. Independent tree comparison
  confirms the merge has the same contents as the locally tested release head.
- Published GitHub release v1.41.2 at 21:04:50 UTC and marked it latest. Independent
  API readback confirms public/non-prerelease status, five ZIP downloads and
  SHA256SUMS.txt. All six public download URLs return HTTP 200 with correct sizes.
- Windows tag CI build, artifact checks and VST3 pluginval strictness 5 succeeded
  and report 1.41.2. GitHub could not acquire a macOS hosted runner after repeated
  attempts; its annotations cite macOS ARM runner capacity constraints. The run
  ended failure with macOS cancelled and the automatic release job skipped.
  A subsequent cancellation request found it already completed; no retry is active.
- Published the independently verified local macOS universal build of the same
  source and the unchanged successful Windows CI packages. All five uploaded ZIPs
  were downloaded again: CRC, real binary versions/architectures, macOS extracted
  signatures and SHA-256 checks pass; hashes match original ZIPs and GitHub digests.
  Windows numeric FILEVERSION and string FileVersion/ProductVersion are 1.41.2.
  Corrected the package checker after inspecting JUCE's ResourceRc generator:
  JUCE omits numeric PRODUCTVERSION (zero), rather than emitting the assumed value.
  Original checker and the failed assertion/correction receipt are preserved.
- Local checks remain build exit 0, CTest 6/6, 37 editor renders, VST3 pluginval
  SUCCESS and all three deep/strict signatures plus arm64/x86_64 inspection.
  Current AU validation in CI did not run. No fresh Cubase/Intel DAW or 32-sample
  monitoring verification was performed; previous limits remain open. macOS
  packages are ad-hoc signed, not Developer ID signed/notarized. Release notes
  disclose build provenance and the CI limitation.
- Re-read the immutable tag's complete 267-path tree and 186 history/docs/evidence
  contents; local/GitHub contents and SHA-256 agree. Final main evidence is reconciled
  after this documentation-only commit through the adjacent release reconciliation
  receipt. Separate internal/other-machine logs remain unidentified and UNVERIFIED.
  Historical entries, older proof files, tags and release assets are retained.
- Evidence and separate requirement/quality reviews: docs/RELEASE_1.41.2_2026-12-29.md
  and docs/verification/2026-12-29-release-1.41.2/. Final documentation changes do not
  change the released source or move its tag; their push skips a redundant build.
- Was hätte ich besser machen können? Check runner allocation early and prepare
  the verified local package fallback while CI builds Windows, so a capacity queue
  does not hold up an otherwise verified release.

## 1.41.2 — 2026-12-29 — Release preparation

- User explicitly authorized merging PR#2 into main and publishing a new GitHub
  version with macOS/Windows downloads. Selected next patch1.41.2 after confirming
  publishedv1.41.1, clean source and mergeable PR head5c2025f.
- Before edits, freshly read main's210-path/130-content and PR branch's245-path/
  164-content history/docs/evidence sets; complete contents match prior readbacks
  and independent local SHA-256 checks. All unique prior entries retained.
  Separate internal/other-machine logs remain unidentified and UNVERIFIED.
- Updated CMake's single version source to1.41.2; header branding derives from it.
  Homepage copy now targets the release. Historical1.41.1 verification retained;
  new version renders and build receipts will be recorded separately.
- Updated workflow release highlights for the actual UI/genre changes. Tag builds
  now stage a draft release so its five packages can be independently verified
  before publication. This is a package-check stage, not an extra user approval.
- Local1.41.2 universal build exit0, CTest6/6 exit0,37 actual editor renders,
  VST3 pluginval strict5 SUCCESS/exit0; all three signatures and architectures pass.
  Preserved37 previous1.41.1 renders and its raw LastTest.log, independently hashed,
  before rerunning the shared build tree. New release preview images are separate.
- Pending: guarded merge preserving commit history,
  tagged CI builds, package version/CRC/signature/hash checks, publication and
  final main/tag/logbook readback. No publication claimed at preparation time.
- Was hätte ich besser machen können? Keep version metadata, screenshots and
  release notes together before tagging; check the packaged binaries rather
  than inferring a release version from its filename.

## Unreleased — 1.41.1 development — 2026-12-29 — UI polish and music-style skins

- Implemented the five approved presentation changes: larger/brighter labels,
  larger switches with explicit ON/OFF and keyboard focus, thinner LED arcs and
  restrained glow, readable unit-aware value badges, and a two-row header with
  preset/mode priority. Kept the machined-metal character and classic cyan/amber.
  Inactive controls retain76% opacity; corrected Master-row label/hit-area spacing.
- Added six visual genre themes: Funk/Soul, Rock, Metal, Jazz/Blues, Dub/Reggae,
  Electro/Synth. The12 original skins and automatable skin indices remain intact.
  Genre choice is a separate atomic UI session field, serialized with the session,
  with original-skin fallback for old sessions. It does not change sound controls.
- Skin changes use the existing message-thread timer and rebuild the static cache
  only when the selection changes. Removed the raw-this async skin listener;
  popup callbacks use a SafePointer. No DSP/parameter-layout/audio-callback change.
- Reconciled full210-path trees and130 complete history/docs/evidence contents for
  main890f2d3 and review branch8d417ce before editing; retained the unique review
  entry by branching from it. Separate internal/other-machine logs unidentified,
  UNVERIFIED. Work is on codex/ui-polish-1.41.1; main is unchanged.
- JUCE8.0.10 universal macOS VST3/AU/Standalone build exit0. Current CTest6/6 passes,
  including a new GUI/state test:32 unit-formatted controls, host power binding,
  stable original skin choices, genre state/legacy restore, live genre refresh,
  header non-overlap and inactive contrast.37 actual editor renders cover all18
  themes at1024/1440 plus an open-editor theme switch. Selected renders inspected.
- VST3 pluginval1.0.4 strict5 SUCCESS/exit0, GUI skipped; all three bundles pass
  deep/strict signatures and arm64+x86_64 inspection. No installation performed.
  GUI test initially failed24 image writes at its default output directory;
  fixed the test destination with an explicit build directory and writability
  check, then reran the actual failure case and full suite successfully.
- Local development ZIP hash/CRC and copied bundle files independently verified.
  Evidence and separate requirement/quality reviews: docs/UI_POLISH_2026-12-29.md
  and docs/verification/2026-12-29-ui-polish/.
- GitHub run52605144773 atf247ed6 is SUCCESS: macOS build/signatures/AU validation/
  VST3-pluginval and Windows build/artifact checks/VST3-pluginval all pass. Both
  scans report1.41.1. Uploaded release-macos18181051473 and
  release-windows18181245769; branch dispatch intentionally skips publication.
  CI does not enable CTest;6/6 and37 editor renders are the local checks. Artifact
  digests are GitHub-reported metadata. Complete job logs fetched and hash-receipted.
- Updated the GitHub homepage text in README.md and README_de.md at the user's
  request: clearer product description, current screenshots,6 genre styles plus
  12 originals, formats/build instructions and measured Live/Studio latency with
  host/interface limits. Replaced stale skin counts and unsupported blanket claims.
  Fresh release API read confirms publishedv1.41.1; the new UI preview and CI
  artifacts are explicitly distinguished from that release. Local links/images
  checked; the existing author/license declaration was retained.
- Changes and homepage copy are pushed through draftPR#2 on the feature branch.
  Main/release remain unchanged pending integration. Final complete tree/content/
  SHA-256 readback for known branch copies is retained beside the repository.
- Was hätte ich besser machen können? Establish a writable render destination
  before running the GUI matrix, and inspect the minimum editor size early;
  that exposed spacing errors a build-only check would miss.

## Design review — 1.41.1 — 2026-12-29

- Reviewed the user's new hardware UI using screenshot_v141.png and current
  source at890f2d3. The screenshot precedes the1.41.1 tick-mark/compressor-spacing
  fixes; those existing improvements were accounted for, not proposed as missing.
  No plugin was running for a fresh visual check; no audio/GUI state was changed.
- Suggestions, not implementation: larger/brighter labels at normal window size;
  readable value/unit badges; restrained, consistent highlights; clearer small
  switches and disabled-state legibility; a quieter header and more visible brand.
  Preserve the graphite/cyan/amber hardware character. Prioritize typography and
  switch readability before decorative detail. All skin variants remain unreviewed.
- Before review,210 tracked paths and130 full history/docs/evidence contents
  matched fresh GitHub readback. User README changes and all history preserved.
  Known-copy tree/content/SHA-256 reconciliation is retained beside the repository;
  other internal/other-machine logs remain unidentified and UNVERIFIED.
- Documentation only; no implementation, build or runtime acceptance claimed.
- Was hätte ich besser machen können? Distinguish the dated screenshot from newer
  source changes before suggesting layout changes; next visual pass should use a
  fresh1.41.1 capture at the user's normal editor size.

## Unreleased — 1.40.0 — 2026-12-29 — Version build

- User explicitly selected version1.40.0 (not1.4.0). Updated the CMake project
  version and derive the JUCE plugin version from PROJECT_VERSION to keep all
  generated formats consistent. DSP and parameter identities remain unchanged.
- Before work, freshly read the full known GitHub tree and90 complete history/
  documentation/verification contents, including binary evidence via base64;
  matched169 tracked paths and independently rechecked local SHA-256 contents.
  Separate internal/other-machine logbooks remain unidentified and UNVERIFIED.
- Completed a clean JUCE8.0.10 Release rebuild of source commit768a2b4 before the
  version change: macOS VST3/AU/Standalone, arm64+x86_64. CMake/build exit0,
  CTest5/5, pluginval1.0.4 strictness5 with GUI tests disabled SUCCESS, all three
  bundles pass deep/strict ad-hoc signature checks and architecture inspection.
  Full logs retained at /private/tmp/fm-build-2026-12-29 pending final evidence.
- Rebuilt1.40.0 locally: all three universal formats, CTest5/5, pluginval strict5
  SUCCESS and deep/strict signature checks exit0. All packaged Info.plists report
  1.40.0; copied files hash-match, ZIP CRC passes. Local universal package:
  FunkyMooseAmp-builds/FunkyMooseAmp-1.40.0-macOS-universal.zip, SHA-256
  49ce5be581dfa32fdad6e2b8f38e1a99fa9dc70748046dea5a01019fe49914e4.
- First dispatch52522821561 exposed a retired macos-14 runner before compilation
  (unsupported macos-14-arm64-us-default). Updated only the macOS label to macos-15
  via the GitHub connector, commit3adf2b2; independently fetched and fast-forwarded
  locally. GitHub's retirement notice confirms the replacement label:
  https://blog.github.com/changelog/2026-10-01-github-actions-macos-14-runner-image-retirement/
- Corrected dispatch52523406751 at5b958a6 is SUCCESS: macOS build/signatures/AU/
  VST3-pluginval and Windows build/artifact checks/VST3-pluginval all pass; both
  scans report1.40.0. Uploaded release-macos18146236951 and release-windows18146341735.
  Superseded first run cancelled; no Windows failure inferred from cancellation.
  No tag/public release created. CTest ran locally; GUI/Intel runtime and prior
  Cubase limitations remain open. No plugin installation or Cubase setting change.
- Full evidence, exact commands/exit codes, artifact/source-log receipts and review:
  docs/BUILD_1.40.0_2026-12-29.md and docs/verification/2026-12-29-build-1.40.0/.
  Final independent known-copy tree/content/SHA-256 reconciliation is retained
  beside the repository; unidentified internal copies remain UNVERIFIED.
- Requirement review: exact user-selected version is the single source for JUCE
  metadata. Quality review: minimal CMake change; existing production logic intact.
- Was hätte ich besser machen können? Confirm the exact three-part version before
  starting a potentially long release build; retain source/exit-code provenance
  so a successful prior-version build cannot be confused with the new version.

## Unreleased — 2026-12-29 — Cubase transitions, CDC and profiler-free controls

- Reconciled all159 known tracked paths and81 full history/docs/verification
  contents with GitHub at25e3b3a before work; unrelated internal copies remain
  unidentified and UNVERIFIED. Preserved historical entries and original takes.
- Found CDC ON host-deactivating the Amp when armed. Turning CDC OFF restored
  active processed monitoring; intentionally kept OFF in the saved test project.
- Recorded seven Live/128 DI/internal-bypass/host-bypass changes and three
  Studio/32 DI changes. Dated PCM24 analyzer exit0: all ten ramps have16ms10–90%
  duration, consistent with20ms smoothing; no diagnostic abrupt step/flat1ms gap.
  Stationary50Hz criteria do not prove subjective inaudibility or hardware timing.
- Verified recording defers Live/Studio both directions until Stop, displaying
  0.38/21.58ms afterward. Actual stopped restart audio remains UNVERIFIED: system
  loopback start rejected by the tool's audio-input-model requirement.
- One32-sample Octaver stress xrun coincides with native sample start. Two further
  120s no-profiler control recordings (editor closed/open) had no logged dropouts
  at observed reset/end checkpoints. Earlier overload cause remains unproven;
  substantial GUI drawing is a candidate cost, not a confirmed cause. No
  speculative production-code change or new build/CTest/pluginval claimed.
- Secured13 independently hash-verified short WAV/project copies. Restored128,
  Stereo Out -infinity/mute OFF, Live/OctOff/Mix0, stopped/unarmed, closed editor,
  disabled Punch-Out, restored locators and saved project. A fader double-click
  briefly reset0dB during the blocked loopback preparation; safely restored and
  documented. System volume/mute unchanged.
- Added dated evidence, numerical analyzer and Cubase monitoring notes to the beta
  guide. Requirement and quality reviews distinguish covered/open cases in
  docs/CUBASE_TRANSITIONS_2026-12-29.md. Final known-copy reconciliation is recorded
  beside the repository; separate unidentified histories remain UNVERIFIED.
- Was hätte ich besser machen können? Check CDC and processed output before
  armed tests; establish profiler-free baselines before intrusive sampling, and
  verify fader values using proven controls before unmuting.

## Unreleased — 2026-12-29 — Cubase DI/bypass plateaus; 32-sample comparison

Request: continue DI blend, both bypass paths and the 32-sample overload diagnosis;
restore 128 and save/clean the test project. Overload causality remains open.

History reconciliation
- Fresh complete GitHub tree at 6cd8aca matched all 143 local tracked paths/blob
  IDs and all 63 known history/documentation/verification text contents/SHA-256.
  Previous continuation baseline also matched. Separate internal/other-machine
  FunkyMoose history remains unidentified and UNVERIFIED; no unique record removed.

Changes, decisions and actual checks
- Recovered a newer Cubase backup as Ohne Titel-02.cpr, retaining earlier CPR/WAVs;
  located one missing historical raw take in the original temporary Audio folder.
- Secured paired raw/post-Amp cases with static DI0, Wet100, Blend50, internal
  Master Off and actual Cubase Insert Bypass. Parameter values checked stopped.
  At 128, raw references align exactly modulo 960 samples. Five-second templates:
  Blend50 differs from half DI + half Wet by 9.37223e-7 peak, both bypass plateaus
  differ from DI by at most 1.19209e-7 (one PCM24 step). Assertion script exit 0,
  threshold 2e-6. This stationary 50Hz check does not prove absolute PDC, broadband
  phase, transition smoothing/clicks or real bass attack/tracking performance.
- At 32, recorded active/closed editor (20.73s), fully deactivated/closed (28.03s),
  and active/open editor (27.75s). Overload dark at observed checkpoints, peaks
  roughly 21/15/19%; last two display no audio dropouts. Sampled collection windows
  are not a complete reset xrun counter. Seconds 2..18 of raw/deactivated audio
  are exactly periodic; active prints have small cycle differences below 1e-4.
- Earlier overload NOT reproduced. Whole-host CPU is higher with editor open,
  and source has full-canvas timer repaint, but no causal proof. No speculative
  rendering/DSP repair. A native-control timeout sample shows ordinary main-thread
  event wait and continuing BAIOS work, not the previously repaired lock inversion.
- Uwe restored 128 manually during a control outage; control then recovered.
  After a final 32 comparison, independently restored/read selected 128 again.
  Final Stop visually checked, editor closed, both record arms off, source monitor
  on, capture monitor off. Master/insert active, Live, Wet100; both locators 1.1.1.0.
  Audio selection auto-arm ON and temporary channel shortcut unassigned already
  matched original values after restart. Project saved; system volume unchanged.
- Seventeen short recording/project copies independently SHA-256 verified against
  originals. Added bounded-memory analysis and reproducible paired-case assertions,
  full facts, profiler excerpts and continuation report. Long/older takes preserved.
- No production source/binary or existing test changed; no new build/CTest/pluginval
  claimed. New numerical assertion checks and independent copy checks exit 0.

Two-part review
- Requirements: static DI/bypass, recording evidence and return to 128 verified;
  historical overload cause and dynamic/broadband/hardware/PDC acceptance remain open.
- Quality: raw-only alignment avoids output-fitting a false pass; phase ambiguity
  and bounded inspection windows explicit. All historical records retained.
  Details: docs/CUBASE_CONTINUATION_2026-12-29.md and its verification directory.

Was hätte ich besser machen können?
- The right locator accumulated digits (111 instead of 11), so a duration cap was
  never established. Verify both visible locator AND finalized test-file length
  before expanding a recording matrix. Use fresh AX indices and deliberate single
  edit clicks; double clicks and stale window focus proved unreliable.

Known repository copies receive independent post-push full-tree/content/SHA-256
readback in the adjacent reconciliation receipt. Other internal copies UNVERIFIED.

---

## Unreleased — 2026-12-28 — Fix synchronous latency-notification lock inversion

Request: clean up Cubase, secure a Post-Amp print, test DI/bypass/mode changes,
find the 32-sample overload cause and return to 128. Full host acceptance is open.

History reconciliation
- Before changes, freshly fetched GitHub tree and all known text records matched
  the independently read local baseline `f2e1a61312d6cd5df8f6f357abde80098b8bf00b`:
  121 tracked paths/blob IDs and 42 history/documentation/verification contents
  and SHA-256 values. Separate internal/other-machine copies remain unverified.
- Historical entries, source-specific evidence and failed attempts are retained.

Diagnosis and code changes
- Two read-only samples of the old Cubase test process consistently showed the
  main thread in applyPendingProcessingMode -> setLatencySamples -> host semaphore
  wait, while BAIOS waited for the JUCE callback lock. Our mode function held that
  lock while synchronously notifying the host: a lock inversion when host graph
  reconfiguration waits for audio work. This is separate from the earlier
  unexplained 32-sample overload indicator and from noWindowsAvailable errors.
- Added a bounded cross-thread listener regression before repairing production:
  original code fails two assertions, exit 1. It checks lock availability and
  prepared-mode publication during synchronous latency notification.
- Keep stopped-mode Octaver/DI/bypass reinitialization under the existing lock,
  publish prepared mode, restore suspension, release lock, then notify host.
  No new audio-callback operation, audio arithmetic or parameter-ID change.

Recovery, actual host checks and remaining tool limits
- Copied the separate test project/files to a dedicated recovery directory and
  independently hashed every copy before ending only our blocked Cubase instance.
  Verified the previously task-installed user VST3 against its receipt, backed it
  up and updated it with the signed fix. No foreign plugin installation replaced.
- Uwe confirmed Cubase's modal restart dialog. Explicit transport Stop followed
  by actual editor changes LIVE 0.38 -> STUDIO 21.58 -> LIVE 0.38ms completed
  without the previous hang. This is not an independent sample-accurate PDC test.
- Recovered test project saved as Ohne Titel-01.cpr; original CPR preserved.
  Temporary channel shortcut was unassigned after recovery, visually checked.
  Reopened CoreAudio settings and independently read 128 samples; no later buffer
  change. Stereo Out stays -infinity; system volume unchanged.
- Coordinate control of several Cubase windows still fails. A window-overview
  attempt also exceeded the requested tool timeout and returned an expired
  continuation. Do not equate these independent tool faults with DSP defects.
- Uwe manually completed group/capture routing and helped open the channel.
  Secured a genuine 18.395-second mono PCM24/48k Post-Amp print. Independent read
  found processed level/harmonics; original/hash plus checked local copy retained.
  Actual audio folder is Music/Cubase Songs/Try/Audio, CPR remains in the temporary
  test folder. Do not silently relocate or discard either source.
- Prepared a continuous DI/Wet/50% reference run with automatic gain corrections,
  comp, gate and MonoMaker off, master 0dB. Capture armed/recording red and Amp
  Monitor On verified. DI0 and Wet100 AX values confirmed; the 50% request timed
  out before verification. New sample showed GUI painting, not the previous
  latency-notification wait. Manual Stop/Save/CloseEditor was requested; current
  transport and last parameter value remain unverified until that is done.
- No passing numerical DI/blend/bypass result is claimed from the incomplete
  take. 32/64 rechecks and the overload cause remain open. Next compare closed
  versus open editor and fully deactivated plugin; bypass keeps DSP warm and is
  not an empty CPU control. No speculative rendering/DSP optimization applied.

Verification / two-part review
- Exact JUCE 8.0.10, Release universal VST3/AU/Standalone build: exit 0. Strict
  signature and lipo checks pass for all three; runtime checks remain arm64 only.
- New focused regression after fix: exit 0. CTest 5/5, exit 0. VST3 pluginval
  1.0.4 strictness 5 without GUI, seed 0x384f10: SUCCESS, exit 0.
- Requirements: the reproduced mode-lock path is repaired and two stopped Cubase
  mode changes observed; a real Post-Amp capture is saved. Complete requested
  monitoring/DI/bypass/PDC/32-sample diagnosis remains blocked, not fulfilled.
- Quality: foreign synchronous host notification no longer spans callbackLock;
  ready state is published first, suspension is restored, and existing numeric,
  allocation, timing, state and tracking checks pass. No general realtime or
  multihost guarantee. Full records: docs/verification/2026-12-28-cubase-host-lock/.

Was hätte ich besser machen können?
- A recursive same-thread lock test would have missed the host's cross-thread
  dependency. Future notification/reconfiguration checks include a synchronous
  host listener probing from another thread before host testing. On a new UI
  timeout, sample both main/audio threads promptly; do not classify every timeout
  as the same tool fault or assume a short requested tool timeout will be honored.

Known repository copies are independently read back after push, comparing full
file lists/blob IDs and all history contents/SHA-256 in the adjacent receipt.
Unidentified internal copies remain unverified; the Cubase task is incomplete.

---

## Unreleased — 2026-12-28 — Cubase input recordings; buffer restored to 128

Request: resume Cubase tests, save first, test monitoring at 32/64 samples,
mode latency, DI and bypass, then restore 128. Full host acceptance remains open.

History reconciliation
- Before this work, all 118 local/GitHub tracked paths/blob IDs and all 39 known
  history/documentation/verification text files matched at
  `de7c9e7c265eaabe4eb143dc7fc99ab0726ff397`, independently read and SHA-256 checked.
  Remote tree rechecked before documentation edits; no intervening branch change.
- Separate internal history/other-machine copies remain unidentified/unverified.
  Historical entries and earlier incomplete-at-the-time reports are preserved.

Changes and observations
- Saved the separate test project first: /private/tmp/fm-cubase-check/Ohne Titel.cpr;
  independently read it and later checkpoints. Final readback 219698 bytes; hash
  and complete input-file facts under docs/verification/2026-12-28-cubase-monitoring/.
- Actual synthetic-input recording with the Amp monitored: 35.4635625 seconds
  at 32 samples and 20.5198542 seconds at 64. Driver values read back in UI.
  Input PCM24 files contain the expected -18dBFS 50Hz sine. These captures are
  pre-Amp, not a proof of processed-monitor signal continuity or DI/bypass/PDC.
- At 32 the red performance overload indicator returned after reset; at 64 it
  was dark at observed checkpoints. Dropout list said none detected, but its
  complete collection interval was not established. No universal xrun-free claim
  and no demonstrated plugin-specific cause. No speculative DSP change.
- Restored 128 and explicitly read back `Einblendmenü 128`. No subsequent buffer
  changes. Output fader stays -infinity; system volume unchanged.
- Added mono FM Print group; routing/print capture remained incomplete. Temporary
  previously unassigned Control+Option+Shift+E opens channel settings, allowing
  the plugin editor to open. LIVE 0.38ms -> STUDIO (pending) was observed, but
  precise record/play state and post-stop applied mode/PDC were not independently
  verified. DI endpoints/blends and both bypass paths remain open in Cubase.
- Main-window clicks failed with noWindowsAvailable; later app access timed out.
  Pending cleanup: explicitly stop transport, confirm applied Live and save,
  remove the temporary shortcut, independently reopen/check 128. Last confirmed
  buffer is already 128; current transport/pending-mode state is unverified.
- Added a dated continuation report and machine-readable observations; the
  earlier report now links to it without removing its historical contents.

Verification / review
- Independent RIFF/PCM24 file analysis and documentation/history preservation
  checks performed; facts/limits distinguished from acceptance. Production DSP,
  test code and plugin binary are unchanged, so previous CTest is not relabeled
  as a new run. Requirement review: save and buffer restoration observed; complete
  monitoring/DI/bypass/mode acceptance still blocked. Quality review: evidence
  records preserve unsuccessful attempts and avoid unsupported DSP diagnoses.

Was hätte ich besser machen können?
- I used the record toggle without an independently visible transport state
  during the mode test. Future host cases first explicitly Stop via the native
  transport command, then Record and verify the red recording state before
  requesting a mode. Also complete a short post-Amp capture before expanding tests.

Known repository copies are independently read back after push, comparing full
file lists/blob IDs and history contents/SHA-256 in the adjacent receipt.
Separate internal copies remain unverified; this is not complete host acceptance.

---

## Unreleased — 2026-12-28 — Cubase preflight; host matrix blocked

Request: test recording monitoring at small buffers, mode latency, DI blend and
bypass in Cubase and repair reproducible problems. This host task remains open.

History reconciliation
- Baseline `6b8ef7452259b4eef95b682142a877c3fa946d1c`: complete 109-file
  GitHub/local tree/blob match; all 30 known history/docs/verification text files
  independently read back and matched by contents/SHA-256 before project changes.
- Separate internal FunkyMoose history and other-machine mirrors remain
  unidentified/unverified. Existing entries are preserved; no global sync claim.

Observed setup and blocker
- Started Cubase Pro 16.0.10.208 arm64 with a separate empty project under
  /private/tmp/fm-cubase-check; no existing music project opened.
- Added the already verified development VST3 to the previously absent user VST3
  directory, recording per-file SHA-256 and verifying signature. No existing
  plugin replaced. Cubase scanned one new effect and loaded FunkyMoose.
- Project 48kHz, built-in CoreAudio 5.3.0.2, original 128-sample buffer changed
  to 32 and read back. A 64-sample option exists but was not tested.
- Input-bus TestGenerator: 50Hz sine, -18dB, INPUT GAIN OFF. Record-armed mono
  amp track monitored this synthetic signal; input -18dB / track about -28.1dB
  and orange monitor state observed. Stereo Out fader lowered to -infinity;
  system volume unchanged. Plugin UI reports LIVE 0.38ms, not a host PDC measure.
- Native app control failed repeatedly, ending with discovery timeout for all
  native apps. User asked to reconnect computer control. Read-only stack sample
  shows Cubase main-loop and BAIOS/JUCE/FunkyMoose callback activity; no proven
  plugin deadlock or xrun cause. Do not repair based on that unconfirmed link.
- Cubase remains open, project unsaved, temporary user plugin installed, buffer
  still 32 (128 restoration pending), output fader down. The observed empty
  preallocated WAV is not a successful recording. Remaining capture/64/PDC/DI/
  bypass/CDC/ASIO-Guard/overload tests are explicitly open.

Independent regression work and verification
- Added explicit 32-sample engine reference/allocation cases, recording-only
  playhead deferral case, and optional --small-buffers timing/finite/latency probe.
  Production DSP, parameter IDs and plugin binaries unchanged; no speculative fix.
- Current test targets built, exit 0; CTest 5/5 passed, exit 0.
  The optional probe also passes functional assertions for both modes at stereo
  48kHz, 32/64/128 samples and 10000 calls per case with active octave/amp/drive/
  comp/Punch/cab, global 50% mix and recording flag.
- Final Live P99.9 times 232.92/423.79/608.17us for 32/64/128. Wallclock maxima
  1782.83/4384.00/1620.92us; one over-budget interval each at 32 and 64.
  Ordinary non-realtime test thread, Cubase running in background: no Cubase
  xrun claim and no bounded scheduling guarantee. Cause unresolved. Initial
  run overlapped CTest; it is retained separately, not silently discarded.
- Added docs/CUBASE_MONITORING_2026-12-28.md and complete focused verification
  records. Full machine stack source stays local; task excerpts and source hash
  are published. No new release or packaged production binary.

Requirements review
- Cubase loading and initial synthetic monitoring are observed. Requested full
  host validation and possible fixes remain incomplete due to the concrete tool
  blocker; processor tests do not substitute for them.

Code-quality review
- Test-only edits preserve production behavior. Timing collection, vector sorting
  and output checks stay outside the measured production callback; timing is not
  used as a flaky CTest gate. Existing allocation/timing suites continue passing.

Was hätte ich besser machen können?
- Save a named test project and capture an early short print before building a
  larger GUI-only workflow. With intermittent app control, that preserves a
  recoverable host checkpoint. Also serialize benchmarks against regression runs
  from the first measurement to separate scheduling contention from DSP cost.

Known repository copies are reconciled again after push using independent full
file-list/blob and SHA-256 readback. The missing internal source remains open.

---

## Unreleased — 2026-12-28 — REAPER host checks and harmonic-safe Live tracking

Request: test Live mode in a DAW, especially latency switching, DI blend and
bypass, then improve octave tracking/sound using concrete evidence.

History reconciliation before implementation
- Complete GitHub review tree at `8bdb40962b53423c70258668ca21a2abcd2c7513`:
  all 93 file paths/blob IDs and all 18 known documentation/verification text
  contents matched local files; SHA-256 values were independently checked.
- Existing history remains preserved. Separate internal FunkyMoose logbook and
  other-machine copies remain unidentified/unverified; no global sync claim.

Diagnosis and changes
- New harmonic-rich regression initially reproduced 36 failures out of 60:
  the Schmitt divider tracked the second harmonic instead of the fundamental.
- Added fixed-storage LivePitchTracker: causal low-rate correlation, near-best
  periodic-peak selection with interpolated peak scores, and a fundamental-period
  holdoff for the existing divider. Pure zero-crossing fallback remains during
  initial uncertainty. No new audio buffering or host latency; Live remains 18
  samples and Studio 1,036. Amp/Mojo and voice oversampling remain enabled.
- Added a fifth CTest suite, 60 steady harmonic cases, 20 quiet/noisy integrated
  oversampled cases, 16 note changes and four silence-confidence checks. Updated
  the non-executable CI template only; workflow OAuth scope is still missing.
- Added isolated REAPER ReaScript, synthetic input generator and assertion-based
  PCM24 render analyzer. Full results and limits are under
  `docs/verification/2026-12-28-daw-tracking/` and
  `docs/DAW_TRACKING_2026-12-28.md`.

Verification and limits
- JUCE 8.0.10: universal VST3/AU/Standalone build and strict signature checks
  exit 0. Final CTest 5/5, exit 0. VST3 pluginval 1.0.4 strictness 5 without
  GUI tests: SUCCESS, exit 0, seed 0x2cdd36b. Runtime arm64 only.
- REAPER 7.86/macOS-arm64: stopped UI mode switches update host PDC 18 -> 1036;
  a playing Live request remains pending at 1036, then stop restores 18.
  The updated build was freshly loaded for the final native DAW renders.
- 26 final host renders at project 48 kHz: both modes, DI/wet, 25/50/75% mixes,
  internal/Wrapper/REAPER bypass, master-off and three automation transitions.
  DI/blend maximum error 1.1920929e-07, compensated impulse at original sample
  48,000. Stationary bypass/master-off errors zero; automated dry/resumed-wet
  windows match references exactly. Maximum tested transition-region step
  0.00172389 (<0.006 limit). No general click-free or hardware-latency claim.
- Initial Studio renders were invalid because test envelopes overrode static
  parameters. Fixed the harness to deactivate prior curves, then repeated.
  A subsequent app-control timeout and premature wrong-mode render request
  triggered a modal ReaScript error. Stack sampling identified ReaScriptErr/modal
  dialog, not a demonstrated plugin deadlock. The disposable host was restarted;
  final Studio renders used its previously GUI-selected, saved Studio state.
  All attempts are retained separately from the passing 26-render receipt.
- Original harmonic field now 60/60 passes; integrated cases 20/20 pass.
  Tested pitch-confidence stabilization 35.98-75.99 ms. This is control-path
  acquisition, not plugin delay or complete acoustic settling. Initial fallback,
  missing fundamentals, chords, slides/noise and real DI listening remain limits.
- Optional matched Live/Studio workload: 81.16/86.63 us median mean block time;
  not worst-case timing or a directly paired pre-change CPU comparison.
- Cubase/other DAWs, recording/record-arm monitoring, real bass DI listening,
  hardware roundtrip, load/thread stress, AU runtime, Windows/Intel runtime remain
  open. No global installation, installed plugin replacement or public release.
  A new local tracking development ZIP is prepared under ignored build/live-dev/.

Requirements review
- Actual DAW PDC, numerical DI blend and bypass/automation cases are checked.
  A reproducible octave error was fixed without raising monitoring delay. This
  supports the measured behavior, not a claim of best sound or universal tracking.

Code-quality review
- New processing uses bounded loops/fixed arrays, a sample-clocked analysis cadence,
  guarded correlation normalization and no heap growth or new callback locks/I/O.
  Existing allocation/block/timing checks pass. No unrelated processor routing
  or parameter IDs were changed. Low-rate analysis is for control only; voice
  antialias filtering remains separate. Broader thread/host guarantees stay open.

Was hätte ich besser machen können?
- Both pure-sine tracking tests and static host cases missed important conditions:
  harmonic dominance and residual automation. Future octave work starts with
  harmonic-rich low-level/noisy signals; every host case explicitly resets its
  automation state before changing parameters. This avoids trusting an invalid
  reference or a technically passing pure-tone result.

Known copies are independently read back after pushing and recorded with full
file-list/blob and SHA-256 comparisons in the adjacent reconciliation receipt.

---

## Unreleased — 2026-12-28 — 18-sample Live mode and causal octave voices

Request: reduce the 21.6-ms Studio delay while retaining amp quality and punch.
Uwe explicitly chose developing a new fast octaver with a different character.

History reconciliation before implementation
- Complete GitHub review-branch tree at
  `638cdd87dc502810047b8b8dc7d1cc0fb7129787`: 85 files, not truncated.
  All 12 known Markdown/history/verification text files matched the local
  baseline by content and SHA-256. Existing entries and receipts are preserved.
- Separate internal FunkyMoose logbook and copies on other machines remain
  unidentified/unverified; no global or cross-machine agreement is claimed.

Decisions and changes
- New instances default to Live: 18 samples, 0.375 ms at 48 kHz, about 98.3%
  less plugin delay than Studio's 1,036 samples. Interface/host buffering is extra.
- New original monophonic LiveOctaver: hysteretic sub-divider, envelope-shaped
  filtering, normalized square-law upper octave, DC removal and 4x oversampling.
  Six samples for octave antialias filtering are retained alongside six each
  for the unchanged oversampled amp and Mojo paths. DI/bypass remain aligned.
  Tracking can differ on attacks, harmonics or chords; no polyphonic claim.
- Studio retains the FFT octaver. Older session states migrate to Studio.
  State schema 132 saves the mode outside APVTS sound parameters, preserving
  existing parameter IDs/MIDI indices and mode choice across sound presets.
- Toolbar exposes mode and measured prepared latency, with pending feedback.
  Message-thread reconfiguration uses JUCE callback lock/suspension and waits
  while transport is playing/recording with callbacks in the last 500 ms.
  Missing transport information requires switching between performances.
  This is a brief reinitialization, not seamless performance-time automation.
- Four-suite root test build; engine references explicitly cover both modes.
  CI documentation template includes the fourth target. Executable workflow
  remains inactive because the existing OAuth connection lacks workflow scope.
- Architecture, full test/pluginval output, benchmark and actual editor snapshot:
  `docs/LIVE_MODE_2026-12-28.md` and `docs/verification/2026-12-28-live/`.
  Local development ZIP is under ignored `build/live-dev/`; no installed plugin
  is replaced, and no public release is published.

Verification of the current code
- JUCE 8.0.10 pinned at `3af3ce009f6a02f6fa651008fffb5b41743a9fab`.
  Universal VST3/AU/Standalone build and strict codesign verification: exit 0.
- CTest 4/4 passed, exit 0. Four sample rates, layouts, variable/oversized blocks,
  DI/master/bypasses, migration, transport deferral and octave spectra/decay.
  Ordinary C++ heap requests counted in exercised normal processor calls: zero;
  reconfiguration, C allocation and background threads are outside that count.
- Selected time-aligned amp/drive/Punch/Cab cases without octave voices:
  maximum sample error 1.16415e-10, peak difference zero. This does not establish
  equality for every modulation/envelope preset or subjective sound quality.
- Selected 14-kHz/48-kHz alias stress: folded 20-kHz component reduced from
  2.75237e-05 to 4.21421e-09, about 76 dB; no universal alias-free claim.
- Optional stereo 48-kHz/64-sample workload, median of three mean block times:
  Live 71.47 us, Studio 79.36 us. Not worst-case/deadline validation.
- VST3 pluginval 1.0.4 strictness 5, GUI tests disabled: SUCCESS, exit 0,
  seed 0x3691902. Actual editor snapshot inspected; no interactive host test.
- Open: real DI listening, DAW latency/transport updates, concurrency/load,
  interface roundtrip latency, AU runtime/auval, Windows and Intel runtime.

Requirements review
- Low plugin delay is achieved without removing amp/Mojo oversampling. User's
  chosen different Live octave character is implemented; Studio remains available.
  Selected punch-preservation cases and host-neutral delay are measured. Real
  performance quality and host behavior still require the open checks above.

Code-quality review
- No FFT or allocation in the normal Live processing path; buffers and oversampling
  are prepared ahead. Control updates use persistent sample counters. Mode changes
  occur outside normal callbacks; JUCE 8.0.10 native wrapper locking was inspected.
  No broad multihost thread-safety claim follows from that inspection.

Was hätte ich besser machen können?
- The first causal prototype omitted voice oversampling to minimize delay. Adding
  it exposed the useful trade-off: six samples buy a large measured reduction of
  the selected alias component. For future nonlinear paths, evaluate antialiasing
  and time-aligned transient preservation together before fixing the latency target.

Known local/GitHub history is independently read back after pushing and recorded
with file-list/blob and SHA-256 checks in the adjacent reconciliation receipt.
Separate internal history remains explicitly unverified.

---

## Unreleased — 2026-12-28 — JUCE 8.0.10, fixed timing and complete bypass fades

Request: continue with JUCE 8.0.10 and repair latency, DI blend, bypass and effect
smoothing. Work continues on `codex/bassamp-foundation-review`, PR #1.

History reconciliation before implementation
- The complete review-branch tree at `854471f3e52a2f593810b62f7a6722cb219b071a`
  was inspected. All eight project/history Markdown files were independently
  fetched from GitHub and matched local contents by SHA-256, including the
  preceding log entry, historical audit, beta guides and research document.
- No separate internal logbook location has been supplied. That history and
  copies on other machines remain explicitly **unverified**. The previously
  recorded search limitations still apply; no full cross-machine agreement is
  claimed. The GitHub main branch remains the historical baseline.

Decisions and implementation
- Downloaded and built JUCE 8.0.10, tag commit
  `3af3ce009f6a02f6fa651008fffb5b41743a9fab`, in task-specific temporary paths.
- Fixed latency is 1,036 samples after preparation: the full 1,024-sample FFT
  path plus two integer-latency oversamplers. Disabled Octaver/Amp/Mojo paths
  preserve delay, keeping their histories running. This costs about 21.58 ms at
  48 kHz plus interface buffering; it is not a low-latency live mode.
- Added preallocated LatencyMix for sample-clocked, linear correlated-signal
  blending. Global DI history is always captured and aligned. Master gain and
  a transparent-below-threshold sample-peak guard now follow the global blend.
  Internal/host bypass and master-off crossfade to delayed original input.
- Corrected FFT phase wrapping and real-FFT/overlap-add gain, complete FFT delay,
  sample-clocked Sag detection, Chorus/Phaser ramps, oversampled Mojo smoothing,
  double advancement of Amp/Slap smoothers, and missing envAttack wiring.
- Compressor bypass now fades Punch, makeup and ceiling together with gain
  reduction. Initial preset enable states are applied before preparation.
  Larger host blocks are processed as preallocated chunks instead of allocating
  by calling prepareToPlay inside processBlock; invalid/unprepared layouts mute.
- Added full processor and timing suites, an opt-in parent CMake test build,
  a switch to prevent automatic plugin installation, and a non-executing macOS/Windows CI
  template using JUCE 8.0.10. Nested test configuration reuses the
  parent's JUCE package instead of importing it a second time.
- Added engine architecture/limits documentation and preserved complete final
  test and pluginval output under `docs/verification/2026-12-28-timing/`.
  Existing IDs and preset data are preserved, but these sound/timing repairs are
  intentionally not audio-identical to the earlier milestone. No versioned
  release or installed plugin was replaced.

Reproduction and verification
- With JUCE 8.0.10 before repair, the timing suite reproduced six failures:
  Sag block-size/polarity differences, undeferred disabled Octaver, incorrect
  FFT delay, and serial/parallel modulation-disable ramps. The additional
  wet-to-DI transition check exposed the compressor's incorrect startup state;
  complete compressor bypass received its own regression test.
- Final CTest: **3/3 passed, exit 0** (DSPRealtime, DSPTiming, ProcessorTiming).
  Processor coverage includes 44.1/48/96/192 kHz, all mono/stereo input/output
  combinations, 0/1/7/64/127/512/2048 sample blocks, switches and repeated prepare.
- Neutral wet impulse peaks and delayed DI match the 1,036-sample host latency.
  Exercised DI/master/bypass references have maximum error 0. Linear 25/50/75%
  blend error is at most 7.45058e-09. FFT unity-pitch error over one second is
  1.81142e-07. Sag block-size/polarity error is 0. Final boosted DI is bounded to
  0.99. Complete ModFX/Compressor and global bypass transitions pass their tests.
- Ordinary C++ heap requests during exercised processor callbacks, including
  oversized buffers and switches at fully dry: **0**. Module allocation test:
  Amp=0, Cab=0, Punch=0 across 498,528 rendered samples. This does not cover C
  allocations, aligned allocations, MIDI workloads, locks or other threads.
- VST3, AU and Standalone universal macOS builds succeeded, exit 0; all three
  bundles passed `codesign --verify --deep --strict`, each exit 0. Runtime tests
  executed on arm64; Intel runtime was not tested. Dependency/SDK warnings remain.
- Current VST3: pluginval 1.0.4 strictness 5, GUI tests disabled, seed 0x5bc626e,
  **SUCCESS, exit 0**. Complete output retains macOS XPC diagnostics. The VST3 SDK
  validator was skipped and AU runtime/auval was not run. No Windows/DAW/GUI,
  blind listening or complete realtime-performance validation is claimed.
- CI template YAML parses with macOS/Windows matrix. The first upload was
  rejected by GitHub because the existing OAuth connection lacks `workflow`
  scope. No workflow was activated. The template is preserved at
  `docs/ci/dsp-checks.yml.example`; engine/docs upload proceeds without changing
  executable workflows. Local checks do not imply remote CI success. Known local/review-branch files are checked
  again after push using independent API readback, file lists and SHA-256; a
  separate reconciliation receipt records hashes and unverified sources.

Two-step self-review
- Requirements: the originally failing timing/ramp cases are covered; actual
  AudioProcessor tests distinguish DI mix, master, internal and host bypass.
  Preset sound changes and the fixed-latency monitoring trade-off are explicit.
- Quality: delay storage is prepared outside audio processing, transitions use
  the sample clock, bypass retains history, and parameter changes no longer post
  latency updates. IR thread handoff, Output Auto Gain, gain range, Gate/Low-Cut/
  routing automation and MIDI realtime safety remain open rather than being
  inferred safe from passing tests.

**Was hätte ich besser machen können?**
Testing only the gain-reduction bypass missed Punch/makeup and the initial preset
state. The extra whole-path transition test caught that gap. For the next DSP
change, include complete-module transitions with secondary stages active and
initial preset states in the first regression set, before host validation.

---

## Unreleased — 2026-12-28 — Bassamp review and realtime filter refactoring

Request: review the bass-plugin market and establish a concrete path toward a
stronger FunkyMooseAmp, including refactoring.

History and source reconciliation
- Connected GitHub identity verified as `blubass`; repository
  `blubass/FunkyMooseAmp`, initial `main` commit
  `d16f2d15c18a96a8ada105e5e9eba3eb2d89473a`.
- The complete GitHub tree was inspected for history/rules. Existing historical
  and project Markdown files were read: CHANGELOG.md, CODE_QUALITY_AUDIT.md,
  README.md, README_de.md, BETA_CHECKLIST.md and BETA_TEST_GUIDE.md.
  Independently fetched GitHub contents and local bytes matched for all six by
  content and SHA-256. Initial CHANGELOG.md SHA-256:
  `b9b7d6eebcc062bbd7723b14c36233b0bfe03f6d3881becb7b75e0a7819dbcc5`.
- No earlier local FunkyMooseAmp checkout or separate internal logbook was found
  in the searched Developer, Documents, Desktop, Downloads or Music file lists,
  or in the searched Walter/WalterServer developer records. This does not prove
  no other history exists. Its location was requested from Uwe and remains open.
  Other machines, private/unidentified logbooks and unsupplied copies are
  **unverified**. This entry preserves the known repository history without
  claiming full internal/GitHub reconciliation.

Decisions and changes
- Added `docs/BASSAMP_REWORK_2026-12-28.md`: manufacturer-source comparison of
  21 plugin/product families, current code findings, priorities and acceptance
  criteria. Competitors were researched through public documentation, not
  auditioned or benchmarked. No competitor code, assets, IRs, models or demo
  recordings were imported.
- Limited the first implementation to allocation-producing filter updates:
  AmpToneModule EQ, CabSim built-in profiles and CompressorModule Punch now use
  JUCE IIR ArrayCoefficients and existing coefficient storage instead of
  constructing temporary reference-counted coefficient objects.
- Added `tests/CMakeLists.txt`, `tests/DSPRealtimeTests.cpp` and
  `tests/README.md` for automated allocation/finite-output regression checking
  and reproducible baseline sample comparison. Plugin IDs, parameters and
  preset data were preserved; no release version was changed.
- Work is isolated on `codex/bassamp-foundation-review`; GitHub review copies
  belong to that branch. Existing main/released history is the baseline.

Verification at the changed source
- Baseline reproduction: 1208 Amp + 1728 Cab + 1152 Punch C++ heap requests
  during the exercised control/process calls; normal test exit 1 as expected.
- Refactor: zero counted C++ allocations in those calls, 498,528 finite rendered
  samples, maximum difference from the same-toolchain baseline 0; compare exit 0.
- CTest: 1/1 passed, exit 0. Sample rates 44.1/48/96 kHz, mono/stereo, block sizes
  1/64/512. Counter excludes C malloc/realloc, aligned allocations, other threads,
  locks and system calls; no global realtime-safety claim.
- macOS arm64 test executable and universal plugin **SharedCode** target compiled
  with local JUCE 8.0.6 / AppleClang 21 / Xcode 27.3, exit 0. Dependency/SDK warnings
  were present. JUCE 8.0.10 from release CI was not tested here.
- Requirement review: filter formulas, order, gains and routing remain the same;
  measured samples match. Quality review: fixed-size arrays reuse second-order
  storage; changes are restricted to the three identified update methods.
- No VST3/AU wrapper build, pluginval, AU validation, DAW test, Windows test,
  listening comparison or complete performance audit was performed. No installed
  plugins were replaced.
- Final known-copy readback uses GitHub API contents at the review commit,
  compared against local bytes by SHA-256. A separate local reconciliation receipt
  records the concrete hashes and any unreachable sources.

Open points
- Resolve the separate internal logbook location and reconcile any additional
  history before claiming complete documentation synchronization.
- Prioritize actual/declared latency, global DI blend and bypass, IR thread
  handoff, ModFX/Sag smoothing, parameter wiring and gain-range consistency;
  see the review document. These issues are not fixed by this filter refactor.
- Validate on the release toolchain and in hosts, then use owned DI recordings
  for loudness-matched blind comparisons. No claim to world-best sound yet.

**Was hätte ich besser machen können?**
The readily available JUCE 8.0.6 was used for the first reproduction while release
CI specifies 8.0.10. This narrows the verification. For the next implementation
step, prepare the exact release dependency first and run the same regression
suite on it before expanding the sound engine.

---

## v1.3.1

KVR feedback update focused on host behavior, bass chorus workflow, and release validation.

Added
- **Chorus XOVER**: New 80-800 Hz crossover control for chorus. Low frequencies stay dry/stable while the chorus is applied above the crossover point.
- **CI Validation**: GitHub Actions now runs macOS codesign checks, AU validation, pluginval, and Windows artifact/pluginval checks before uploading release files.

Changed
- **Sticky Editor Size**: The plugin now stores the last editor size in the processor state and restores it when the UI is reopened by supported hosts.
- **macOS Signing**: Standalone, AU, and VST3 bundles are ad-hoc signed after all resources are copied.

Fixed
- **Legacy State Migration**: Older projects and presets without `chCrossover` are migrated to the 180 Hz default.

---

## v1.3.0

The "Moose Engine" update.

Added
- **Enhanced Sag Simulation**: RMS-style follower integrated into SagModule for more natural power supply sag behavior without audio-rate ripple.
- **Workflow Automation Scripts**: Added `update_defaults.py` for syncing presets with C++ defaults and a robust `apply_presets.py` for baking factor presets into the binary.
- **Improved UI Skins**: Finalized and integrated new themes: CyberMoose, IceMoose, and DesertMoose.

Changed
- **Branchless DSP Loops**: Significant CPU optimization in SmartGate and Mojo modules (removed branching in hot processing loops).
- **Refined Tube Feel**: Better asymmetric saturation curve in AmpToneModule for a meatier character.
- **Preset Management**: Factory presets are now alphabetical and more robustly embedded.

Fixed
- **Gain-Staging**: Adjusted internal GAIN/VOLUME compensation in Amp Module when using Auto-Gain.

---

## v1.2.0

Improved stability, feature set and DSP behavior.

Added
- **Integrated High-Precision Tuner**: Graphical chromatic tuner for studio and live use.
- **Real-time Safe MIDI Learn**: Easy parameter mapping (optimized for Akai MPK Mini & others).
- **Skin System**: 9 selectable visual styles (Classic, Midnight, Vintage, Electric, Used Up, Bloody, Orange, Ampeg, Toxic).
- **DSP Safety Guards**: Intelligent culling of denormals/NaNs and soft-clipping to prevent "digital snow" artifacts.
- **Additional Parameter Smoothing**: Smoother transitions for gain and EQ shifts.

Changed
- **Internal DSP Optimizations**: Performance improvements for the Amp and CabSim modules.
- **Improved Standalone Logic**: Automatic mono-summing for instrument inputs to avoid one-sided signal/noise.
- **Polished UI**: Refined typography and layout for better readability.

Fixed
- **Signal Issues in Standalone**: Fixed cases where the standalone app wouldn't receive audio from specific hardware inputs.
- **DSP Glitches**: Resolved artifacts when combining high Octaver levels with Tube saturation.
- **Consistency**: Fixed various minor UI refresh and preset loading bugs.

---

## v1.1.0

Added
- Improved cabinet simulation (4x10 and 1x15 profiles).
- Tone shaping refinements for the slap mode.

Fixed
- GUI loading issues in specific VST3 hosts (scaling fixes).

---

## v1.0.0

Initial public release.

Features
- High-quality bass amp module with Tube/Slap modes.
- Sub-octave generator.
- Cabinet simulation.
- Standalone / VST3 / AU formats.

### 1.43.0 preparation correction — 2027-01-02

GitHub rejected the initial unpublished push: OAuth lacks `workflow` scope.
Restored release.yml to the existing gated draft workflow; release notes will be
set directly on the draft instead. Original local commit e48da7e is retained on
local branch codex/release-143-workflow-attempt. No expanded credentials requested.
Only CI tied to the final successfully pushed head will count as release proof.
