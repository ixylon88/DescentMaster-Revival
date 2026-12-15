# PR #158 — Scheduled explosion polygon draw transitions (2026-12-15)

Supplement to the [project handoff](project-handoff.md) and
[#157](project-handoff-pr157.md). #157 merged with both CI workflows passing.

- Retain 170 logical bytes of dying/dead lookup metadata: zero
  is absent/unused, 1..85 represent model ID + 1, no extra PIG
  reads compared with #157.
- Share current and replacement model draw prerequisites.
  Collect active explosion spawn/delete target sets during
  the original object pass (two 44-byte bitsets), revisit only
  marked targets once after attachment checks, restore file
  position. Current unflagged polygon targets only: direct
  Dead retains original mask; spawn selects Dying/current,
  resets parent mask to 1 for >1 roots (debris part mode),
  then checks Dead from that model. Override is preserved,
  zero mask follows whole/LOD list limits. Both stages marked:
  conservatively validate both starting from snapshot.
- C89/UBSan: 1357 PIG, 104 resource, 332 structure and 32 object
  checks pass; 19 streaming groups (28 new cases), 14 Python
  self-tests. 118500 independent draw-state comparisons,
  4948 synthetic prior-current-valid / transition-invalid cases.
  Prior 5135 table-bound comparisons also pass. Original archive
  unchanged. Reference: 15 distinct paired saves, 661 normal
  polygon records, zero active explosion sources/targets, so
  original positive scheduled transitions are **not covered**.
  Reference object variants are hypothetical, not original
  scheduled events. No original-game/Windows execution or write gate.
- [Format notes](file-formats/D1_EXPLOSION_TARGET_MODELS.md),
  [German research continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK_PR158.md),
  [reproduction](../modern/tools/D1_EXPLOSION_TARGET_MODELS.md).

Next: the unguarded deletion lookup of nonpolygon targets,
target liveness/slot lifetime, stage ordering and repeated
actions, unscheduled explosion/other model producers, numeric
geometry, network/cache and full write gate (#54).
