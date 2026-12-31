# I3: external observations of visibility, laser warnings, motion and restore

Follow-up to [controlled I1/I2](D1_CONTROLLED_CLOCKS_AND_RESTORE.md)
and [research tracker #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
Two complementary private fixed-cycle DOS research archives: five view/shot
routes and eight movement/restore routes, each two sampled runs and one
sampling-disabled control. The latter is not a retail test.

![I3 visibility, weapon, path and restore phase comparisons](../research/figures/d1-i3-external-observations.svg)

## Provenance and reproducibility

- Historical DOS source [f6fb1c30a067](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1);
  I0 reports, complete original approach bytes and runtime metadata equal
  to I1 timing. Reference program SHA-256
  `bcac1725cc9b20a6e78b1fbbdebad795c7a0c335ba225a5fe66322e261d2cf66`.
  No additional guest hook, write or trace; external sampling at backend
  yields using linked offsets.
- View producer [Win64 #285](https://github.com/ixylon88/Descent-Win64/pull/285),
  checked at [2195c48b577c](https://github.com/ixylon88/Descent-Win64/tree/2195c48b577c24788bf95e72474322eb4c330303);
  motion producer [#286](https://github.com/ixylon88/Descent-Win64/pull/286),
  checked at [956dc0b2f7e1](https://github.com/ixylon88/Descent-Win64/tree/956dc0b2f7e1159e0ce6aa71b7a87df0b63cf584).
  Exact Python tool blob IDs checked in the independent verifier.
  Fixed 32000 cycles; Node 24.24.0, Python 3.12.16, emulators 8.5.3,
  pngjs 7.0.0, UTC, eight virtual clock reads/ms.
- 206 + 282 manifest-covered payloads, 39 captured runs (26 sampled,
  13 blind). Both sampled exports are identical per lane; every shared
  blind export is byte-identical. The earlier reference view matches
  I1 timing after removing only the new view group and coalescing
  unchanged projections. The common motion seed is exactly the view
  turn route's saved endpoint; only expiry uses the original approach.
  All three cheat-enabled routes are isolated disposable copies:
  sham, cloak and expiry. All other routes use ordinary game rules.
- Read-only [independent verifier](../../modern/tools/verify_d1_i3_observations.py)
  and both original producer readers PASS. No guest build/replay or
  private save, image, executable or raw log added to Git.
  Each non-warm route has an independently matched start and end DGSS
  projection, including object generation and local AI. Warm matches
  the saved state on both sides of the actual rewind. The verified
  layouts are bounded DGSS v7, ordinary level 1, skill 2, 285 segments,
  264-byte objects, 184-byte local AI, 2500 16-byte point records,
  eight 16-byte cloak records. These are not generalized format admission.

## 1. Distinguish frame publication, clock advance and AI outcome

All times and vectors below are raw signed 16.16 unless specified;
Q = 65536. A frame label is not an advance ordinal or an instruction
timestamp. Repeated yields with unchanged GameTime can show new writes.
One render-only frame occurs in every view route. The five routes
contain 196, 231, 229, 229, 228 positive advances = 1113.
The eight motion routes contain 52, 50, 142, 187, 197, 201, 694, 46
positive advances = 1569; warm has an additional rewind (not an
advance), and its 46 include outgoing and resumed flight.

In every view route, robot slot/signature 8/8 (type 2, id 3) has
previous_visibility 2 with time_player_seen equal to GameTime at frame
69, mode 3 at 70, and first changed position with nonzero velocity at 71.
This is ordered external evidence, not the exact FVI caller/outcome
or proof that all objects are updated at each renderer publication.

The three controlled fire routes share all earlier advance projections
with the turn-only route. Press durations are 40 virtual ms, with the
same virtual wait boundaries. At the resolved press, native timing
already differs:

| Route | Frame | Turn dt / GameTime | Shot dt / GameTime |
|---|---:|---|---|
| wide | 203 | 2604 / 631775 | 2603 / 631774 |
| early | 209 | 3722 / 650571 | 3724 / 650573 |
| shot | 212 | 2836 / 660293 | 2838 / 660295 |

[OBJECT.C:737–760](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L737-L760)
rotates robot center into view coordinates, rejects behind-camera
points, then checks absolute x and y against 4Q, **not** x/z or y/z.
For each chosen pilot-eye sample we independently evaluate the fixed
point dot product of the robot-minus-eye vector with the three sampled
view axes (shift right 16). All have positive z. This is a geometric
check at the sampled camera, not pixel-exact projection or a proof that
the sampled camera is the one at the actual warning write.

| Route | Camera point [x,y,z] | Final fired bolt slot/signature | Warning | Robot shields |
|---|---|---|---|---|
| wide | 577135, 452536, 464078 | 76/117 | no | 25 → 25 |
| early | 231899, 219568, 808409 | 67/121 | yes | 25 → 25 |
| shot | 121636, 114669, 859282 | 64/122 | yes | 25 → 15 |

All three reset then publish a list containing robot slot 8 at the
press clock, and provide a pilot camera sample. Wide's pilot camera
sample is in the next frame at the same clock. Early and shot bind the
warning to the actual pilot bolt (slot, signature and creation clock),
not just an index; each salvo has two distinct pilot bolts. On early,
warning frame 209, velocity update 210 with the bolt present and
fired flag cleared, bolt absent and warning cleared at frame 211.
Shot corresponds to 212, 213, 215, then damage at frame 215 in a
later sample. Initial zero warning points at the pilot and does not
mean a valid weapon; sentinel -1 disables regardless of retained
signature. No warning in view/turn.

Source contrasts: [RENDER.C:831–838](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L831-L838)
publishes slot indices, [RENDER.C:2016](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L2016)
clears count; [LASER.C:822](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L822)
sets fired slot; [AI.C:1618–1666](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1618-L1666)
checks weapon type, signature, field of view, laser direction and
distance. List membership is neither confirmed pixel visibility nor
the warning predicate nor proof of a hit. A changed velocity does not
by itself prove that the evasion branch executed; the actual caller
and exact intra-frame order between unsampled writes remain open.
Do not conflate this warning with the stale index homing acquisition
defect [VIS-01 / DOS #40](https://github.com/ixylon88/Descent/issues/40).

## 2. Motion and contacts: separate controls

Same exact turn seed, bump/coast match through advance 5, bend/straight
through 48, cloak/sham through 35; equal declared wait boundaries,
not generally equal later steps. Coast has no corresponding contact.

In bump, three distinct clocks show paired nonlethal shield losses
and a PA_PLAYER_COLLISION event at the pilot position, plus all eight
shared cloak records refreshed with that clock/position. At least one
sampled contact is close to the sum of object radii (within Q/256),
not a reconstruction of the continuous collision solver.

| Frame | Pilot shield loss | Robot shield loss |
|---:|---:|---:|
| 23 | 44001 | 234676 |
| 28 | 18616 | 99287 |
| 29 | 3540 | 18884 |

[COLLIDE.C:1052–1065](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1052-L1065)
publishes awareness, invokes robot-hit logic, then bumps.
[COLLIDE.C:521–641](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L521-L641):
force F, mass m, damage approximately |F|/(8m), ship receives F/4
and normal robot damage is halved. Saved masses are 4Q and 1.5Q.
Therefore robot/pilot damage ratio is approximately
2m_p/m_r = 16/3, subject to integer truncations and quick magnitude.
Each measured pair agrees within eight raw shield units. Not a proof
of a particular FVI intersection, actual force vector, or a lethal
score path (existing COL-04 is separate).

## 3. Path ownership and successive AI estimates

Bend: after chase/visibility loss, allocation 8 has length 7, direction
+1, goal 25 and point segments 14,15,15,24,24,25,25. Cursor indices
0..6 observed at frames 56,62,72,88,105,117,132. Actual segment visits
match the deduplicated route. Straight control retains cursor zero.
At frame 143 allocation 15 starts with length 13, cursor zero:
25,24,24,15,15,14,14,12,12,8,8,16,16; visibility 2 and chase at 153;
later allocation at 154 is a separate interval. This reinforces
the need to preserve active length, cursor, direction and point
coordinates, not just robot segment or a raw pool offset.
[AIPATH.C:878–879, 952–1044](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L952-L1044)
consumes and bounds the cursor; no pool-exhaustion or save-overwrite
case here (existing KI-06 / DOS #15).

[AI.C:1831–1845](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1831-L1845)
uses slot modulo 8, not one estimate per robot; strict delta > 2Q
followed by random displacement. [AI.C:3550–3584](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3550-L3584)
refreshes all slots for particular awareness events. Cloak activation
sets all eight to the same position/time, then estimates separate.
The sham control enables cheats but does not activate cloak.
Cloak slot zero updates at start+131438, +264002; expiry route updates
14 times. No precise caller attribution: slot zero is shared.
The expiry lane brackets [GAME.C:2078–2098](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2078-L2098)
strict > 30Q: last earlier clock 1966072 (8 raw units before the
threshold 1966080), off at 1969212 (3132 raw after).
The native step is 3140 raw; no exact instruction-time or retail
timer claim. The cheat activates the normal timed flag but does not
establish the full pickup/expiration path in a retail game.

## 4. New independent restore defect: RST-10

Same exact moving turn save at GameTime 691040; both observed states
contain the saved player and robot velocity before final initialization.
Compare the last sample **at the restored clock before the next
positive game advance**, not flight displacement after unequal dt.

| Raw vector | Saved value | Menu restore | In-flight restore |
|---|---|---|---|
| Pilot velocity | [-221899,112622,923] | [0,0,0] | [-221899,112622,923] |
| Robot velocity | [234032,-47985,115193] | same | same |
| Next dt | not the comparison anchor | 13107 | 2690 |

[STATE.C:920–938](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L920-L938)
reads the stored object table. Menu load then enters game with
[GAME.C:2712–2714](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2712-L2714)
calling fly_init. [GAME.C:2001–2010](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2001-L2010)
zeros ship velocity, thrust, rotational velocity and rotational thrust.
The in-game [Alt+F3 path](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3576)
does not go through that game-entry call. Only linear velocity was
observed here; other clears are source-derived. Both next steps have
neutral controls. Warm reload also briefly shows an empty robot type
while the restored clock is already published; do not infer a
consumer of that intermediate state (known RST-09/DOS #120).

This loss of serialized movement is an independent context-dependent
restore defect, not merely a different frame length: [DOS #128
RST-10](https://github.com/ixylon88/Descent/issues/128) targets patch15a,
with normal new-game/new-ship reset preserved. No historical or
reference branch change. The Win64 [audit #288](https://github.com/ixylon88/Descent-Win64/issues/288)
finds structural avoidance at the current native checkpoint boundary:
[FlightState](https://github.com/ixylon88/Descent-Win64/blob/26ab3874ad54205da9fc801753769431477e0fe2/src/core/flight_physics.h#L35-L36)
contains linear and angular velocity;
[capture and restore](https://github.com/ixylon88/Descent-Win64/blob/26ab3874ad54205da9fc801753769431477e0fe2/src/core/flight_checkpoint.cpp#L635-L718)
copy complete ship state after baseline validation, not via a second
flight initialization. Durable DIFF (#177) and both future load
entry points require explicit regression coverage. Not a verified
Win64 runtime bug. DMR should read the stored state without silently
zeroing vectors based on assumed load mode.

## 5. Scope and next step

The new checker derives projections from saves and raw samples, tests
577135 etc. via dot products, bounds path slices, checks force ratio,
cloak interval and pre-step restore difference, and rejects five
mutations (blind export, robot generation, path length, applied clock
and warm velocity). Both producer offline reports independently
regenerated from the bounded private archives. No claim of complete
AI/FVI coverage, elapsed host timing, arbitrary save validity,
retail equivalence or native Win64 equivalence. Continue with I4
door/visibility/timing and preserve separate phase and identity
contracts; no extra private Actions runs.
