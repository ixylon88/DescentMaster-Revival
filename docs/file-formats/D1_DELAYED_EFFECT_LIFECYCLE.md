# D1 delayed effects, removal, attachments and contents

Scope: registered D1 1.5 historical source, ordinary single-player robot
and clutter destruction, ordinary attachments and debris; no retail
execution, resource-specific radius comparison or new editor write permission.
This extends [explosion targets](D1_EXPLOSION_TARGET_UNION.md),
[restored attachments and debris](D1_RESTORED_ATTACHMENTS_AND_DEBRIS.md),
[explosion target models](D1_EXPLOSION_TARGET_MODELS.md) and
[Smart creation](D1_SMART_RUNTIME_CONTRACTS.md). Special boss death,
multiplayer ownership, network segment selection and synchronization require
separate investigation.

## Two clocks, three objects

Pinned historical [FIREBALL.C:900–1135](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L900-L1135)
and [COLLIDE.C:471,1212–1270](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1212-L1270):

| Clock / object | Admission and transition |
| --- | --- |
| Original target | Ordinary lethal hit requests a delay of Q/4 (Q=65536). Successful request sets OF_EXPLODING and CT_NONE, not MT_NONE or RT_NONE. The hull may still move and be drawn. |
| Invisible delay | OBJ_FIREBALL, ID -1, CT_EXPLOSION, MT_NONE, RT_NONE, life=D, spawn_time=0, delete_time=-1, target slot retained. |
| At delay expiry | Countdown first reaches zero or below, is clamped to zero, and marks the delay object pending. The secondary uses the target's **current** position, segment and size, not the delay object's saved origin. |
| Secondary | Stage-1 clip for a robot (otherwise fallback or ship clip); visual radius 2.5 times target size. Attempt allocation before contents, sound and breakup. If admitted, copy target physics where active; delete_time=initial clip life/2. |
| Target retirement | At secondary midpoint, invoke the model/deletion policy; this need not physically free the slot immediately. Secondary continues to its own expiry. |

At each eligible object update life first decreases by FrameTime
(unless immortal). The delay spawns and the secondary removes at
inclusive thresholds. For positive constant dt, initial life L and
threshold H, first eligible crossing is max(1, ceil((L-H)/dt)).
For positive L and H <= L, the overshoot is less than dt, except
a first update of an initially reached threshold. The secondary's
timer begins with its own clip duration, not the delay's negative
remainder. Both clocks are simulation time; frame scheduling is separate.
By [OBJECT.C:1900–2080](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1900-L2080)
a new higher slot may get an update in the same frame, whereas a newly
reused earlier slot waits. Marked objects skip subsequent movement and
are normally reclaimed at the next object-pass prelude, before the
ascending live-slot pass. A primary hit fireball, a delay controller,
a second visible fireball and an exploding robot are distinct records.

Failure branches are asymmetric. Failure to allocate the invisible delay
calls the retirement policy immediately and returns before ordinary
contents release or breakup (also before setting OF_EXPLODING/CT_NONE
here). Failure to allocate the secondary still runs contents, sound
and breakup, then retires the target immediately. Fragment admission is
per piece. The immediate explosion path has no delayed contents branch;
failure also retires directly. There is no transactional rollback of
previously admitted children. A dead-model mapping may preserve a
destroyed object rather than mark it for release; without a mapping,
the player is hidden, other objects marked pending. See the target-model
reference for domain conditions; no universal "delete every exploding
object" assumption.

The delay and secondary retain a slot, not a signature. The first
callback checks the slot against Highest_object_index (not ownership);
the deletion callback relies on the stored slot. Reclamation excludes
fireballs with an assigned delete_objnum, including a secondary whose
delete_time was already disabled. These are identity/lifetime obligations,
not a new proven ordinary-target reuse incident; do not infer a real
stale-target incident from an arbitrary corrupted slot.

## Attachment is a render-order relationship, not a transform

[OBJECT.C:1525–1555,2247–2307](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2247-L2307)
and [RENDER.C:856–878,1570](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L856-L878):
parent head, next/previous sibling, parent slot and OF_ATTACHED are
distinct from the segment object list. Insertion prepends the child.
Ordinary attached hit fireballs have their own world position and life;
they do not automatically follow their parent's transform. The ordinary
renderer suppresses independent rendering and draws them after the
parent in attachment-list order, subject to normal visibility and
positive life. A parent which is not rendered does not supply that
draw call. Child deletion repairs neighbors or head. Parent deletion
detaches all children, not necessarily destroys them; inactive
attach_parent is retained. The exceptional missing-parent/head branch
is not a general malformed-graph recovery algorithm.

