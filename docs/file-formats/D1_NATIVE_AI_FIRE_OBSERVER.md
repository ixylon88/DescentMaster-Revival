# D1 native ordinary tick: selected muzzle, committed shot and KI-23

Continuation of [#322](D1_NATIVE_AI_PATH_OBSERVER.md). This
step reaches actual ordinary ranged-robot firing, public callbacks
and the resulting projectile/flash/light state, without changing
production code or implementing another game controller.

## Pins and historical source relationships

DMR dev at start: merged [#322](https://github.com/ixylon88/DescentMaster-Revival/pull/322),
`4c7a253e89617bac3f54d2640be5b2c4a0642a87`; both public CI runs
successful. Win64 dev still
[2ae0d927d90aabe1115544387496e0088be4687f](https://github.com/ixylon88/Descent-Win64/tree/2ae0d927d90aabe1115544387496e0088be4687f)
(0.0.116 package 34, #227; unchanged
[evidence manifest](D1_NATIVE_TICK_EVIDENCE.json), 83 blobs / 44
implementations). No checkpoint capture/restore; active AI
and pending alerts still outside this pin's checkpoint admission.

Historical DOS source `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
local MAIN/AI.C (85a092e4844ff0f3ff17405438052a91883ce876) and
LASER.C (4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647) checked
against pinned Git blobs; ROBOT.C read directly at the same pin
(d26a561ffb0b267f6afe396164fdf1284b27958f).
Static relationships only, not a DOS executable measurement:

- [ROBOT.C:169–214](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.C#L169-L214):
  model-local gun point transformed up the submodel hierarchy,
  then transformed and translated into world coordinates.
- [AI.C:2805–2814](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2805-L2814):
  choose muzzle if due and distance/weapon guards pass; otherwise
  zero the coordinate and observe from body.
- [AI.C:2634–2680](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2634-L2680):
  ranged visible firing checks aiming and selected gun, skips the
  actual firing call if the gun point is all-zero, then sets recoil
  and increments the gun cursor. The zero sentinel is also a valid
  world point, hence KI-23 below.
- [AI.C:1237–1247](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1237-L1247):
  burst clock resets to min(Q/8, wait/2) before the burst ends,
  otherwise wait and rapid count zero.
- [AI.C:1285–1399](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1285-L1399)
  and [LASER.C:419–451](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L419-L451):
  ranged firing proposes a shot and separate point-ray muzzle
  qualification may refuse the launch; the historical caller
  still raises awareness and schedules the clock after the creation
  call. The native port's earlier muzzle rejection differs; do not
  conflate this with an additional source bug. Motion-leading defect
  is already [DOS #11](https://github.com/ixylon88/Descent/issues/11)
  / [Win64 #150](https://github.com/ixylon88/Descent-Win64/issues/150).
  Historical homing, melee, cloak, animated gun and multiplayer
  variants are not measured here.

## Six controlled native fixtures

Reuse the synthetic four-room corridor and mixed ABC door sequence,
one live Still guard in slot 0, identity orientation, zero translation,
normal AI enabled, no animation asset. Unlike #322 this guard has
two synthetic guns and an ordinary non-homing, non-persistent
weapon. Difficulty 4 makes the aim-error amplitude zero while
the implementation may still consume its private random draws;
no RNG equivalence assertion. Q=65536, speed 2Q, life Q/16=4096,
length Q (visible placement offset Q/2), radius Q/4, strength Q.
No damage radius, no sound ID, synthetic flash clip 3 and size Q.
Root-part mounts only; no submodel transforms measured.
Firing wait Q/2, burst count 3, 60 ordinary fixed ticks/sec.
Short life and slow speed ensure no physical contact before expiry.
All positions/orientations remain exactly fixed in each run, no
physical shot hit, cloak, robot damage or pilot damage.

| Case | Robot z | Pilot z | Local gun 0 / 1 | Admission |
| --- | ---: | ---: | --- | --- |
| clear | −1 | 13 | z=2 / z=4 | both inside room 0 |
| origin | −2 | 12 | z=2 / z=4 | both geometrically legal; first world point zero |
| blocked-mount | −1 | 13 | (21,0,2) / z=4 | first beyond solid x=20; second legal |
| portal-sight | 0 | 40 | z=2 / z=4 | both in room 0; A initially blocks target |
| portal-muzzle | 0 | 40 | z=21 / z=22 | exaggerated test mounts cross A into room 1 |
| fire-disabled | −1 | 13 | z=2 / z=4 | explicit fire control off, AI still active |

The translated pair has identical offsets/relative target and
direction, same clear room. These are artificial legal collision
geometry and accepted model definitions, not claims about the
frequency of such positions or mounts in shipped assets.
For the portal cases A opens at tick 80. The long-mount fixture
is deliberately exaggerated to isolate segment assignment.

Native ordinary [UpdateRobot](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L403-L425)
selects the gun when ready, separately validates its muzzle,
computes sight from the candidate or body fallback, and rotates
on ready rejected sight/muzzle. [Actual firing gate](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_ai.cpp#L548-L555):
valid room, visibility 2, nonzero muzzle and aiming condition.
[FireRobot / LaunchEnemy](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_fire.cpp#L23-L118)
select the next gun, schedule burst, place actual bolt and produce
flash/light/callback/alert. [RobotMuzzle and RobotSight](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_collision.cpp#L523-L556)
are measured separately at endpoints using the fixed pose and live
mask; the candidate-query is not an assertion that the internal
controller checks a muzzle during cooldown. Public shot callbacks
and actual bolt records establish emission, not a logical pose label.

## Actual emissions and retry/clock behavior

| Case | Actual committed ticks | Count |
| --- | --- | ---: |
| clear | 1,9,17,47,55,63,93,101,109 | 9 |
| origin | none | 0 |
| blocked-mount | 2,11,20,51,60,69,100,109,118 | 9 |
| portal-sight | 80,88,96 | 3 |
| portal-muzzle | 80,88,96 | 3 |
| fire-disabled | none | 0 |

Clear first launch: gun 0, world z=1 (65536 raw), room 0, then
gun 1, rapid 1, next_fire=8192, goal Recoil. Second shot gun 1
at tick 9, rapid 2; third gun 0 at 17 resets rapid 0 and
clock=32768, next launch 47. Physical firing wait is tick-quantized:
absolute deadline T(n)>=D, T(n)=floor(nQ/60), and D=T(birth)+
8192 or 32768. At tick 2 no new shot, clock 7100, pose still
not an event marker. At the blocked-mount tick 1 body sight 2,
candidate room -1, no shot, clock -1092 and gun moves 0→1.
At tick 2 legal gun 1 fires and resets short clock; every
later due blocked gun attempt costs a tick but not a new burst
unit or clock reset. This is native ordering, not a DOS parity proof.

Both portal cases attempt alternating mounts while blocked
(79 is the last blocked tick, next gun 1, raw clock -86289).
For the short mount the muzzle query is room 0 even before
opening, but the sight query is false. For the long mount
the muzzle query itself is -1 while A is closed; after opening
it is room 1. Both fire precisely at 80 using gun 1; bolt
and flash/light are in room 0 or 1 respectively, while the
robot remains in room 0. First-birth z: 297096 vs 1476744
raw, distinct from flash z=262144 vs 1441792, respectively.
The zero and disabled controls maintain logical Fire (5) with
no Recoil goal from actual emission and no bolt or muzzle effect.

## KI-23: valid world zero is not "no selected gun"

Given identity orientation, local muzzle offset (0,0,2) and
world centre (0,0,-2), the valid gun point is (0,0,0).
In the native origin fixture it is accepted by the independent
actual RobotMuzzle query (room 0), sight 2, ready, forward aim
and positive weapon configuration; **no projectile is created**.
Over 120 ticks gun remains 0 (the second independently legal
mount is never reached), logical Fire, next_fire=-131072,
rapid 0, no callbacks/bolts/flashes/lights. Translating both
bodies by +1z gives the clear fixture's nine actual emissions.
This is a demonstrated native defect for the tested stationary
geometry, not a claim that every robot is permanently disabled.
It is distinct from a genuinely blocked muzzle, which advances
gun 0→1 at the due tick without consuming a shot.

Historical ROBOT.C produces the same legal world-zero value;
AI.C tests the coordinates to decide that no gun was selected.
Upon the ranged visibility-2 branch, it suppresses the call
even if all real eligibility conditions hold, then still rotates
the gun/recoils. That is a confirmed static logical ambiguity,
not evidence of retail occurrence or identical native stalling.
The proposed fix is to distinguish explicit selection validity
from position and retain the other firing/visibility gates;
the homing branch needs separate qualification. No production
patch is part of this research PR. New independent
[DOS #105 / KI-23](https://github.com/ixylon88/Descent/issues/105)
(target `patch15a`) and
[Win64 audit #229](https://github.com/ixylon88/Descent-Win64/issues/229)
track both versions. Existing aiming issue is not a duplicate.

## Birth tick and finite-precision continuation

[FlightSimulation](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/flight_simulation.cpp#L294-L321)
moves robots before projectiles. Each visible bolt in this
fixture starts at muzzle z+Q/2 before movement (length Q,
offset zero), then moves and loses life in the **birth tick**.
The public tick endpoint is not raw birth state. Actual first
clear shot sampled after tick 1: z=100488, life=3004, slot 0,
owner robot 0, room 0; initial muzzle-light remaining=20753
(Q/3 floored minus 1092); flash age=1092 at z=65536.
The subsequent lifetime sequence 3004,1912,820, then
retired at tick 4; no collision. Slot 0 reused at tick 9
with different muzzle/flash; this is storage identity, not
an event identity. Full projection includes all bolt fields,
flash entries and the ordered eight light records; ninth
clear emission overwrites light slot 0 at 109. After expiry
light position/segment may remain, but remaining=0. First
flash retires at tick 120 (two seconds including birth).
No actual sound or renderer presentation.

The first exploratory position oracle assumed constant speed;
a too-tight velocity assumption failed on tick 2. Source
[MoveBolt:322–432](https://github.com/ixylon88/Descent-Win64/blob/2ae0d927d90aabe1115544387496e0088be4687f/src/core/d1_robot_hits.cpp#L322-L432)
reconstructs velocity from rounded displacement even for a
clear trajectory. The exact independent positive integer oracle
uses Q, integer dt=1092/1093, displacement
`d=floor(v*dt/Q)`, position `z'=z+d`,
`v'=floor(d*floor(Q^2/dt)/Q)`. No native math helpers used
in the recurrence. For first clear emission:

| Tick | raw z | raw velocity | life |
| ---: | ---: | ---: | ---: |
| 1 | 100488 | 131071 | 3004 |
| 2 | 102671 | 131011 | 1912 |
| 3 | 104853 | 130951 | 820 |

The final recurrence passed exact values at all live endpoints.
Not a new speed bug classification, no long flight or FPS
equivalence claim; preserving actual velocity and lifecycle
at the committed boundary matters. Restoring from the muzzle
and nominal definition speed alone is not equivalent to this
observed endpoint. The shot input/decision, owner/slot,
cooldown/burst/gun, life/position/velocity and effects are
separate. No persistence format decision.

## Verification and limitations

[External observer](../../modern/tools/d1_native_tick_observer.cpp)
and unchanged [verifier](../../modern/tools/verify_d1_native_tick_observer.py):

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan.
Unchanged manifest verified, both builds passed with byte-identical
stdout, all previous cases rerun. Six cases × 120 ticks, 24
actual OnRobotShot callbacks in full runs, matching same
per-prefix callback counts, 1440 new state and 720 report
comparisons; six local comparator mutations (bolt position,
owner, life, flash age, light time, stuck gun) and six resets.
All sampled values also compared across repeated reads and
fresh bound/unbound uninterrupted prefixes. Cumulative 45372
state / 22506 report comparisons, 93 mutations per build;
previous 2520 geometric query sets separate. SVG rasterized
and visually checked.

W11 actual ordinary fire/muzzle decision and W08 projectile
birth/short clear expiry, W02/W03 projected read/tick coverage
extended, no entire family closed. No actual impact, damage,
multi-robot or render, private CI, original assets, retail DOS
or Windows gameplay, or actual capture/restore. Related
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#150](https://github.com/ixylon88/Descent-Win64/issues/150),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177),
[DOS #105](https://github.com/ixylon88/Descent/issues/105)
and [Win64 #229](https://github.com/ixylon88/Descent-Win64/issues/229).
Next: actual projectile movement to wall/player contact,
damage, retirement and owner/reflection consequences with
separate hit/expiry qualification.
