# Release 1.41.2 — 2026-12-29

User explicitly authorized merging PR#2 into main and publishing a new GitHub
version with macOS and Windows downloads. Latest published version was1.41.1;
tagv1.41.2 did not exist. Next patch version1.41.2 is used consistently in CMake,
generated plugin metadata, UI branding, new screenshots and release copy.

## Preflight and preservation

Fresh full main210-path/130-content and PR245-path/164-content history/docs/
verification reads matched known copies. All164 local PR contents were independently
SHA-256 compared. Unique review history remains included. Separate internal/other-
machine logbooks remain unidentified and UNVERIFIED. Earlier dated records and
1.41.1 release assets are preserved.

The shared test directory is reusable, so37 prior1.41.1 renders and the raw
LastTest.log were copied and independently hash-checked before the new run.
The preservation receipt retains original paths, backup paths and original hashes.

## Current local checks

JUCE8.0.10, Release, universal arm64+x86_64, automatic installation OFF:

- Build exit0; CTest6/6 exit0, including session migration, live skin changes,
  32 controls and37 actual editor renders.
- VST3 pluginval1.0.4 strictness5, GUI skipped: SUCCESS/exit0, reports1.41.2.
- VST3, AU and Standalone: independent deep/strict signatures and architecture
  checks all exit0. Signatures are ad-hoc, not Developer ID/notarized.
- Version changes only; UI/genre implementation and DSP unchanged from the
  previously validated PR. Historical monitoring/Intel DAW limits still apply.

Evidence: [release verification](verification/2026-12-29-release-1.41.2/).
![Release UI](verification/2026-12-29-release-1.41.2/classic-1440.png)

## Publication procedure

The existing tag workflow builds macOS VST3/AU/Standalone and Windows VST3/
Standalone with signatures, AU validation and VST3 pluginval as applicable.
Release highlights now describe the actual readability/genre work. Tag releases
are staged as drafts for independent package checks before publication; this
adds no additional user approval step. Publication remains authorized by the user.

After the guarded merge, tag builds, archive CRC and binary version/architecture/
signature checks, release publication and main/tag readback will be recorded here.
No merge or publication is claimed by this preparation record.

## Review and reflection

Requirement review: local1.41.2 binaries and metadata are checked; guarded merge,
tag build, independent archive inspection and publication remain pending.

Quality review: single CMake version source; current UI/DSP behavior unchanged;
old evidence is retained in separate locations. Archive inspection will verify
actual Info.plist/PE version resources, rather than trusting filenames.

Was hätte ich besser machen können? Keep version, screenshots and release notes
together before tagging, and preserve reusable temporary evidence before reruns.
