# DSP regression checks

These tests build separately from the plugin and do not install or open an audio
device. They exercise AmpToneModule, CabSim's two built-in filter profiles, and
CompressorModule's Punch switch with deterministic sine/impulse test signals.

```sh
cmake -S tests -B build/dsp-tests -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/juce_install
cmake --build build/dsp-tests --config Release --parallel 4
ctest --test-dir build/dsp-tests -C Release --output-on-failure
```

Use the installed JUCE package also used for the plugin. On multi-configuration
generators the executable is in `build/dsp-tests/Release/`.

Coverage: 44.1/48/96 kHz, mono/stereo, 1/64/512 sample blocks, 32 automated changes
per combination, including the first process call after preparation. Every sample
must be finite. C++ `new`/`new[]` calls in the measured setters and process calls
must be zero. The test deliberately counts only C++ heap requests on its own
thread. It does not instrument C allocation functions, aligned allocation,
background threads, locking, system calls or the full plugin callback.

For numerical comparison, build this same test against an unchanged source tree
at `d16f2d15c18a96a8ada105e5e9eba3eb2d89473a` with the same compiler, build flags
and JUCE version. The tests directory must be copied into that tree because it
did not exist in the baseline. Record the baseline, then compare the changed build:

```sh
/path/to/baseline/FunkyMooseDSPTests --record /tmp/funkymoose-before.f32
/path/to/changed/FunkyMooseDSPTests --compare /tmp/funkymoose-before.f32
```

`--record` permits nonzero allocation counts and writes raw interleaved-by-test
float samples, not a playable music file. Normal execution and `--compare` reject
nonzero allocation counts. Comparison also requires the same sample count and a
maximum absolute difference no larger than `1e-6`. Reference files are local test
artifacts, not committed fixtures; compare only on the same platform/toolchain.

## Observed results, 2026-12-28

macOS 27.3.1 arm64, AppleClang 21 / Xcode 27.3, Release, JUCE 8.0.6 available from
the existing local RMXShell dependency. The release workflow uses JUCE 8.0.10;
that version and Windows have not been tested in this session.

| Run | Amp C++ allocations | Cab C++ allocations | Punch C++ allocations | Exit |
| --- | ---: | ---: | ---: | ---: |
| Baseline, normal check | 1208 | 1728 | 1152 | 1 (expected regression reproduction) |
| Baseline, record reference | 1208 | 1728 | 1152 | 0 |
| Refactor, compare reference | 0 | 0 | 0 | 0 |

498,528 samples compared; maximum absolute difference **0** in this run. Baseline
reference SHA-256:
`092729f7164a6ab0be6be23702bed26c6ee0cbe7b893177b1f691014cc3af294`.
CTest: 1/1 passed, exit 0. This proves the exercised allocation regression is
fixed and these rendered samples are unchanged; it does not prove that the entire
engine is allocation-free, click-free, compatible with every host, or better
sounding than another plugin. The broader open findings are in
`docs/BASSAMP_REWORK_2026-12-28.md`.

The initial test build emitted warnings in JUCE 8.0.6/Harfbuzz and the current
macOS SDK. They are dependency/compiler warnings, not a warning-free build claim.

## Follow-up: JUCE 8.0.10 and full processor timing

The statements above describe the earlier filter-only milestone. The follow-up
uses the exact JUCE 8.0.10 release dependency, tag commit
`3af3ce009f6a02f6fa651008fffb5b41743a9fab`, and intentionally changes sound/timing.
The original filter-only audio reference is therefore not a golden reference for
the repaired Sag, Octaver and master path.

To run all three suites, configure from the repository root:

```sh
cmake -S . -B build/timing -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/juce-8.0.10-install -DFUNKY_BUILD_TESTS=ON -DFUNKY_COPY_PLUGIN_AFTER_BUILD=OFF
cmake --build build/timing --config Release --target FunkyMooseDSPTests FunkyMooseTimingTests FunkyMooseEngineTests --parallel 4
ctest --test-dir build/timing -C Release --output-on-failure
```

The standalone tests project still builds the two module suites. The root build
also exercises the actual AudioProcessor. Its tests cover 44.1/48/96/192 kHz,
mono, stereo, mono→stereo and stereo→mono; variable 0/1/7/64/127/512/2048 sample
blocks against a 256-sample preparation; internal bypass, host bypass, master-off,
master gain at fully dry, stable latency under switches, repeated preparation,
wet-to-DI transition, linear 25/50/75% blends and final boosted-DI peak protection.
The direct DI reference has zero maximum error in the exercised cases; neutral
wet-path impulse peaks equal the reported 1,036 samples. This does not claim that
filter phase or all shifted-pitch transients equal a simple delay.

