# Release 1.43.0 — 2027-01-02

## Published 1.43.0 — verified outcome

Published at 2027-01-02T14:36:09Z as the latest stable release:
https://github.com/blubass/FunkyMooseAmp/releases/tag/v1.43.0 (release ID507469586).
PR#5 is merged; immutable annotated v1.43.0 targets main merge
6a455a74f9b9b7b9b1315dabd3004eff2c3eff7f. No older tag or asset was replaced.
The earlier preparation/checkpoint sections below are dated history, not current status.

Fresh tag run53280409605 passed all three jobs: macOS12/12 and Windows11/11
regression suites, zero failures/skips, VST3 pluginval level5 SUCCESS on both,
AU VALIDATION SUCCEEDED, full GUI log Editor failures=0. Final PR sanitizer run
53278971128 passed ASan/UBSan11, TSan AsyncResources and RTSan RealtimeControl.
Local JUCE8.0.10 universal build/full12-suite check passed, with final harness-only
GUI check rerun; release CI uses pinned JUCE8.0.18-security. Test-harness/ASan
integration corrections and the original failures are retained below and in evidence.

All five draft ZIPs were downloaded and inspected before publication: CRC, safe
paths, real embedded binary version1.43.0, macOS arm64+x86_64/strict codesign and
Windows PE x86_64/file+product version. Negative probe rejects an old1.42.0 binary.
Uploaded SHA256SUMS.txt without replacing any asset. Independently downloaded all
six public files with unauthenticated HTTPS: HTTP200, byte sizes and SHA-256 equal
to the checked draft and GitHub asset digests; binary checks repeated, exit0.
All five ZIPs plus checksums are public and /releases/latest resolves to1.43.0.
macOS signatures are ad hoc, NOT Developer ID/notarized. See verified-packages.json,
public-verification.json and CI logs in docs/verification/2027-01-02-release-1.43.0/.
ZIP binaries remain release assets, not repository blobs. Original archived logs/
patches retain their whitespace and Windows CRLF; editorial diff-check excludes
those evidence bytes rather than rewriting the original records. Full CI artifact lists/
SHA-256 include screenshots; selected text evidence and the genuine release Metal
render are archived in Git. Other renders remain in the CI artifacts/local staging.

English/German READMEs now show the actual tag-built Metal skin (visible v1.43.0),
release links and PHASE compatibility/limits. The older development render is kept.
These final documentation/evidence changes do not alter tagged Source/tests/CMake.
No installed plugin, Cubase project or audio-interface setting was changed here.
The unique cause of the historical32-sample overload and real-bass listening remain
open; no universal correction for arbitrary custom IR/modulation is claimed.

One status fetch was blocked by automatic approval review because its usage limit
prevented review, not because the action was judged unsafe. Following the user's
subsequent “go”, the normal elevated request succeeded; no bypass was used.
The OAuth workflow-scope rejection is separate: workflow remains byte-unchanged.
The rejected original local commit's raw object/format-patch are archived with
origin, while its local backup ref itself has no GitHub counterpart.

Final reconciliation procedure: preserve historical entries at their originating
commits, push the documentation descendant of the release merge to both main and
development, fast-forward the separate main worktree, independently fetch GitHub
into its separate object database, compare complete filelists/every blob byte and
SHA-256 for all eight known histories plus current working files and the internal
verification mirror. External receipt:
../FunkyMooseAmp-reconciliation-2027-01-02-release-1.43.0.json.
Only that receipt's actual exit0 can substantiate completion; unknown internal or
other-machine copies remain explicitly UNVERIFIED. The receipt is external to
avoid changing its own committed input and creating a self-referential hash.

Was hätte ich besser machen können? Check OAuth scopes before preparing workflow
edits, and use state-driven GUI waits instead of assuming a fixed run-loop wait
means the timer fired. Future releases retain exact-head CI and actual public
binary verification as dependencies before success claims.

Preparation, not a publication claim. Uwe explicitly authorized merging the current
new-look/DI-bass-fix branch and publishing a new version with macOS and Windows
downloads. Next minor version is 1.43.0; CMake is the binary version source.

Before work, a fresh independent HTTPS clone read/compared all six known histories:
3008 complete paths, blob bytes and SHA-256, exit 0. Preflight receipt
`/private/tmp/fm-release-1.43.0-preflight.json`, SHA-256
`45f5b29f8c19ac8ec05ac3ce28253f93887d79cdd5173354bd7272884f7e65ac`.
Unknown internal/other-machine mirrors remain UNVERIFIED. Existing historical
records and release tags/assets are retained. The README-only main history was
merged first; its one CHANGELOG conflict was resolved after proving all main-only
text is already present once and its complete older history matches byte-for-byte.

