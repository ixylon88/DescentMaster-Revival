# D1 native factory, morph and object identity continuation observer

[German research report](../research/D1_NATIVER_FABRIK_FORTSETZUNGS_BEOBACHTER.md) · [Previous wall-trigger witness](D1_NATIVE_WALL_TRIGGER_CONTINUATION_OBSERVER.md) · [Research backlog #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)

## Scope and pins

DMR base `bbccc04a255f5cc5e952680c319d10d0a29c165d` (#334 merged; both public CI checks successful). Unchanged Win64 dev `cb79b180e65251968997988c437ab9aaa9ce9da1` (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240)); same 88 [manifest](D1_NATIVE_TICK_EVIDENCE.json) blobs and 49 core sources. Upstream [factory continuation test](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/tests/matcen_continuation_tests.cpp), blob `260f1a25c2c85f33274f4562ca10791373dd9c05`, was read, not executed. This independent witness uses actual flight-trigger crossings, different station/link order, synthetic model hierarchies, sparse level slots, an independent timer/random/morph oracle and deliberately simultaneous births/expiry. No game assets, no save-file implementation.

Seven-room corridor, boundaries z = −20,20,60,100,140,180,220,260, Q=65536. Ship starts (0,0,15) in room 0. Mass 3Q, drag Q/16, thrust 6Q, radius Q; forward ticks 1–125, reverse 126–195 (fixture ends at 195); one primary salvo at 143 (speed 2Q, life Q/4, two normal bolts, energy 2Q). No door blocks geometry. Difficulty 2, factory grid duration Q, initially three activation lives; on activation capacity 5 and disable interval 26Q. No robot guns or damage/kill scenario. One intact immobile level robot in slot 2 of a six-slot immutable prefix (room 6); other slots 0,1,3,4,5 are absent targets. Generated types use mass 3Q, drag Q/16, hull radius Q, shields (100+type)Q, max speed 2Q, turn time Q.

| Station index | Room | Type mask/list | Actual trigger order |
|---:|---:|---|---|
| 0 | 4 | {2,5} | second link on A |
| 1 | 3 | {4} | first link on A |
| 2 | 5 | {10} | sole link on B |

Source A (0/4, 0→1) links rooms [3,4], source B (1/4, 1→2) links room 5. Both have ON and Matcen flags (16|64), with initial ordinary raw timers Q/2 and −1. Reverse B has no trigger. Station visits remain table ordered, **not** link request ordered.

## A. Native grid, robot and allocation identities

| Completed tick | Reached event | Identity/clock |
|---:|---|---|
| 21 | A physically crossed | activation reports stations 1,0; grid reports 0,1; effect slots 0,1; timers 0, capacity 5, lives 2 |
| 51 | First grids exactly half their clip duration | timer Q/2; no generated robot |
| 52 | Two actual births, station order 0,1 | robot slot 6/type 2/room 4; slot 7/type 4/room 3; capacity 4; morph root initial, children hidden |
| 65 | Explicit draw-order adapter | [7,6,2] (not a renderer invocation) |
| 100 | Both first morphs complete | same robot slots 6,7, no live morph records |
| 104 | B physically crossed, station 2 grid | effect slot 2, new cue |
| 134 | Third grid exactly half duration | no third robot yet |
| 135 | Third actual birth | robot slot 8/type 10/room 5, RunFrom behavior |
| 141 | Two first grids reach storage age 2Q | slots 0,1 released from shared effect/bolt pool |
| 143 | Actual primary salvo | new bolt slots 1,0; remaining grid still slot 2 |
| 145 | Explicit new draw-order adapter | [8,7,6,2] |
| 173 | Third morph completes | slot 8 stays live, empty forming-part list |
| Return | Ship returns 2→1 | no new activation |
| 195 | Final boundary | three generated intact robots, one level robot; original holes remain |

The tested model uses a root with opposite X-axis points plus zero, two children (positive Y and negative Z) and one grandchild (negative X). Type 2/4 root extent 2Q, type 5 (allowed but not selected) 3Q, type 10 Q; initial root points have half extent, other points are at their pivot. Child 1 target Q on Y (and zero), child 2 target −Q/2 on Z, grandchild target −Q/2 on X. Native hull already exists at birth, with full model radius, initial orientation facing the pilot, stationary linear motion, initial morph rotational velocity and native departure route; creation is after the robot move pass. Observed displacement while a morph still exists is nonzero. No claim about rendered polygons/pixels.

Reference and independently initialized source fly through actual first crossing, capture at tick 21 while two grid cues are pending, verify capture does not consume them, then destroy source. Compare uninterrupted reference (never captures or restores), one fresh load and repeated fresh loads through tick 195. Every completed boundary is compared, captured, cue delivery checked, and repeated lane destroyed/rebuilt. Compare ship/pilot/palette, projectiles/impacts/muzzle lights, station state, exact sparse slot prefix, generated origin/type/radius/shield/initial orientation, current robot pose, all observed AI route/decision/joints, morph phase/points/velocity/targets, trigger timers/flags, drawn order and draw-membership bits. Weak pointer to the discarded generated model expires on destruction whenever a generated robot exists; fresh model binding, no retaining previous model lifetime. Fresh reports remain empty and subsequent actual events agree in order across lanes.

**Grid sound policy:** Win64 deliberately does not save pending factory presentation sound, unlike pending combat sounds/countdown delivery state. At 21 both actual numeric cues delivered in station order to source/control: stereo 36895/36895 (0), 45087/45087 (1). Restoring the pending capture yields no old cues. At 104 the new grid cue 36893/36893 (2) is actually generated and delivered identically in all three lanes. A separate fresh candidate loaded from its *pre-consumption* checkpoint also remains silent, by the explicit factory policy. Not a claim that arbitrary audio histories are identical; no playback. See pinned [savegames policy](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/savegames.md#L294-L297) and [diagnostic boundary](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/diagnostic-boundary.md#factory-reports-and-sound).

## B. Independent clocks, random sequence and morph hierarchy

Define T(n)=floor(nQ/60). A grid produced at g has age T(n)−T(g); creation is at the first n with age >Q/2 (strict). On activation at a, the disable clock already subtracts that tick: remaining = 26Q−[T(n)−T(a−1)]. After birth at b, waiting timer = T(n)−T(b). In this fixture each station has a single activation and birth, no quota pressure or occupant. Check all three station states at each observed tick; untouched station is omitted from delta. For the waiting visits, axial separation d is independently measured from the ship coordinate; threshold d/64 + 2Q + 2r, with additional r draw when >5Q (5Q+r), or <2Q (3Q/2+2r). Use independent widened LCG computation modulo 2^32, r=floor(state/65536) mod 32768. The first grid draws give states 1103527590 and 2524885223 in station order; at the first birth the next state 662824084 chooses type 2 from mask {2,5}; the single-type station 1 birth does not advance this stream. On tick 104 station 2 grid state is 2780109717, on tick 135 its single-type birth leaves the stream unchanged at 1047820095 after the earlier station visits on that same tick. The saved RNG checked at each captured boundary against the independent oracle; never reset to seed on restore. Different historical FrameTime and shared DOS random call order are not numerically equated to this native stream.

For each axis-only point, initial x0, target x1, raw duration D=floor(|x1−x0|/3), velocity v=3Q sign(x1−x0). For starting tick s and completed tick n, E=0 before s, otherwise T(n)−T(s−1). Remaining=max(0,D−E); position=x1 when remaining is zero, else x0+3 sign(x1−x0)E. Root starts at b+1, child starts in its parent's completion tick (increasing part order); completion is the earliest reached boundary with E>=longest point duration. This closed form does not call native point advance or fixed multiply. Independently predicts every raw point and hierarchy phase, including zero point, while the morph exists:

| Part / parent | Slots 6 and 7: start → complete | Slot 8: start → complete |
|---|---|---|
| 0 / root | 53 → 72 | 136 → 145 |
| 1 / 0 | 72 → 91 | 145 → 164 |
| 2 / 0 | 72 → 81 | 145 → 154 |
| 3 / 1 | 91 → 100 | 164 → 173 |

The checkpoint keeps only phase plus position and residual time for **growing** parts. Hidden points and completed destinations, hierarchy, target and velocity reconstructed from bound immutable model. After whole-model completion, forming-part list is empty; same robot ID, type, motion and AI owner remain. The test compares whole robot motion and AI between lanes rather than independently predicting that physics.

## C. Admission and identity counterfactual

17 isolated bad restore candidates rejected, all leave fresh public state and reports/cues unchanged; one original retry after each group succeeds:
- At grid: count, duration, duplicate station, changed immutable type mask, impossible zero capacity during forming, missing grid (with its slot returned to free list), incorrect grid age, duplicate effect pool slot.
- At birth: unvisited/wrong station 2, unknown type 31, type 10 outside station 0's mask, wrong part count, completed child under growing root, missing point, remaining > baseline, negative remaining, drawn placeholder slot 5.

A separate structurally admitted counterfactual at simultaneous birth swaps the two complete generated records in their saved append sequence. The fresh candidate binds slot 6 to the former slot 7 type and vice versa, with no report replay. Same collection of identities but different mapping: this is direct evidence that append order is logical state, not sorting metadata. It is not asserted to be reachable from the original fixed inputs, or an authentication failure in the current limited validator.

Each grid record stores effect slot, exact age, station; center, clip and size derive from that station. Shared effect/bolt order and free-list tail must not be regrouped. No arbitrary cross-namespace numeric association: robot slot 6 is not a projectile/effect slot. Level prefix length, not occupied robot count, gives the start of appended IDs. Actual manufacture count equals appended generated count only in this admitted no-kills/no-offspring/no-boss scope. Reset returns the original sparse prefix and factory defaults.

## Historical and native evidence

Static DOS pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; five exact sources:
- [SWITCH.C 238–251](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L238-L251), `c752a53f2208c51776da8f4852ba421546bbb9f4`: trigger links dispatched in list order.
- [FUELCEN.C 444–484](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L444-L484), [528–784](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L784), [860–878](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L860-L878), [1281–1289](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L1281-L1289), `8af10e2644805f1dd41a73df71b24198d386c0bd`: descriptor-to-mixed-station mapping, activation lives/clock, independent phase, strict half threshold and capacity debit, station-table dispatch, signed creator, statistics before allocation, disable-index defect.
- [MORPH.C 152–168](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L152-L168), [326–453](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L326-L453), [544–564](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L544-L564), `6c4d7b123bd0a4749e3c0486300e01de2240564c`: temporary five-record pool, pointer/signature-based slot reclamation, ordered child start, saved physical state restored, missing-context paths.
- [OBJECT.C 1939–1950](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1939-L1950), `abecf7abceb472073d56a69375a301185520a731`: morph deliberately falls through to AI.
- [STATE.C 687–716](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L687-L716), [735–742](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L735-L742), [1016–1023](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1016-L1023), `49acde87f394f336ab9167b3970d701ad7494204`: historical DOS **finishes active morphs in the running population before writing** (restores saved control and physics; missing-context fallback marks terminal), writes object records and both descriptor/station arrays. It does not serialize the transient morph point arrays. This is the previously documented historical save normalization (#309), not an additional confirmed bug. Native capture leaves live points/physics unchanged and restores their continuation.

Pinned native [station and model advancement](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_matcen.cpp#L27-L143), [factory birth](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_robot_factory.cpp#L49-L100), [station dispatch](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_robot_factory.cpp#L230-L261), [morph before AI](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_robot_contact.cpp#L251-L270), [tick ordering](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/flight_simulation.cpp#L277-L318), [morph delta](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/matcen_checkpoint.cpp#L20-L89), [factory restore](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/matcen_checkpoint.cpp#L115-L192), [prospective slot references](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/robot_checkpoint.cpp#L124-L149), [shared pool retirement](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_laser.cpp#L742-L757).

Historical issue disposition is unchanged: KI-16 [DOS #28](https://github.com/ixylon88/Descent/issues/28) deliberately compatible; KI-17 [DOS #26](https://github.com/ixylon88/Descent/issues/26) and KI-18 [DOS #25](https://github.com/ixylon88/Descent/issues/25) structurally avoided (actual bound factories, count after successful append); KI-20 [DOS #31](https://github.com/ixylon88/Descent/issues/31) and KI-21 [DOS #32](https://github.com/ixylon88/Descent/issues/32) structurally avoided by owned optional morph and ordinary death/AI guards. See pinned [original-fix register](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/original-game-fixes.md#robot-movement-and-creation). This fixture exercises successful birth, morph continuity and level reset only; no allocation exhaustion, mixed fuel station respawn, missing-context historical rendering or terminal morph death executed. No newly established independent DOS error, no DOS crash or stock reachability claimed.

## Reproduction and limits

From DMR root with exact pinned WIN_ROOT:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0: check-only PASS; optimized and fail-fast UBSan PASS, stdout byte-identical; #334 prefix unchanged. 529 continuation comparisons (175 boundaries × 3, 2 retries, 1 alternate append order, 1 later pending-cue policy control), 181 fresh successful loads (including alternate and cue control), 17 rejected restores. Cumulative 19,245/6,492/80, 7 separately excluded captures unchanged. Previous 47,604 state / 23,622 report comparisons / 220 prefix mutations, 38 NoClip, 2520 geometry sets, 3+5 direct wide-clock cases and one direct same-room dispatch control unchanged. No entire witness group closure.

DIFF: preserve factory identity, lives/capacity/disable and forming clocks, RNG, ordered actual births after immutable prefix, current robot motion/AI/joints and unfinished point deltas, explicit draw references, shared effect/bolt allocation and free order. Do not equate manufactured count with arbitrary living object count or treat omitted presentation cues as gameplay state. Existing [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#156](https://github.com/ixylon88/Descent-Win64/issues/156), [#176](https://github.com/ixylon88/Descent-Win64/issues/176), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) stay open. No DOS/Windows executable or stock asset use, actual renderer/audio, active damage/kills, blocked station, exhausted allocation or five-morph limit, repeated activation or factory expiry, boss gates, offspring or file serialization. No engine/schema or private workflow changes.
