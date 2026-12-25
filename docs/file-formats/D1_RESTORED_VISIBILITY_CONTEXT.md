# D1 DGSS v7: restored visibility context and live ownership

Research [#287](https://github.com/ixylon88/DescentMaster-Revival/pull/287)
continues [#286](D1_AI_FVI_VISIBILITY_CONTRACT.md),
[restored object order](D1_RESTORED_OBJECT_ORDER.md),
[wall resources](D1_WALL_RESOURCES.md) and
[AI consumer references](D1_AI_CONSUMER_REFERENCES.md).
Scope: Registered D1 source-level qualification, not a game simulation,
full save parser, new editor rejection or authorization to write.
The source is pinned to [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The checker hashes nine exact source blobs and performs independent
abstract bookkeeping/evidence tests; it does not execute original DOS code.

## 1. Three observation boundaries

For an in-level restore (not a between-level transition), distinguish
the serialized snapshot S, the reconstructed state R immediately after
restore, and the actual state Q at a reached FVI call.

| Evidence | At S / R | At Q |
|---|---|---|
| Object slot, type, signature, position, segment, flags | Record restored; current identity within the reconstructed snapshot | May have moved, died, been replaced or changed eligibility |
| Object next/prev, segment head | Saved next/prev discarded; reconstructed by ascending slot visits and insertion at head; descending slot order per segment | Live chain, possibly relinked |
| Player record and objnum | In-level player record loaded after base level | AI hit comparison uses current player slot, not a signature comparison |
| Child topology, vertices, faces | Base-level resources, not recreated from side overlay | Matching live level geometry required |
| Wall array, active-door array, trigger array | Restored as separate records | Can change during the frame |
| Side wall_num, tmap_num, tmap_num2 | Restored per-side overlay replaces level defaults | Animation/effects may update current mapping |
| Texture table and referenced bitmap flags | Matching resource identities needed | Current mapping and flags at reached branch needed |
| Rendered-object slot list | Not serialized; not reconstructed by object relinking | A particular render populates it; may be stale |
| FVI point/type/side globals and query history | Not reconstructed by matching valid save references | Only a captured call/return proves actual provenance |

Source: [STATE.C 707–733](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L707-L733)
and [899–1034](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L899-L1034);
[OBJECT.C 1185–1203](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1185-L1203).
Object signatures establish continuity only within a qualified observation
lineage: a matching integer across unrelated games or restored timelines
does not prove identity. The next signature is rebuilt from the live loaded
records; the free list is rebuilt separately. Do not confuse an invalid
active reference (e.g. known vacant referenced slot) with missing historical
evidence (e.g. an unrecorded render's signature).

The normal game-frame sequence, subject to the previously documented
end-level/demo/other guards, is render (if selected), time calculation,
effects, walls, triggers, object movement (including local AI), fuel centers,
global AI. Within the object phase, lower-index objects can already have
changed state before a later object reaches AI. See
[GAME.C 3969–4046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3969-L4046)
and [OBJECT.C 2034–2051](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2051).
This is not a promise that the next frame, render or particular AI call is reached.

## 2. Directional portal evidence

For an already established geometric side-intersection candidate and a
reached robot AI query, resolve the approached side using its child,
current wall reference, live wall record and current texture mapping.
For ordinary robot queries (not the player physics cheat), the gate is
flight allowed OR WID exactly transparent wall (6), because AI requests
FQ_TRANSWALL. This is a gate on that contact, not a whole-ray result.

| Known reached branch | Possible WID | Gate |
|---|---:|---|
| No-child solid side (-1) | 2 | block |
| External sentinel (-2) | 8 | block |
| Real child and no wall, or WALL_OPEN | 5 | pass |
| Illusion off | 5 | pass |
| Active illusion, bitmap flag unknown | 3, 7 | pass |
| Blastable wall already blasted | 7 | pass |
| Unblasted blastable, transparency unknown | 2, 6 | unknown |
| Door opened flag, in applicable branch | 7 | pass |
| Door opening, flag not opened | 6 | pass |
| Closing/closed door without opened flag, unknown transparency | 2, 6 | unknown |
| General transparency branch with known opaque / transparent flag | 2 / 6 | block / pass |

The actual precedence matters: child sentinels, no-wall sentinel, type
(open/illusion/blastable), flag, opening state, then bitmap flag.
[WALL.H 149–211](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L149-L211),
[WALL.C 175–259](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L175-L259),
[FVI.C 1149–1165](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1149-L1165).
The primary mapping is used when (tmap_num2 & 0x3fff) is zero;
otherwise the masked secondary mapping supplies the super-transparency
flag. A valid wall reference does not alone give a valid texture mapping.
The bitmap test relies on resource flags, not sampled texels.
Unknown values are not silently replaced with base-level defaults.
An invalid reference is separately diagnosed even when a short-circuit
gate can be resolved without consuming the field.

For a nonempty set M of possible valid WID outcomes, let P = {3,5,6,7},
B = {2,8}. Define evidence gate pass if M is a subset of P, block if M
is a subset of B, otherwise unknown. This is a diagnostic abstraction:
it does not enumerate possible world states, prove referential validity
or expand the permitted mask domain. Example: missing bitmap flags
cannot block an already established opening-door gate (M={6}), but prevent
a conclusion for a closed door with no opened flag (M={2,6}).
The same doorway's reverse face must be resolved independently from its
own side; wall/texture/animation conditions are directional.

A closing door can lose its opened flag at an animation threshold
([WALL.C 732–754](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L732-L754)).
With an opaque current mapping, this can change the gate from 7 (pass)
to 2 (block) before local AI, even in a valid save with unchanged topology.
No claim that any particular saved door has moved through that threshold.

## 3. Candidate identity is not a render list or chain index

The AI sight query uses the current candidate chain from the reached
segment; FVI filters candidates before examining their contacts
([FVI.C 1055–1092](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1092)).
The strict local minimum retains the first equally close eligible
positive contact. Example using supplied equal reported distances:
P (player slot 2), B (eligible blocker slot 5) in the same segment.
Historical order P,B picks P; reconstructed order B,P picks B, all
else equal. The AI condition accepts HIT_NONE or HIT_OBJECT whose slot
equals the current player slot; FOV then distinguishes values 1 and 2.
A different blocker instead returns 0. See
[AI.C 1010–1035](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1010-L1035).
This is a local tie witness, not a proof of a globally selected result;
previous FVI arithmetic and result-lineage limitations still apply.
Neither the historical nor reconstructed chain establishes current
eligibility without the live object records, collision matrix and
robot attack_type resources.

Separate render-derived single-player homing acquisition:
[RENDER.C 828–839](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L828-L839)
(the list is cleared at [render_mine, 2010–2016](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L2010-L2016)) stores robot/player slot indices
only. [LASER.C 565–598](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L565-L598)
uses a later dereference and checks local-player exclusion, robot cloak,
dot and visibility; it does not revalidate live robot/player type or
render-time signature. A recorded slot can be deleted
([OBJECT.C 1549–1556](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1549-L1556))
before a subsequent selection; unlinked/deleted records need not erase
position. Its helper takes the current position, radius 0x10,
FQ_TRANSWALL without FQ_CHECK_OBJS, and accepts HIT_NONE
([LASER.C 458–483](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L458-L483)).
Do not equate render candidates with AI FVI candidates; do not conclude
what target was actually selected. VIS-01 is a source-level missing
lifetime/type check, conditional on a stale entry reaching the acquisition
branch and satisfying its remaining predicates. No DOS runtime trace.

For supplied capture/current states in the same lineage:

| Capture | Current | Evidence |
|---|---|---|
| slot 5, signature 17 | slot 5, signature 17 | identity match, still check type/flags |
| slot 5, signature 17 | slot 5, signature 18 | different identity |
| slot 5, signature 17 | known vacant | absent |
| slot 5, signature unknown | live slot 5 | unknown historical identity |

These are classifications of observations, not new rejection rules.
An unknown render-time signature does not make a DGSS file invalid.

## 4. Door list defects and their observability

Earlier research #121–126 in [volume 1](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md)
documents per-part timer advance, asymmetric waiting/closing transition
and reserve-space use. It did not issue separate maintenance trackers
for the following independent logic errors. The evidence below uses
valid small abstract ledgers, not corrupt files; actual level incidence,
animation impact and runtime behavior are not measured here.

| ID | Source and logical consequence | Maintenance |
|---|---|---|
| DW-01 | [WALL.C 601–635](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L601-L635), [963–968](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L963-L968): entering WAITING clears the timer after the active list, not the current entry; elapsed opening time is carried into waiting. | [DOS #44](https://github.com/ixylon88/Descent/issues/44) |
| DW-02 | [668–694](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L668-L694): two linked parts inspect the first part's two chains twice, not both pairs. A second-part-only obstruction is missed. | [DOS #41](https://github.com/ixylon88/Descent/issues/41) |
| DW-03 | [581–637](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L581-L637), [696–759](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L696-L759): record removal during part loop means the same address may now belong to another active door, or remaining parts are not completed. Closing invokes whole-record close [530–565](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L530-L565). | [DOS #43](https://github.com/ixylon88/Descent/issues/43) |
| DW-04 | [948–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L970): the outer dispatch advances after a removal shifts the successor to the current index. Even single-part door B can miss its scheduled update when A completes. | [DOS #42](https://github.com/ixylon88/Descent/issues/42) |
| VIS-01 | Render-derived homing candidate identity not checked at consumption (section 3). | [DOS #40](https://github.com/ixylon88/Descent/issues/40) |

The two door compaction findings are independent: DW-03 concerns
a continuing inner loop and record ownership; DW-04 concerns the outer
frame scheduler even for one-part doors. A fix to either alone does not
prove the other. The extra closing timer write is not a prescription
to clear the active closing timer each frame. Keep the existing per-part
clock behavior and temporary directional state difference distinguished
from newly asserted bugs until a separate compatibility decision.

Win64 general audit [#182](https://github.com/ixylon88/Descent-Win64/issues/182)
for DW-01–04 (linked doors were out of scope of historical port task #109);
[#178](https://github.com/ixylon88/Descent-Win64/issues/178) for VIS-01,
with timing audit #141. Verify the actual port before alleging a port defect.
DOS fixes belong in separate PRs against patch15a; no historical/dev
changes. No save mutation or new write permission.

## 5. Reproduction and follow-up

With Python 3.12.16 and exact source checkout at the pinned revision:

```sh
python modern/tools/verify_d1_restored_visibility_context.py --source /path/to/original
```

Alternatively use --source-files with a directory containing the nine
exact original MAIN files. It verifies Git blob hashes even in detached
mode. Local execution with detached exact files:
114 ordered anchors, 78 abstract witnesses (63 nonempty valid mask
subsets, 3 gate examples, 7 identity cases, 1 tie classification and 4
door ledger checks). This is not an independent game implementation,
instrumented source run, private save validation or new C89 build.
The source checks require the pinned file bytes. See
[tool instructions](../../modern/tools/README.md#restored-visibility-context).

Next: capture source/candidate identity, actual traversed segment/side
observations, masks and return fields with call/frame provenance in
bounded differential traces; separate known invalid references from absent
history and qualify equality of observations across restored and original
timelines. Use existing FVI and object-order evidence rather than
recomputing the engine from saved data.