## Debris and pool pressure

[FIREBALL.C:321–373,919–935](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L321-L373):
select dying model if mapped, then attempt one object for each
noncentral submodel; keep parent's centre mask even if every attempt
fails. Each admitted piece begins at parent's current centre/orientation,
radius from the piece, selected model and mask, inherited texture override.
Life=2 seconds, drag=0, mass = parent mass * piece radius / parent radius
(using fixed-point muldiv). Three random components form a normalized
direction; a fourth selects an integer speed 10..40, added to parent
velocity; no scatter draws on failed allocation. Expiry uses life < 0
for CT_DEBRIS; wall contact has its own explosion path. At exact zero
debris need not expire yet. Use [COLLIDE.C](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C)
for collision conditions, not a blanket rule for all contact types.

[OBJECT.C:1289–1376,1394,1486,1547](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1289-L1376):
reclamation requests a target occupied count, considers already pending
or free records, gathers candidate slots in scan order, prioritizes debris,
unassociated fireballs, flares, then other weapons. It only marks pending
records; the following deletion sweep actually releases them.
The code incorrectly uses the decreasing deficit as the scan bound:
two pieces and a deficit of two -> first piece marked, second never
visited. A later eligible entry may be skipped even if none was marked.
Separately, restore resets the debris count before reading records; if N
debris records are loaded, physical occupancy exceeds the counter by N.
Later successful births/deletions keep the offset unchanged until another
reset. This can admit more debris than the detail quota, independently of
the global slot budget; this was described previously in the restored
attachments document and now has its own patch issue.

## Contents: one batch decision, independent admissions

[FIREBALL.C:575–899,1068–1083](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L575-L899).
Ordinary single-player fixed positive object contents override the robot
type default. Otherwise a robot with a positive default count draws
floor(16*r/32768) < probability, then 1+floor(max_count*r2/32768).
Each of the sixteen first-draw buckets has 2048 values. The conditional
count is in 1..max_count; probability zero still consumes the first draw
if a positive default count is present. No independent draw per item for
whether the batch exists. Suppression/replacement occurs before creation:

- Cloak nearby -> none; active player cloak alone is not that check.
- Full Vulcan reserve -> no loose ammo or cannon.
- Owned or nearby duplicate primary weapon/quad: one draw strictly above
  16384 converts the entire batch to one energy (Vulcan to ammunition);
  otherwise none. Boss-gated energy is suppressed after substitution.
- Nearby means current segment plus at most two links, regardless of door
  state, not Euclidean distance or FVI visibility. Legitimate exit child
  -2 is not a segment; the historical recursion incorrectly excludes only
  -1, unlike IS_CHILD in SEGMENT.H. Repeated segments are depth bounded.
- Each powerup attempt consumes three scatter draws before its allocation.
  Single-player scatter = parent velocity + fixed multiply of
  (quick parent speed + 32) by the per-axis centred random factors.
  A successful energy/shield/Concussion packet consumes an additional
  lifetime draw: 192 to just below 224 seconds; others use the allocator's
  immortal default. Powers use bounce, mass 1 and drag 512 raw units.
- Child robots start at the parent centre with identity orientation,
  normalized parent direction plus three scatter components and
  renormalization, speed factor exactly 2*(32+quick parent speed).
  The assignment of 2 is active; only the network conditional is
  commented out. Child properties come from its own ID, but the
  initial collision size uses the fixed object-type-indexed robot model.
  It is not necessarily equal to the child's own model radius.
- First failed allocation stops the batch without undoing previous births.
  If count was reduced to zero, the historical direct egg helper returns
  an uninitialized local index; the ordinary delay handler ignores it.

Network-specific branches are deliberately excluded from the model:
MULTIBOT.C:1082–1127 gates positive counts again, resets RNG and handles
transmission; network keys and powerup lifetime also differ. These do not
establish equivalence to the single-player model.

## Historical issue register and Win64 comparison

All source defects below are tracked independently for the unofficial
DOS 1.5a patch; no historical or dev game source edited.

