# D1 Registered: robot producers, materializer clocks and morph lifecycle

[PR #277](https://github.com/ixylon88/DescentMaster-Revival/pull/277)
continues [special AI](D1_SPECIAL_AI.md) (#276), original
robot-center/station binding ([segment geometry](D1_SEGMENT_GEOMETRY.md)),
[morph producer eligibility](D1_PIG_METADATA.md#morph-producer-eligibility-and-alternate-interpreter-pr-151-research-only)
and the existing [transient selector policy](D1_REGISTERED_VALIDATION.md#object-mode-tuples-and-transient-morph-selectors-pr-111).
Historical source revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.
Read-only semantic research; no new editor gate.

## Boss gating: actual producer and failure clock

[AI.C:2090–2208](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2090-L2208),
[GAMESEG.C:1954–1967](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L1954-L1967).
Negative gate destination selects one entry from the level-initialized
gate list as in #276; it does not select by distance to the player.
This draw precedes the global boss-created robot count. Count every
occupied OBJ_ROBOT with signed matcen_creator=-1 (also marked dead
until its type changes). A count strictly greater than 2d+3 blocks,
so a successful creation at equality yields 2d+4 (4–12 for d=0..4).
No per-activation capacity or lives are involved.

If count permits, one supplied draw chooses one of eight corners,
another the fixed scale r/65536 (0 to 32767/65536). The requested
point lies along the corresponding center-to-corner segment, not
uniformly throughout the volume. The original source computes
the center twice. Fixed multiplication uses arithmetic high bits
(FIX.H:107–110, FIX.INC:74–77, VECMAT.ASM:332–343).
A single intersection check compares quick center distance strictly
below the sum of radii, for player, robot and reactor objects
in this segment only. Equality passes; other types do not block
this predicate. The comment suggesting repeated placement is
inconsistent with the single attempt. No wall-radius test here;
[OBJECT.C:1385–1467](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1385-L1467)
checks/locates the center and can fail allocation; a successful
object allocation alone is not a full-radius fit certificate.

All three failure paths (count, intersection, allocation) write
Last_gate_time=T−floor(3G/4), G the gate interval (nonnegative
representable intermediate scope). With the strict scheduler
comparison in #276 the next time-eligible retry is after
G−floor(3G/4)=ceil(G/4), not immediately or after G. Other
distance/visibility/authority conditions still apply. At
failure equality G/4 is insufficient when G divides by four;
expiry by discrete tick can be later. This refines the
deliberately simplified failure callback in #276.
For default 5–3 s intervals, retry eligibility is after
1.25–0.75 s. Future clamp and effect requests remain separate.

Success sets radius from polygon model and robot mass, drag,
levelling flag and shields from Robot_info; tag=-1. Type 10
uses AIB_RUN_FROM, all other supplied valid robot types AIB_NORMAL.
Initialize AI with hide segment -1, request size-10 morph effect
and positional sound, call morph_start. No six-segment path
or explicit turn to player in this producer. On success
Last_gate_time=T; increment player level and total robot counters.
Effect allocation and lack of a morph slot do not cancel
a successful robot. NETWORK exports new object index, and the
scheduler sends success only (AI.C:2571–2587).

## Ordinary materializers: two index domains and state

[FUELCEN.H:170–231](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.H#L170-L231).
Station is a mixed array of up to 50 fuel/repair/control/robot
centers, RobotCenters contains up to 20 matcen descriptors.
Segment.value binds to Station, segment.matcen_num binds to
RobotCenters, RobotCenters[i].fuelcen_num binds back to Station.
Do not conflate these indices or normalize the historical RDL
segnum mismatches already covered in the earlier geometry research
(see the linked geometry contract for the authoritative findings).

[FUELCEN.C:388–484,1281–1327](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L388-L484).
Construction sets Capacity=MaxCapacity=(d+3)Q, Timer=-1 raw,
Flag=0, descriptor defaults HP=500Q, interval=5Q. These
descriptor HP/interval fields are not consumed by robotmaker_proc.
init_all_matcens iterates actual Station types, grants 3 Lives,
clears Enabled and Disable_time (not the whole station record).
Trigger looks up the station through the descriptor link.
Exact Enabled==1 or zero Lives returns; otherwise decrement
Lives, Timer=1000Q, Enabled=1, Capacity=(d+3)Q, Disable_time=
(30−2d)Q. Flag is not reset. Request a light halfway to
vertex zero, life same duration, intensity 8Q. Failure
of light allocation does not undo activation.

**KI-16 — wrong signedness domain in local quota.**
[OBJECT.H:421](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L421),
[TYPES.H:35–38](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/INCLUDES/TYPES.H#L35-L38),
[FUELCEN.C:672–681,764](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L672-L681).
Producer tags station s with byte(s|0x80), but byte is signed char.
Under the historical two's-complement 8-bit byte / 32-bit int
representation the value is s−128, sign-extended at XOR.
For example 0x85 becomes −123, XOR 0x80 gives −251, not 5.
For all s=0..49 the comparison to s fails. The intended
count threshold >d+3 is unreachable for correctly tagged
ordinary center robots; the independent global quota, activation
Capacity/Lives and other gates still constrain creation.
Test deliberately checks signed conversion on the host and all
50 legal station indices. An unsigned reinterpretation of
the byte before removing bit 7 would be a different predicate;
do not change the original tag format or reinterpret boss −1.
No claim of a current port bug.

**KI-17 — wrong table domain on player entry/respawn.**
[FUELCEN.C:1281–1288](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L1281-L1288)
iterates i<Num_robot_centers but clears Station[i].Enabled
and Disable_time, rather than actual linked matcen stations.
[GAMESEQ.C:1629–1643](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1629-L1643)
calls disable_matcens from StartLevel. With five stations
and two centers at Station[1] and [4], disable clears [0]
and [1], leaves [4] enabled; initializer instead visits
[1] and [4]. Valid synthetic table, no real level assertion.

## Two-phase scheduler

[FUELCEN.C:584–784,860–870](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L584-L784),
[GAME.C:4036–4046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4036-L4046).
The normal game sequence moves objects first, then visits
stations, then AI-frame-all; robot suspension skips the
materializer procedure entirely. Enabled==0 returns; then
a positive Disable_time decrements by FrameTime. Reaching
zero sets Enabled=0 but does not return: the **same**
visit can still advance phase/create a robot. A subsequent
visit returns. If pending Flag=1 survives disabling, a later
trigger takes the pending phase (Timer set to 1000Q).
These are state-ordering observations, not proof the last
creation or retained phase was unintended.

The duration clock precedes multiplayer authority, capacity,
descriptor (-1/empty mask), and global quota checks. Normal
Registered multiplayer only permits robot-making on the
robot-enabled master. Global count expression uses player
level counters (num_robots_level−num_kills_level), with
cutoff >= initial level resource count +15. This is not a
scan of current live objects. Timer advances only after
these gates. In particular capacity exhaustion freezes
the phase clock, not the activation-duration countdown.

![Two phases](../research/figures/d1-materializer-states.svg)

| Phase | Reached-visit behavior |
|---|---|
| 0, wait | Timer += F. Singleplayer: redraw top_time=quick-distance/64+2r+2Q each visit; if >5Q redraw 5Q+r2. Lower fallback (<2Q) unreachable with valid nonnegative distance/draws and representable arithmetic. Multi uses 5Q. |
| 0, strict Timer>top | Intended local count test (KI-16); if exceeded, Timer/=2. First player or robot anywhere in segment blocks, requests its collision handler, Timer=top/2. No radius test; other types do not block this scan. |
| 0, free | Request size-10 morph Vclip at segment center; set orientation if effect object exists; sound only for nonnegative sound ID. Even if effect creation fails, Flag=1, Timer=0. |
| 1, strict Timer>clip.play_time/2 | Debit EnergyToCreateOneRobot (default Q), clear Flag and Timer, choose one of allowed robot types, request creation at segment center. No repeat occupancy or local quota check; shared early global/authority/capacity checks still apply. |
| Other flag | Reset Flag and Timer after shared gates. |

Type selection enumerates bits 0..31 in ascending order,
then floor(r*N/32768) for N>1. A singleton consumes no draw.
Only valid supported resource IDs were used in dynamic tests
(the bitmask width is not a promise of 32 loaded robot types).
A newly arriving robot/player in the segment during phase 1
does not prevent the allocation request; this difference from
phase 0 is not a demonstrated level collision. Collision
handler mechanics were not simulated. The separate network
receive producer [MULTIBOT.C:855–909](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTIBOT.C#L855-L909)
changes phase/capacity then invokes the same create helper;
network packet handling not executed.

**KI-18 — premature robot statistics on failed allocation.**
[FUELCEN.C:528–575](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L528-L575)
increments both player counters *before* obj_create; on
failure returns NULL without rolling back. In contrast
boss gating increments only on success. Phase 1 already
debited capacity and reset the state. Example at initial
count 10, player level count 24 and kills 0: a failed
allocation increments count to 25 and leaves capacity
debited but produces no robot. Next attempt is blocked by
the global >=25 condition even if allocation now succeeds.
No assertion that capacity consumption on failure is itself
unintended; the inaccurate statistics and resulting quota
decision are the classified bug. Counter overflows are not tested.

For a real success the standard robot resource values and
levelling are assigned as for the boss, with the same type-10
behavior; ordinary creation additionally builds a six-segment
path and reasserts AIM_RUN_FROM_OBJECT for type 10.
Caller assigns station high-bit tag, faces player and requests
morph. No guarantee the path succeeds or the morph slot exists.

## Frame cadence: independent redraw is not a fixed deadline

For a fixed, zero supplied distance, a new r in 0..32767
sets top_time=2Q+2r each eligible phase-0 visit. Starting
Timer=0 with constant F, no obstacle, fixed resources, no
suspension/capacity/authority blocking and assuming independent
uniform supplied draws, the probability of starting the effect
on visit k conditional on reaching it is

p_k = min(1,max(0,ceil((kF−2Q)/2)/32768)).

Strict > explains the ceiling. At kF=2Q it is zero;
at 2Q+1 it is 1/32768. Survival S_k is the product of
(1−p_j) over j=1..k (S_0=1). Expected time in seconds
is (F/Q) times the sum over k>=0 of S_k. Because a new
draw occurs every eligible visit, more frequent simulation
visits can start the effect earlier even with identical
elapsed time, unlike choosing one random deadline on entry.

| Nominal cadence | F raw | Expected first effect request (s) |
|---:|---:|---:|
| 30 Hz | 2184 | 2.218239734 |
| 60 Hz | 1092 | 2.156408864 |
| 120 Hz | 546 | 2.111672597 |

![Redrawn threshold waiting model](../research/figures/d1-materializer-redraw-clock.svg)

This is the wait after Timer reset, NOT first trigger
latency (trigger writes 1000Q), full robot generation time,
measured DOS/Win64 FPS, behavior at general distance or
a proof of the original CRT draw independence/distribution.
The cap at large distance has its own redraw; random consumption
also changes with visit count even when the threshold is not
reached. Simulation cadence and render cadence should be
audited separately.

## Morph lifecycle and persistence

[MORPH.C:149–168,325–453](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MORPH.C#L325-L453).
Five slots: choose first with null object, OBJ_NONE or mismatched
signature; no free slot returns before changing control/render.
Thus allocation may succeed with no morph animation. On entry
capture control/movement/entire physics, set CT_MORPH, RT_MORPH,
MT_PHYSICS and rotvel (0x4000,0x2000,0x1000).
Root point stages already documented in #151 (3 units/s).
Actual ascending submodel loop updates active nodes, marks
completed nodes visible and activates children. Higher-index
child can receive an update in the same visit, lower-index
child waits for next. Isolated control-flow tests use
supplied unit-duration point operations, not actual vertex
arithmetic. Completion restores entire saved physics (including
velocity), control/movement and RT_POLYOBJ and frees slot.
With no matching data mark should-be-dead (do_morph_frame).
[OBJECT.C:1939–1950](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1939-L1950)
falls through from CT_MORPH to AI even before completion,
unless robot suspension; ranged actual-fire helper returns on
CT_MORPH (AI.C:1302). No claim that every AI action or contact
is suppressed during morph.

[STATE.C:685–742,1016–1033](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L685-L742)
finishes live RT_MORPH before writing the object array, or
marks dead and neutralizes selectors without a morph record.
This mutates the running object state, not just output bytes.
No transient point arrays saved. Ordinary center's 16-byte
descriptor and 40-byte station record are serialized (including
Flag, Enabled, Lives, Capacity, Timer, Disable_time); pending
Vclip object is separate. Disabled Flag=1, exhausted capacity
with nonexpired duration, and stale timer are not intrinsically
corrupt or proof of a historical phase-0 action. Counts need
not equal a current live-object count. Do not repair counters,
creator tags or normalize phase/clock values from a snapshot.
Existing resource/structure constraints, transient morph
selector policy and actual installation identity still apply.
No new validation or production write permission.

## Evidence and scope

[Reproduction](../../modern/tools/README.md#d1-robot-creation-and-materializer-clocks).
25 pinned blobs and working file hashes; Python 3.12.16,
GCC 14.2.0 strict C89, release fragments with NETWORK,
UBSan/bounds; explicit two's-complement host byte conversion,
bounded integer math. 7,200 gate/cooldown and placement cases,
74,120 materializer state/dispatch cases, 50 signed creator
witnesses, 180 activations and two init/disable namespace
witnesses, 2,700 morph slot/hierarchy comparisons, 32,768
two-type draws, 163,840 near-distance threshold draws and
four continuous state/transition witnesses. All PASS.
Assembly fixed-multiply high bits modeled for bounded host
products; quick distance, real geometry, allocation, path,
effect/audio/network and point-update callbacks stubbed.
No actual level, full engine, CRT, private save or port run.
Two SVGs rendered and inspected. Port audit #156 and timing
#141 are separate; historical findings not current port defects.
