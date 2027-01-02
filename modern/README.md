# Descent Save Editor — independent implementation

This directory contains **new, independently written C89 code** for a future
Descent I/II save-game editor. This is not Scott Early's original Descent
Master application, nor a redistribution of the recovered VB3 source.

For the motivation behind the format, resource and geometry research, see
[Why all the trouble with data we don't even edit?](../README.md#why-all-the-trouble-with-data-we-dont-even-edit)
in the project README. The full write-safety contract is still under development.

## Supported pilot files and save slots

**Check compatibility before using the independent Win32 editor.** The
currently accepted formats are identified by the file's internal signature
and format version, **not** just its `.PLR`/`.SG?` extension or the game
edition selected in the interface.

| Game edition (reference installation) | Pilot `.PLR` file | Save slot `.SG0`-`.SG9` | Current Win32 support |
|---|---|---|---|
| **Descent I Registered** (v1.5) | `RLPD` **v7** | `DGSS` **v7** | Pilot browsing and save reading; editing only after validation |
| **Descent II Registered** (v1.2, Vertigo Enhanced) | `RLPD` **v24** | `DGSS` **v22** | Pilot browsing and save reading; editing requires a validated Registered single-player layout/footer |
| **D1 Shareware 1.0–1.3** | `RLPD` v4 | No separate save sample | Not supported |
| **D1 Shareware 1.4 / 1.5 Test Flight** | `RLPD` v5 | `DSSS` v5 | Not supported; partial historical layout research |
| **D1 Registered 1.0 / Destination Saturn** | `RLPD` v7 | `DGSS` v6 | Pilot header recognized, save not supported; distinct object widths |
| **D1 Registered 1.4 / 1.4a** (including Anniversary/Venture) | `RLPD` v7 | `DGSS` v7 observed in 1.4/1.4a/Anniversary/Venture | Headers recognized; full variant validation pending |
| **D2 Registered 1.0 / 1.1** (including Infinite Abyss) | `RLPD` v21 / v23 | `DGSS` v22 | Pilot headers not accepted; save header recognized, variant validation pending |
| **Descent II Demo 1.0** | `RLPD` **v17** - not accepted | `DGSS` **v19** - not accepted | **Not supported yet** ([research issue #52](https://github.com/ixylon88/DescentMaster-Revival/issues/52)) |

These are **internal file-format version numbers**, not game release
versions. The Registered game releases shown in parentheses are the
reference installations used for the research; the same format header
may exist in another game patch without proving that its entire layout
is compatible.

A recognized header **does not guarantee** that the entire save is valid
or safely editable. In particular, a D2 `DGSS` v22 file must pass the
Registered single-player footer checks before any write is permitted.
Truncated files and unsupported **header versions** are rejected,
rather than decoded using guessed offsets. A different or unverified
variant with an otherwise accepted header is **not automatically safe
to edit**; the relevant layout checks still matter. There is **no
fallback** to a Registered save layout for Demo v19.

A `.PLR` file is used to identify a pilot and discover matching save
slots; **the editor does not modify pilot files**. For example,
`PILOT.PLR` maps to `PILOT.SG0` and subsequent slots. Descent I uses
`SG0`-`SG9`; Descent II uses `SG0`-`SG8` for normal slots and
reserves `SG9` for a backup. Individual supported saves can also be
opened without choosing a pilot first.

See [pilot and slot research](../docs/file-formats/PILOT_AND_SAVE_SLOTS.md)
for the filename conventions and [field-reader notes](../docs/file-formats/FIELD_READER.md)
for the validated layouts. These restrictions describe the **new
independent editor**, not the separate historical Descent Master 2.0a.

## Weapon reference for DOS and Windows 9x

The weapon analysis covers its five original baseline editions plus the
historical D1 releases examined in the supplement, including Saturn.
Test Flight 1.5 is newly identified but its weapon records have not yet
been cross-checked. See the [executable inventory](../docs/file-formats/EXE_VERSION_INVENTORY.md)
for the broader reference collection. The weapon analysis is supplied
in two text formats:

- [WEAPONS.md](WEAPONS.md) is the authoritative Markdown reference.
- [WEAPONS.txt](WEAPONS.txt) is the **generated** plain-text version,
  with a maximum of **78 columns**, ASCII characters and table rows expanded
  to readable field/value records. It works with DOS `TYPE` / `MORE` and
  classic Windows Notepad without a Markdown viewer.

See [historical D1 weapon comparison](WEAPONS.md#d1-historical-edition-cross-check-examined-releases) and the [research tool instructions](tools/README.md) for the reproducible historical supplement. The baseline generator must not silently discard it.

When `WEAPONS.md` changes, regenerate the derived text on a development
machine using:

```text
node modern/tools/render_weapons_text.js
```

CI runs `node modern/tools/render_weapons_text.js --check` and
`node modern/tests/test_weapons_text.js`, failing if the generated
file is stale, incomplete or wider than 78 columns. Local Win32 builds
do **not** require Node.js: `Copy-WeaponsReference.ps1` copies both
checked-in references into the output directory and converts LF to
**CRLF**, preserving 7-bit ASCII for Windows 9x and DOS. Both files
are included in all four editor build artifacts.

## Planned targets and sequence

1. **Win32 x86**: Windows 95/98/ME and suitable NT-family versions. First
   deliverable: a read-only native WinAPI prototype. Historical OS support is
   a *goal*, not yet confirmed.
2. **Win16**: Windows 3.1/3.11, sharing the C89 core.
3. **DOS 16-bit**: an independent character-mode editor with the same core,
   ideally producing a single real-mode DOS executable without an extender.

The DOS build is deliberately planned **last**, but its memory constraints
influence the core from the beginning. Avoid unrestricted dynamic memory,
platform APIs in the core, large local arrays, C99 features, and objects above
16-bit segment limits. Save files must eventually be handled incrementally.

Open Watcom is a possible compiler family for Win16 and DOS. Visual C++ 6.0
is a potential compiler for the historic Win32 target. Building with a modern
MSVC toolchain **does not guarantee** that the resulting executable runs on
Windows 95, even when linking /MT or setting an old PE subsystem version.
Actual historical compiler and OS runtime tests are required.

### Executable header compatibility

A Windows 2000 tester reported that the December 1, 2026 MSVC/x86 build
runs on Windows 10 but is rejected on Windows 2000 as **not a valid Win32
application** ([issue #10](https://github.com/ixylon88/DescentMaster-Revival/issues/10)).
The build log contained **LNK4010**: modern MSVC did not accept the requested
`/SUBSYSTEM:WINDOWS,4.0` and selected its default instead. This is a strong
candidate for the loader failure, not proof that no other compatibility
issues exist.

The **modern** MSVC/x86 build now requests its supported minimum GUI subsystem
version **5.01** and parses the finished EXE to verify the *actual* PE32/x86,
Windows GUI and subsystem-version fields. **Version 5.01 does not make the
binary compatible with Windows 2000 (5.00)**; nor does a correct subsystem
version guarantee compatible OS API imports or runtime dependencies.
A separate legacy Win32 build must use a suitable historical toolchain and
undergo Windows 2000 and Windows 95/98/ME runtime tests.

## Read-only foundation — merged PR #15

- `core/dms_probe.[ch]` reads at most eight header bytes and the file size.
- `core/dms_format.[ch]` checks the signatures and little-endian
  header versions documented in
  [Supported pilot files and save slots](#supported-pilot-files-and-save-slots),
  without relying on file extensions.

- `win32/main.c` displays classification, file size and header version.
- `tests/test_formats.c` checks known, unsupported, truncated and unknown
  synthetic headers, including that the file bytes remain unchanged.
- `core/dms_fields.[ch]` reads confirmed **description, mission, level,
  lives, energy and shields** from known DGSS save formats only. It checks
  file lengths before field reads and never opens a file for writing.
- `win32/main.c` presents these values in separate **Savegame** and
  **Player values** groups. Unsupported files show the recognized header but
  never fill the fields with guessed values; a canceled file dialog retains
  the previous preview. No game data or write functionality is added.
- `tests/test_fields.c` covers signed levels, 16.16 fixed-point values,
  both game formats, truncated files, and byte-exact preservation.
- [Field offsets and limitations](../docs/file-formats/FIELD_READER.md).
- Header classification **does not validate the whole save** or distinguish
  game variants (shareware, demo, registered). More versions may exist.
- No third-party source, binaries, save games, icons or historical resources
  are distributed.

## Read-only D1/D2 game, ship, weapons and inventory overview

Both the modern x86 EXE and the Open Watcom `nt_win` / `win95` builds
share the same native Win32 interface, which now has **two pages**:
**Game & ship** (description, mission, game/version, callsign, level, score,
time, lives, shields, energy and status) and **Weapons & items**
(5 primary and 5 secondary weapon slots in D1; 10 each in D2; ammunition
and inventory flags). The original read-only pages remain available; the first safe-copy writer was validated and merged in PR #16; the energy/shields experiment follows below.

The core uses source-verified D1/D2 player offsets and decodes the original
**raw laser-level byte** without clamping or guessing a weapon name.
Historical Descent Master's special missile-as-primary feature must survive
future round-trip writes. The PR #16 copy experiment changes **lives only**.

The **Game & ship** page also shows the selected primary and secondary weapon
slots, difficulty, the saved cheat status and (for D1) the turbo setting.
An unknown selected-weapon index remains visible as a raw number. For D2,
the **Weapons & items** page distinguishes a headlight that is owned and
switched on from one that is owned but currently off.

For registered D2 v22 saves, the reader now also attempts to decode the
**afterburner charge and Omega charge** from a validated 952-byte trailer
at the end of the file. A missing or unrecognized trailer is clearly
reported as unavailable, never guessed. The charge display is a percentage
of 16.16 `F1_0`, and unusual out-of-range values are not clamped.
Shareware and other suffix layouts require separate research.

Cheat state is interpreted as a boolean (zero/off, nonzero/on); an
unexpected nonzero integer is shown with its **original hexadecimal value**
for diagnostic purposes. No game-save bytes are changed.
The original D1 game zeroes the score at the moment cheats are activated,
but our reader intentionally does not change a score just because the stored
cheat flag is on. Reconstructing a score from before cheat activation would
require a previous save; no such restoration is attempted here.

After launching, open **copies** of real D1 and D2 saves and compare
every displayed value against the historical editor. A successful header
check or populated UI is **not** proof of correct values.

For a Descent I v7 save with an empty mission filename, the UI
now shows **`Descent: First Strike (built-in, inferred)`**. The original D1
source defines this built-in mission without a file name, and saves the
nine-byte filename field, which explains the blank value reported in one
real D1 save. This label is an inference from the original game source, not
saved text. The C89 reader retains the raw empty value and never writes it.
A blank D2 mission filename continues to be labeled as empty until verified.
See [field format notes](../docs/file-formats/FIELD_READER.md).

Open an unsupported or truncated file and verify that previous values are
cleared (no stale fields). Cancel the file dialog and verify that the
previously displayed file stays selected. Weapon possession, secondary ammunition and Vulcan ammunition are decoded.
Other primary-ammo slots remain available in the read-only model but are
not presented as ordinary ammo in the UI. **Laser-level descriptions**
come from compact, source-grounded C89 tables, based on the historical
`DMLASERS.TXT` names and original game's actual raw projectile IDs.
The **Weapons & items** page retains the editable **raw laser-level
byte (0..255)**, unchanged on Save, but now labels it correctly:
**raw 0..3 = Laser 1..4** in D1/D2; **D1 Registered raw 17 = Smart
missiles** and other confirmed special IDs stay unshifted. In D2
**raw 4/5 = Super Laser 5/6**. In D1 Registered raw **4** is
**Blue plasma shot**; old D1 Shareware reference numbers for
special projectiles are translated to actual raw IDs (e.g.
historical item 5 = projectile/raw 4). The game-data references
document both numberings. These **display-only** changes correct the earlier
reference-number convention in issue #36; see
[issue #46](https://github.com/ixylon88/DescentMaster-Revival/issues/46).
Not every uncommon projectile name is independently game-tested.
The list can be switched between **shareware/registered** for Descent I or
**demo/registered** for Descent II because the save header does not specify
the edition. The C89 reader now provides cautious, source-based hints:
D1 v7 is registered-style (published save writer excluded SHAREWARE);
D2 mission `d2demo` suggests the demo; a recognized 900-segment D2
registered footer suggests Registered. The UI preselects the matching
reference list when possible, shows when the edition remains uncertain,
and still permits manual selection. This changes display only; no bytes
are modified.
The uploaded historical `DMLASERS.TXT` is **not** part of the repository or
runtime distribution. Four sparse tables use the actual stored **raw**
laser byte as key and preserve missing entries. The descriptions
follow the current private corrected reference; raw 7 in D1 Registered
retains a historical crash warning even though it was removed from
the maintainer's preferred list. This implementation does **not**
reproduce the original D1 save-write off-by-one bug.
The names remain descriptive references for less-tested projectiles;
normal Lasers and D2 Super Lasers follow the original firing code.
The C89 tests verify version-specific mappings, sparse gaps and
source-preserving raw bytes. One numbered **Laser level** dropdown
replaces the redundant raw-number entry: selecting raw 17 stores 17
without turning the displayed reference number into a save offset.
D2's **Super Laser 5/6** is not another independently owned weapon:
ordinary `LASER_INDEX=0` uses saved raw `player.laser_level=4/5` to
fire the D2 Super Laser projectiles (IDs 30/31). The game's internal
`SUPER_LASER_INDEX=5` is a special pseudo-slot, not an editable
ownership flag. The Win32 row therefore reads **Super laser (level)**,
with its checkbox disabled; the C89 save planner rejects any attempt
to toggle D2 primary mask bit 5, but preserves an existing unusual
value byte-for-byte. The raw laser-level selector remains separately
editable and is not automatically normalized. See
[issue #43](https://github.com/ixylon88/DescentMaster-Revival/issues/43).

The base Laser row and its locked checkbox are omitted, while its saved
ownership bit is untouched. The edition selector is on Pilots / savegames,
beside the file-opening controls. The shared header displays the validated
DGSS v7/v22 version next to the save name on all tabs. The current Save
path uses the same byte-verified UTC backup/Restore
machinery for the raw laser u8 and timed Cloak/Invulnerable edits;
[the laser XP test plan](../docs/testing/LASER_LEVEL_FIRST_WRITE.md)
documents manual acceptance. Only verified IDs have asserted
game-derived captions; remaining special-projectile labels are descriptive
and can be refined from future D1/D2 gameplay tests.
This laser feature is based on the now-merged timed-effects PR #34
and targets `dev`, independent of the legacy selected-primary offset
tracked in issue #27.

Full game save validation, the optional multiplayer/coop layout and
**general** save-file writing are **not** supported. See [the player layout](../docs/file-formats/FIELD_READER.md)
and the [manual VM test checklist](../docs/testing/LEGACY_WIN32_VM_TESTS.md).

## First write milestone: lives in a new copy (merged PR #16)

Historically, the first write experiment provided a **New lives** field
(0–255) and a **Save edited copy...** button, which created an entirely **new**
save file through native Win32 `CREATE_NEW`; it never replaces the original,
and it refuses to overwrite any existing destination. The copied data is
compared **byte-for-byte** with the source, allowing only the single lives
byte to differ. The resulting copy is opened again by the read-only reader
to confirm the intended value. On failure, only a newly created partial
output is removed.

The C89 core only *prepares* a patch (no writing); all disk changes are
isolated to `win32/dms_save_copy.[ch]`. D1 DGSS v7 is accepted; D2 DGSS
v22 additionally requires the recognized registered 952-byte footer.
Unrecognized D2 variants remain read-only. The writer does not change
weapons, score, laser values, cheats or any other fields.

Both Windows compiler workflows execute native Win32 integration tests for
the exclusive create, byte-for-byte equality, source preservation, same
source/destination path rejection, existing-file collisions, invalid values
and unsupported formats. Strict GCC/C89 continues to test the shared core.

**Historical experiment only.** That earlier copy dialog derived its
default extension from the opened single-player save (for example
`PLAYER.SG4` -> `TEST.SG4`), and appended it to bare filenames.
The **Save edited copy...** button was later removed from the UI;
the `CREATE_NEW` copy/verification engine remains in use by direct Save.
The old `*.sg?` file filter alone cannot determine an actual extension.
A nonstandard source filename falls back to `.sg0`; an explicitly typed
extension is preserved. The original game may require the normal callsign
and slot naming convention to offer the new file in its load menu. Test disposable saves
and verify the result in the game before using this feature beyond the VM.
See [the step-by-step first write test](../docs/testing/FIRST_SAFE_WRITE.md).
PR #16 was tested with a VM and merged; PR #17 remains a draft.

## Second write milestone: signed 16.16 energy and shields (merged PR #17)

The first lives-only feature is extended to **Energy** and **Shields** while
using the exact same `CREATE_NEW` writer; there is still **no in-place Save**
and no overwrite of existing files. Editable `Game & ship` inputs now
include Lives (0–255), Energy and Shields. Only these three fields can be
changed. The writer uses a shared ordered byte patch plan and verifies
**the entire new file** against the original, allowing at most nine changed
bytes: 4 for energy, 4 for shields, and 1 for lives.

Both attributes use the original game's **signed 32-bit, 16.16 fixed-point**
representation. To avoid losing bits when showing existing nonintegral
values, editable inputs are generated directly from the stored integer
with **five decimal places**, not from the two-decimal read-only display.
The strict decimal parser is locale-independent (`.` separator, up to
five fractional digits) and accepts the complete representable range
**−32768 to approximately +32767.99998**. We do **not** restrict values
to in-game conventions such as 100 or 200, nor do we clamp unusual values.
The original integer is retained exactly if the input has not changed.

The parser and formatter are ordinary, independent C89 functions. Their
tests exercise 65,536 different subunit fixed-point patterns, signed
boundaries and invalid input. Further C89 tests validate patch offsets;
MSVC and Open Watcom run native Windows integration tests for D1/D2 copies,
rounding-free no-op copies, collisions and source immutability.

The same D2 limitation applies: only recognized registered-style DGSS
v22 saves can be edited, not arbitrary demo/coop files. Weapons, score,
cheats, raw special laser values and all other bytes are preserved.

**PR #17 passed the user's real-save test and is merged into `dev`.**
See [the energy and shields VM test plan](../docs/testing/ENERGY_SHIELDS_FIRST_WRITE.md).

## Third write experiment: compact ship fields and primary weapons (draft PR #18)

The three duplicate edit controls at the bottom of Game & ship have been
removed. **Shields, Energy and Lives are now edited directly where their
values were previously displayed**. The 780×490 client area is restored,
without reducing any read-only information. At this historical stage,
the separate Save edited copy button still existed; it was later removed
when direct Save with a verified UTC backup became available.

The first weapon editing capability uses native **checkboxes in the
existing Primary weapons rows** on Weapons & items. This is for weapon
ownership only, **not ammunition or currently selected weapon changes**.
D1 offers 5 known primary slots; D2 offers 10. Standard Laser and the
currently selected primary are locked against deselection; the C89
validation repeats those checks even if the UI is bypassed. Vulcan ammo,
secondary weapon ownership and ammo, laser-level descriptors, and all
other values remain read-only.

The existing shared C89 patch planner may change at most two more bytes:
D1's u8 mask at player+46 or D2's u16 mask at player+46. It preserves every
unrecognized bit and refuses attempts to change reserved bits. Combined
with Lives, Energy and Shields, the maximum is **11 changed bytes**;
unchanged values omit their patch entry. The exact same CREATE_NEW-only,
byte-verifying Win32 writer is reused, with no new write implementation.
The D2 Registered-style footer requirement remains in force.

Synthetic C89 and native Win32 tests verify single-mask-byte edits, lost
Laser/current selection rejection, reserved-bit preservation, byte-exact
no-op copies, and refusal to overwrite existing destinations.

**PR #18 is a draft and must remain open until the user's real-game VM
test succeeds.** Follow [the primary weapon test instructions](../docs/testing/PRIMARY_WEAPON_FIRST_WRITE.md).

## Pilot and save-slot browser (merged PR #19)

The original game does not scan arbitrary `.SG?` filenames. It derives
each filename from the selected `.PLR` pilot's callsign: for example
`PILOT.PLR` maps to `PILOT.SG0`, `PILOT.SG1`, and so on. Descent I
uses ten normal slots, SG0–SG9; Descent II uses SG0–SG8 and reserves SG9
for an autosave backup. The modern `.PLR` file stores pilot settings and
campaign progress, **not a saved-game directory**. D1 pilot versions
before v7 are a special historical exception and require separate
migration support.

The native **Pilot & saves** page offers a three-stage workflow:
**choose a Descent game directory**, choose a pilot from the discovered
`.PLR` list, then open a save from its ten fixed slot entries. Pilots
are detected in the selected directory and optionally an immediate
`Players` subdirectory, with no recursive scan and no file writes.
The C89 reader validates D1 v7 or D2 v24 `RLPD` signatures; unsupported
pilot formats are not listed. The slot view explicitly includes empty
slots, incompatible/invalid saves and D2's SG9 backup, with description
and level for readable saves. Selecting or double-clicking a valid slot
opens it in **Game & ship**; the direct **Open save...** button remains.

The directory chooser uses the classic Windows 95-compatible
`SHBrowseForFolderA` API (not the newer Shell UI). Filesystem discovery
is isolated in `win32/dms_pilot_discovery.[ch]` with Win32 integration
tests, while slot mapping remains portable ANSI C89. This milestone is read-only with respect
to the pilot: **no pilot settings, slot assignments or filenames can
be edited, renamed, cloned or deleted**.

Future pilot-clone support must copy/rename the complete appropriate set
of PLR, SG, optionally MG and D2 secret-level/backup files. The code does
not yet assume rewriting internal save callsigns is needed. This must
be tested against an actual cloned pilot before enabling file operations.
See [source-verified pilot and save slot research](../docs/file-formats/PILOT_AND_SAVE_SLOTS.md).

**PR #19 is merged.** Full runtime and save verification on historical
Windows versions remains necessary. Direct Save with backups is described
in the next section.

## Direct Save with UTC backups (merged PR #19)

The pilot page now places **Save** next to **Open selected save**, while
**Open game directory...** is on that page's top left. The **Save** button
is disabled when no editable value differs from
the loaded game save; changes to Lives, exact signed 16.16 Energy/Shields,
or known primary ownership bits enable it. Invalid numeric input is treated
as dirty and rejected when saving. Switching to another file with unsaved
changes requests confirmation.

Direct Save first writes a new **temporary file in the same directory**
using the existing safe CREATE_NEW writer, then verifies every byte
against the original. **Only after this succeeds** does it rename
the original `PILOT.sg0` to a unique UTC backup such as
`PILOT.sg0-2026-12-06T09-44-22Z`, and rename the verified temporary file
to `PILOT.sg0`. An existing backup is never overwritten; second-level
timestamp collisions receive numeric suffixes. A final byte comparison
checks the new canonical game save against the preserved backup.
The separate **Save edited copy...** UI action was removed as redundant;
the underlying verified exclusive-copy writer and regression tests remain.

If either rename or final validation fails, the editor attempts to
**restore the original filename** and deletes only its own temporary
output *after* successful rollback. If even restoration fails, the
timestamped original is preserved and its precise recovery path is
displayed. A deliberate second-rename failure is exercised by a test-only
fault injection compiled into native Win32 regression tests, not the
distributed application.

**Limitations:** This is not a filesystem transaction. Crashes or power
loss between the two renames can leave the canonical filename temporarily
absent, although its timestamped backup remains available. Run the
editor when the game is closed. Pilot editing, clone, move and delete management remain separate
planned features. Verified **Restore backup...** is developed in the
following milestone; it does not make the two-rename process atomic.

### Restore a previous UTC save backup (experimental)

The **Pilots / savegames** page provides **Restore backup...** directly
below the pilot list. It works for any open supported single-player save,
including one opened individually without a selected game directory. Choose a previously recorded UTC backup for that
**same** save slot. The selected backup is copied to an exclusively created
staging file and verified in full; the **current** slot is preserved as a
new UTC-suffixed backup before the selected version is activated.
Both Direct Save and Restore reuse the same Windows 95-compatible
activation and rollback implementation. A byte-identical restoration is
a no-op. On rollback failure the exact recovery path is displayed.

The UI requires explicit confirmation and warns about unsaved edits.
There is no silent overwrite or deletion of older backup generations.
Restoration currently requires a valid existing canonical D1/D2 save;
it does not yet repair missing/corrupt slots. This remains a non-atomic
two-rename operation, and the game must be closed while saving.

See [Restore backup tests and limitations](../docs/testing/RESTORE_BACKUP.md).

### NTFS rename atomicity and per-OS save optimization

**An individual same-volume rename on local NTFS can be an atomic
namespace operation, but two consecutive renames are not one atomic
transaction.** In particular, our current sequence

```text
PILOT.sg0         -> PILOT.sg0-2026-12-06T09-44-22Z
PILOT.sg0.dms-new -> PILOT.sg0
```

has a short interval in which the canonical `PILOT.sg0` name is absent.
If a process/system fails then, the original remains at its timestamped
backup path, but the game may temporarily find no save in that slot.
NTFS journaling and an individually atomic rename do **not** make this
two-step sequence atomic, nor do they alone guarantee that all contents
are durable across sudden power loss.

Historically, Windows NT 4.0 uses NTFS on-disk version 1.2, while
Windows 2000 uses NTFS 3.0 (sometimes called *NTFS 5.0* after the OS).
**The exact filesystem and Win32 API availability both matter:** Windows
2000 can also run FAT/FAT32. The *current* Microsoft API reference
lists Windows XP as the *minimum supported client* for `ReplaceFileA`
and `MoveFileExA`, but that is **not the first OS to have supplied them**.
In particular, the historical Microsoft KB274487 explicitly documents a
`ReplaceFile` implementation and WRITE_DAC permission bug in
**Windows 2000**, especially on NTFS network shares. Thus the API's
historical presence is established. Separate, synthetic local-NTFS
file-replacement and backup tests have since succeeded on actual
Windows 2000 SP4 and Windows XP SP3 VMs; however, ACL-denial,
ambiguous failures, concurrency and crash semantics **remain unverified
for the production editor**.

### Target-specific Save/Restore integrity on Windows 2000 and XP (experimental)

**Implementation candidate in PR #42, historically VM smoke-tested but not yet merged:**
The *same shared* Save/Restore activation function now selects the
following two strategies at runtime. The target binary label alone
does not determine which filesystem path is used.

| Build / environment | Save and Restore activation |
| --- | --- |
| Windows 9x / NT4 compatibility build | Original two-`MoveFileA` activation and reversible rollback. No modern native replacement API is imported. |
| Windows 2000 / XP, or newer NT, with **absolute, canonical paths on fixed local NTFS**, no reparse-point parents/files and an available `ReplaceFileA` export | Use the guarded, native NTFS strategy described below. |
| FAT/FAT32, UNC/network drives, reparse-point paths, unavailable native APIs or older Windows | Keep the original tested two-`MoveFileA` strategy. Never infer NTFS from Windows version alone. |

On the **native NTFS path**, the editor still creates the staged save with
`CREATE_NEW`, flushes and verifies its bytes. It opens a read handle
sharing READ and DELETE (not WRITE), creates an *independent*
`CopyFileA(slot, backup, TRUE)` UTC backup that cannot overwrite a
previous backup, flushes it and verifies exact source/backup bytes.
It checks the canonical file identity against the held handle and
revalidates the prepared edit or chosen Restore backup. Finally it
calls `ReplaceFileA(slot, stage, NULL, 0, NULL, NULL)` once and verifies
the resulting canonical save.

**After a native commit attempt, there is no blind retry or automatic
fallback.** On a failure or ambiguous post-check the independent
backup and any remaining stage are retained, the operation reports
a recovery-required status and the GUI displays the backup path.
The user must inspect the filesystem state before trying again.

This improves the normal single-call namespace replacement but is
**not a full transaction**: a filename change can race the final identity
check, permissions/ACL handling depends on the actual OS and caller,
and flushes do not guarantee survival of sudden power loss. The game
should be closed while saving or restoring. The native path has passed modern-host synthetic integration tests and
isolated production-writer `--native-only` checks on actual Windows 2000
SP4 + Update Rollup 1 and Windows XP SP3 NTFS VMs (**54/54 PASS each**,
10 December 2026). These results do not cover all GUI interactions,
ACL denial, races or abrupt power loss.

The objective is **better continuity of the canonical `.sg?` save name
during replacement**, not merely the availability of additional Kernel32
exports. Even a single supported namespace replacement is **not** a
power-loss-proof transaction or a guarantee that file contents have
reached stable storage. Preserve the existing exclusively created and
flushed staging file, full byte comparison, unique original backup,
failure reporting and recovery guarantees.

The standalone experiments on Windows 2000 **and** XP have already
confirmed normal replacement, metadata behavior, occupied-backup
collisions, file locking and conservative synthetic recovery states.
Critically, `ReplaceFileA` **can overwrite an existing backup filename**
when passed that name directly: never rely on its backup argument for
no-clobber protection. A read handle that shares `FILE_SHARE_DELETE`
also does **not** exclude a competing rename of the canonical filename.

A controlled *real* ACL/WRITE_DAC denial by a separate owner
remains a deferred research issue ([#41](https://github.com/ixylon88/DescentMaster-Revival/issues/41)).
The editor must fail closed when a native replacement cannot merge
permissions safely; it never uses ignore-ACL or ignore-merge flags.
The unit and integration tests cover synthetic file bytes, native
commit failure injection, the existing legacy rollback and backups.
Final release review must still distinguish tested Save/Restore outcomes
from untested ACL-sensitive, concurrent and partially completed failures.

This is tracked under [Issue #20](https://github.com/ixylon88/DescentMaster-Revival/issues/20).
Until the experimental path is merged, the *released* editor still uses
the original two-rename writer. The two-rename warning above remains applicable to every
environment where the conservative fallback is selected.

References: [historical Microsoft KB274487 (archive)](https://www.betaarchive.com/wiki/index.php/Microsoft_KB_Archive/274487),
[ReplaceFileA API](https://learn.microsoft.com/en-us/windows/desktop/api/winbase/nf-winbase-replacefilea),
[MoveFileExA API](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexa).

**Standalone experimental NTFS probe (not production):** The
[Windows 2000/XP replacement VM test guide](../docs/testing/NTFS_REPLACEMENT_VM_PROBE.md)
describes the separate console programs built for the two legacy profiles.
They probe ReplaceFileA, MoveFileExA with a verified independent backup, and
locked/read-only error cases using only freshly created disposable files.
The standalone research probes remain independent of the actual
editor. PR #42 has additionally implemented the conditional native
path in the shared Save/Restore writer; regression and manual VM
testing of this **new production path** must not be confused with
earlier research-probe VM results.

The follow-up is tracked in **[the per-OS atomic replacement
investigation](https://github.com/ixylon88/DescentMaster-Revival/issues/20)**.

See [direct save and recovery tests](../docs/testing/DIRECT_SAVE_BACKUP.md).
PR #19 was merged. Full save/rollback testing on historical
Windows installations remains necessary.

## Pilot-first navigation and file context (experimental)

The three navigation buttons are ordered **Pilots / savegames**,
**Game / ship**, **Weapons / items**, with the pilot page shown first.
On Pilots / savegames, **Open game directory...** and
**Open individual save...** appear at the top of their respective columns,
each with a multiline, read-only full-path display directly below.
Paths are scrollable/selectable/copyable without truncating or colliding
with adjacent labels. The compact footer repeats the game directory and
selected save paths in separate horizontally scrollable fields.

The **Pilots (.PLR)** and **Save slots** headings and list controls are
disabled until a game directory is selected. Opening an individual save
always detaches the previous game-directory/pilot context **after a
successful file load**, even when the individual save happens to reside
inside the old directory. No attempt is made to guess whether it belongs
to a previously selected pilot. This KISS rule prevents misleading
pilot/slot associations. Cancelled or failed file selection does not
detach the folder; unsaved edits are confirmed before changing files.
Opening a game directory clears the previous individual-save selection,
after asking before discarding unsaved edits.

**Save** is next to **Open selected save**, but remains disabled until
an editable value is dirty. Both the legacy and experimental NTFS
activation reuse the same staged, byte-verified UTC-backup writer;
navigation/layout does not alter file-format parsing or overwrite rules.
**Restore backup...** is beneath the pilot list, replacing the redundant
selected-pilot name display. It is enabled when a supported save is loaded
(even for an independent save file) and disabled when no save is loaded.
The removed **Save edited copy...** button does not affect the staging,
byte verification or UTC backup safety logic.

See [the pilot-first UI smoke-test checklist](../docs/testing/PILOT_FIRST_UI.md).

An ownership checkbox is intentionally disabled for **whichever primary
weapon is currently selected** (Vulcan, Fusion, Plasma, etc.); the
standard Laser is also mandatory. The selected row now gets a dynamic
`(primary weapon)` annotation where it fits, otherwise `(primary)`;
very long names use `(P)` only when neither phrase fits. This is not a special restriction on Vulcan.
Vulcan ammunition and the 5 D1 / 10 D2 secondary ammo counts
are editable in the next experimental milestone without changing any
ownership bits implicitly. Primary weapon names are defined together in
the `primary_names` table in `main.c` (intentionally hardcoded); the
selected-primary suffix is produced by one shared formatting function
rather than separately in each weapon row.
Other classic Win32 UI captions are kept near their control definitions.
The related group caption is **Game / ship settings**.

## Editing Vulcan/Gauss and secondary ammunition (merged PR #25)

The **Weapons / items** page presents a Vulcan/Gauss **Raw** ammo
textbox with its calculated **In game** value directly underneath, plus
one secondary **Ammo** field and an independent **Flag** checkbox per
missile type. D1 offers five secondary slots; registered D2 offers ten.
A checked Flag is a stored possession bit, **not** a guarantee that the
game can fire the missile. The original D1/D2 weapon checks require
both possession and sufficient ammunition. Zero ammo makes the weapon
unavailable even when the possession bit remains set.

Vulcan/Gauss ammunition is stored as an **unsigned 16-bit raw count
(0–65,535)**, which is exactly what the textbox displays and accepts.
The game multiplies this number by a 16.16 factor when displaying shots:
**raw 784 → 10,000** for D1 and **raw 1,568 → 20,000** for D2.
The read-only **In game** preview underneath the textbox updates as
you type, including the original game's 32-bit arithmetic behavior
for unusual large raw values (for example **raw 10,000 → −3,514** in
D1 and **62,018** in D2). Above the original game's normal cap
(D1: 784; D2: 1,568), the preview displays **over max**.
This is a warning, not a clamp: every valid u16 raw value can still
be entered and stored, but the game may handle extreme values oddly.
No `raw:` text appears inside the textbox. The Gauss cannon shares
the Vulcan reserve in D2.

**Over-capacity experiment (corrected observation):** The negative D1
Vulcan HUD count does **not** imply unlimited ammunition. The tester
subsequently confirmed that firing actually reduces the stored raw
ammunition: raw **65,535 → 65,530** corresponds to a calculated D1 HUD
display of **−16,013 → −16,077**. This matches the original 16.16
scale and 32-bit wraparound; the negative number is misleading display
arithmetic, not a second, infinite ammunition pool. The HUD can also
extend beyond its intended layout. The editor deliberately shows the
real raw count and calculated game preview separately, without a special
cheat switch. Use expendable saves when experimenting above game limits.

Secondary quantities remain raw unsigned 16-bit numbers, 0–65,535;
their stored ownership flags are separately editable. Neither field is
inferred or auto-cleared from the other. The current selected secondary
weapon's possession flag is protected against deselection. Unknown bits
and the original game-specific slot counts are preserved.

The same ANSI C89 patch planner, Win32 exclusive staging writer, full
byte comparison, UTC timestamped backup and rollback are reused. The
maximum byte-level plan is **35 bytes**: 9 stats + 2 primary flags +
2 secondary flags + 2 Vulcan + 20 D2 secondary ammo. All other bytes
and original file length are preserved. Unrecognized D2 layouts remain
read-only; invalid input refuses rotation; no-op Save creates no backup.

The game's HUD shows **lives minus one** (reserve ships); the editor
labels the original saved byte **Lives (total)** without changing it.

See [the D1/D2 ammunition test checklist](../docs/testing/AMMUNITION_FIRST_WRITE.md).
Actual game-load validation is required before merging this milestone.

### GUI startup regression protection

The first PR #25 executable builds silently exited on startup because
the ammo-editor Weapons page created **83** controls against an obsolete
per-page registry limit of **80**. This is fixed with a capacity of 128.
Build/test scripts now run the **real linked Win32 executables** with
`--ui-smoke`, exercising `WM_CREATE` and all child-control creation
without displaying the window or opening a save. A nonzero exit code
or timeout fails CI, including for all three Open Watcom target profiles.
Earlier PR #25 artifacts must not be used for manual save tests.

## Persistent inventory flags (merged PR #29)

The **Item inventory** panel on **Weapons / items** now offers
source-verified persistent inventory checkboxes for **blue/yellow/red
keys, full map and quad lasers** in D1 and D2; **ammo rack, energy
converter, afterburner equipment and headlight ownership** are
additionally editable in registered D2. D2-only options are disabled
in D1, where some flag bits have entirely different meanings.

**Invulnerability and cloak** remain *read-only*: the original games
also save effect timestamps, so a checkbox alone cannot safely
create a lasting timed effect. D2's independent **HEADLIGHT_ON** flag
is still displayed separately and is preserved without modification.
The editor changes ownership only; it never fabricates afterburner
charge, headlight runtime state or any other game-side effect.

This extends the same ordered, byte-verified ANSI C89 edit plan from
35 to **39 maximum bytes** (4 potential inventory flag bytes).
Source-checked bit masks prevent unknown, transient and game-specific
flags from changing. The existing Win32 stage, UTC backup, Restore
and rollback code is shared unchanged, as are per-platform source files.

The D2 **Ammo Rack** doubles the normal capacity of Vulcan/Gauss
(raw 1,568 → 3,136, HUD 20,000 → 40,000) and all secondary missile
slots; it does not automatically fill ammunition. The raw Vulcan
`over max` hint now follows the live Ammo Rack checkbox. D1's `0x80`
flag has a different meaning and never doubles its capacity. Ammo
storage remains unchanged, and out-of-range raw values are still
accepted with a warning.

**Manual D1/D2 game testing** has confirmed keys, full-map outlines
and quad lasers; D2 headlight on, afterburner and energy converter
were also observed working. The Ammo Rack's practical pickup-cap
behavior is still awaiting a targeted game test.

See [the inventory manual and regression checklist](../docs/testing/INVENTORY_FIRST_WRITE.md).
Run real D1/D2 gameplay tests with expendable saves before release.

## Ammo layout and Game max / Type max actions (draft PR #32)

The **Weapons / items** page keeps all fields and source-derived D1/D2
semantics but gives the primary and secondary groups more space. The
inventory group moves right; its labels use single-line Win32 controls,
and the real-executable CI startup check verifies the actual font/DPI
text width to prevent silent wrapping or clipping.

Each secondary ammunition textbox has a live **over max** or **invalid**
label in the same row. The warning uses the original game's carrying
limit for its missile type. In D2, toggling the **Ammo rack** checkbox
immediately doubles those limits (even before Save). In D1, the same
bit means radar and never changes the carrying limit. Warnings do
**not** clamp values or change weapon ownership.

Below both ammo groups are **Game max** and **Type max** buttons:

- **Game max:** sets Vulcan/Gauss to raw 784 (D1), 1568 (D2), or 3136
  (D2 with Ammo Rack); secondary buttons fill all five D1 or ten D2
  missile rows from the original `Secondary_ammo_max` table. Ammo Rack
  doubles each D2 missile limit.
- **Type max:** sets raw `65535` (the unsigned 16-bit storage limit)
  for Vulcan and other weapons, **except D2 Proximity and Smart Mines**,
  which are limited to **99**. The original D2 `GAUGES.C` bomb HUD
  formats `B:99` into a five-byte buffer; larger bomb counts can
  overwrite memory. A one-line note below the D2 secondary weapon
  list explains the protective exception. Values above 99 are marked
  **unsafe** and rejected by both the UI and the shared C89 save planner.
  An old unusual save remains readable without being silently clamped,
  but must be corrected before saving further edits. Other Type max
  ammunition is experimental and can still overflow game HUD displays.

Buttons edit **the visible ammunition fields only**, never ownership,
selection, game files or backups. The normal **Save** action remains
necessary and continues to use the single C89 planner, source-byte
verification, Win32 `CREATE_NEW` stage, UTC backups and Restore.
Unavailable D1 secondary rows are never modified.

See [the ammo UI acceptance checklist](../docs/testing/AMMO_LAYOUT_AND_PRESETS.md).
The small Vulcan vertical-alignment improvements are included here;
further DPI visual review is still required before merging.

## Identifying a test build

The title bar displays both the **intended build target** and
provenance of the **actual compiled EXE**:

- Windows 9x / NT 4: `Descent Save Editor [9x/NT4] - PR #23 | abcdef12`
- Windows 2000: `Descent Save Editor [W2K] - PR #23 | abcdef12`
- Windows XP: `Descent Save Editor [XP] - PR #23 | abcdef12`
- Modern Windows: `Descent Save Editor [Win10/11] - dev | abcdef12`

The target marker is selected at **compile time**, not detected from
the running OS. A W2K-targeted executable may also run under Windows 95;
the marker still reads `W2K`, since it identifies which binary was tested.
The existing PR/branch/commit label remains unchanged.

The eight hexadecimal digits are the beginning of the source commit hash.
The PR number increases with new pull requests, while the hash changes with
new commits even within one PR. For PR checks, GitHub compiles a temporary
merge of the PR into its target branch. The title deliberately displays the
**PR head/source commit**, whereas each artifact's `BUILD-INFO.txt` also
records the **full PR SHA and CI checkout/merge SHA**. These are not
interchangeable. On a regular branch build the displayed hash is the branch
commit; local builds identify themselves as local.

`Write-BuildInfo.ps1` creates `dms_build_info.h` alongside the build output,
and each Win32 compiler includes it without modifying the shared C89 core.
`tests/Test-BuildInfo.ps1` covers synthetic PR, push and local builds.
The generated files are not committed. All four Win32 executable
variants use the same build-label mechanism. Always test the artifact for the
specific PR and commit under review rather than reusing an older executable.

## Building and testing

From an **x86 Visual Studio Developer Command Prompt**, execute:

    powershell -NoProfile -ExecutionPolicy Bypass -File modern\Build-Win32.ps1

The script compiles and runs a C89 test executable, then builds the Win32 GUI.
The /MT option selects the static MSVC CRT. The application intentionally
uses only native WinAPI facilities (including the OS common file dialog),
not MFC, .NET or a separate runtime installation.

Output: modern/out/DmsEditor32.exe. Build products are ignored by Git.

The Win32 CI verifies compilation/tests against a current MSVC toolchain.
Legacy runtime startup has been reported on Windows 95; full read/write
compatibility and the actual XP profile still require separate tests.

## Experimental legacy Win32 build (issue #10)

The separate `Build-LegacyWin32.ps1` script uses **Open Watcom 2.0** with its
Win32 (NT) target to compile the **same** C89 core and native Win32 GUI source.
It builds and runs the existing three synthetic test suites on the build host,
then checks the *linked* EXE for x86, PE32, Windows GUI and an older (4.x
or earlier) subsystem version. There is no runtime installation bundled,
historical executable, game data, or decompiled VB3 source.

From a PowerShell window with the Open Watcom NT/x86 environment configured:

    powershell -NoProfile -ExecutionPolicy Bypass -File modern\Build-LegacyWin32.ps1

Output: `modern/out-legacy/DmsEditor_w2k.exe`. The legacy build
intentionally omits the modern DPI manifest and modern Microsoft linker.
It is an **experimental artifact**, not a verified Windows 95/98/ME/2000
release. An old PE subsystem number does not establish compatibility:
imported operating-system functions, runtime requirements and actual OS
behavior still need inspection and VM testing.

The pinned Open Watcom GitHub Actions environment builds this variant in
`.github/workflows/legacy-win32.yml` and publishes a separately named
`EXPERIMENTAL` artifact after all tests pass. The artifact also
contains `PE-imports.txt` with imported DLL names and API entry points
captured by Microsoft's `dumpbin` (inspection only, not compilation). Review the imports before testing on historical Windows;
the presence of an old subsystem value is not sufficient. Maintain the
modern MSVC build and checks independently.

### Dedicated Windows 9x / NT4 test profile

### Win9x versus Legacy: same code, different linker profiles

The three Open Watcom profiles are **not independently maintained
editors**. `Build-LegacyWin32.ps1` passes the **same C89 core sources,
Win32 GUI source (`win32/main.c`) and save/backup implementation** to
the same Open Watcom 2.0 compiler for both outputs. The original two profiles differ only by the linker
target and output name; the XP profile also sets its PE subsystem version:

| Property | Windows 95/98/ME build | Windows NT/2000 legacy build |
| --- | --- | --- |
| Source files and behavior | Shared | Shared |
| Compiler | Open Watcom 2.0 (`wcl386`) | Open Watcom 2.0 (`wcl386`) |
| Linker option | `-l=win95` | `-l=nt_win` |
| Executable | `DmsEditor_w9xnt4.exe` | `DmsEditor_w2k.exe` |
| Verified PE format | x86 / PE32 / GUI subsystem 4.0 | x86 / PE32 / GUI subsystem 4.0 |
| OS compatibility | Test separately on Win9x | Test separately on NT/2000 |

The target profiles can produce different executable startup/runtime
linkage and imported dependencies. **Do not assume that their actual
DLL import tables differ without comparing the generated binaries.**
CI publishes per-build PE import reports precisely for this reason.
All profiles share the existing regression tests and require VM checks; a
compatible PE header alone does not prove execution on an older OS.

The contemporary output, `DmsEditor32.exe`, uses the **same C/Win32 source
files** but modern MSVC instead of Open Watcom, a PE GUI subsystem
version of 5.1 and a system-DPI-aware manifest. It is **not** the
Windows 2000/9x-compatible build.

The Windows 2000-targeted `DmsEditor_w2k.exe` uses `nt_win`; the
`DmsEditor_w9xnt4.exe` uses `win95`. Both share the C89 core,
pilot/slot scanner, Win32 GUI and verified save/backup writer. The latter
profile is reported running under **Windows 95 RTM, OSR1, OSR2.x,
Windows 98 Gold/SE, Windows ME and Windows NT 4.0** (user tests,
2026-12-06). Unexpectedly, the `nt_win` profile was also reported
running under Windows 95 RTM and OSR1. Actual API imports and complete
save/write behavior still require verification; startup success alone is
not a release guarantee.

### Dedicated Windows XP CI candidate

The third Open Watcom build is `DmsEditor_xp.exe` with `nt_win`,
`WINVER=0x0501`, `_WIN32_WINNT=0x0501`, and a supplementary
`runtime windows=5.01` WLINK directive provided in the ignored build
output directory. The linked **PE32/x86 GUI subsystem 5.01** is verified
after linking. The common source and regression tests are unchanged.

CI publishes `DescentSaveEditor-xp-x86-EXPERIMENTAL` including the
executable, `PE-imports-XP.txt`, and build metadata, separately from
`DescentSaveEditor-w9xnt4-x86-EXPERIMENTAL` and
`DescentSaveEditor-w2k-x86-EXPERIMENTAL`. The XP build has **started successfully in the user's XP test**
(2026-12-06). Full file saving, restoration and fault recovery on XP
remain to be verified before claiming complete XP support. Filename suffixes indicate intended
targets, not hard runtime limits. Descent-Win64 and the modern MSVC
Windows 10/11 editor remain independent and unchanged.

## Continuous integration

The GitHub Actions workflow in .github/workflows/modern-win32.yml:

| Check | Purpose |
| --- | --- |
| **C89 Conformance** (GCC/Linux) | Enforce strict ANSI C89 language rules and run core tests; keep the shared code suitable for DOS, Win16 and Win32. |
| **Win32 Build & Tests** (MSVC/x86) | Compile and test the Windows version and upload `DmsEditor32.exe` as an artifact (14 days). |

**Conformance refers to the C language, not a portable EXE.** It does not
prove DOS/Win16/Win32 compatibility; each target needs its own build and tests.

Open a pull request against dev and inspect its Checks section or the Actions
tab. Download the Windows executable from the successful workflow run
under **Artifacts**.

The uploaded binary is a **test build**, not an independently verified
Windows 95/98/NT compatible release.

### System-DPI awareness

The Win32 EXE embeds an application manifest containing `dpiAware=true`.
The UI sizes its window, controls and dialog font using the system DPI and
legacy Win32 APIs (`GetDeviceCaps`, `MulDiv`, `CreateFontA`); no newer
DPI-specific API is imported. The build verifies that the setting is
actually embedded in the resulting EXE.

The mode is **system-DPI-aware**, not per-monitor aware. When moving the
window between monitors with different scaling, Windows may still rescale
it. Older Windows versions should ignore the modern manifest setting, but
actual runtime compatibility needs testing with an appropriate historical
compiler build. Test 100%, 125%, 150%, and 200% system scaling on modern
Windows; check font clarity and absence of clipped controls.

## Next milestone

The early field-edit experiments above are retained as historical development
notes. The current priority is full resource-aware D1 Registered write safety
([#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54)), beginning
with integration of the directory-ancestry diagnostic from PR #232 into held
Save, Restore and recovery scopes. The experimental safeguards are not yet
a production write gate.

See the [current engineering status and roadmap](../README.md#where-the-project-stands)
for the remaining work and platform sequence. The
[continuing research journal](../docs/research/DESCENT_TECHNIK_UND_MATHEMATIK_FORTSETZUNG.md)
records detailed evidence and reproducible tests.

### Native Win64 research archives (not editor support)

The separate [ANSI C89 research envelope probe](../docs/file-formats/D1_RESEARCH_ENVELOPE_C89.md)
checks only the physical revision-1 synthetic A/P archive, exact manifest,
registered independent basis and byte integrity. It does not parse the
logical delta, publish pilot values or grant read/edit/load admission.
The production editor still does not support native Win64 save files.

The next separate [ANSI C89 typed logical-delta probe](../docs/file-formats/D1_RESEARCH_DELTA_C89.md)
checks canonical JSON, typed scalar membership against the registered basis,
complete ordered collection extents and limited phase relationships.
Its FIELDS_ONLY status does not constitute a reconstructed candidate,
and the three deferred cross-owner negative cases are explicitly tracked.
This is still a development-only read-only probe, not editor support.

The separate [ANSI C89 absolute candidate probe](../docs/file-formats/D1_RESEARCH_CANDIDATE_C89.md)
merges the authenticated basis and delta into the complete narrow A/P
authority; cross-owner and absolute domain checks precede read-only
publication. CANDIDATE_ONLY is distinct from a native/production save
or any edit, load, or write right. The production editor remains unchanged.

The separate [ANSI C89 field inspector and prospective edit-plan probe](../docs/file-formats/D1_RESEARCH_EDIT_PLAN_C89.md)
classifies exact candidate rows and permits planning only two bounded live
pilot resources (energy/shields). The immutable candidate is retained,
not changed or cloned; the prospective view is revalidated. PLAN_ONLY
does not authorize serialization, native restoration, or a file write.
No production editor UI or permission has changed.

The separate [ANSI C89 canonical plan delta encoder](../docs/file-formats/D1_RESEARCH_ENCODE_C89.md)
compares the prospective map against the authenticated initial basis
and emits the bounded canonical JSON member without an extra heap map.
DELTA_ONLY is not a manifest, ZIP or native/production save. The private
test runner wraps the member with an independent Python ZIP writer and
checks the entire reconstructed authority with two readers. No production
editor permissions have changed.

The separate [ANSI C89 canonical ZIP staging API](../docs/file-formats/D1_RESEARCH_STAGE_C89.md)
now produces the full research ZIP from PLAN_ONLY via two measured
encoder passes, then independently verifies the actual reopened private
staging bytes with a fresh complete candidate and exact plan comparison.
STAGED_ONLY and VERIFIED_STAGE are distinct from a native/production save
or an activation decision. The API does not select or replace a file;
filesystem identity, safe transactions and production admission remain open.