`DSPTiming` checks the complete FFT latency, unity-pitch phase/gain, Sag block-size
and polarity invariance, 20-ms modulation disable ramps, and complete compressor
disable including Punch/makeup. It initially reproduced six old timing failures;
the additional processor transition check exposed the compressor's wrong startup
state. These tests are separate from the C++ allocation regression.

Final local result: **3/3 passed, exit 0**. Ordinary C++ heap requests in exercised
processor calls, including oversized blocks and effect switches at 0% wet: **0**.
All three universal macOS bundles built and passed codesign verification;
VST3 passed pluginval 1.0.4 strictness 5 with GUI tests disabled. Runtime execution
was on arm64. AU runtime validation, Windows, DAW/listening tests and latency/CPU
under live hardware load remain open. A non-executing CI template at `docs/ci/dsp-checks.yml.example` defines macOS and
Windows regression jobs. GitHub rejected the executable workflow upload because
the OAuth connection lacks `workflow` scope. The template has not been activated;
no remote CI result is claimed.

Complete final outputs: [verification records](../docs/verification/2026-12-28-timing/).
Architecture, deliberate sound changes and the 21.58-ms-at-48-kHz trade-off:
[engine timing](../docs/ENGINE_TIMING_2026-12-28.md).


## Follow-up: Live / Studio modes (2026-12-28)

The preceding results are historical Studio-mode records. The current root build
adds `FunkyMooseLiveTests`; add that target to the root build command above to
build all four suites. Latest result: **4/4 passed, exit 0**, JUCE 8.0.10.
Engine tests now explicitly exercise both Live (18 samples) and Studio (1,036
samples), including aligned DI, bypass and neutral wet impulses. The standalone
tests project remains the two module suites.

Live tests cover session migration, pending transport changes, preset independence,
causal octave spectra/decay, four rates, integrated oversampling and block-size
invariance. Selected time-aligned amp/Punch configurations have maximum sample
error 1.16415e-10 against Studio with octave voices disabled. A selected alias-stress
component is reduced about 76 dB by the new voice oversampling. These checks do
not replace listening with real bass recordings or testing host latency updates.

`FunkyMooseLiveTests --benchmark` runs an optional median-of-means timing probe;
`--screenshot /absolute/path/editor.png` exports the actual JUCE editor after the
suite. Neither option opens an audio device. The benchmark is not a deadline test.
See [Live architecture and limits](../docs/LIVE_MODE_2026-12-28.md) and
[complete verification records](../docs/verification/2026-12-28-live/).


## Follow-up: DAW and harmonic tracking (2026-12-28)

Root build now adds `FunkyMooseTrackingTests` (OctaverTracking); build all five
targets before CTest. The standalone tests project also includes the new module
suite, so it now has three suites. Latest root result: **5/5, exit 0**.
The original 60 harmonic cases reproduced 36 failures before the repair and all
pass afterwards. Twenty quiet/noisy integrated cases, 16 confidence transitions
and four silence checks extend that coverage.

REAPER 7.86 actual VST3 checks and 26 passing native renders are separate from
CTest. See [host reproduction](host/README.md),
[architecture and limits](../docs/DAW_TRACKING_2026-12-28.md) and
[full records](../docs/verification/2026-12-28-daw-tracking/).


## Cubase preflight follow-up (2026-12-28)

Current root CTest: 5/5 passed, exit 0. Engine references now explicitly include
32-sample blocks; LiveMode also tests a recording-only playhead flag. Optional
`FunkyMooseLiveTests --small-buffers` measures per-call median/P99/P99.9/max at
stereo 48kHz and 32/64/128 samples for both modes, with finite output and stable
latency/recording deferral assertions. Run it separately from CTest. Its functional
exit code is not a timing pass and its ordinary test thread does not measure host
xruns. Some measured wall-clock intervals exceeded nominal budgets.

Actual Cubase recording/PDC/DI/bypass validation remains blocked by native app
control after initial synthetic 32-sample monitoring setup. See
[explicit status and recovery](../docs/CUBASE_MONITORING_2026-12-28.md) and
[records](../docs/verification/2026-12-28-cubase-preflight/).

## Cubase latency-notification lock regression (2026-12-28)

`FunkyMooseLiveTests --mode-host-lock` runs the focused synchronous-host-listener
regression. It also runs in the regular LiveMode suite. During both mode-change
notifications, another thread must acquire the callback lock, and the prepared
mode must already agree with the reported latency. A cross-thread tryEnter makes
the old lock-order failure report assertions instead of deadlocking the test.
The original implementation fails two assertions (exit 1); the corrected one
passes (exit 0). Current CTest: 5/5, exit 0. This test is not a full host graph or
an audio-device deadline test. See [Cubase diagnosis and limits](../docs/CUBASE_HOST_LOCK_2026-12-28.md).
