# PR #157 — Dying/dead model table bounds (2026-12-15)

Supplement to [project handoff](project-handoff.md) and
[#156](project-handoff-pr156.md). #156 merged with both CI workflows passing.

- At the fixed PIG tail, validate both signed 32-bit replacement
  tables for declared model slots only: -1 or a declared ID, zero
  included. Do not follow chains or interpret unused source slots.
  8N additional logical input bytes, four-byte scratch buffer,
  unchanged metadata layout and no new allocation or file pass.
- Old model texture/translation table boundaries remain unchanged.
  Invalid entries fail closed via the existing PIG metadata
  diagnostic, with cleared reader output.
- The actual model switch is caller-dependent: explosion chooses
  Dying[current] and resets the parent part mask to 1 only when
  multiple roots exist. Dead[current] retains the mask and override.
  Immediate failures can bypass dying selection; saved delayed
  explosion stages can invoke deletion against a target, including
  a render-union access without a renderer guard.
- C89/UBSan: 1351 PIG and 85 resource checks pass; 5135 differential
  trials (4788 synthetic, 347 reference, 876 additional expected
  rejections), exact accepted metadata and unchanged inputs.
  Five matching installations share one reference PIG; 78 declared
  models, one dying and two dead references. 18 integrated streaming
  groups, including 12 new cases, pass. Original archive unchanged.
  No original-game/Windows execution or write authorization.
- [Format notes](file-formats/D1_MODEL_REPLACEMENT_VALIDATION.md),
  [German research continuation](research/DESCENT_TECHNIK_UND_MATHEMATIK_PR157.md),
  [reproduction](../modern/tools/D1_MODEL_REPLACEMENT_VALIDATION.md).

Next: caller-specific transition and target checks, preserving the
distinction between dead-only and dying-then-dead paths, including
mask/override, debris and nonpolygon target-union concerns. Other
model producers, network, numeric safety, cache lifecycle, full
write gate and original-game tests remain open (#54).

Continued in [PR #158 — scheduled explosion model transitions](project-handoff-pr158.md).
