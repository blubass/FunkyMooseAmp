# Release 1.42.0 — 2026-12-31

**Published 2026-12-31 at 15:07:49 UTC:** [v1.42.0 and all downloads](https://github.com/blubass/FunkyMooseAmp/releases/tag/v1.42.0).

## Publication outcome

PR #4 is merged into main at 24f0812ef7dcd3e546b581ef6236d8af8c18daad.
Annotated tag v1.42.0 (object dabce350d8e5278e93dd69c98d061f3157e9ce31) targets
that exact merge, whose tree equals tested PR head 6002710. Both fresh tag builds
and the automatic draft-release job succeeded in
[workflow 52985160093](https://github.com/blubass/FunkyMooseAmp/actions/runs/52985160093).
Windows: nine CTest suites and VST3 pluginval strictness 5. Intel macOS universal:
ten suites, installed AU validation and VST3 pluginval strictness 5. Full logs,
XML, AU output and screenshots are retained. The redundant main run 52985039910
was intentionally cancelled after the identical-commit tag build started.

All five draft ZIPs were downloaded and independently checked: CRC, real 1.42.0
binary versions, Windows x86_64 PE version resources, macOS arm64/x86_64 and deep/
strict extracted signatures. Their hashes/sizes match GitHub's asset digests.
SHA256SUMS.txt was uploaded before publishing. Release ID 505500159 was addressed
directly while the draft's tag endpoint returned HTTP 404; release list, download
and ID lookup confirmed the draft. The workflow recorded the same discovery delay.
This was a draft-lookup issue, not a missing release or failed package check.

Publication and latest status were separately read through GitHub APIs: public,
not draft, not prerelease, latest v1.42.0, five ZIPs plus SHA256SUMS.txt. All six
public URLs were downloaded again without login: HTTP 200, sizes and SHA-256
match the checked originals and GitHub digests. The public ZIPs passed the same
CRC/version/architecture/signature checker again, exit 0. No asset was replaced.
The earlier v1.41.2 release and its tag remain preserved.

English/German homepages now link v1.42.0, show a real 1.42.0 tag-build screenshot,
and describe REFINED/ORIGINAL, IR/MIDI changes and the actual framework/test matrix.
This documentation follow-up does not alter Source, tests or CMake from the tag.

## Verification scope and reconciliation

Requirement review: authorised merge and public version with all five downloads
and checksum file are confirmed. Downloaded contents and real embedded versions
were checked, not inferred from filenames.

Quality review: immutable tag on the merge; preserved commit/history entries;
one CMake version source; exact source equivalence to the validated implementation;
independent public-download checks. macOS signatures are ad hoc, not Developer ID/
notarized. New Cubase/interface/real-DI listening acceptance and a causal explanation
of the old 32-sample overload remain open. No user audio settings or installed
plugins were changed by this publication; registrar restarts occurred only in CI.

After the final main documentation commit, a fresh explicit fetch and complete
four-way tree/content/SHA-256 comparison cover main, implementation, audit and the
immutable v1.42.0 target. Independent readback is recorded beside the repository in
FunkyMooseAmp-reconciliation-2026-12-31-release-1.42.0.json to avoid self-reference.
Separate internal/other-machine logs remain unidentified and UNVERIFIED. Earlier
records, branch-specific entries and receipts are preserved; global mirror equality
is not claimed.

Evidence: [public download checks](verification/2026-12-31-release-1.42.0/public-verification.json),
[actual package versions](verification/2026-12-31-release-1.42.0/published-verified-packages.json),
[CI record](verification/2026-12-31-release-1.42.0/tag-ci-record.json),
[checksums](verification/2026-12-31-release-1.42.0/SHA256SUMS.txt).

Was hätte ich besser machen können? Read the full reconciliation's completed
exit-0 result before merging, even when prior receipts and the expected head match.
Keep verification completion, mutation and independent readback strictly sequential.

---

## Preparation record — preserved

## Preparation and authorization

User explicitly authorized merging PR #4 into main and publishing version 1.42.0
with macOS and Windows downloads. PR head 6002710cc89590ccc01df6ec54629354f4d84c2b
merged with history preserved at 24f0812ef7dcd3e546b581ef6236d8af8c18daad.
An independent local tree check confirms the merge tree is identical to that
reviewed head. No DSP, parameter or version change is introduced by publication.
The existing CMake version is 1.42.0. Tag v1.42.0 is annotated and targets the merge.

## Preflight and timing correction

A fresh independent HTTPS GitHub clone fully re-read all paths and contents:
main 285 files at e0e032d, audit 304 at ecc956d, implementation 483 at 6002710.
All 1072 local/GitHub contents, Git blobs and SHA-256 match. The previous complete
receipt was independently re-read and its SHA-256 remains
17f637b263bd4948924c339a6eedfb9f929075c180833a255b21982cb638fd0b.
Separate internal/other-machine logbooks remain unidentified and UNVERIFIED.

The full preflight process was launched before the merge, but its final exit-0
output was collected too late, after the merge action. This sequencing error is
explicitly retained; the successful comparison found no divergence. Before tagging,
merge parents and exact tree equality were separately verified with exit 0.

## Publication checks

Tag builds, actual package verification, draft/public release readback and final
reconciliation will be appended after execution. Previous successful development
checks remain documented in DSP_IMPROVEMENTS_2026-12-29.md; they are not described
as new tag-build results. No public 1.42.0 release is claimed by this preparation.

Was hätte ich besser machen können? Treat the completed, read exit status of the
full reconciliation as a hard dependency before calling merge. Future mutations
must follow the checked result sequentially, even when earlier snapshots match.
