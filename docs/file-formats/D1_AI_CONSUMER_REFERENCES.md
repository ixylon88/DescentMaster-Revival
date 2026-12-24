# D1 Registered: conditional AI reference consumers

Follow-up to [PR #278 and its audit](D1_AI_SNAPSHOT_AUDIT.md),
[PR #279](https://github.com/ixylon88/DescentMaster-Revival/pull/279)
and the scope of [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Historical source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
editor baseline `0c40fc9483113a4b299d98b03ff56d3fb89fa190`.
Ordinary in-level DGSS v7, selected current installation. The existing
reference rejection rules, spatial and timing decisions, pending bits,
review/activation path and save bytes are unchanged.

## 1. Danger cache: existing physical bound (correction to #278)

Object+182 is the i32 signature; object+186 is the signed i16
danger_laser_num. The signature is a historical identity observation,
not the array index. [AI.C:1618–1666](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1618-L1666)
first checks the −1 sentinel, then addresses the physical object
array before checking the type/signature. A mismatch can clear the
cache; a matching weapon does not establish that it will evade this
visit. The physical array has 350 slots, not the saved count.

| Saved signed cache slot | Current reference decision | Meaning |
|---|---|---|
| −1 | Accepted | No cached danger |
| 0–349 | Accepted by this predicate | May refer to a freed slot, different type/signature, or slot beyond saved prefix |
| Less than −1 or greater than 349 | Reference failure in objects | Outside the physical optional-index domain |

**Correction:** the previous audit looked at the narrower
`dms_d1_ai_object` helper and overlooked the already enforced
`dms_d1_object_record` rule in the same streaming walker
([dms_d1_object.c](../../modern/core/dms_d1_object.c), optional_index,
control+28). There is no missing slot-bound check to add. The
existing object tests already included 349, 350 and −1; this PR
exhaustively exercises all 65,536 signed short encodings against
the signed-domain definition, with an object count of one. No
duplicate rule in the AI diagnostics.

The producer copies the successfully created player's laser slot
and current signature ([LASER.C:807–822](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L807-L822),
[OBJECT.C:737–762](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L737-L762)).
Fresh dynamic object allocation zeroes the entire object
([OBJECT.C:1406–1421](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1406-L1421)).
The packed level object reader and AI initialization do **not** explicitly
write the danger field
([GAMESAVE.C:827–906](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESAVE.C#L827-L906),
[AI.C:609–676](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L609-L676)).
Do not impose −1 as the sole initialization value or require that
the cache match the currently saved target. No new historical
corruption or original-game crash is claimed.

## 2. Door side: saved mode is not reached dispatch

GOALSIDE is a signed byte at object+164. The actual OPEN_DOOR
branch uses a side number after the authority check; the
center helper consults Side_to_verts, with six rows.
[AI.C:3362–3382](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3362-L3382),
[GAMESEG.C:229–238](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L229-L238).

The saved mode is at local+3. Before the final movement switch:

- Skip count, agitation/retargeting, retry handling, materializer
  interior, awareness aging and distance slicing may return or
  change the selected mode. This is not a replay-complete snapshot.
- In the brain's special phase, if it is in the player's segment,
  the routine moves away but does not itself overwrite GOALSIDE
  or the current mode. Therefore the stored side can survive into
  OPEN_DOOR.
- Elsewhere a non-STILL brain searches all six sides; a found
  qualifying door writes both OPEN_DOOR and that valid side.
  No qualifying door triggers a door-path request unless already
  FOLLOW_PATH. The wrapper calls the ordinary random-path constructor,
  which sets FOLLOW_PATH on completion. These are source-level
  phase relationships, not a guarantee of successful path generation.
- The OPEN_DOOR brain assertion is debug-only. Do not ignore a
  saved OPEN_DOOR mode for a different robot ID or reject every
  other mode for an out-of-range stale side.

Sources:
[AI.C:2720–2955](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2720-L2955),
[AI.C:2019–2034](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2019-L2034),
[AI.C:3050–3088](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3050-L3088),
[AIPATH.C:704–740](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L704-L740).

The new observation is intentionally only `saved_mode==7 AND raw_side>=6`
in an occupied CT_AI slot. It identifies a saved pair needing further
qualification, not an actual runtime access, invalid level topology
or certain crash. Non-door contexts may retain any side byte;
even a physically valid side does not prove a currently openable door.

## 3. Station endpoint: physical index versus owner

The FOLLOW_PATH station branch reads the endpoint before calling
the follower
([AI.C:3231–3257](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3231-L3257)).
The follower itself has a pathless check; it cannot protect an earlier
caller. After station re-planning there is a second unguarded endpoint
read ([AIPATH.C:969–990](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L969-L990)).
The historical reset explicitly clears only start and length,
not local mode
([AIPATH.C:1239–1251](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L1239-L1251)).
Thus a following station may genuinely be saved with no allocated
path. This is the already recorded KI-05 in the context of KI-06,
not a new defect class.

For signed stored start s and length L, the endpoint expression
at the reached consumer is e=s+L−1. For a nonempty accepted span,
e is in the span by the existing predicate; that still does not
prove the historical allocation frontier. For a pathless state
(s=−1 OR L=0), two distinct observations are useful:

| Stored state | What the endpoint expression means |
|---|---|
| Pathless; e within physical pool | No owned endpoint, despite the arithmetic landing inside the physical array |
| Pathless; e outside physical pool | No owned endpoint and no physical point at that index |
| Nonempty, valid owner span | Existing current span check; later reset/replan can invalidate it |

The report counts the stored pair behavior=STATION (0x85),
mode=FOLLOW_PATH (2), and pathless. A second count is the subset
with e outside [0,2500). All signed arithmetic is widened to
long before addition/subtraction (range of two i16 operands and
one subtraction is safely representable even with 16-bit int).
Neither condition follows a point pointer, reads a foreign waypoint
or assumes the saved state is the state reached at dispatch.
A pathless STATION in STILL, or ordinary pathless nonstation,
does not trigger this observation. A valid path does not cover the
second consumer after replanning.

![Saved pair observations and reached consumer domains](../research/figures/d1-ai-consumer-references.svg)

## 4. Independent diagnostic integration

The optional existing location pass adds a `DmsD1AiConsumerReport`
to `DmsD1LocationReport`, also visible in
`DmsD1ValidationReport.locations`. The Reader's heap-allocated
location context adds only 350 bytes (one facts byte per slot), not a
second object or AI table. Validated object records produce candidate
bits; ascending physical local records qualify them with the stored
mode. Existing reference and resource checks are not weakened.
The danger-domain rule stays in the object validator, not here.

| Report field | Meaning |
|---|---|
| checked | Completed location/structure/resource pass; zero on failure (including trailing/truncated file or RDL close) |
| door_side | Count and first physical slot of stored OPEN_DOOR/outside side pairs |
| station_pathless | Count and first physical slot of stored following-station/no-owner pairs |
| station_outside | Subset of station_pathless whose signed endpoint lies outside physical pool |

First_slot is meaningful only if count is nonzero. Reports are
cleared along with the location report on failure; spatial/timing
holds remain independent and may retain completed observations.
The normal reference-only and shape-only interfaces have no
additional report. No public binary-layout change to
DmsD1StructureReport or DmsD1AiReferences. The expanded location
report is an internal C89 build-time type, not a file format.

`--inspect-ai-consumers SAVE PIG RDL [HOG_ENTRY]` on the existing
C89 test CLI prints the ordinary integrated candidate status and
an additional line with checked/count:first_slot values. There is
no write or repair operation. Nothing here changes the candidate
status; the successful candidates remain INCOMPLETE pending=3,
and exact original consumer reachability and decisions about
unsupported continuation profiles remain unqualified. This avoids
rejecting legitimate historical path resets by merely observing
a stale pair. No production authorization or new global predicate
has been introduced.

## 5. Executed tests and next step

Python 3.12.16 and GCC 14.2.0, strict C89, UBSan. The extended
[audit runner](../../modern/tools/README.md#d1-ai-snapshot-contract-audit)
verifies 12 original source blobs and consumer/producer order
anchors, all 65,536 signed cache values through the existing
object predicate, all 2,048 side/mode combinations in the new
report helper, station sentinel/domain/slot boundaries, and
51 end-to-end synthetic cases (44 incomplete, six existing
structural failures, one independent spatial hold with a
completed observation). Failure cases check the report is zeroed.
All 15,698 C89 checks passed, 21 prior cross-layer cases,
three factory masks, 37 earlier spatial/boss/index/morph cases,
and all 18 earlier source/model replays passed as well.
The full streaming-positions suite also passed locally.
The CI-only matrix invocation requires no historical source.
No original engine execution, historic DOS ABI assertion,
private reference save, actual port or platform runtime test.

Next: qualify the stored time fields and actual frame/visit-dependent
signed arithmetic, beginning with next_fire, time_since_processed,
shared cloak delta and Overall_agitation. Use consumer guards;
do not infer a blanket nonnegative-timer invariant. Preserve the
two remaining pending bits until full qualification and subsequent
original/staged/output and original-game tests.
