# D1 installation-bound snapshot association

Scope: issue #54, read-only integrated Registered DGSS-v7 candidate
diagnostic. This is a stronger association with the selected directory,
not proof of the original installation or authorization to write.

## What the original actually stores

Public source revision [f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1):

| Source | Git blob | Evidence |
|---|---|---|
| [STATE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L657-L765) | `49acde87f394f336ab9167b3970d701ad7494204` | 657–682 mission/levels/player; 685–756 in-level state; 757–762 footer; 855–907 restore target; 1007–1036 overlay onto loaded level |
| [MISSION.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MISSION.C#L355-L407) | `77031f721dc714b97e40dc70b3a9dbf1499f9d11` | 355–407 built-in filenames and named mission/HOG; 531–542 lookup by name |
| [CFILE.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/CFILE/CFILE.C#L226-L251) | `1f7aa4feaa7e5694d237fdc1a1d6bb5e45bd59ed` | 226–251 alternate/base HOG order; 287–325 loose-file precedence |
| [PIGGY.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L647-L678) | `5a360a4e069d426021efd2bb24d38490fc646410` | 647–678 conventional PIG filename, optional -piggy override, CFILE open |
| [MULTI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTI.C#L2777-L2787) | `df5d76a818424d5e8f377f4fc12ae03522d64b95` | 2777–2787 generate multiplayer game ID; 2822–2840 restore/save ID linkage |

The packed save at offset 5028 has a 4-byte between-level flag,
9-byte NUL-terminated mission ID at 5032, signed current and next
levels at 5041 and 5045. The original loads the mission by name
and starts either current or next level before applying the snapshot.
For this increment only in-level candidates are supported. The
existing mission mapping can identify between-level next targets,
but the common resource walker does not validate their semantics.

The v7 footer's state_game_id is not a level checksum. The
multiplayer writer creates a session identifier by XOR of fixed
timer seconds, N_players shifted left by four, and the first
four bytes of each callsign interpreted as a uint; zero becomes
one. This does not hash any game resource. The save writer stores
no HOG/RDL/PIG digest or complete immutable level geometry.
The restore code does not compare one. No extra DOS disassembly
claim is made in this increment.

## Selected installation and bounded path resolution

`dms_resolve_d1_installation` reuses the existing C89 mission reader,
level resolver and bounded path join. Given a save S and explicit
directory D, it obtains the target from S, then selects an RDL in
the original order (within supported directory context):

1. Loose target RDL in D.
2. Entry in named mission HOG in D (including supported MSN override).
3. Entry in DESCENT.HOG in D.

Fallback only for an absent loose file or absent HOG file/entry;
malformed, inaccessible or ambiguous higher-priority assets stop
selection. The bounded paths are empty on failure. Attempted mission
and level statuses remain available for diagnostics; unchecked stages
are initialized as invalid argument. Only standard loose DESCENT.PIG
in D is passed to the integrated walker. It is checked by the existing
PIG reader, not opened for a redundant successful preflight. A missing
or invalid PIG is reported by the existing PIG metadata diagnostic
(not yet distinguished by its individual IO/format causes).

The original has other configuration options (-piggy, archive
fallback, CD paths). We do not emulate them here; no automatic search
in other directories, alternate media or substitute PIG. Native
filesystem case rules apply. No general guarantee about symlinks,
hardlinks, atomic identity or concurrent replacements is made:
stable save and resource paths/contents across repeated opens remain
a caller obligation. The RDL metadata is resolved first, then parsed
by the existing integrated geometry walker, not a single-open
operation across both stages.

`dms_d1_validate_installation_candidate(S,D,&report)` in
dms_d1_installation.c delegates to the integrated candidate validator
only if resolution succeeded, preserving structural, spatial,
timing and resource diagnostics. The report carries both stages and
a flag indicating whether the candidate was called. Candidate status
INCOMPLETE and pending=3 remain unchanged even on success. No caller
argument claims a stronger identity; there is no new write gate.
The existing explicit-path APIs and editor/staging APIs are unchanged.

A small translation of every RDL vertex may preserve all relevant
IDs, memberships and inside-tests for a snapshot; a sufficiently
large translation does not. Calling A(S,R) the present acceptance
predicate, two distinct resource byte strings R1 and R2 may satisfy
A(S,R1) = A(S,R2) = true. This is an experimentally checked
counterexample to inferring equality of historical resources from
the existing checks. A future private hash manifest can bind
observed versions after capture, but cannot retroactively supply a
missing save fingerprint.

## Reproduction and results

The C89 structure executable now supports
`--validate-installation SAVE GAME_DIRECTORY`. Exit 3 is incomplete,
1 means held/failed; there is no successful authorization exit.
The report exposes resolution, mission, level, source, checked,
candidate, pending, structure, spatial and section. Build the
structure test with the source list in the GCC workflow (also
updated in both Windows build scripts):

```sh
B=$(mktemp -d)
flags="-std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing,dms_mission,dms_d1_installation}.c modern/tests/test_d1_structure.c -o "$B/structure"
cc $flags modern/core/{dms_mission,dms_level,dms_d1_geometry}.c modern/tests/test_mission.c -o "$B/mission"
(cd "$B" && ./mission && ./structure)
python3 modern/tools/verify_d1_installation.py "$B/structure"
# Optional private cross-check: add --archive ARCHIVE
```

GCC 14.2, strict C89/UBSan: 152 mission/resolution checks,
332 structure checks, 50 isolated validation checks. 31 existing
streaming groups and the PR #185 synthetic resource differential
(696 summary, 25 snapshot and 3 geometry/candidate comparisons)
passed. 20 installation scenarios: 7 incomplete, 13 holds;
7 explicit-path comparisons matched. Includes both translations,
loose/mission/base precedence, corrupt and duplicate HOGs, missing
target, PIG missing/corrupt, secret level, invalid header, unsupported
between-level and bad mission ID. Byte preservation checked.

Optional anonymized private cross-check: same-directory resources
only, 13 archive directories containing conventional PIG, 15
unique exact in-level layout candidates, 195 combinations:

- 56 incomplete/accepted combinations, 139 held (59 mission,
  61 level, 19 integrated resource holds).
- 13 unique saves accepted in at least one directory; all 13
  accepted in more than one directory. Duplicate/identical assets
  may exist; the results are not independent original installations.
- For both remaining named-mission saves, the descriptor exists
  elsewhere in the archive but not within any tested PIG directory.
  No implicit cross-directory union is performed. Earlier PR #185
  deliberately investigated candidate pairs across explicitly
  selected mission-definition roots; the different result is expected.

The temporary per-directory copies use original/upper/lower-case
basename aliases to approximate DOS case behavior on Linux, not a
general case-insensitive filesystem implementation; conflicting
case-insensitive archive members are rejected. No private paths,
asset bytes, save contents or hashes are published. No game load or
editor write test, no proof of original installation identity.

The subsequent agreed selected-context contract and additional footer
profile restrictions are documented in [D1_RESOURCE_CONTEXT_PROFILE.md](D1_RESOURCE_CONTEXT_PROFILE.md).
