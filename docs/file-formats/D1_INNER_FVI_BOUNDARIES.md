# Inner FVI boundaries, candidate order and returned-field lineage

Refs #54, #286, #289–#293. Continues
[input/time checkpoints](D1_INPUT_TIME_CHECKPOINT.md),
[geometric prerequisites](D1_AI_FVI_VISIBILITY_CONTRACT.md),
[capture points](D1_VISIBILITY_CAPTURE_POINTS.md) and
[caller producer](D1_VISIBILITY_PRODUCER.md).
This is an isolated source qualification and actual synthetic portable
Win64 experiment. It does not modify Win64, the original DOS tree,
the pending producer PR #185, the observation-v1 schema or save formats.
Related [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178)
and [#177](https://github.com/ixylon88/Descent-Win64/issues/177);
[DOS #39](https://github.com/ixylon88/Descent/issues/39) (FVI-05)
and [#49](https://github.com/ixylon88/Descent/issues/49) (FVI-07)
are already tracked, not new bugs.

## 1. Actual call boundary, not the previous caller Boolean

Pinned [Win64 dev ebd9561](https://github.com/ixylon88/Descent-Win64/tree/ebd9561782520c944d4ccf215f340132dc876221),
[d1_collision.h:53–102](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_collision.h#L53-L102),
[d1_collision.cpp:504–632](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_collision.cpp#L504-L632).

| Wrapper | Inner query and consumer |
| --- | --- |
| RobotSight | Empty/inactive front contact rejects before Intersect. Otherwise Q/4, ordered contacts, TRANSWALL-equivalent; returns true for None or Object index 0. Melee shrinks moving radius only against objects. |
| ReactorSight | Front guard; adds Q/4 to first-room contact radii; Intersect radius zero. Accepts None or Object index 0. |
| ObjectVisible | Raw radius 16, no contact array, TRANSWALL-equivalent; only None accepted. |
| RobotMuzzle | Zero radius, contacts, TRANSWALL-equivalent; returns resolved segment on None, otherwise -1. |
| SweepProjectile | Supplied radius, optional ordered contacts/ignore list, transparent-texel callback, no requested path. |
| Sweep | Supplied radius, optional ordered contacts/ignore list, path and melee; no transparent wall callback. |
| TraceSight | Separate direct point Search::Visit, no Intersect membership/retry/path machinery; returns Invalid on exhaustion or unresolved None. |

Q=65536. The Win64 enum is None=0, Wall=1, **Invalid=2,
Object=3**; DOS uses NONE=0, WALL=1, OBJECT=2, BAD_P0=3
([FVI.H:77–102](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.H#L77-L102)).
Translate explicit native names, not integer labels; Win64 Invalid
also covers exhaustion/unresolved results, not just BAD_P0.

At [AI caller 396–409](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_robot_ai.cpp#L396-L409)
a muzzle query can precede routine sight; a failed muzzle lookup changes
the origin back to the body. Sight target and cloak direction estimate
can differ. The inner trace must be bound to the actual wrapper and
native call ordinal within the step, not a planned target or a single
per-step Boolean. Homing, explosion, reactor and the separate boss
sight are distinct call sites; this fixture calls the wrappers directly,
not their full gameplay callers.

## 2. Minimal prospective observations

[DOS FVI.C:881–1001](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L881-L1001)
and [1055–1302](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1302);
[Win64 Search::Visit:386–467](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_collision.cpp#L386-L467).
Recommended trace records (not a committed data format):

1. Actual wrapper/guard, query ordinal, origin/end, claimed start
   segment, supplied radius, contact/ignore identities and order, flags/
   effective mode. The contact vector index is local to this query;
   map it at construction to an independent logical identity.
2. Actual pass entry, pass ID (first or retry), visited-prefix state,
   actual recursive visit/parent/entry room; initial and final masks.
   DOS masks follow the object loop and may use a changed wall radius;
   Win64 masks precede candidates. Capture effective radius separately.
3. Eligible sphere calls: candidate identity/radius, moving radius,
   *numeric distance* and previous nearest. Zero may be a historical
   rejected start/tangent contact, not an ordinary geometric miss.
   Copy point only when the original path has assigned it. Winner is
   strict nonzero distance less than nearest; the encounter sequence
   therefore matters. Log actual face-contact method/point, doorway
   result and transparent classification **or** texel decision only if
   reached; distinguish skipped versus false. Log the selected child,
   shared visited gate, actual recursion and accepted/rejected child
   result, not a synthetic path replay.
4. First result, membership recovery, retry entry/result and actual
   field replacement, then exported result and caller interpretation.
   Preserve the provenance of type, point, segment, side, side segment,
   normal and object independently. A returned path is not a visited
   list. A pass that ran but failed to locate a segment is not missing
   diagnostic evidence; a missing trace is not a skipped pass.
5. Native invocation and pass IDs must be scoped by the external
   step/anchor and capture epoch. Include per-record field validity
   and bounded-prefix/overflow status; unknowns must survive projection.
   DOS bad-start returns before list/count/normal writes; do not read
   unspecified fields, invent zeros or initialize engine memory for
   diagnostics. DOS FVI-04 globals and FVI-05 retry can mix sources;
   a normal field may not match the retained type or point.
   Win64 WallHit is initialized but inactive fields still have no
   consumer meaning. No DOS producer is implemented in this step.

The experimental sink below logs only an explicitly limited subset of
this contract in a temporary translation unit. Eligibility failures,
all skipped faces, individual texture callbacks, original chain IDs,
timing stamps and DOS field validity are not completely instrumented.

## 3. Actual detached Win64 experiment

Compile the same independent data-free fixture against the original
collision translation unit and a temporary copy with observation calls
inserted at the exact pinned line locations. The observer copies
already calculated scalars and initialized Win64 records to a fixed
8192-event buffer, with no I/O within the FVI calls. The fixture
drains it after each call; overflow fails the experiment, not the
production simulation. No extra geometry/door/texel call is introduced.
Compare complete public return records (including normal/side/object,
requested paths and actual callback invocation counts) byte-for-byte
between both compiled programs. This is not a measurement of overhead,
a complete equivalence proof, or a full-game instrumented runtime.

### Actual outcomes

In a three-room invented corridor with faces at z=20,60,100:

| Case | Inner observation | Caller/public outcome |
| --- | --- | --- |
| Empty or inactive front contact | Explicit guard, no Intersect entry | false |
| Guessed endpoint; actual pilot off ray | None | true |
| Actual pilot on ray | Object index 0, first segment -1, corrected membership 1 | true |
| Nearer blocker in room 0 | Object index 1; rejected farther recursive pilot hit | false |
| Coincident eligible pilot and blocker | Reverse candidates 1 then 0, distance 2146304 for both; strict comparison retains 1 | false |
| Same coincident blocker inactive | Only eligible pilot is selected | true |
| Closed wall | Gate -1, no recursion; 1 transparency query | false |
| Transparent wall | Same geometric contact; gate 1, recursion; 1 transparency query, 0 texel queries | true |
| Transparent projectile texel | 1 texel query, 0 transparency queries | None |
| Clear physical path | Visits 0,1,2 | Path [0,1,2] |
| Wall-hit physical path | Visits 0,1,2, first path contains only 0; final append | Path [0,2], wall side 4 of room 2 |
| Wrong start room | Actual early guard, no Visit | Invalid, requested path cleared |
| Point trace over 100 rooms | 99 entered, 98 child-unwind aborts, explicit exhausted gate at child 99 | Invalid at original pose |

The coincident candidates also produce native winner index 1 when
fixture identities A/B are swapped in Sweep. The objects intentionally
have identical numeric geometry; the independent identity binding
changes, not the numeric output. A contact-array index is not a stable
object ID. The robot case demonstrates the additional semantic
difference between a pilot and an eligible blocker, not that the
pilot-first convention may be arbitrarily reordered.

One separate **deliberately oversized** sphere test uses a single
room -20<=z<=20, p0=0, radius=60, target z=40. Its first wall
point is z=-40, outside the room; actual zero-radius retry returns
Wall at z=20 and the wrapper updates position/segment/wall fields.
Another target z=10 uses the same radius and first result. The
retry returns **None**, z=10, room 0; the outer return is **Wall**,
z=10, room 0, normal (0,0,-Q), side 4, side room 0. These are actual
portable FVI runs of the existing FVI-05 compatibility branch,
not claims that a normal robot (radius Q/4) or ship can reach this
oversized setup in a real mine. The retained result must not be
misidentified as the second pass result.

The wall-path observation actually reproduces the known bounded
Win64 FVI-07 compatibility gate. The source copy is bounded unlike
the historical C loop; [0,2] is not the true visited path. The
FVI-06 bad-start public path is empty instead of an uninitialized
DOS count. The cap witness is bounded in this Win64 point wrapper;
it proves neither DOS cap reachability in shipped levels nor a DOS
runtime fault. Existing issues #39, #49 and #178 remain the correct
tracking; no additional independent historical bug is established.

## 4. Implication for the logical differential checkpoint

The proposed diff in #177 is relative to the **concrete initialized
game data and compatible rule profile**, not an executable snapshot,
byte patch, rendered image, or event replay log. Define B as the
specific baseline (resource identity plus initialization semantics),
S as the authoritative live logical state at a qualified boundary,
and D as logical keyed changes. The test property is

    Apply(B, D(B, S)) ~ S

where ~ requires equivalence of subsequent authoritative state and
effects under identical admissible input, not equality of memory
addresses or serialization bytes. Compare against B directly rather
than implicitly inheriting another mutable save. For this research
stage, the operation vocabulary and representation are intentionally
not finalized. Omission, explicitly changed-to-default, deletion/
inactivation and newly created identity must remain distinguishable;
ordering is state when it affects the next decision (e.g. a tie).
Doors, contact inputs/identity and gameplay-visible publication are
reconstructions only after equivalence is demonstrated.
A completed query's stack, local masks, visit log and retry records
are **diagnostics**, not automatically persistence fields: if the
checkpoint is after the completed call and there is no later
consumer, do not store them. Persist the authoritative inputs and
any surviving consumer state needed to reproduce the next call.
If a future checkpoint is allowed inside a call, the prerequisites
change. Do not select that boundary or commit a JSON schema here.

This refines the separation in #293: a diff is cheap by eliminating
redundancy against actual baseline values, not by dropping order/
identity or decision-relevant state. The saved semantic model and
compatibility policy must be qualified before implementation.

## 5. Reproduction

Pinned DOS [f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
and Win64 dev above. Use exact source byte content; the script
reuses the #293 manifest and Git-blob verifier. All 10 C++ build
inputs (including transitive headers) plus 3 inspected Win64 caller
files and 5 DOS sources are checked; no original game assets.
Python 3.12.16 and GCC 14.2.0, C++17 -O1 -Wall -Wextra -Wpedantic
-Werror. The optional output path must not exist; both binaries and
instrumented source are made in an isolated temporary directory and
removed after the run. Raw records are synthetic, locally produced.

```sh
python3 modern/tools/verify_d1_inner_fvi.py --win64 WIN64_ROOT --dos DOS_ROOT --output NEW_OUTPUT_DIRECTORY
python3 modern/tools/verify_d1_visibility_producer.py --self-test
python3 modern/tools/verify_d1_visibility_alignment.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --self-test
python3 modern/tools/verify_d1_input_time_state.py --self-test
# Prior #293 fixture export, not a new game run:
python3 modern/tools/verify_d1_input_time_state.py --probe PRIOR_JSON
inkscape docs/research/figures/d1-inner-fvi-retry.svg --export-filename=/tmp/d1-inner-fvi-retry.png
inkscape docs/research/figures/d1-logical-diff-fvi.svg --export-filename=/tmp/d1-logical-diff-fvi.png
```

Local PASS: 18 exact Git blobs, 95 source anchors, two strict builds,
24 byte-identical public case records, 1028 actual inner events,
111 observation checks plus 8 deliberately contradicted records;
134 existing producer/alignment/schema controls plus 4 old arithmetic
controls and 36 checks on the retained #293 fixture export. The prior
export was revalidated, not regenerated in this step. SVGs rendered
and visually inspected with Inkscape 1.4.
No actual DOS instrumentation/execution, full simulation or real mine,
Windows package, trace timing/RNG noninterference, new save codec or
save-write authorization. Findings are source/fixture evidence for
later producer integration and independent differential checkpoint
experiments after reproducible builds. Next: specify field-validity
and bounded nested records for the native comparison stream, including
DOS entry/exit provenance and mapping at actual call sites.
