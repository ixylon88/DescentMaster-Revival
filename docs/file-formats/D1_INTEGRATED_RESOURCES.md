# D1 integrated resource diagnostics

Scope: Issue #54, DOS Registered DGSS-v7. This is an opt-in
resource-dependent snapshot diagnostic, not write authorization.
No editor or staged-review entry point is switched to it yet.

## Common metadata and snapshot walker

The new `DmsD1ResourceSet` groups the 13 previously independent
summaries with one additional logical-sound predicate for morph
Vclip 10. `dms_d1_pig_resource_set` requests all summaries in the
same PIG metadata/directory pass; it does not read the PIG through
each older public entry point in succession. Existing bounded seeks
(e.g. to bitmap payloads) are still needed. This is not a claim of
a single physical disk read or a performance benchmark. The output
is cleared on failure.

The aggregate is allocated once per resource-dependent structure
walk and freed again. The old entry points still request their
previous subset of data; public metadata structures are unchanged.
The new integrated mode also checks:

- All 12 explicit player projectile actions, including later possible
  inventory changes and the flash route; no prediction of firing.
- Saved sprites: frame references, paging, renderer-specific bitmap
  shape and applicable pickup sound. Saved robots: direct model,
  joints, explosions, sound, weapon references.
- Potential open/close or blast actions on saved animated walls.
- Scheduled explosion drops: select the source/target and candidate
  once, reuse the existing substitute rules, and check the possible
  materialized robots and powerup pickups as well as existing
  creation, expiry and death routes.
- Factory masks and possible gate robots, including morph clip
  resources. A bounded per-snapshot success cache prevents repeated
  direct robot checks; difficulty-dependent predicates are prepared
  once.

Potential actions are checked more conservatively than reachability
from this instant: dormant inventory choices or an action on a door
that is not presently moving can still be diagnosed.

## Factory mask, gates and morph resource

For the 32-bit saved robot factory mask m define
F = { r in [0,32) | ((m >> r) & 1) = 1 }.
Every selected bit must refer to a declared robot (at most 30
physical rows). The morph resource is checked even for an empty
factory mask because original level paging touches the morph clip
independently of those bits.

The super-boss paging roster is
G = {0,1,8,9,10,11,12,15,16,18,19,20,22}.
The creation roster has 21 weighted entries but the same unique
IDs. If a checked robot has boss flag 2, the candidate set expands
by G and requires the morph resources. This is a set union, not a
prediction of random draws. A hypothetical flag 2 within G would
re-enter the same roster through original recursive robot paging,
so the resource diagnostic reports a potential paging cycle instead
of following that recursion. This is source-derived, not a
reproduced retail crash.

For one stable PIG summary and difficulty, only successful
robot checks enter cache C. The uncached work is R minus C,
where R is F (or F union G if the gate route is selected).
On success add that robot to C. The shared morph clip is validated
once: defined timing, draw bitmap resources, paging and valid
normal/low-memory sound mapping (negative logical sound stays silent).

Public source revision:
[Descent source f6fb1c30](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The following are public source blob IDs, not private resource hashes.

| Source | Blob | Relevant evidence |
|---|---|---|
| [FUELCEN.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C) | `8af10e2644805f1dd41a73df71b24198d386c0bd` | 706–756: morph clip and factory selection |
| [AI.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C) | `85a092e4844ff0f3ff17405438052a91883ce876` | 400, 2574–2580: weighted gate roster and choice |
| [PAGING.C](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PAGING.C) | `ba125fb5902caacca95887dc24c567beffddd0b4` | 235 onward, 330–345: boss recursion and factory mask / morph paging |
| [VCLIP.H](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.H) | `df1a468729f6179f07e87dc8578d070899e183e0` | VCLIP_MORPHING_ROBOT = 10 |

The actor, player and wall format documents remain the detailed
references for their prior individual source and DOS-code anchors.
Factory/gate integration above is based on the public C source;
no additional DOS instruction anchors are asserted here.

## Entrypoints and reproduction

The structure test executable exposes separate opt-in commands:

```text
test_d1_structure --check-integrated-resources SAVE SEGMENTS PIG
test_d1_structure --locate-integrated-positions SAVE PIG LEVEL [HOG_ENTRY]
test_d1_structure --validate-integrated-candidate SAVE PIG LEVEL [HOG_ENTRY]
```

The corresponding functions are in dms_d1_structure.h and
dms_d1_validation.h. The first command receives only a segment count;
the second independently uses RDL geometry (loose or HOG entry).
The third also applies the existing spatial and effect-timing policy.
Even an otherwise accepted candidate has pending=3 (identity and
remaining semantics), returned as INCOMPLETE, not write permission.
The previous validation and edit-review APIs retain their behavior.

The differential script takes a previously built structure executable
and resource shared library (before this change) and the newly built
equivalents, using the same local build procedure as the existing
resource oracles:

```sh
python3 modern/tools/verify_d1_integrated_resources.py \
  OLD_STRUCTURE NEW_STRUCTURE OLD_RESOURCE_LIBRARY NEW_RESOURCE_LIBRARY
# Optional, private archive path (never included in published results):
# add --archive ARCHIVE
```

Local strict C89 / UBSan: 642 resource, 1480 PIG, 332 structure
and 15 wall animation checks; 31 existing integrated groups.
The synthetic differential verifies 696 summary comparisons across
29 PIG trials (4 reader rejections), 25 integrated snapshot
comparisons (16 expected rejections), and 3 geometry/candidate
comparisons, plus byte preservation. Previous actor, wall, projectile
and drop oracles were rerun without discrepancies.

CI follow-up: the first Open Watcom build failed to link the isolated
validation orchestration test (E2028, missing integrated location
stub). Reproduced using GCC before correction. The shared test stub
now exposes both entry points and counts the integrated path separately.
The real policy, edit-integrity and effect-timing modules remain linked.
Reproduction from the `modern` directory (GCC, Linux):

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined \
  -fno-sanitize-recover=undefined core/dms_d1_validation.c \
  core/dms_d1_position_policy.c core/dms_d1_edit_integrity.c \
  core/dms_d1_effect_timing.c core/dms_d1_installation.c tests/test_d1_validation.c \
  -o /tmp/dms-d1-validation-tests
(cd /tmp && ./dms-d1-validation-tests)
```

50 orchestration checks passed, including legacy route isolation,
integrated success (still incomplete), structure/spatial/timing holds,
missing arguments, and byte preservation. The 2,469 core checks passed
again locally. Windows CI results are separate.

Anonymized optional reference run: 14 unique PIG candidates, 13
rejected by the existing profile reader, 336 summary comparisons.
With 15 exact layout candidates and the compatible PIG, both walkers
accepted 13 and held 2 first at fuel centers. This is the
segment-count-only comparison. Independently resolving level
resources through mission definitions produced 15 unambiguous
resource pairs (deduplicated by bytes); both geometry-based walkers
accepted all 15, with identical location reports. All 15 candidate policies also
matched: candidate=1 pending=3 structure=0 spatial=1 (incomplete,
spatially accepted). This checks the
resource candidates, not the identity of an original installation.
No original-game load or edited-save test was performed and no
private inputs are published.

Remaining scope: actual installation identity, remaining snapshot
semantics, integration with the staged edit review and editor gate,
and original-game tests on disposable edited copies. Not a simulation
of factory timers, morph progression, future random choices, FVI
fallbacks, cache history or all future wall and AI states.
