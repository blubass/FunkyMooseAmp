# Changelog

All notable changes to this project will be documented in this file.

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
