# Version 1.40.0 build — 2026-12-29

User requested a fresh build, then a GitHub version build, and explicitly selected
**1.40.0**, not1.4.0. CMake now declares project version1.40.0 and JUCE derives its
plugin VERSION from `${PROJECT_VERSION}`. Plugin identifiers, parameters and DSP
are unchanged by this version step.

## History reconciliation

Before work, freshly read the complete known GitHub tree and90 full history,
documentation and verification contents (including PNG via base64). All169 tracked
paths/blob IDs matched local HEAD768a2b4. The complete remote payloads matched the
earlier independent readback byte-for-byte, and all local files were independently
read again and SHA-256 compared with those remote-content receipts. No historical
record or original take was removed. Separate internal/other-machine FunkyMoose
logbooks remain unidentified and **UNVERIFIED**. Final known-copy reconciliation
is recorded beside the repository.

## Actual local builds and validation

Pinned JUCE8.0.10, source commit3af3ce009f6a02f6fa651008fffb5b41743a9fab;
macOS27.3.1 arm64, Release, deployment target11.0, universal arm64+x86_64.
`FUNKY_BUILD_TESTS=ON`, `FUNKY_COPY_PLUGIN_AFTER_BUILD=OFF`.

| Check | Pre-version source768a2b4 (1.3.1 metadata) | Version1.40.0 sourcefff453b |
| --- | --- | --- |
| CMake / build | Configure0, clean rebuild0,146.04s | Auto-configure and version rebuild0,139.12s |
| Formats | VST3, AU, Standalone | VST3, AU, Standalone |
| CTest | 5/5, exit0,8.59s | 5/5, exit0,9.18s |
| pluginval1.0.4 | Strictness5, GUI skipped, SUCCESS/exit0 | Strictness5, GUI skipped, SUCCESS/exit0; reportsv1.40.0 |
| Architecture checks | All three arm64+x86_64 | All three arm64+x86_64 |
| `codesign --verify --deep --strict` | All three exit0 | All three exit0 |

CTest covers DSPRealtime, DSPTiming, ProcessorTiming, LiveMode and OctaverTracking.
Full commands, outputs, durations and exit codes are retained under
[verification evidence](verification/2026-12-29-build-1.40.0/). The pre-version
build is explicitly distinct from the version build; no old success was relabeled.
Compiler warnings are confined to deprecated `wstring_convert` in the JUCE/VST3
manifest helper; the final signing target and independent signature checks pass.
pluginval emits host-service connection warnings but completes SUCCESS/exit0.

AU runtime, Intel runtime, GUI validation, subjective listening and hardware
roundtrip are not established by these local build checks. The unchanged-code
Cubase32-sample diagnosis and stopped handoff limits remain as documented in the
[Cubase transition report](CUBASE_TRANSITIONS_2026-12-29.md).

## Local package

`/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp-builds/FunkyMooseAmp-1.40.0-macOS-universal.zip`
contains VST3, AU and Standalone. All copied files were independently hash-checked;
copied bundles pass strict signature verification; archive CRC passes. All three
packaged Info.plists declare CFBundleVersion and CFBundleShortVersionString1.40.0.

- ZIP bytes:61,793,564.
- SHA-256:`49ce5be581dfa32fdad6e2b8f38e1a99fa9dc70748046dea5a01019fe49914e4`.
- Signatures are ad-hoc; no notarization or installation performed.
- Build source isfff453b14123c8f5abbbbf0ebe9a32aad92ee4be. The corrected CI head
  differs from it only in workflow/logbook changes; production-source diff is empty.

## GitHub build

Initial dispatch[52522821561](https://github.com/blubass/FunkyMooseAmp/actions/runs/52522821561)
failed to allocate its macOS runner before compilation:
`The configuration 'macos-14-arm64-us-default' is not supported`.
GitHub [retired macOS14 and recommends macos-15](https://blog.github.com/changelog/2026-10-01-github-actions-macos-14-runner-image-retirement/).
Updated only `runs-on: macos-14` to `macos-15` through the GitHub connector,
commit3adf2b2, then independently fetched and fast-forwarded locally. CLI OAuth
scopes were not changed. The superseded first run was cancelled; its unfinished
Windows job is not classified as a source/build failure.

Corrected dispatch[52523406751](https://github.com/blubass/FunkyMooseAmp/actions/runs/52523406751)
uses head5b958a62c0ab80cfb29b8230b9546e0b6dd20d86 on
`codex/bassamp-foundation-review`, event`workflow_dispatch`. The complete run is
**SUCCESS**. All declared steps in both build jobs concluded success:

- macOS job162498297732: JUCE installation, configure, build, deep/strict bundle
  verification, **AU VALIDATION SUCCEEDED**, VST3 pluginval **SUCCESS**, zip and upload.
  The VST3 scan explicitly reports1.40.0.
- Windows job162498298162: JUCE installation, configure, build, VST3/Standalone
  existence checks, VST3 pluginval **SUCCESS**, zip and upload. The scan reports1.40.0.
- Publish GitHub Release job is skipped as expected for a branch dispatch; no tag
  or public release was created. CTest5/5 was run locally; the existing release
  workflow does not enable CTest. GUI and Intel runtime acceptance remain open.

| Artifact | ID | Bytes | GitHub archive SHA-256 |
| --- | --- | --- | --- |
| release-macos |18146236951 |61,679,007 |`e3c0329bdf0b9eaa07e36c7f79a73d671c88fb5f0abb02155058c4c7cab484d9` |
| release-windows |18146341735 |16,535,970 |`df6912d44d21f29084dde015502c320a592a3d673519d87acd2657e8c33ceb9a` |

The artifact digests above are GitHub-reported metadata, not independently
downloaded archive hashes. Artifacts expire2027-03-29 per GitHub. Complete source
job logs were fetched, materialized without dropping CR characters, and hashed
locally; complete validation excerpts and original-log receipts are retained in
the verification directory. Local package inspection is independently recorded.

## Review and reflection

Requirement review: exact requested version is generated consistently for all
formats; local build/test/package checks pass. GitHub macOS and Windows build,
validation and artifact upload all pass. Existing Cubase acceptance limits remain
separate; this version step does not resolve the historical32-sample overload.

Quality review: the version has one CMake source; the runner repair is a single
confirmed-cause change. No DSP, parameter identity, dependency version, install
destination or token permission was changed. Raw evidence is retained separately
from concise conclusions.

Was hätte ich besser machen können? Confirm the exact three-part version before
the lengthy build and check runner availability before dispatch. Preserve source
revision and version in every build receipt so successful older builds cannot be
confused with new-version acceptance.
