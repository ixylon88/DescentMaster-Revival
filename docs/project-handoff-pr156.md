# PR #156 — Saved polygon weapon inner-model validation (2026-12-15)

Supplement to [project handoff](project-handoff.md) and
[#155](project-handoff-pr155.md). The #155 PR is merged
with both CI workflows passing.

- The existing weapon scan retains signed-byte raw inner model
  (+2), 30 additional logical metadata bytes. No new resource
  reads or heap. Actual live OBJ_WEAPON / RT_POLYOBJ with no
  override and raw inner <128 may draw the inner model
  regardless of nominal Weapon_info.render_type. Negative
  raw values skip that draw. Zero is active.
- Use the shared model/part-mask predicate for the outer and
  inner; a zero mask allows independent, already checked LOD
  chains and normal lists. A nonzero mask bypasses each LOD
  chain. Restore resets network alternate selectors; optional
  network and subsequent changes are not checked here.
- Strict C89/UBSan: 1297 PIG and 85 resource checks, no failure.
  70258 differential trials (55935 synthetic, 1219 reference
  record, 13104 reference PIG mutations), 4430 additional
  expected rejections. All 661 original polygon records pass;
  one polygon weapon, zero original potential inner draws,
  so actual positive inner coverage is via disposable
  synthetic/resource cases. Original archive unchanged.
  Previous 36026 #155 comparison outcomes unchanged.
  14 new integrated cases, 17 streaming groups and 14 Python
  self-tests pass. No local platform or original game run,
  no complete personal save matrix or writer authorization.
- [Format notes](file-formats/D1_INNER_WEAPON_VALIDATION.md),
  [German research continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK_PR156.md),
  [reproduction](../modern/tools/D1_INNER_WEAPON_VALIDATION.md).

Next: later model replacements including dying/dead tables
and their actual callers, saved-mask/override capacities
when the starting model changes; independent producer
weapon initialization. Network, numeric coordinate/lighting
safety, cache lifecycle, full write gate and original-game
tests remain open (#54).

Continued in [PR #157 — dying/dead model table bounds](project-handoff-pr157.md).
