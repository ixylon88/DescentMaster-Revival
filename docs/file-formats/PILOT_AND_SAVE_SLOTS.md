# Pilot files and save slots – source-verified investigation

## Key finding

**Modern Descent I and Descent II save slots are separate files.**
The pilot's `.PLR` file is *not* a container of current DGSS game saves.
The games build save filenames from the currently selected player's
8-character-or-shorter callsign and a fixed slot index, in the same
directory as the pilot file.

This explains why merely placing `TEST.SG1` beside a different pilot's
`.PLR` does not make the slot visible in that game's load menu.
The game expects `<callsign>.SG1`, and only if that slot number is part
of the game edition's defined save slots. **An existing slot does not
necessarily need to be replaced**: a free matching slot can also work.
The independent editor still never overwrites existing files.

## Primary evidence from published game source

- D1 [`MAIN/STATE.C`](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C),
  `state_get_save_file` and `state_get_restore_file`, use
  `sprintf(filename[i], "%s.sg%d", Players[Player_num].callsign, i)`,
  with `NUM_SAVES=10`: **SG0 through SG9**.
- D2 [`SOURCE/MAIN/STATE.C`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/STATE.C)
  uses `%s.sg%x`, `NUM_SAVES=9`: **nine normal manual slots,
  SG0 through SG8**. The file at **SG9** is used as an *autosave backup*.
  D2's restore logic also refers to additional secret-level files,
  including `secret.sgb`, `secret.sgc` and numbered variants.
- Both games use `%s.mgN` for multiplayer/coop saves. The first pilot
  overview displays normal single-player `SG` slots only.
- D1 [`MAIN/GAMESEQ.C`](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESEQ.C)
  and D2 [`SOURCE/MAIN/GAMESEQ.C`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/GAMESEQ.C)
  select pilots with `*.plr` and copy the chosen filename stem to the
  active player's callsign.
- D1 [`MAIN/PLAYSAVE.C`](https://github.com/videogamepreservation/descent/blob/master/MAIN/PLAYSAVE.C)
  defines pilot saved-game version **7** and explicitly documents:
  version 6→7 **removed the saved_game array** from the pilot file.
  Older pilot versions **could** contain embedded save states; the
  original game's migration logic converts these into separate SG files.
- D2 [`SOURCE/MAIN/PLAYSAVE.C`](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/PLAYSAVE.C)
  defines pilot version **24**. This file stores preferences, mission
  progress, control mappings, weapon order, net statistics, and joystick
  information, but no modern SG file directory/array.

The published restore functions in D1/D2 overwrite the loaded save
player callsign with the callsign of the currently selected pilot
(`strcpy(Players[Player_num].callsign, org_callsign)`). This suggests
cloning might not require rewriting an internal callsign in every DGSS
file merely for gameplay, but **has not yet been validated in real games**
and cannot be a general assertion for all variants.

## Read-only milestone (PR #19)

The third page, **Pilot & saves**, now starts with the original
Descent-Master-style workflow: **choose a game directory**, then choose a
pilot from a **list of recognized .PLR files**. The Win32 code searches the
selected directory and at most its immediate `Players` subdirectory
(no recursive scan). Unsupported/unknown pilot formats are skipped. The
list is sorted by callsign and limited to 64 recognized pilots; the
limit is shown explicitly if reached.

The portable C89 core checks recognized `RLPD` pilot version 7 (D1)
or 24 (D2) and the normal short pilot filename. Selecting a pilot
generates `<callsign>.sg0` through `<callsign>.sg9` in its *actual*
directory, with **all ten slots displayed**, including empty slots and
the D2 SG9 automatic backup row.

Each row shows empty, invalid/other-game, or save description and level.
The game type must match the selected pilot, and an existing slot can
be opened in the normal editor via button or double-click. The normal
**Open save...** button remains a separate direct-file option.

The folder selector uses classic `SHBrowseForFolderA` with
`BIF_RETURNONLYFSDIRS`; it does not require the newer Shell dialog
introduced after Windows 95. Folder enumeration uses
`FindFirstFileA/FindNextFileA`. The Windows discovery logic is isolated
from the portable C89 filename/format parser and has synthetic
filesystem-based integration tests. Neither folder browsing nor
opening a pilot changes any file. Older embedded-save PLR versions are
intentionally reported unsupported rather than silently misread.

## Future pilot manager, staged safely

1. First implement further **read-only** PLR metadata and slot display:
   pilot name, version, difficulty default, mission highs, control setup,
   D2 weapon order and joystick settings; optionally display SG thumbnail.
2. Add a **safe move/copy/clone plan preview** that lists every file to
   transfer, the source/destination names, game version and expected
   collisions. Copy the PLR and numbered SG/MG files as a cohesive set.
   D2 special secret/autosave files require explicit separate semantics.
3. For clone-to-another-installation, copy into a **new destination
   directory** first; do not overwrite an existing pilot. If renaming
   the clone, carefully verify all filename references and actual
   game-load behavior. **Never assume deleting a file on one system
   means deleting it on the other.**
4. Only then consider **slot deletion, backup/replace and in-place pilot
   settings writes**, with detailed reversible backups, source file
   validation, atomic destination creation and byte-for-byte tests.

No user-identifying pilot name, historical executables, private real
save files or screenshots are committed.

## Expanded reference inventory (PR #118)

The observed D1 Shareware pilots are RLPD v4 in 1.0–1.3 (2212
bytes each) and RLPD v5 in 1.4/Test Flight 1.5 (472 bytes each).
Both latter samples use DSSS v5 separate saves; the older four
installations contain no separate save sample. D1 Registered and
Saturn pilots have RLPD v7, while D2 Demo 1.0, Registered 1.0, 1.1
and 1.2 samples have RLPD v17, v21, v23 and v24 respectively.
These are reference observations, not changes to the independent
pilot reader (only v7/v24 accepted). See the
[per-edition inventory](EXE_VERSION_INVENTORY.md) and
[historical D1 layouts](D1_HISTORICAL_FORMATS.md) for exact scope.
