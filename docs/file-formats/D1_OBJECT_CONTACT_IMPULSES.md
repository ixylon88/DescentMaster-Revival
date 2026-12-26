# Registered D1: object-object contacts, impulse and retry boundaries

Continuation of [object/material wall reactions](D1_WALL_MATERIAL_CALLBACKS.md);
[research tracker #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Pinned [DOS source](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1) and [Win64 source](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4).
Static source and data-free arithmetic/identity witnesses only. No original
game execution, new gameplay implementation or save-write admission.

## 1. Detection and callback point are different contracts

[FVI.C:835–848](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L835-L848),
[1055–1091](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1091): the object candidate must
not be marked SHOULD_BE_DEAD, be the mover, be in the local ignore list
or be related by LASER.C's directional parent rule. Either directional
collision-matrix entry permits detection. A robot/robot candidate is
skipped unless **both** have attack_type nonzero; an attack-type robot
contributes 3/4 of its radius. Player/player and the specified cooperative
player/player-owned weapon pairs halve the player radius, regardless of
which operand is moving. These are FVI radii, not permanent object sizes.

[PHYSICS.C:969–984](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L969-L984) computes the handler
point from actual (not reduced) sizes r0, r1 and accepted centers p0
(target), p1 (mover): p_hit = p0 + (p1-p0) * r0/(r0+r1).
Both zero is an asserted-out case, not a validated runtime input.
In units, p0=(0,0,0), p1=(4,0,0), r0=3, r1=1 gives (3,0,0).
The collision matrix and dispatch macros in COLLIDE.C:1874–2058
canonicalize unlike argument types; same-type handlers retain call order.
An enabled candidate is not necessarily a meaningful handler.

## 2. Full-vector impulse, recipient asymmetry and rounding

[COLLIDE.C:577–647](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L577-L647),
[PHYSICS.C:1163–1172](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1163-L1172),
[VECMAT.ASM:370–395](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L370-L395).
For two MT_PHYSICS objects of positive masses m0,m1 and velocities v0,v1,
the ideal rational expression is

    J = (2 m0 m1 / (m0+m1)) (v0-v1)

J is passed to object 1, -J to object 0 (in that order). It includes
the whole relative vector: no collision-normal projection, approach
test or true rigid-body tangential friction solve here. For two ideal
full recipients the formula exchanges whole velocities for equal mass
and conserves total momentum; that is a property of the formula, **not**
a general guarantee for historical gameplay.

For Q=65536 and representable nonnegative raw masses M0,M1:

    W = 2 floor(M0 M1 / Q)
    J_i = trunc((V0_i-V1_i) W / (M0+M1))
    inverse_M = trunc(Q^2 / M)
    delta_V_i = floor(J_recipient_i * inverse_M / Q)

The second step is the signed multiply/divide instruction of
vm_vec_scale2 (not two separately rounded divisions); component-wise
C division for quarter/scaled turn truncates toward zero.
Only bounded fixture arithmetic is considered, not overflow or
zero masses. vm_vec_scale2 has its own zero-denominator early return;
that is not a proof of valid mass anywhere else.

Recipient rules of bump_this_object:
* PF_PERSISTENT skips the recipient branch entirely.
* Player takes quarter J (component truncation) and, if damage_flag,
  quick magnitude of that quarter divided by own mass and by 8.
* Robot/clutter/control centre branch tests Robot_info[id].boss_flag;
  otherwise full J, rotation input J/(4+difficulty), optional damage
  from full J. The boss lookup is type-nonspecific in this branch;
  actual clutter/control-centre reachability with MT_PHYSICS needs
  independent resource/initialization proof, so no additional bug claim.
* Weapon has no general impulse recipient case.
* When either object lacks MT_PHYSICS, the other's impulse is -m*v
  directly through phys_apply_force, then early return (no force damage
  or rotation in this branch). It ideally stops; fixed inverse rounding
  may leave residuals. Both nonphysics is an asserted-out case.

The quick norm sorts absolute components a>=b>=c, then uses
a+t+floor(t/2), t=floor(b/4)+floor(c/8) (VECMAT.ASM:424–471).
Force damage then divides by mass and 8. Robots divide again by 4
for attack_type==1 or 2 otherwise (COLLIDE.C:520–548).
Force damage rejects exploding/marked-dead recipients before calculating;
downstream robot damage uses strict shields < 0 for death, not <= 0
(COLLIDE.C:1233–1273). Rotation in PHYSICS.C:1239–1266 uses full
magnitude / 8, minimum turn durations (robot 1/4 s, other 1/2 s),
small-force four-second path; the robot-only stronger branch also sets
SKIP_AI_COUNT=2. This is not angular-momentum conservation.

Example: equal mass 4, robot velocity (8,4,0), stationary player.
J=(32,16,0), robot receives -J and stops; player receives J/4
and moves (2,1,0) immediately. Total momentum changes from (32,16,0)
to (8,4,0). Identical full recipients would exchange the velocities.
The tangential component also transfers. The active mover's velocity
can subsequently be reconstructed from total frame displacement
(PHYSICS.C:1027–1044); the other is updated immediately and can still
have its own movement phase. Do not compare intermediate impulse to
completed-frame velocity or infer order independence. This behavior is
a historical nominal design choice, not a bug merely because it is
nonconservative.

## 3. Pair-specific handlers and weapon survival

| Pair | Callback response after accepted detection |
| --- | --- |
| Robot/robot | Two-body bump with force damage; FVI both attack-type gate |
| Robot/player | Local awareness, claw attempt/AI reaction, sound, hull bump with damage; claw can separately bump without force damage and apply difficulty-based damage |
| Player/player | Two-body bump with force damage |
| Player/control centre, player/clutter | Hull bump with damage flag; static-object branch overrides it |
| Robot/control centre | Normalized direction but zero supplied bump strength (1033–1046); not a generic solid hull impulse |
| Weapon/robot | Boss hit marker before last-hit gate; parent-signature self filter; radius explosion first; player-owned direct damage only when not exploding/not harmless; surviving robot bumped without force damage; then maybe_kill_weapon |
| Weapon/player | Damage captured first; persistent gate; visual/radial effects, maybe_kill_weapon, no-force-damage bump, then direct shield damage only without radius and not harmless |
| Weapon/control centre | Player-owned multiplier damage; nonplayer impact effect without direct reactor damage |
| Weapon/clutter | Direct shield subtraction using weapon shields, not multiplier; explosion/expiry |
| Weapon/debris | Player-owned contact with nonexploding debris; explosion and marked-dead weapon |
| Weapon/weapon | Destroyable gate; same ID and parent index suppression; radial detonation/expiry logic |
| Player/powerup, player/hostage | Collection/rescue-specific handler |
| Weapon/hostage | Enabled FVI, empty handler |

Sources COLLIDE.C:1023–1065,1146–1348,1367–1426,1597–1667,
1739–1847,1915–2034. Source order is significant; the table does not
assert reachability of each callback in every mode.

maybe_kill_weapon (1161–1183): Proximity marks dead immediately.
A nonpersistent weapon hitting another weapon loses half the other's
current shields and expires at <=0 (clamped to 0). A persistent weapon
does not lose shields in this inner block. Nonpersistent against a
nonweapon expires; the apparent nonweapon quarter-shield subtraction
inside the nested branch is unreachable. The comment suggesting a
persistent weapon weakens is not the executable rule. Do not change
this without a compatibility decision. The direct projectile multiplier
and shield durability are distinct. Weapon/weapon same-ID same-parent-index
suppression (1812) does not compare parent signatures at that stage;
LASER.C:143–174 has a separate related-object filter using signatures.
Document this as another identity-sensitive observation; actual
destroyable resource combinations and shooter lifecycle remain to be
qualified independently, not a newly reproduced error here.

Persistent last-hit gating is **consecutive**, not an all-target set.
A,A is suppressed; A,B,A can hit A again. FVI per-movement ignore
list independently suppresses already handled candidates for later
queries in the same movement operation.

## 4. New historical defects

### COL-03 / [DOS #55](https://github.com/ixylon88/Descent/issues/55)
Object creation initializes last_hitobj=-1 (OBJECT.C:1469–1475).
The two persistent handlers check last_hitobj against only object index
(COLLIDE.C:1286–1293,1604–1608). OBJECT.H:359–367 includes no last-target
signature; deletion/allocator/creation replace identities at the same
slot (OBJECT.C:1246–1285,1417–1422,1524–1557).
Consequently a still-live shot can erroneously suppress the next
contact with a different target in its remembered slot. A=slot12,
signature71 then B=slot12, signature72 is a conditional source identity
counterexample, not a recorded game encounter. Use generation-aware
consecutive identity in patch15a; do not casually change historical
save layouts or replace it with an all-target blacklist. Runtime-only
state and restore policy need design.

### COL-04 / [DOS #56](https://github.com/ixylon88/Descent/issues/56)
Force damage selects killer source according to type; the subsequent
score award reads the same laser parent-signature field for *every*
other object (COLLIDE.C:533–548). Robot/robot and robot/player hull
handlers reach it with nonweapon control unions. The relevant four AI
bytes overlap PATH_DIR, SUBMODE, GOALSIDE, CLOAKED
(OBJECT.H:359–367,431–438; AISTRUCT.H:195–210) in historical little-endian
packed layout. These bytes are not a weapon owner signature. For a
zero-filled player control union an equality can be coincidental.
The predicate is type-inappropriate independently of actual frequency.
A numerical equal/unequal alias witness does not assert those exact
AI flag combinations occur in retail. Death counts and awarded score
are separate (COLLIDE.C:1263–1270). Require typed source attribution,
separate local/remote cases and decide nonplayer-credit compatibility
for patch15a. No change to network or scoring behavior in this PR.

### COL-05 / [DOS #57](https://github.com/ixylon88/Descent/issues/57)
PHYSICS.C:432,555 declares 100 integers; at 630 the list is empty.
Count increments before FVI and the limit is 8 for player, 3 otherwise
(701–710), but a returned proximity-weapon contact refunds the charge
(749–755). After a callback the moving object retries iff it is not
marked dead and (persistent or all three velocity components exactly
unchanged); such a retry appends the candidate slot (989–996).
The next query writes a -1 sentinel (719). A capacity of 100 integers
supports at most 99 entries with a terminator. There is no capacity
guard on either write; the charged counter does not bound free
selections. This is a source capacity-contract defect, not an observed
out-of-bounds execution, concrete retail contact pattern or crash.
Patch15a needs a deterministic capacity policy preserving ordinary
in-range semantics and separately qualifying actual runtime reachability.
The verifier checks capacity arithmetic only, never writes outside an
array. Earlier FVI path/visited bounds are separate issues.

## 5. Win64 static comparison

* [d1_robot_contact.cpp:25–29,104–121,151–178](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_robot_contact.cpp#L104-L121):
  full-vector ContactForce, quarter player response, full robot push,
  boss gate, difficulty rotation and quick-magnitude force damage.
  Static recipient stops the other body. [d1_robot_hits.cpp:313–323](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_robot_hits.cpp#L313-L323)
  surviving robot receives projectile impulse without additional force damage.
* Last-hit index is stored in each bolt (d1_laser.h:92); HitRobot and
  HitPlayer keep consecutive gates (d1_robot_hits.cpp:275–303,
  d1_robot_contact.cpp:130–136). Native robot creation inspected
  ([d1_robot_offspring.cpp:77–85](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_robot_offspring.cpp#L77-L85))
  appends a robot, not a general reused slot; level reset truncates
  runtime children (d1_robot_hits.cpp:110–114). Thus same-slot recycled
  robot generation is not present in the inspected append-only path,
  but must be re-audited with future slot reuse or save restore.
  No general proof covering all future lifecycle paths.
* RecordKill explicitly reconstructs the historical packed bytes for
  Contact attribution without union reinterpretation
  ([d1_robot_hits.cpp:184–208](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_robot_hits.cpp#L184-L208)).
  This preserves the historical comparison by design, not an
  accidental native aliasing defect. The scoring semantics need
  an explicit compatibility/correction choice.
* [ship_movement.cpp:39–83,175–203](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/ship_movement.cpp#L39-L83)
  and [d1_robot_hits.cpp:329–437](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_robot_hits.cpp#L329-L437)
  use dynamic ignore vectors, avoiding the specific fixed-array
  capacity defect (COL-05). Charged/free retries and survival remain
  a comparison obligation: pilot callback checks before/after
  velocity for robot/ordinary projectile, but Proximity gives FreeRetry
  independently of that check. Port projectile loop retries surviving
  hits and ignores candidate; this is not a proof of exact DOS gate
  equivalence. Robot/pickup move budgets likewise need actual caller
  comparison. Port projectile contacts filter same proximity category
  (d1_proximity.cpp:115–137), so do not equate every historical
  weapon/weapon case with the native port.

Existing audits [Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183),
[#178](https://github.com/ixylon88/Descent-Win64/issues/178) and timing
[#141](https://github.com/ixylon88/Descent-Win64/issues/141) remain open.
No new Win64 runtime bug asserted.

## 6. Reproduction and follow-up

Node.js (BigInt support), from repository root:

    node modern/tools/verify_d1_object_contacts.mjs

The same standalone no-dependency ECMAScript model was executed in the
available V8 tool runtime (no local shell available in this session).
It passed 240 impulse rows, 6 recipient policy controls, weighted point,
radius and quick-norm controls, 8 post-handler retry gates, 4 identity
and 4 consecutive-hit controls, 5 score witnesses and 4 capacity controls.
No reproduction of actual gameplay or capacity overrun. The source pin
files below were fetched by revision and again by listed Git blob ID;
all returned texts matched exactly. No local raw-file hash calculation
or original executable run; public CI will independently run the model.
The older test scripts are unchanged.

| Pinned source | Git blob |
| --- | --- |
| DOS MAIN/COLLIDE.C | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` |
| DOS MAIN/PHYSICS.C | `604b1fbc8448004ef84a8854af2d1d0951a66397` |
| DOS MAIN/OBJECT.C | `abecf7abceb472073d56a69375a301185520a731` |
| DOS MAIN/OBJECT.H | `8eba158be8a009a3813251c8ef04caabeb542788` |
| DOS MAIN/LASER.C | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` |
| DOS MAIN/FVI.C | `b80747581e13ce2c2af220b410a66d2cd896d925` |
| DOS MAIN/AISTRUCT.H | `e21563cfd7e3e5839e3c2672674fed3ff620916b` |
| Win64 src/core/d1_robot_contact.cpp | `590b336b11b4dc8b2c13afa11c5b9b6abe431f19` |
| Win64 src/core/d1_robot_hits.cpp | `1f2e625efd437b7d2e8cccea8a979de6b65166a8` |
| Win64 src/core/d1_laser.h | `abe3fa88b36f6629f737062cb9700333d2e7e458` |
| Win64 src/core/ship_movement.cpp | `c2c96a9900330d8a26b36548875833a8256acaa7` |
| Win64 src/core/d1_robot_offspring.cpp | `e39c0fdb5975c9f0778af0ef6735307fb26de5f7` |
| Win64 src/core/d1_proximity.cpp | `c96beb184b42f0989e9d6e06565127635886cef1` |
| DOS VECMAT/VECMAT.ASM | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` |
| DOS FIX/FIX.ASM | `b7d5498fdd115669902d87ad84b7833f72abf0ac` |

For runtime #301: capture mover/target (type, slot and generation),
true vs FVI radius, accepted centers and handler point, masses, raw
velocities, J before recipient policy, actual kick/rotation, flags,
shield deltas and points source, damage/expiry order, last-hit state,
remaining time, before/after velocity and charged/free retry counters,
ignore occupancy and final displacement/reconstruction. Pair the same
observed inputs, distinguish the moving recipient from the other's
later update. Keep #50 local DOS witness as initial boundary.
Next static slice: radial impulse and blast exposure/visibility, damage
falloff, secondary children and kill attribution paths, including
the pre-existing expiry bug DOS #48. No runtime checklist completion.