| ID | Historical defect and boundary | Current port audit |
| --- | --- | --- |
| [EXP-07 / DOS #64](https://github.com/ixylon88/Descent/issues/64) | Nonrobot delayed clutter uses robot sound ID domain even when numerically in range; conditional invalid lookup, no sound/crash observed. | [#183](https://github.com/ixylon88/Descent-Win64/issues/183): inspected ordinary robot path takes typed sound metadata; other target sequences separate. |
| [OBJ-01 / DOS #70](https://github.com/ixylon88/Descent/issues/70) | Shrinking prefix reclamation does not satisfy attainable deficit. | [#183](https://github.com/ixylon88/Descent-Win64/issues/183): separate occupancy budgeting, no equivalent shrinking scan in inspected path; exhaustion equivalence open. |
| [OBJ-02 / DOS #65](https://github.com/ixylon88/Descent/issues/65) | Lost debris count after restore, previously noted. | [#177](https://github.com/ixylon88/Descent-Win64/issues/177): live vector size, save implementation still planned. |
| [DROP-01 / DOS #68](https://github.com/ixylon88/Descent/issues/68) | Child radius/actual model lookup mismatch conditional on resources. | [#184](https://github.com/ixylon88/Descent-Win64/issues/184): explicitly retained historical egg radius; compatibility decision needed. |
| [DROP-02 / DOS #66](https://github.com/ixylon88/Descent/issues/66) | Indeterminate return on suppressed batch; ignored in reached SP handler. | [#183](https://github.com/ixylon88/Descent-Win64/issues/183): defined ItemBatch early returns. |
| [DROP-03 / DOS #69](https://github.com/ixylon88/Descent/issues/69) | Exit -2 passed as segment index with positive depth. | [#183](https://github.com/ixylon88/Descent-Win64/issues/183): current recursion explicitly requires nonnegative neighbor. |
| [ATT-01 / DOS #67](https://github.com/ixylon88/Descent/issues/67) | Three debug unlink assertions assign rather than compare; release valid-chain behavior unaffected. | [#177](https://github.com/ixylon88/Descent-Win64/issues/177): future persisted effect identity/relations; no claim of equivalent Port assertion. |

Port source pin `55e559b72d806138d444f04eb1138e9ba48ad05b`.
[Robot update](https://github.com/ixylon88/Descent-Win64/blob/55e559b72d806138d444f04eb1138e9ba48ad05b/src/core/d1_robot_hits.cpp#L239-L269)
implements delay/midpoint, releases contents before breakup, reobtains
parent by stable index after vector growth, and advances debris separately.
[Offspring](https://github.com/ixylon88/Descent-Win64/blob/55e559b72d806138d444f04eb1138e9ba48ad05b/src/core/d1_robot_offspring.cpp)
accounts for pending delays, impacts, live drops and debris in the budget,
but retains assigned robot slots; exact DOS slot reuse/order is not assumed.
[Drop](https://github.com/ixylon88/Descent-Win64/blob/55e559b72d806138d444f04eb1138e9ba48ad05b/src/core/d1_drops.cpp)
uses explicit nonnegative neighbors, defined batch return and separate item
RNG. [Scene](https://github.com/ixylon88/Descent-Win64/blob/55e559b72d806138d444f04eb1138e9ba48ad05b/src/scene/robot_scene.cpp#L192-L230)
separates radius and child model intentionally. The port's ordinary path
does not establish the behavior of all nonrobot explosions, destroyed
models, or future saved attachments. Separate streams and appended
robot slots prevent an exact per-frame shared-RNG/allocator equivalence.

## Reproduction and observation contract

At the DMR repository root, Python 3 (locally 3.12.16):

```sh
python3 modern/tools/verify_d1_delayed_effects.py
python3 modern/tools/verify_d1_delayed_effects.py --historical "$DOS_SOURCE" --win64 "$WIN64_SOURCE"
```

The optional paths must be checkouts of the pinned revisions above.
The verifier checks ten DOS and twelve Win64 Git blob identities and
then independently models 40 threshold crossings, 16 allocation
combinations, 3125 reclamation cases, quota offset, depth/sentinel
behavior, all 32768 first RNG values, and synthetic radius and list
invariants. It neither executes the original code nor dereferences an
invalid pointer. Existing Win64 reference traces/tests were inspected,
not rerun. Public DMR CI runs the data-free invocation.

Future runtime trace: frame/cursor, target slot+signature, current
position/segment/type/id, controller slot+signature, stage and clocks
before/after, allocation attempt/result, contents source/count before
and after replacement, RNG ordinal and values, selected model/radius,
parent mask, attachment head/links, debris count/actual occupancy,
pending/destroyed/render state and physical free event. Capture
placeholder failure vs secondary failure separately. Record nonrobot
sound lookup as typed domain decision, not an actual out-of-range
read. Compare save/reload boundaries separately, including positive
life, pending removal, inactive union and signature. Keep private
resources and traces outside the repository. See [research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
