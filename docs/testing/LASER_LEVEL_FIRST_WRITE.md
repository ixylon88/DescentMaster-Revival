# Raw laser level and numbered reference list (Issue #36)

## Why the offset matters

In issue #36 the modern editor implemented a user-requested raw-byte
dropdown (0..255), with each item displaying the same-numbered historical
`DMLASERS.TXT` reference. This corrected a separate read/write offset
bug but **did not establish that every label matched the actual game**.

**Correction — issue #46 (10 December 2026):** In D1 and D2, raw 0..3
actually fire **Laser 1..4**. The previous labels were off by one
(e.g. raw 3 wrongly said Laser 3). D1 Registered's special raw IDs,
including **17 = Smart missiles**, must NOT be globally shifted.
D1 Registered raw 4 corresponds to **Blue plasma balls**, confirmed
by the D1 weapon table. The historical D1 Shareware reference list
numbered special projectiles one higher than their actual IDs:
item 5 is projectile/raw 4, item 9 is projectile/raw 8, etc.
In D2, raw 4/5 fire Super Laser 5/6 and raw 6+ fires
projectile `raw+26`. The current C89 lookup keys all
descriptions directly by the **stored raw byte**.
These are **descriptive changes only**, not changes to
the stored raw byte or selected primary weapon.

The independent C89 editor uses a version-specific lookup; the user's
private corrected VB3 editor has its own `DMLASERS.TXT` source and
is not distributed in this repository.

The feature does not change the selected/equipped primary-weapon slot.
The separate historic VB3 2.0a off-by-one problem remains Issue #27.
The old D1 `ListIndex + 1` write defect is documented separately in
`docs/reverse-engineering/LASER_LEVEL_ROUNDTRIP.md`.

## Implementation

- Raw `player.laser_level` is one unsigned byte: **D1** player
  `0x13BD + 42 = 0x13E7`; **D2** player `0x16BD + 42 = 0x16E7`.
- **Weapons & items** now has a single numbered laser dropdown:
  `Laser level [17 - Smart missiles]` (D1 Registered), without an
  extra raw-number field or duplicate descriptor. Its 256 entries
  represent raw bytes **0..255** in strict numeric order. The shared
  save planner independently rejects invalid raw values.
- The historical reference-edition selector is now on the first tab
  **Pilots / savegames**. The **Open individual save...** button sits
  in the middle, with the edition selector on its right. This selector
  changes reference descriptions only, never the saved laser byte.
- The redundant base-**Laser** row and its locked ownership checkbox
  were omitted. The underlying possession bit is still preserved.
- The shared header on **every** tab shows the validated save format
  beside the file name: `SAVE.sg0 | DGSS v7 (Descent I)` or
  `SAVE.sg0 | DGSS v22 (Descent II)`. Unsupported and incomplete
  files never display an asserted validated version.
- The C89 lookup contains version-specific, sparse descriptions
  keyed by the **stored raw byte**. Raw **0..3 = Laser 1..4**
  for D1/D2; D1 Registered raw **4 = Blue plasma balls** and
  **17 = Smart missiles**; D2 raw **4/5 = Super Laser 5/6**.
  D1 Shareware's older 1-based special-projectile reference numbers
  are converted when constructing the static table. Raw **7** in
  D1 Registered retains a known-crash warning. Save writes exactly
  the selected byte, e.g. `17` becomes `0x11`.
- No selected-primary value, ownership bit, weapon-ammo value, clock,
  or unknown field is changed as a side effect.
- The existing C89 patch plan extends by at most **one byte** at
  `player+42`, rechecks the source byte and retains ordered, bounded
  original/new values. The same Win32 stage/verify/UTC backup/rollback
  and Restore machinery handles this feature alongside the separate
  timed Cloak/Invulnerability edits from PR #34.
- Do not ship the third-party historical `DMLASERS.TXT` file.

## Automated checks

- C89 tests for source-grounded labels: D1 shareware and registered,
  D2 demo and registered, missing entries, D1 normal raw **0..3**,
  D1 special **17**, D2 Super Laser **4/5**, and selected high raw
  values including **31, 32, 255**.
- C89 patch plan tests for D1/D2 offsets, unchanged raw values, exact
  requested value, invalid **256**, no unrelated byte entries.
- Win32 integrated Save-copy and Save-with-backup/Restore tests:
  raw **0, 17, 32, 255**, read-after-write, exact one-byte difference,
  unchanged selected weapon/inventory, failed **256** without an output
  or backup. The original save is preserved.
- CI must pass GCC/C89, MSVC/x86 and all Open Watcom Win9x/NT4, W2K
  and XP profiles; linked GUI smoke must still pass.

## Manual XP VM test

