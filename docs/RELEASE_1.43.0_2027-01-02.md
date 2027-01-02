# Release 1.43.0 — 2027-01-02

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
