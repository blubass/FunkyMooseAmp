# Release 1.41.2 — 2026-12-29

**Published at 21:04:50 UTC:** [v1.41.2 and all downloads](https://github.com/blubass/FunkyMooseAmp/releases/tag/v1.41.2).

## Publication outcome

PR #2 is merged at `65687793ba3c2f78a1649cfa5902f49d0c640797`. The annotated
tag `v1.41.2` resolves to that commit, whose tree matches the locally tested
release head `34f2a49ebc4f411fbc188c2a2d108ab289ec279e` exactly. The release is
public, non-prerelease and latest, confirmed by a separate GitHub API read.

Five downloads are available: macOS VST3/AU/Standalone (arm64 + x86_64), Windows
VST3/Standalone (x86_64), plus SHA256SUMS.txt. All six public URLs returned HTTP 200
with the expected sizes. Each uploaded ZIP was downloaded again and independently
checked for CRC, actual binary versions, architecture and macOS extracted bundle
signatures. SHA-256 matches the original archives and GitHub's published digests.

## Build provenance and limits

[Tag workflow 52610395636](https://github.com/blubass/FunkyMooseAmp/actions/runs/52610395636)
built and validated Windows successfully, including VST3 pluginval strictness 5
reporting 1.41.2. The macOS job never acquired a hosted runner after repeated
attempts. GitHub's annotations cite macOS ARM runner capacity constraints; it ended
cancelled and the workflow ended failure, skipping automatic publication. A later
cancellation request found it already completed. The redundant main build had
already been intentionally cancelled.

To complete the authorized release, the three already verified local universal
macOS bundles were packaged using the workflow's same ZIP layout and published
with the two unchanged Windows CI archives. The local build used JUCE 8.0.10,
passed all six tests and VST3 pluginval, and all three bundles passed deep/strict
signature and universal architecture checks. No new AU validation ran in this
tag's CI. Release notes state this provenance explicitly. Signatures are ad-hoc;
Developer ID signing/notarization and new Cubase/Intel DAW/32-sample monitoring
tests are not claimed. Historical monitoring limits remain open.

The initial package checker incorrectly expected numeric Windows PRODUCTVERSION.
Inspection of the pinned JUCE 8.0.10 ResourceRc generator showed that it emits
numeric FILEVERSION and the FileVersion/ProductVersion strings, omitting numeric
PRODUCTVERSION. The revised checker parses the real string resource hierarchy,
requires all three supplied version values to be 1.41.2, and records the omitted
numeric product field as zero. The initial checker and correction receipt remain
available; both real Windows binaries pass the revised checks.

## Reconciliation and review

The complete immutable release tree (267 tracked paths) and 186 complete
history/docs/verification contents matched local Git and independent SHA-256
checks. This follow-up main commit contains documentation/evidence only; the tag
is retained unchanged. Main's final tree/content readback is recorded after the
commit in the adjacent `FunkyMooseAmp-reconciliation-2026-12-29-release-1.41.2.json`.
Separate internal/other-machine logbooks remain unidentified and UNVERIFIED.

Requirement review: the requested merge and public new version with all five
macOS/Windows downloads are confirmed; English/German homepage release links,
local links and images are checked. Published asset hashes match checked binaries.

Quality review: the version still comes from one CMake source; release binaries
use the tested source tree. Historical entries and proof files are retained. The
package checker now follows actual JUCE resource semantics, and release notes
distinguish local macOS verification from successful Windows CI. No DSP change
was introduced by publication.

Evidence: [publication manifest](verification/2026-12-29-release-1.41.2/publication-manifest.json),
[package checks](verification/2026-12-29-release-1.41.2/verified-packages.json),
[publication readback](verification/2026-12-29-release-1.41.2/publication-readback.json),
[runner annotations](verification/2026-12-29-release-1.41.2/macos-runner-annotations.json).

Was hätte ich besser machen können? Check runner allocation early and prepare
the verified local package fallback while Windows CI runs, reducing waiting time
when GitHub cannot supply a macOS runner.

---

## Preparation record — preserved from before merge/publication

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