Scope: new convex/machined metal UI, light reflections/cached shadows, 18 skins,
direct Cab choices/separate IR loading, smoothed DI phase alignment. Raw0 and
Wet100 endpoints retained; PHASE appended and old sessions/presets default OFF.
Limits: arbitrary Custom IR/modulation phase not universally corrected; up to
1.49 dB residual near 10% Amp in the offline sweep; old 32-sample overload not
reproduced but unique cause unresolved; existing engineering host tests do not
replace real-bass listening/hardware-loopback acceptance. macOS signing is ad hoc,
not Developer ID/notarized. See the existing DI/design journals for dated proof.

Release sequence: validate exact PR head on both platforms; merge preserving
history; independently check merge tree equals validated head; annotate immutable
v1.43.0 on that merge; validate fresh tag builds; download/inspect every draft ZIP
(CRC, actual binary version, architectures/signatures and asset digests); upload
checksums; publish; independently download all public files and recheck. Append
actual outcomes after execution. No new release or test success is claimed here.

Was hätte ich besser machen können? Keep the completed preflight as a hard
mutation dependency, and record actual package contents before publication rather
than inferring versions or availability from filenames and workflow labels.

Preparation correction: GitHub rejected the first push because this OAuth token
has no `workflow` scope and the commit changed release.yml. This is GitHub OAuth
authorization, not an automatic approval-review rejection. No broader credentials
were requested. Preserved the rejected local commit e48da7e under local branch
codex/release-143-workflow-attempt, restored the existing tested workflow unchanged,
and will set the new notes directly on the draft. The first PR request may have
seen the older remote head; only checks on the final updated exact head count.

CI integration review found that the unchanged ASan/UBSan workflow builds a fixed
nine-executable target list, while CTest now registers two additional bass/phase
executables. Added an ASan/UBSan-only dependency from the already-requested engine
test target to those two new executables. Neither is skipped or deregistered;
standard builds and DSP source are unchanged. Fresh final-head CI must demonstrate
that all eleven Linux ASan/UBSan tests actually run. Superseded-head checks do not
count toward final release acceptance.

First final-head macOS CI failed EditorPresentation: 12 Cabinet selection/
automation highlight assertions; parameter and hit-target assertions passed.
All eleven audio tests passed, including DIPhaseAlignment; GUI ran 79.45 s, so
this was not a test timeout. Retained the failed XML/full log/screenshots locally
under pr-validation-macOS-failed. Source uses a timer to reflect parameter state;
the harness assumed a fixed CFRunLoop maximum-duration call plus one pending-timer
flush guaranteed refresh. Replaced only those Cabinet waits with condition-driven
JUCE/CF event pumping, bounded at 1 s, yielding briefly for the timer thread.
All original assertions, cases, hit tests and cache checks remain unchanged; no
production UI/DSP change and no timeout/acceptance criterion removed. Fresh CI on
the updated exact head is required; passing older-head checks are historical.

## Verified merge and tag checkpoint

Final PR head d4603d164e05add8f472d89120ce071672fdb046 passed all five checks.
Fresh cross-platform run 53278971121: macOS12/12, Windows11/11, no skipped tests,
VST3 pluginval SUCCESS on both and AU VALIDATION SUCCEEDED. Full macOS GUI log
ends Editor failures=0; the passing JUnit stdout is truncated at1024 bytes and
must not be treated as the full GUI log. Sanitizer run53278971128 passed all
11 ASan/UBSan tests, AsyncResources underTSan and RealtimeControl underRTSan.
The original failed macOS GUI XML/full log and local rejected workflow patch/
raw commit are preserved with provenance, not discarded.

Before merge, independently completed/read exit0 for the final full reconciliation:
FunkyMooseAmp-reconciliation-2027-01-02-release-1.43-premerge-gui-verified.json,
SHA-256 16582dd8f84e608938a8257deecbfd45061b769fcb01ca1299a9d42063b3031e.
PR#5 merged at2027-01-02T09:46:34Z as6a455a74f9b9b7b9b1315dabd3004eff2c3eff7f.
Independently fetched main and verified its full tree equals the tested PR head.
Annotated v1.43.0 object3ef6d2cbd5849d584ba3aabc4a0ce444885265ac targets that merge.
Tag build53280409605 is running; redundant main build53280350860 was cancelled
only after confirming the independent tag build of the identical commit started.
No public release is claimed at this checkpoint. Draft/package/public checks
remain pending and must be read before publication. No local Cubase/driver or
installed-plugin changes were made by the release work.
