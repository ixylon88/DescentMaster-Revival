# Registered D1: radial explosion exposure, visibility and owner identity

Continuation of [object contact impulses](D1_OBJECT_CONTACT_IMPULSES.md).
Pinned [DOS source](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1) and [Win64 source](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4).
See also historical research [#172](https://github.com/ixylon88/DescentMaster-Revival/pull/172)
(fixed-point prerequisites), [#173](https://github.com/ixylon88/DescentMaster-Revival/pull/173)
(wall explosion), [#179](https://github.com/ixylon88/DescentMaster-Revival/pull/179)
(parent consumers). This step separates source contracts and numerical
witnesses from actual gameplay. No new save-write gate.

## 1. Radial dispatch, effect allocation and recipients

[FIREBALL.C:147–259](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L259):
first allocate a fireball (OBJ_FIREBALL, CT_EXPLOSION, MT_NONE, RT_FIREBALL).
If allocation fails, return before the radial loop. If successful, the
positive maxdamage gate enables the entire loop, including force. Radius
must exceed distance; zero radius cannot admit a nonnegative distance.
A positive maxforce with zero maxdamage does **not** enter the loop.
The Vclip lifetime and visual size of the new explosion object do not
multiply the applied radial damage. The scan is over current object slots
in ascending order, with Highest_object_index reevaluated by the loop.

Eligible types: player, control centre and robot except when current
parent is a robot with the same robot ID. Weapons are explicitly excluded
to avoid secondary projectiles detonating siblings; powerups, debris, etc.
are also outside the radial predicate. The predicate reads the current
parent record for robots before distance and visibility, which gives
the previously tracked ownerless defect [EXP-01 / DOS #45](https://github.com/ixylon88/Descent/issues/45).
The scan does not first exclude exploding or marked-dead robot recipients.
Motion/rotation precede the nonnegative-shields damage gate; the downstream
robot helper additionally rejects already exploding. The player motion
also precedes downstream local-player, invulnerability, dead and end-level
damage gates. Consequently no damage is not equivalent to no impulse.
The reactor has damage but no radial force application in this switch;
COLLIDE.C:1089–1144 checks supplied owner index and current OBJ_PLAYER type,
network invulnerability and shield/death state separately.

[FIREBALL.C:274–318](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L274-L318) distinguishes the
outer wrapper: if source object is nonnull, the Smart-child selector is
requested even when the fireball allocation failed. This is a selector
request, not a guarantee of child generation (the selector checks SMART_ID)
or successful allocation. Expiry double dispatch remains
[EXP-02 / DOS #48](https://github.com/ixylon88/Descent/issues/48);
two requests are not necessarily two successful blasts.

| Producer | Peak damage | Radius | Peak force |
| --- | --- | --- | --- |
| Ordinary radial weapon | table strength S at difficulty | weapon damage radius R | S |
| Volatile wall impact | floor(S/4) + 10 | R + 30 | floor(S/2) + 5 |
| Player death | 50 | 40 | 150 |
| Every fourth exploding-wall effect | 4 | 20 | 50 |

Shown in fixed units (quarter/half truncate raw fixed integers).
Ordinary explosion uses weapon table strength, not current projectile
shield durability or direct-hit damage multiplier. Origin is the weapon's
current center (FIREBALL.C:288–301), while volatile wall impact supplies
the hit point (COLLIDE.C:895–908). Exploding walls supply owner -1 and null
source (FIREBALL.C:1262–1272). Allocation and per-object effects are separate
from visual lifetime; current damage is not spread across animation frames.

## 2. Quick metric, strict range, linear falloff and mass

FIREBALL.C:185–198 uses target and explosion centers only, not summed
target and explosion radii. Let Q=65536, offset u=p_target-p_explosion.
For sorted nonnegative absolute raw components a>=b>=c,
[VECMAT.ASM:424–471](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L424-L471) computes

    t = floor(b/4) + floor(c/8)
    d = a + t + floor(t/2)

d is the quick approximate distance, not Euclidean norm. It is
axis-permutation and sign symmetric (for bounded representable values),
but direction dependent relative to Euclidean radius. Example:
(4,3,0) has Euclidean norm 5, quick distance 5.125; (3,3,3) has
Euclidean norm sqrt(27), quick distance 4.6875. This is a cheap
historical approximation, not an independent bug. The range is strict
d<R, followed by visibility. With representable nonnegative raw
D_max, F_max and positive radius R:

    D(d) = D_max - floor(d D_max / R)
    F(d) = F_max - floor(d F_max / R)

This is the single signed multiply/divide kernel (FIX.ASM), for positive
values equivalent to ceiling the exact nonnegative linear falloff.
For D_max>0 and d<R, at least one raw unit of damage remains.
Outside or exactly at R there is no exposure. An invisible target receives
neither term; a traversable transparent wall does not attenuate the value.
For a player-death producer (50,40,150), d=20 gives damage 25 and force 75.

[VECMAT.ASM:628–655](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L628-L655):
the same quick metric normalizes u, then fixed multiplication scales
the components by F(d):

    n_i = trunc(u_i Q / d)
    J_i = floor(n_i F(d)/Q)
    inv_M = trunc(Q^2/M)
    delta_v_i = floor(J_i inv_M/Q)

The formulas are bounded fixtures (positive mass, representable
intermediates); no claim about out-of-range data or original CPU traps.
At exact coincident center d=0, normalization skips division, u is zero,
so radial impulse is zero despite maximal damage. A zero rotation vector
returns from PHYSICS.C:1197–1208. Quick-normalized vector need not have
Euclidean unit length; F(d) is not a guaranteed Euclidean impulse magnitude.
The same input impulse applied to different masses yields inverse-mass
velocity changes; no frame duration is multiplied into this instantaneous
kick. The unused pos_hit calculation at FIREBALL.C:197–198 is not a
second contact point used by this damage routine.

## 3. Visibility is a wall contract, not a render or projectile test

[LASER.C:456–483](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L456-L483) object_to_object_visibility
requests p0=source center, startseg=source segment, p1=target center,
raw radius 0x10 (=1/4096 unit), thisobjnum=source slot, no ignore list,
flags supplied by caller. FIREBALL.C:188 supplies FQ_TRANSWALL, without
FQ_CHECK_OBJS: other robots, weapons, and player hulls do not occlude.
Only HIT_NONE admits exposure; HIT_WALL blocks, other returns fail.

**Requested vs effective radius:** [COLLIDE.C:1978–2034](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1978-L2034)
initializes the matrix to RESULT_NOTHING and enables only selected
wall pairs. OBJ_FIREBALL vs OBJ_WALL is not enabled. [FVI.C:1094–1104](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1094-L1104)
sets rad=0 before wall tests when this pair is RESULT_NOTHING.
Thus the actual radial fireball wall query has zero radius, despite the
wrapper requesting 0x10. The weapon-source Smart selector uses the
same wrapper but its OBJ_WEAPON wall pair is enabled, so retains 0x10
at this stage (other existing FVI fallback/error paths are separate).
The wrapper is not the AI sight query or a render-frustum test.

[WALL.H:150–161,211](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L150-L161),
[WALL.C:175–187,203–260](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L203-L260),
[FVI.C:1149–1175](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1149-L1175) establish the permission
contract, after accepted face intersection:

| Current side | WID | Blast FQ_TRANSWALL | Projectile FQ_TRANSPOINT* |
| --- | ---: | --- | --- |
| Solid side, no child | 2 | blocks | blocks |
| External sentinel | 8 | blocks | blocks |
| Linked open/no wall | 5 | passes | passes |
| Enabled illusion (opaque/transparent) | 3 / 7 | passes | passes |
| Blasted, opened | 7 | passes | passes |
| Linked transparent closed/intact wall | 6 | passes whole side | only clear texel |
| Opening door (even without transparent bitmap flag) | 6 | passes whole side | only clear texel |
| Linked opaque closed/closing unflagged | 2 | blocks | blocks |

*Subject to ordinary projectile query and geometric hit conditions.
For texture classification, low 14 overlay bits == 0 selects base
BM_FLAG_TRANSPARENT; otherwise only overlay BM_FLAG_SUPER_TRANSPARENT.
This is the current side state/material, not image alpha or per-texel
sampling. If a valid portal is traversed, the query continues in its
neighbor; other opaque walls along the line still block the path.
An opening door may already pass blast sight before WID_FLY_FLAG
permits movement. An illusion can be visually solid yet physically pass.
The grate makes the distinction intuitive: a projectile striking a solid
bar can stop while a blast ray crosses the same classified side.
No claim that every level grate or door has a particular resource flag.
No wall traversal incurs per-wall damage reduction.

The existing FVI boundary/return-record defects and folded-side/texel
issues remain independent; this model takes admitted intersection
and doorway classification as inputs. It does not reconstruct the
historical geometry or demonstrate a particular retail blast ray.

## 4. Rotational input and owner defects

### EXP-04 / [DOS #58](https://github.com/ixylon88/Descent/issues/58)

[FIREBALL.C:223–241](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L223-L241) sets the angular
input from full J. Inside the identified-parent branch, lack of braces
means only X is conditional on killer != ConsoleObject; Y/Z are divided
by two for every identified parent. Then all three divide by two again.

| Source class | Linear force passed | Input to phys_apply_rot |
| --- | --- | --- |
| No parent | J | (Jx/2, Jy/2, Jz/2) |
| Local player parent | J | (Jx/2, Jy/4, Jz/4) |
| Other identified parent | J | (Jx/4, Jy/4, Jz/4) |

Integer truncation on each division. The anomalous self-owned Y/Z
attenuation was already verified in [#172](https://github.com/ixylon88/DescentMaster-Revival/pull/172);
it now has its own patch15a ticket. The comment describes an extra
reduction for another owner, not two coordinate axes for self.
A bounded example J=(8,8,8) gives input (4,2,2) for self,
(2,2,2) for other and (4,4,4) for none. This is **rotation input**
only, not finished angular velocity. Translation uses full J in all
three cases. PHYSICS.C:1239–1266 and 1197–1234 compute rotation rate,
orientation-dependent pitch/heading differences and saturate the result.

Robot blast rotation uses -2*(7-difficulty)*J_i/8 before phys_apply_rot
(FIREBALL.C:204–211); the direction points toward the blast. Unlike
bump_this_object, this path is not gated by the boss flag or persistent
flag. A still-present exploding hull may get the motion before damage
is rejected. No change to those historical policies here.

### EXP-05 / [DOS #59](https://github.com/ixylon88/Descent/issues/59)

Weapon creation stores the parent type, slot and signature
(LASER.C:304–318); the radial wrapper passes only parent slot
(FIREBALL.C:288–301). The current robot ID/type test does not qualify
that slot's generation. General allocator/free/deletion/creation
(OBJECT.C:1246–1285,1417–1422,1524–1557) can replace an identity in that
slot. An old robot's surviving radial weapon could then be filtered
using a different robot ID or a nonrobot type, so the set of affected
robots changes. Even deletion with no reuse removes current robot
classification. A conditional source witness, no measured lifetime or
level sequence. This is distinct from EXP-01 (parent=-1); the slot may
be valid and occupied. Current parent index is also carried to the
reactor and kill-source consumers; local score grants on robot death
require source object != NULL and parent index == local player slot,
not a new signature test. Do not equate damage, death count, score or
reactor permission. For patch15a decide generation-qualified live
ownership and unavailable old owner policy; stored parent type is not
a cached launch robot ID. Do not fabricate one.

### EXP-06 / [DOS #60](https://github.com/ixylon88/Descent/issues/60)

FIREBALL.C:223–241 leaves killer=NULL for ownerless radial player damage;
COLLIDE.C:1696–1698 also calls player damage with NULL for materializer.
On accepted local lethal damage COLLIDE.C:1575–1592 subtracts killer
from Objects unconditionally. A null pointer does not belong to that
array: the operation cannot promise a meaningful object index or -1.
[PLAYER.H:225](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L225) documents -1 for no killer;
GAMESEQ.C:493,548,593 initializes it. This is a source defect independent
of EXP-01's robot filtering; actual original result is not inferred.
The desired no-killer value is explicit -1 if absent, with valid identity
for real killer. MULTI.C:2263–2273 serializes a negative killer as -1
but MULTI.C:626–630 rejects negative killer in the tally function; that
downstream sentinel policy needs separate network qualification. Do not
claim a network tally fix from storing -1 alone. No out-of-bounds
execution/pointer subtraction is performed in the verifier.

## 5. Pinned Win64 source audit

* [d1_explosion.cpp:175–212](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_explosion.cpp#L175-L212):
  positive damage/radius, quick distance and strict range, whole-wall
  visibility, fixed linear falloff and zero-displacement guard. Explicit
  code preserves historical player-axis asymmetry (EXP-04); this is a
  compatibility decision, **not an accidental missing native brace**.
  Any correction requires a separate compatibility decision; no such
  switch was verified here. Full translation remains unchanged. D1Flash::Damage (162–166) calls player.ApplyDamage
  with amount, not a killer pointer, so no null subtraction occurs in
  the inspected single-player path (EXP-06). Attribution coverage for
  future multiplayer/restore remains an audit, not a proven full fix.
* [d1_collision.cpp:517–522](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_collision.cpp#L517-L522)
  passes 0x10 to ObjectVisible unconditionally, with whole-wall permission
  and no object list. This matches the requested historical wrapper
  radius, but **not** the effective fireball wall radius 0. Near a wall
  or folded side the geometric predicates can differ. The analytic
  clearance controls only establish that 0 and 16 are distinct radius
  contracts, not actual paired FVI results. Compare a separate effective
  fireball query, without changing weapon-source visibility or AI sight.
* [projectile_walls.cpp:196–242](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/scene/projectile_walls.cpp#L196-L242)
  whole-wall Transparent delegates without pixel query to Passes, uses
  current door/material, and tests exact render|render_past class before
  optional UV/texel test for projectile Allows. This preserves the
  whole-wall versus texel distinction; actual resource/geometry
  equivalence remains unmeasured.
* [d1_laser.cpp:646–706](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_laser.cpp#L646-L706) uses explicit
  ownerless wall effects and player/robot owner enum; robot filter uses
  native type metadata for owner robot slot. Native AppendRobot
  (d1_robot_offspring.cpp:77–85) appends rather than recycling an old
  general object slot. Thus the exact EXP-05 recycled-generation defect
  is not present in the inspected append-only path; dead owner metadata
  can persist, unlike DOS current-slot classification. Verify future
  recycling and restore. Wall effect path does not consult owner -1
  as a robot slot. Player/reactor/robot ordering differs from raw
  historical global ascending slot scan; actual consequences should be
  observed, not declared a new bug.
* [d1_robot_contact.cpp:181–197](https://github.com/ixylon88/Descent-Win64/blob/4f2e308a4219d6fb6912e4ce542d4356b14495e4/src/core/d1_robot_contact.cpp#L181-L197)
  pushes even boss/still-present hull, applies rotation and damage.
  d1_laser.cpp:770–771 retains the two original expiry Impact calls:
  the pre-existing EXP-02 audit is still important for reference vs fix.
  d1_laser.cpp:700,706 adds visual impact and requests Smart split after
  radial responses; allocation policy may differ from original fireball
  gate. Compare explicit capacity/exposure/selector outcomes next.

Existing [Win64 #183](https://github.com/ixylon88/Descent-Win64/issues/183)
(explosion/lifetime), [#178](https://github.com/ixylon88/Descent-Win64/issues/178)
(FVI/visibility), [#182](https://github.com/ixylon88/Descent-Win64/issues/182)
(door phase), [#156](https://github.com/ixylon88/Descent-Win64/issues/156)
(robot scoring) remain open. No new native crash or measured discrepancy
claimed.

## 6. Reproduction and follow-up

From the repository root with Python 3 (checked 3.12.16):

    python3 modern/tools/verify_d1_radial_exposure.py
    python3 modern/tools/verify_d1_radial_exposure.py --historical <historical-export> --win64 <port-export>
    node modern/tools/verify_d1_object_contacts.mjs
    python3 modern/tools/verify_d1_wall_response.py
    python3 modern/tools/verify_d1_wall_materials.py

First command requires no game resources; optional roots verify exact
raw Git blob bytes using source IDs embedded in script. The actual
local run verified 13 DOS and 7 Win64 sources, 648 falloff/visibility
rows, 184 quick norm sign/permutation/normalization cases, 16 doorway,
32 visibility, 16 material and 8 radius/clearance controls, 1029 signed
rotation input cases, 6 owner, 4 attribution and 4 allocation controls.
All three preceding verifiers passed locally. The #304 SVG was rendered
and inspected now that the shell is available again; its historical
report is not silently rewritten. No original or native port gameplay
run, only bounded data-free models and byte-exact source inspection.

| Pinned source | Git blob |
| --- | --- |
| DOS MAIN/FIREBALL.C | `8dcc41ebacbeb04e8ae41509917326d725779b84` |
| DOS MAIN/COLLIDE.C | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` |
| DOS MAIN/LASER.C | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` |
| DOS MAIN/OBJECT.C | `abecf7abceb472073d56a69375a301185520a731` |
| DOS MAIN/FVI.C | `b80747581e13ce2c2af220b410a66d2cd896d925` |
| DOS MAIN/WALL.C | `1112ebf08c652a60a7de5b42269fd1e0400de4f9` |
| DOS MAIN/WALL.H | `a2520988bda01a011d64565356276f25c4c0969e` |
| DOS MAIN/PHYSICS.C | `604b1fbc8448004ef84a8854af2d1d0951a66397` |
| DOS MAIN/PLAYER.H | `a5c8dd4d9a9d9036637b49c754f66189bec873dd` |
| DOS MAIN/MULTI.C | `df5d76a818424d5e8f377f4fc12ae03522d64b95` |
| DOS MAIN/GAMESEQ.C | `5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f` |
| Win64 src/core/d1_explosion.cpp | `b279f1cdb44f49d06a12f5078475729a32d29179` |
| Win64 src/core/d1_robot_contact.cpp | `590b336b11b4dc8b2c13afa11c5b9b6abe431f19` |
| Win64 src/core/d1_robot_hits.cpp | `1f2e625efd437b7d2e8cccea8a979de6b65166a8` |
| Win64 src/core/d1_collision.cpp | `2a4a076895381d6f0b8edd44cff00c95abbcdb9f` |
| Win64 src/core/d1_laser.cpp | `15371450ec538e26c8096886cf7e7e1c2df576d8` |
| Win64 src/core/d1_robot_offspring.cpp | `e39c0fdb5975c9f0778af0ef6735307fb26de5f7` |
| DOS VECMAT/VECMAT.ASM | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` |
| DOS FIX/FIX.ASM | `b7d5498fdd115669902d87ad84b7833f72abf0ac` |
| Win64 src/scene/projectile_walls.cpp | `d07f7f4a18760aa5ea557c902ce508a30f32a7f1` |

For runtime [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301):
record request/allocation outcome, producer, origin and actual segment,
source type/slot/signature and current owner identity, candidate type,
shield/mass, quick distance and range, raw requested/effective FVI radius,
wall and live door/material class, whole-wall/texel flags, query result,
force/damage/rotation input, recipient velocity before/after, damage
gate, death/score/attribution, and dispatch/child counts. Capture
ordinary, volatile, player-death, and environmental blasts separately;
include zero/strict boundary, opaque/grate/opening/illusion, self/other/no
parent, same/different robot type, and live/exploding recipient controls.
The first DOS witness remains [DOS #50](https://github.com/ixylon88/Descent/issues/50).
Next static step: Smart-child candidate selection after blast, random
draw order, owner propagation under deletion/reuse, capacity, initial
bounce/target updates and expiry dispatch. No runtime checklist completion.
