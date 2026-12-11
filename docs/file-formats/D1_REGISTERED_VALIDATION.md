# D1 Registered DGSS v7 — full-validation research

Status: source-derived layout hypothesis for [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54). **Not a write authorization or a completed validator.** Reference game: DOS D1 Registered v1.5 (January 5, 1996). Independent binary verification with real saves and the matching level assets is still required.

## Evidence and fixed prefix

The published [STATE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/STATE.C) defines version 7 in its non-Shareware branch. Both `state_save_all_sub` and `state_save_old_game` write a 100 x 50 byte indexed thumbnail, not an additional 768-byte palette. The latter is used in converting a legacy between-level save. The following offsets agree with the existing field reader; all multibyte numbers are little endian for the DOS reference.

| Offset (hex) | Bytes | Field |
|---|---:|---|
| 0000 | 4 | DGSS identifier |
| 0004 | 4 | Format version = 7 |
| 0008 | 20 | Description |
| 001C | 5000 | Thumbnail |
| 13A4 | 4 | Between-level flag |
| 13A8 | 9 | Mission filename field |
| 13B1 | 4 | Current level (signed) |
| 13B5 | 4 | Next level (signed) |
| 13B9 | 4 | GameTime |
| 13BD | 120 | Player including ABI padding |
| 1435 | 1 | Selected primary |
| 1436 | 1 | Selected secondary |
| 1437 | 4 | Difficulty |
| 143B | 4 | Cheats enabled |
| 143F | 4 | Turbo mode |
| 1443 | variable | In-level body if between-level flag is zero; otherwise footer |

Between-level saves omit the in-level body, AI and automap. For the candidate normal DOS layout the exact between-level file size is 0x145B (5211 bytes), including the 24-byte version-7 footer. Its next level must still be resolved and validated; length alone does not prove safety. Whether to support editing this variant must be decided from actual game behavior, including legacy conversion.

## In-level body (serialization order)

Record widths below are **candidate** sizes calculated from original field declarations, assuming 32-bit DOS integers/fix, 16-bit shorts/fixang, natural alignment up to four bytes, and original array constants. The original writer dumps native C structs, so these sizes must not be derived using the editor compiler's native `sizeof` or treated as independently confirmed. No original source code is copied into the editor.

| Section | Candidate bytes | Source maximum / dependency |
|---|---:|---|
| Object count + objects | 4 + 268 × O | O <= 350; includes unused object slots |
| Wall count + walls | 4 + 24 × W | W <= 175 |
| Active door count + doors | 4 + 16 × D | D <= 50 |
| Trigger count + triggers | 4 + 56 × T | T <= 100 |
| Segment side state | 36 × S | six sides × three 16-bit fields; S from loaded level |
| Reactor destroyed + time | 8 | two 32-bit fields |
| Robot center count + records | 4 + 16 × R | R <= 20 |
| Control-center triggers | 42 | 16-bit link count, ten segment and ten side indices |
| Fuel center count + records | 4 + 40 × F | F <= 50 |
| Control-center state | 20 | five 32-bit fields |
| AI state | 104588 | candidate breakdown below |
| Automap | 800 | MAX_GAME_SEGMENTS, non-editor build |
| Version-7 footer | 24 | six 32-bit fields |

Candidate in-level length:
`110693 + 268*O + 24*W + 16*D + 56*T + 36*S + 16*R + 40*F`.
This equation is a diagnostic cross-check, not a validity test.

The AI block (see [AI.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/AI.C) and [AISTRUCT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/AISTRUCT.H)) consists of two leading 32-bit values, 350 local AI records (candidate 184 bytes each), 2500 path-point records (16 bytes each), eight cloak records (16 bytes each), and thirteen final 32-bit values. Check only meaningful active entries: unused capacity, union members, padding and stale state need not be zero. Footer fields are game ID, rapid fire, ugly robot cheat, ugly robot texture, physics cheat and Lunacy.

Source declarations: [OBJECT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/OBJECT.H), [WALL.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WALL.H), [SWITCH.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/SWITCH.H), [FUELCEN.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/FUELCEN.H), [SEGMENT.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/SEGMENT.H), [POLYOBJ.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/POLYOBJ.H).

## Why trusted level context is required

The segment-side array has **no stored count**. The original loader calls `StartNewLevelSub` before reading it, and iterates using `Highest_segment_index`. The level loader obtains this count from the mine data ([GAMEMINE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMEMINE.C), [GAMESAVE.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/GAMESAVE.C)). An EOF-fitting segment count, even if unique, is not authoritative. The file may be malformed, or may belong to an unsupported mission or ABI. Do not scan for a plausible footer or silently assume a built-in mission.

Plan: resolve the mission and current/next level against the actual installation (including HOG/loose level precedence and secret-level mapping), parse only the needed metadata using bounded reads, and supply verified level context to the C89 validator. If context cannot be established, retain read-only access but refuse edits. For individual save opening, provide a way to select the matching game installation rather than guess. Do not ship copyrighted level assets. Support custom missions only when the required metadata and rules are verified.

The historical loader also has an alternate object-record retry path (Saturn variant, three fewer bytes per object). Do not support it implicitly because the header matches. Do not use the game ID alone as proof of single-player mode.

## Research diagnostic

`modern/tools/inspect_d1_layout.py` is a standalone Python 3 standard-library tool for development only. It opens saves read-only, bounds input size, checks record counts and exact EOF using candidate record widths, and reports *all* fitting segment counts. With independently known S, pass it explicitly. It does not inspect the semantic content of every record and is deliberately not linked to the editor or used by write planners.

From repository root:
```text
python modern/tools/inspect_d1_layout.py --self-test
python modern/tools/inspect_d1_layout.py path/to/PILOT.SG0
python modern/tools/inspect_d1_layout.py --segments N path/to/PILOT.SG0
```
Replace N with the actual level's known segment count. `[None]` means a matching between-level candidate; `[]` means no matching candidate. Multiple candidates are ambiguous. The synthetic self-test includes short/extra data, wrong version/flag/count and wrong segment count. It proves the diagnostic's layout arithmetic only, not game validity.

## Production implementation checklist

- Verify every ABI width against independently parsed real Registered v1.5 saves with independently resolved level counts; capture anonymized metadata, not personal saves, in the repository. Cross-check the original compiler's struct packing where possible.
- Implement a streaming, platform-neutral C89 parser using explicit widths, checked arithmetic and small buffers compatible with planned 16-bit frontends. Separate recognition, readable preview and full write validation.
- Validate references according to record type/active state: player/object references, active object segments, wall/side references, door parts, trigger links, robot/fuel center indices, reactor references, active AI paths, level/mission relationships, and weapon-selection/field constraints. Audit original consumers and legitimate sentinels before selecting invariants. Do not reject intentionally supported over-max values solely because they exceed pickup limits; do not equate structural consistency with guaranteed gameplay.
- Audit all current field planners in `modern/core/dms_fields.c` and all file destinations in `modern/win32/dms_save_copy.c`. Both copy output and in-place save activation need the same full input and actual output validation. The Restore path currently uses field reading and byte equality: validate the selected backup and its staged output before activation too. Define repair/restore behavior explicitly if the live original is already invalid.
- Keep byte-difference verification independent of full format validation. Validate the actual staged bytes before replacing/publishing. Fail closed; avoid partial publication, preserve original and backup semantics, and verify rollback on failure. Use the same cross-format contract in #55.
- Add synthetic positive/negative C89 regression fixtures for each section and write path, then load edited expendable copies in the reference game and save again. Do not mark #54 complete or change README compatibility promises until verified.

No editor code or behavior is changed by this research increment.
