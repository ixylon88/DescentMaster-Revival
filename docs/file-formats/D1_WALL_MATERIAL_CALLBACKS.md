# Registered D1: object-dependent wall callbacks, material gates and attachment identity

This extends [wall response boundaries](D1_WALL_RESPONSE_BOUNDARIES.md).
Source reference: [historical DOS tree](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
and [Win64 comparison tree](https://github.com/ixylon88/Descent-Win64/tree/ecbecb5f7fa62600ed499ff85d038469b17f6f37).
The observations below are static source contracts with bounded synthetic witnesses, not a reconstruction of the retail executable, a runtime trace or a new save-validation predicate. All fixed-point values use Q = 65536; raw integers are distinguished from units.

## 1. Geometric detection, callback, and survival are separate

DOS MAIN/PHYSICS.C:903–959 selects impact only if the displaced wall-normal component is nonzero, moved time positive and the resulting negated normal speed positive. Otherwise it selects scrape. The callback runs **before** the survival gate: an object marked for death does not enter the normal stick/slide/bounce response. A survivor with PF_STICK is recorded against the wall, stops and does not retry; otherwise the current (possibly callback-modified) velocity is projected or reflected and the movement retries.

MAIN/COLLIDE.C:479–492, 654–760, 862–974, 1978–2058:

| Object | Positive normal impact | Scrape |
| --- | --- | --- |
| Local player | Primary damage-rate gate; ordinary wall contact and speed-dependent effects | Positive primary damage only |
| Remote player | Early return | No local effect |
| Robot | Brain ID or RUN_FROM, exact KEY_NONE, closed, unlocked door | No robot handler |
| Weapon | Bounce or zero-velocity early exit; otherwise overlay, wall, material and death handling | Same handler with speed 0 |
| Debris | Debris handler | Same handler with speed 0 |
| Powerup | No special callback, despite enabled wall collision | No special callback |

The table is not a guarantee of geometrical reachability for every object type. For example, the detection matrix enables HOSTAGE/WEAPON (COLLIDE.C:2013), but its object-pair dispatch is a NO_COLLISION handler (1946). FVI.C:1063 consults the detection matrix; PHYSICS.C:989–1005 can retry a surviving persistent object or one with unchanged velocity while ignoring the reported object. Detection alone therefore does not imply a damage event. Actual pair-specific impulses and retry costs are the next investigation.

## 2. Player material and impact arithmetic

COLLIDE.C:650–692 reads current primary texture damage first. Positive damage returns immediately, including skipping ordinary wall handling. Other surfaces call wall_hit_process with **raw 20** (20/Q fixed units); that is not 20 shield points. No intent conclusion is drawn from this literal.

For the nonnegative incoming speed h (raw fixed), damage d = floor(h/128).
The first awareness event is at d >= floor(Q/3) = 21845, i.e. h >= 2796160
(42.666015625 units/s). Volume is min(Q, floor((h-2796160)/20))
on this branch, positive only starting twenty raw speed units later.
Damage is gated on no invulnerability and shields strictly greater than 10Q.
It is not a minimum-shield clamp; damage can cross below ten.
The downstream apply_damage_to_player (1548–1595) further rejects dead,
invulnerable or end-level cases. Awareness and impact sound are not
conditioned on that shield gate.

In the scrape path, only positive current primary damage rate D matters,
not the volatility flag. Each reached callback uses the **whole original
FrameTime**, with raw dose floor(D*FrameTime/Q) for nonnegative operands.
At D=8Q and FrameTime=Q/16 one callback contributes Q/2, two supplied
callbacks Q before additional filters. Do not infer the number of callbacks
from this expression. Invulnerability stops damage, not the additional red
flash, hiss and bump/rotation. Hiss is shared and uses strict G > L+Q/4 or
G < L (equality does not emit); stay inside representable clock arithmetic
for this test; overflow is separately tracked by DOS #29.
The bump uses first side normal, not necessarily the selected FVI normal,
plus a normalized random perturbation scaled by 1/8; AI.C:1693ff consumes
three random draws and the rotation assignments consume two more.

## 3. Weapon order, material, and door gates

COLLIDE.C:862–974: PF_BOUNCE bypasses all of this callback, including overlay
and material; zero current velocity also exits. Otherwise the overlay
effect is attempted first (face-zero UV, covered separately), then the
wall is processed, then **current** material is read. Either current base
volatile flag or a nonzero current overlay with volatile flag qualifies.
Overlay lookup masks the low 14 bits (rotation occupies the upper bits);
zero overlay is absent, not texture zero. Damage rate and volatility are
independent resource properties (BM.H:233ff); a volatile overlay need not
make player scrape damaging.

For weapon strength S at selected difficulty, radius R, impact size I,
the volatile path supplies (raw positive values):
* Damage = floor(S/4) + 10Q.
* Radius = R + 30Q.
* Force = floor(S/2) + 5Q.
* Visual size = I + 3Q.

The volatile hit sound is outside the ordinary silent-projectile check.
An ordinary hit uses the configured sound/vclip and radius-dependent
explosion; player-owned non-flare weapons expire, player-owned flares
can survive; non-player-owned weapons expire. PF_STICK is assigned to
flares in LASER.C:297–304; it is a separate physics flag.

WALL.C:820–898 processes a blastable wall *before* testing local shooter
ownership; robot fire can damage such walls. Ordinary door/key handling is
local-player-gated (including the special boss opening exception);
the robot-body callback has the narrower exact KEY_NONE/closed/unlocked gate.
Wall damage (375–415) subtracts the supplied damage on both connected wall
faces when not blasted, with strict hps < WALL_HPS / number_of_frames for
blasting and strict frame thresholds thereafter. An effect or door callback
can change the material read by the next branch; do not cache pre-hit
material as the post-wall material.

## 4. Two attachment defects

### COL-01 — wall zero is both accepted and discarded

[WALL.C:973–1024](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L973-L1024),
WALL.H:163–168. The add function accepts any valid wall including index zero;
a free record has wallnum = -1. A selected record is then cleared by the
rotating cleanup if occupied and (wallnum = 0 or signature mismatch).
Thus a live, matching weapon attached to wall 0 is removed from the
attachment table, independently of any initialization question.
Removal of the record is not removal of the weapon itself; a subsequent
wall-opening release may miss it.

The global C static table has default zero initialization and count zero.
If no intervening initializer, recount or other mutation occurs, 32 distinct
cleanup selections produce count -32. The indexed source search for these
symbols did not identify a separate initializer; this is **not** exhaustive
binary startup verification. The count example is explicitly conditional,
whereas the wall-zero predicate contradiction is unconditional for that
valid record. FrameCount % 32 selects one entry per call; GAME.C:3959
precedes wall processing at 4017. RENDER.C:1686–1689,1756–1764 advances
FrameCount during rendering; 32 advancing selections are not a guarantee
of 32 simulation ticks or fixed elapsed real time.

Track [DOS #53](https://github.com/ixylon88/Descent/issues/53) for patch15a.
Desired invariant: occupied count equals number of non-free records;
free -1, wall 0 valid, remove stale entries once, no underflow of count.

### COL-02 — release uses current slot type, not recorded identity

[WALL.C:1028–1048](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L1028-L1048).
Release returns if count equals 0, otherwise resets count and recounts
other records. On a matching wall, it checks current OBJ_WEAPON type
but not saved signature before assigning lifeleft = Q/4. The record
is removed regardless of current type. Door opening (589–590) and blast
(342–343) call release on both faces.

OBJECT.C:1246–1285,1405–1427,1524–1557: freeing a slot invalidates old
identity and pushes it on the free list; creation can pop that slot
and issue a new signature. GAME.C:3959,4017,4038 and OBJECT.C:2045 show
the separation of rotating cleanup, wall phase and object deletion.
A possible ordered state is an attached record on a nonzero wall,
old weapon deleted, slot allocated to new weapon with distinct signature,
wall released before the selected record is revisited. A matching wall and
current OBJ_WEAPON pass; unrelated new weapon life is *assigned* Q/4,
shortening or lengthening its remaining life. This is a source-supported
conditional witness, not a measured retail sequence. A valid release's
assignment versus a cap is a separate historical compatibility decision.

Track [DOS #54](https://github.com/ixylon88/Descent/issues/54) for patch15a.
Require signature match before lifetime mutation; remove record/recount
once even on mismatch.

## 5. Win64 comparison (static, current pinned source)

* src/scene/projectile_walls.cpp:148–179 uses face-zero monitor UV, current
  material, both-layer volatility and base-only contact damage.
* src/core/ship_movement.cpp:85–99 separates scrape, robot contact and
  ordinary pilot contact. d1_robot_contact.cpp:33–60 uses whole dt per
  reached scrape, extra flash, first normal and five draws from a dedicated
  lava stream (not DOS's shared stream), with a widened subtraction on the
  hiss gate. This is not a proof of full-event equivalence.
* src/core/d1_doors.cpp:112–129,173–185 handles blastables before hostile
  rejection and the robot door gate. d1_robot_hits.cpp:365–401 resolves
  overlay before wall and lava, and alerts before that sequence (order
  difference to be measured, not declared a bug).
* src/core/d1_laser.h:99–100 stores stuck_segment/stuck_side in each living
  bolt. d1_laser.cpp:762–781 caps its own remaining life at Q/4 and clears
  stuck_segment upon release; expired bolts are erased (823–826).
  d1_doors.cpp:131–140 checks segment/side on opening or blasted doors.
  There is no separate wall-index-zero sentinel table or stale object-slot
  lifetime write in this inspected path. Neither exact DOS defect is
  structurally inherited; native fixture tests remain warranted.
  The cap deliberately cannot extend an almost expired flare, unlike the
  original assignment.

Related open audits: [Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182)
(door/attachment), [#183](https://github.com/ixylon88/Descent-Win64/issues/183)
(material) and [#141](https://github.com/ixylon88/Descent-Win64/issues/141)
(time). Do not infer new Win64 defects from the DOS defects.

## 6. Reproduction and follow-up

With Python 3, from repository root:

    python3 modern/tools/verify_d1_wall_materials.py
    python3 modern/tools/verify_d1_wall_materials.py --historical <historical-export> --win64 <port-export>
    python3 modern/tools/verify_d1_wall_response.py

Optional directories refer to the exact trees pinned above; raw blob bytes,
including original line endings, are checked. The verifier uses synthetic
material inputs, threshold cases, conditional attachment state witnesses and
a desired count invariant, not an engine simulator. No game assets,
executables or private saves are required or published. The script runs in
public DMR CI without either private checkout. Local verified output: 12 DOS
and 7 Win64 source blobs, 36 material cases, 168 impacts, 64 robot door and
8 wall dispatch cases; scrape/hiss/volatile controls; 6 cleanup, 64 startup
selections, 18 release and 32 ring cases; preceding 102401-position wall
response model also passes.

Runtime tracker [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301):
record actual callback sequence and pre/post material IDs, raw flags/damage,
object type and identity, FrameTime, FrameCount, selected attachment record,
stored/current signatures, occupancy/count and lifetime before/after release.
Include nonzero wall controls and exact identity controls, distinguish
record removal from object expiration, and count actual reached scrape
callbacks. First DOS observer remains [DOS #50](https://github.com/ixylon88/Descent/issues/50).
No new write permissions, no gameplay edits, and no completion of runtime
checklist items. Next: object-object handler impulses, persistence/death and
retry effects with the same phase separation.
