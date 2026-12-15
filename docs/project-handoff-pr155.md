# [PR #155](https://github.com/ixylon88/DescentMaster-Revival/pull/155) — Saved normal polygon override / part mask (2026-12-15)

Supplement to [project handoff](project-handoff.md), following merged PR #154. See [format notes](file-formats/D1_OVERRIDE_VALIDATION.md), [research journal continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK_PR155.md) and [reproduction instructions](../modern/tools/D1_OVERRIDE_VALIDATION.md).

Restored the locally retained override increment and reran
from exact merged #154 baseline 48f5339b56ea9b196359cdd6c6c9263286f8d6f8.
Live RT_POLYOBJ mask +252 fits declared submodels; +256
override -1 or declared texture (zero valid). On active
override require base count <=10; mask zero additionally
requires every LOD successor count <= base count. Valid
nonzero mask bypasses LOD. Conservative over all successors,
no global ordinary-list monotonicity, no new gate for unused
slots/inactive render union. Existing wall/Eclip candidate
and low-memory bitmap validation reused. Add one temporary
85-byte count array and one retained mode byte per model;
reuse the descriptor and LOD walks. Internal metadata ABI
and ctypes layout updated together; no new heap/read or writer.

Strict C89/UBSan: 1282 PIG and 64 resource checks (baseline
1265/52), zero failures. 12230 synthetic record comparisons
(3192/9038) and 23796 reference comparisons (8593/15203).
Five matching PIG occurrences, 78 models allow both modes;
15 distinct same-directory v7 saves, 661 original normal
polygon records accepted, nine active overrides. All masks
zero. Candidate sets 765 normal/592 low-memory, in range
64x64. Archive unchanged; dying/dead links inventoried only.
12 new integrated cases and all 16 streaming groups passed;
14 saved-model Python self-tests passed. Report, diagram,
format notes, reproduction and tested blobs updated.
No full private save matrix, original gameplay, local
platform builds or authorization change. CI tracked
separately. #54 open.

Next: actual saved normal polygon weapon inner model
reference (weapon type, render, override branch and
nonnegative inner ID), including nonzero mask compatibility
and its own LOD. Distinguish nominal producer from saved
consumer, later model transitions/dying/dead references,
optional network, numeric geometry/depth, cache lifecycle.

Next increment: [PR #156 — saved polygon weapon inner model](project-handoff-pr156.md).