Use disposable D1 and D2 game saves, with Descent closed during editing.

1. Open an original save. Note the current raw laser level and
   selected primary weapon. **Save without editing must not change
   the laser byte or any other values.**
2. Choose dropdown raw value **17**. The item begins `17 -`.
   In D1 Registered it is `Smart missiles`; in D2 Registered,
   after the version-specific mapping, it is `Weak white laser`.
   Switching the edition selector on the **first tab** must preserve
   the exact raw value.
3. Save, reopen and check the raw value is **17**. Inspect the game
   behavior, noting which actual effect/projectile appears.
4. In D2 Registered check **4 = Super laser 5**, **5 = Super laser 6**,
   **22 = Green plasma balls**, **31 = Enemy smart missiles**
   and **32 = Enemy earthshaker missiles**.
   Also check unusual unlisted values, e.g. **255**, can be saved/restored
   without normalization.
5. Verify **0 = Laser 1** and **3 = Laser 4** in both games.
   For D1 Registered, **4 = Blue plasma balls** and **28 = Boss
   mega missiles**. For D1 Shareware, check that historical reference
   5 now labels raw **4**; raw 7 remains unlisted.
6. Confirm the list contains 0..255 only. The C89 and native
   Save API tests independently reject raw 256 before making a backup.
   The D1 Registered entry **7 - Screw up** has caused a game crash in
   a real-game test. Avoid valuable saves when investigating it.
7. Confirm selected primary weapon, possession flags, ammunition,
   Cloak/Invulnerable and exact original UTC backup are unchanged
   unless explicitly modified. Test **Restore**.
8. Review the field/label fit at 96 DPI and scaled DPI on the XP
   test machine.

Keep this feature separate from the historical VB3 issue #27.
Timed-effects PR #34 has been merged into `dev`; the laser feature now
targets that branch directly. The tester confirmed the new dropdown
works in the original game under XP, including examination of values
20, 23 and 26. Further per-edition and GUI/DPI acceptance remains
worth checking before merging PR #37.

## D1 Registered discoveries (10 Dec 2026)

A real-game test indicates D1 Registered raw **26**, formerly
`unknown`, fires **Slow Plasma cannon** projectiles at the
regular Laser weapon's lower firing cadence, rather than the
faster Plasma Cannon cadence.
The projectiles also appear slower than ordinary Plasma Cannon shots.
The lower cadence was clarified by a subsequent real-game test; projectile
speed is still only a visual observation, not a measured value.
This is a tester observation, not a speed measurement or a guarantee
for other executables. D1 Registered raw values **20** and **23** were
previously both described as Spreadfire shots. The original
`DESCENT.PIG` distinguishes the regular **Spreadfire bullets** (20)
from **Silent spreadfire bullets** (23): the latter has no wall-hit
sound and a higher weapon-info strength value. The tester initially
observed no visible difference. The list retains two distinct raw
numbers rather than
silently treating them as the same ID; internal technical differences
(if any) have not yet been confirmed. The names **Screw up**,
**Flares**, **Vulcan cannon** and **Spreadfire shots** (20) use
consistent initial capitals.

The Weapons tab uses `Laser level` without a trailing colon, matching
the labels of the other primary weapons.

The original D1 `LASER.C` passes the raw laser level as the projectile
type in the Laser firing case, while fire cadence is derived from the
selected primary weapon. There is no general validity check for
unusual projectile IDs in the shown fire path. **Screw up (7)**
crashes the tested game executable; the precise engine-level failure
point is not yet confirmed. This unusual value stays representable
for byte-exact round-trip/forensic purposes, with a visible warning.

## Dropdown width regression (10 December 2026)

The original combined laser selector displayed an unusually wide popup:
the closed 150-logical-pixel control forced its dropped list to 304
logical pixels using `CB_SETDROPPEDWIDTH`. That override was removed.
The final layout increases **both the closed combo field and the opened
list** by exactly **half the native vertical-scrollbar width**, computed
with `GetSystemMetrics(SM_CXVSCROLL) / 2`. The horizontal position,
list height and other controls are unchanged. The native pixel
measurement avoids double DPI scaling.

The linked GUI smoke test checks that both widths agree and equal the
original closed control width plus the half-scrollbar increment.
For example, a 17-pixel scrollbar adds 8 pixels
(integer division). On XP, inspect the expanded list at 96 DPI and
at any scaled DPI in regular use. Long descriptive values can still
be clipped; numeric IDs remain visible, and Save uses the selected
index rather than the text label.

PR #34 was squash-merged to `dev`; the exact source tree of its last
feature commit matched the resulting `dev` tree. PR #37's branch now
includes the `dev` squash merge as an additional parent, without
changing the feature files, so GitHub reports it mergeable.
