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
