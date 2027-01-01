# D1 native logical differential storage: group-level contract

**Research proposal, 1 January 2027, after #367.** This is the next
step of [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
not an implemented serializer, member-complete wire schema, native disk
acceptance, approved editor write permission or new historical bug.
The [86-row classification](D1_LOGICAL_DIFF_CLASSIFICATION.md)
([review source TSV](D1_LOGICAL_DIFF_CLASSIFICATION.tsv)) joins each exact
semantic group to its previous policy, current native owner/source,
baseline or anchor, authoritative information, possible omission and
first discriminating validation. The
[original persistence ledger](D1_PERSISTENCE_MATRIX.md),
[continuation projections](D1_CONTINUATION_PROJECTIONS.md),
[protocol](D1_CONTINUATION_PROTOCOL.md) and
[acceptance gates](D1_NATIVE_DIFF_ACCEPTANCE.md) remain authoritative
for their respective scope. Do not equate group coverage with every
C++ member being classified or a supported native phase having passed.

## 1. Baseline is not simply the level file

The current native [CampaignCheckpoint](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/scene/campaign_checkpoint.h)
keeps the active mine, population, previously completed campaign totals,
the flight, optional exploration and resource identity separately.
[Entry() and Restore()](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/scene/campaign_checkpoint.cpp)
validate the stock route and totals, derive the level entry with the
**original mine-entry pilot and saved difficulty**, check resource/map
identity, restore a fresh flight and publish exploration/totals after
flight validation. A synthetic in-memory identity can be unbound; a
disk candidate must be bound. The
[flight checkpoint](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/flight_checkpoint.h)
already carries both entry and live pilot; the restore checks entry,
difficulty, auto-levelling, debris limit, supported pickup animation
and presence of owners against the fresh baseline.

Define conceptually:

```text
L = verified effective mine, mission, resource identities
R = supported simulation rules and construction options
E = exact logical pilot state at this mine's entry
H = validated completed campaign ledger, independent of current mine
B = Construct(L, R, E)
X = current admitted semantic state, including live player, time and history
D = Delta_B(X) with required anchors
R_B(D, H) ≡ X together with H
```

H is a required independent campaign anchor, **not** a substitute for E
or for current mine state. E is the construction anchor, not a mutable
default obtained from a pilot file. The actual field layout of E, H and
X is a later choice. A campaign may start directly in a later mine;
the current implementation validates whether prior totals are required.
Do not infer previous score, kills, populations or rescued hostages from
the current score, alive robot count or file name. The R1 normal
comparison exposed the distinct incoming score and final settlement;
R3/H/T expose independent progression/rescue; I2 demonstrates the next
weapon decision after restore.

A selected native resource identity is the
[effective input contract](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/docs/savegames.md#resource-identity):
loaded level bytes, stock mission including unvisited mines, PIG table
prefix and masks under the actual mode. Whole HOG/PIG digests diagnose
repacking; no raw resources in the delta. **Always compare both recorded
whole-file digests with freshly verified inputs. For native save/editor
writes, exact equality of both HOG and PIG digests is a necessary
condition** (not sufficient: the logical identity, rules, full candidate
and transaction still require validation). Semantic equivalence after
repacking does not authorize edits; keep read/restore policy separate.
Do not bless a mismatch by silently updating the recorded digests.
See [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
and the [combined pilot/placement research](D1_STOCK_PILOT_PLACEMENT_RESEARCH.md).
Equality of HOG/PIG files is insufficient if a rule selects different
collision masks (I6).

Historical DOS DGSS v7 carries no original HOG/PIG fingerprint.
Resolve the selected game-directory resource context, correlate the
save with those actual files, validate the entire supported snapshot,
and preserve the same resource identity through the edit transaction.
That is current association, not proof of historical origin
([context profile](D1_RESOURCE_CONTEXT_PROFILE.md),
[resource receipt](D1_ACTIVATION_RECEIPT_V3.md), #54). Neither same-folder
proximity nor a matching filename authorizes writing on its own.
Do not normalize incompatible rules into matching ones. A schema
version and simulation-rule version must remain independent.

## 2. Nine primary classes, not nine record types

Each group has one primary class for indexing. It can contain constituents
with different roles; the row explicitly separates them. For example
WALL-01 contains immutable pair definitions and mutable flags,
PLY-01 contains construction/ledger anchors and live values, HUD-04
contains both gameplay-relevant tint and presentation. Counts are of
**groups**, not fields, bytes, minimum storage or proven omissions.

| Class | Groups | Logical contract |
| --- | ---: | --- |
| CONTEXT | 5 | Required admission envelope/identity/rules and basis recipe. Never store whole static level or PIG as a mutable delta. |
| ANCHOR | 6 | Exact authoritative boundary/history values that cannot be guessed from the base; mandatory contextual values or explicit typed absence. |
| PATCH | 31 | Exact changed logical value or supported owner state relative to verified B; unchanged can be omitted only if the corresponding base value and normalization are known. Not arithmetic increments. |
| LIFE | 7 | Explicit presence/removal/new identity and lifecycle; new record includes all required state not established by its qualified origin. |
| ORDER | 18 | Preserve causal order, phase, future allocation and pending/consumed actions or their equivalent native representation. Never sort gameplay lists for compression. |
| DERIVE | 6 | Conditional omission with named dependencies, precise independent reconstruction and first reached consumer agreement. |
| EXTERNAL | 7 | Separate metadata, independent file transactions, inactive storage or host/presentation/diagnostic data; no implicit gameplay mutation. |
| GATE | 3 | Admission constraints (phase, network, mid-call); refusal is not an empty valid delta. |
| FEEDBACK | 3 | Split causal values and pending logical feedback from device/presentation choices; keep causal parts and the supported checkpoint continuity until explicitly proven safe to omit. |

The old policy totals are preserved: of the 65 RETAIN rows, 3 are CONTEXT,
6 ANCHOR, 31 PATCH, 7 LIFE and 18 ORDER. The old BASELINE is CTX-04
(CONTEXT); CTX-01 moves from EXTERNAL to CONTEXT because native envelope
and rule checking are obligatory though outside gameplay values.
The remaining old EXTERNAL count is seven. All six DERIVE and three
GATE rows retain their semantics. Three CHOICE rows become FEEDBACK
with an explicit causal/presentation split. No historical field, stage,
dependency or W family changes in the old ledger.

## 3. Operations and exact omission semantics

For each eligible logical owner namespace distinguish the initial
directory and current directory. With B's live IDs I_B and X's live
IDs I_X:

```text
Removed = I_B - I_X
Added   = I_X - I_B
Changed = { k in I_B intersect I_X : projection_B(k) != projection_X(k) }
```

The sets are disjoint. A record with the same numeric slot but a
different lifetime is a different identity where that owner uses
generation/shot attribution. A native append-only robot identity,
placed pickup slot and reusable projectile slot are different domains.
Do not invent a universal historical object/signature field for the
native implementation. If dead owner attribution is legitimate, retain
that typed identity; it is not permission to dereference a current slot.
Pending removal still counts as occupied until the actual owner commits.

| Logical question | Difference semantics | What must not happen |
| --- | --- | --- |
| Field unchanged and known in B | No change for that eligible field | Unknown field silently taken as unchanged |
| Changed exact value | Replace with X's typed value (including 0/false); not add X−B on a second load | Zero interpreted as missing, bool interpreted as integer, lossy numeric conversion |
| Active optional state becomes absent | Explicit clear/typed none, separate from omitted field | Inherit old target, timer or charge from B/outgoing process |
| Baseline placement consumed/destroyed | Explicit logical removal/tombstone appropriate to that owner | Reappear on reload because its unchanged definition exists |
| New logical owner | Explicit creation with complete non-derived initialization and stable origin/key | Reuse old identity or replay old launch, kill, morph or drop to create it |
| Ordered state | Exact sequence or proven deterministic equivalent with same first consumer | Sort free slots, candidate order or pending dispatch by canonical output order |
| Required context/anchor absent | Fail admission, not a delta omission | Guess default rule, seed, entry pilot or ledger |
| Derived value or external data | Reconstruct/omit only under declared policy; validation of input dependencies | Treat unknown, unsupported, dormant, skipped or unconsumed as equivalent to valid zero |

The resource/rule/entry binding is immutable for a given delta.
Every decode constructs a **fresh** B, then overlays valid changes and
installs H. Re-decoding the same bytes from a different outgoing
session must yield the same state. It is not safe to apply changes a
second time onto a live already restored candidate. "No record" is
valid only in a scope with declared baseline and known coverage.
No missing mandatory anchor, unsupported type or unresolved reference
can be interpreted as a default. Explicit null/none is legal only where
the logical domain allows absence; its future encoding is not specified.

Example (illustrative values, not file keys):

| Item | B | X | Difference |
| --- | --- | --- | --- |
| Shields | 100 | 100 | None |
| Energy | 100 | 0 | Exact 0 |
| Enabled flag | true | false | Exact false |
| Optional target | live slot 0 | no target | Explicit clear |
| Placed key 7 | present | absent | Removal |
| Generated child 12 | absent | present | New typed identity and required state |
| Free-slot order | 1, 0 | 0, 1 | Ordered state, same set but different next allocation |

An executable **abstract scalar witness** in the catalog verifier exercises
all 18 typed toy states against all 18 baselines (324 roundtrips) and
the explicit-zero/false/none case, wrong-type/conflicting/unknown changes.
It reuses the established exact comparator; it does not define archive
member names, call the game or implement a second native codec.
The previous continuation protocol already models identity, ordered
allocation, stream and committed-event semantics; no duplicate game
simulator is introduced.

## 4. Bind overlapping research groups to one native owner

Multiple semantic groups can describe the same logical owner or
validation relationship. The following crosswalk prevents two independent
authoritative encodings with conflicting values. These are prospective
logical authority assignments, not a final schema.

| Overlap | Single authority and validate projections |
| --- | --- |
| CTX-03/05/06, PLY-01/06, TIME-01, CTX-08 | Entry and rules construct B; current pilot and completed ledger explicit at their own owners. Current level tick separate from completed campaign ticks. External pilot profile/score writes never follow from a load. |
| PLY-04, OBJ-03, WPN-04 | Ship kinematics, per-robot motion, projectile kinematics at respective owners, not common duplicated packed table. Live references validated after identity registration. |
| OBJ-01/02/04, WPN-07, FAC-04, PLY-05 | Placed prefix, dynamic drops, append-order generated robots, shot/impact pools have distinct ID domains. For each, owner occupancy and order authoritative; derived counts and projections verify membership, no generic all-object array. |
| WALL-01/02/03/04/05/06/07 | Door owner owns current pair phase, time, open bit, front, frame and motion order; trigger owner owns illusion visibility bit; effect owner owns pending clip and completed replacements. Material/passage queried from restored values. A reversal can retain previous frame/open bit; picture alone not a timer. |
| AI-03/04/07/11 | Native per-robot route owns points and cursor; no historical shared path-pool frontier invented. Current alert projection is highest urgency per room plus pending submission count; do not retain an imaginary chronological queue unless a future actual consumer requires it. |
| FAC-01/02/03/04, OBJ-07 | Verified station descriptors; changed station/morph and generated origin, typed owners and live pieces. Actual quota/admission must agree; a derived count is never an independent mutable number that can disagree. |
| RCT-01/02/03/05 and AI-14 | Physical reactor or boss handoff distinct. Store actual progress, trigger/order and pending/delivered cursors at the responsible owners; display seconds is a projection. Never start countdown by replaying the previous kill. |
| OBS-01/02/04, HUD-01 | Ordered bounded Homing list and full drawn set are separate, as is logical explored-room set; warning uses actual prior threat. No thumbnail render or full-map flag can substitute these values. |
| RNG-01 and HUD-04 | Each actual current stream word at its causal owner, including dormant future consumers. Native D1Flash underlying combat palette, optional mixed tint, pickup RNG and pending Fusion draw are not the same as visible colours. |
| HUD-03/05, WALL-08, FX-01/02/04 | Pending logical feedback, count/cue cursor, live effect and committed damage/score ownership independent. Store each actual state once, not host mixer buffers or an event journal that replays past effects. |

Source-backed examples at the pinned Win64 revision:
[PickupCheckpoint](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/drop_checkpoint.cpp)
already emits removed placements and occupied drop slots with an extent;
[door checkpoint](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/door_checkpoint.cpp)
already emits sparse changed pairs and explicit active/exploding order;
[effect checkpoint](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/effect_checkpoint.cpp)
and [factory checkpoint](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/matcen_checkpoint.cpp)
have sparse changes. By contrast
[CaptureCombat](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/robot_checkpoint.cpp)
currently captures placed robot entries in slot order including active
logical fields and separately death and generated provenance. Do not
claim all native in-memory checkpoints are already sparse or disk-safe.
Current C++ struct copies (e.g. D1Flash, D1Debris, RobotAwareness) may
carry private state that still needs a portable explicit field inventory;
neither memcpy nor a happy-path file roundtrip is an appropriate codec.

## 5. Derivation obligations (six conditional candidates)

| Group | Proposed source of reconstruction | Required falsifier |
| --- | --- | --- |
| TIME-03 | Valid native ticks n and fixed 60 Hz rule: for Q=65536, q=floor(n/60), r=n mod 60, T=qQ+floor(rQ/60). The calculation divides before multiplication under the bounded native tick domain. | Adjacent ticks, large supported ticks and exact timer guard; do not infer relative elapsed clocks from only T. |
| OBJ-07 | Actual live/pending debris and effective budget. | Full-to-free admission and repeated restore; separate from historical zeroed counter; RNG still retained. |
| AI-13 | Exact supported native mine/boss destination definitions, order/multiplicity and owner constraints. | Same set, different order with next RNG selection; changed geometry/context rejects. |
| WALL-05 | Actual restored material/doorway state, open bit, bitmap masks and current clip. | Phase reversal with retained previous frame/open bit; first crossing or FVI query; pure display equality is insufficient. |
| RCT-04 | Verified reactor definition/pose/gun geometry from its actual owner. | First actual volley, mismatched type/pose or geometry, absence vs wreck. |
| OBS-05 | Restored known rooms, logical view/pose and declared presentation policy. | Full-map flag without exploration, optional thumbnail, no new Homing publication. |

The exact arithmetic TIME-03 is visible in
[FlightSimulation::TimeAt](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/src/core/flight_simulation.h);
the other rows also have scoped source or in-memory evidence.
**None is declared generally safe for native disk omission by this document.**
Prove reconstruction under actual admitted context and first reached call.
If not yet qualified, retain the authoritative logical inputs or
observable value when supported, otherwise defer/reject that mode;
never invent a replacement historical field or guess an equivalent value.

## 6. Consequences for DescentMaster and the next implementation step

The catalog supports the user-facing distinction between format
recognition, read-only inspection, full validation and authorized
editing. A proposed edit affects X and is regenerated against the same
verified B; validation of all dependencies and the complete staged result
precedes publication. A baseline/rule/entry edit is not an ordinary sparse
change to X: defining a different B requires separately validated
reconstruction or migration, not merely rewriting a digest to match.
An unsupported/unknown version stays read-only or refused under the
envelope policy. Native editor and engine validators/serializers remain
independent; no shared codec.

The next step for Win64 #177 is a **member-level logical owner contract**
for a narrow admitted three-room checkpoint before choosing JSON keys:
- Explicit native sources of the construction recipe E/R/L and prior H;
  qualify exact baseline creation with a direct later-mine and normal
  entry control. Compare entry/current values, not byte copies.
- Specify every required active field's domain/units, conditional
  presence, default/absence, ownership and stable identity scope. Start
  with context, clock, ship/player, pickup tombstone, one new dynamic
  object, ordered allocator/history, prior render observation and RNG.
  Current full target records and private C++ members must have an explicit
  portable mapping; reserve no hidden raw struct data.
- Assign single authoritative fields, validator dependencies and
  deterministic ordering rules. Prove what can be reconstructed or
  explicitly keep it. Numeric exactness and optionality before wire choices.
- Exercise five actual D06 disk test lanes and W families per
  [acceptance plan](D1_NATIVE_DIFF_ACCEPTANCE.md) once a real reader/writer
  exists. The proposed classifications alone do not satisfy D00 or #177's
  baseline/mutable-state implementation checklist.
- The independent editor gets a separate logical edit whitelist and
  dependent validation cases; the Full Map live-pilot-only change
  remains the first existing test oracle. Do not assume every authoritative
  field is independently writable.

Patch 1.5a remains separately tracked and deferred, not a prerequisite
of this contract. No DOS/Win64 behavioral change, no new game runtime
test or historical defect. The [evidence manifest](D1_LOGICAL_DIFF_EVIDENCE.json)
pins 13 research inputs and 28 Win64 sources/documents at
DMR `1823e980b8430092f6d1ddadf7b0b4684aa05e0a` / Win64
`f5be91e9302cc7b711e10be7facfbd93a47e1446`.
The [verifier](../../modern/tools/verify_d1_logical_diff_classification.py)
checks ID/class/prior-policy, source and witness coverage, generated
Markdown and the limited abstract scalar overlay model. It does not
test actual disk serialization, omission or game behavior.
