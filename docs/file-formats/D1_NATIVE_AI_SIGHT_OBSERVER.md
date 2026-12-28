# D1 native ordinary tick: scheduled robot sight and retained awareness

Continues [the door-permission consumer witness](D1_NATIVE_DOOR_CONSUMER_OBSERVER.md)
([#319](https://github.com/ixylon88/DescentMaster-Revival/pull/319), merged
bdea31d7db37be0d1b9c7d2815e75a30ba323215). The previous direct
RobotSight tests did not dispatch an AI decision. This experiment
uses the actual ordinary FlightSimulation tick with a bound D1Laser,
D1Pickups and a live ordinary robot. No production modification.

> This report refers to the package-33 checkpoint boundary and manifest at
> [the merged #320 revision](https://github.com/ixylon88/DescentMaster-Revival/blob/d6ad632d55e7f3be24186e8ccf229450e5aa9ef5/docs/file-formats/D1_NATIVE_TICK_EVIDENCE.json).
> The subsequent package-34 scope and retested observer are documented in
> [the alert and slot witness](D1_NATIVE_AI_ALERT_SLOT_OBSERVER.md).
> Moving doors are now supported by the limited Win64 checkpoint; active AI
> robots remain excluded.

## Evidence and reached phase

DMR base bdea31d7db37be0d1b9c7d2815e75a30ba323215 (dev identical at
start). Win64 0.0.116 package 33, unchanged
[9f4135f76572b06c3481f4b6dd842a01cac829f1](https://github.com/ixylon88/Descent-Win64/tree/9f4135f76572b06c3481f4b6dd842a01cac829f1)
(dev identical at start); the same [evidence manifest](D1_NATIVE_TICK_EVIDENCE.json)
verifies 82 exact Git blobs / 43 implementations. In particular
src/core/d1_robot_ai.cpp = 691488c4a58cfcfa3f6e20c7e0bb9c126f668666
and src/core/d1_robot_contact.cpp = 7b4d49d1594d478b97906e4754514a7190fcff82.

The native [ordinary update](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/flight_simulation.cpp#L247-L318)
advances doors, moves the pilot, then invokes MoveRobots, before
projectile updates. [MoveRobots](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/d1_robot_contact.cpp#L217-L276)
delivers alerts, builds the actual contact list (pilot first), calls
UpdateRobot and publishes the resulting motion.
[UpdateRobot](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/d1_robot_ai.cpp#L332-L425)
performs earlier fire-clock, alert, memory and pose updates, then
the distance/urgency scheduling guard. If reached, it calls RobotSight
with live permissions and evaluates facing. ObserveSight (130–135)
classifies 0=blocked, 1=clear outside the cone, 2=clear within the
cone; previous_visibility is updated for the uncloaked pilot.
Acquisition and decision (497–528) may renew last_seen and memory,
promote stimulus or choose Watch vs Idle. Readback uses public
Awareness, Joints and RobotMotion, not private callbacks or private
state mutation. RobotSight independently queried by the observer at
the completed endpoint with the same pilot contact and live geometry;
this query is NOT the scheduled decision itself. The actually reached
decision/skip is established via state changes and pinned dispatch
logic, not an instrumented inner-call counter.

Historical MAIN/AI.C at
[f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C)
rechecked blob 85a092e4844ff0f3ff17405438052a91883ce876.
[992–1030](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L992-L1030)
combines FVI with field of view,
[1861–1901](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1861-L1901)
conditionally updates previous_visibility, wakes the pose and records
a last-seen timestamp; [3021–3046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3021-L3046)
implements the distance/awareness-based time slicing and object-number
skew. These are historical source relationships, not a DOS executable
measurement or a claim that Win64 memory is a byte-for-byte representation
of DOS last-seen timestamps. No new independent historical defect.
The existing DW-04 issue [DOS #42](https://github.com/ixylon88/Descent/issues/42)
and [Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182)
remain open; stale-by-design sampled visibility is not itself a bug.

## Controlled fixtures

Reuse the three mixed histories BAC, ABC, ACB and the independent
door oracle from #318–319 (duration A/C=2 s, B=1 s, three triggers
before tick 1, common explicit door-cue drain before 330).
One synthetic slot-0 Still guard at segment 0 center, facing +z;
uncloaked living pilot at adjacent segment 1 center. Ship radius 5,
robot radius 2, no weapon/animation resources, max speed zero,
valid turn time 1 s, difficulty 1, firing disabled; no pose override,
renderer, real gameplay assets or other objects. A dummy valid player
laser definition is required by the existing core constructor but
no shots occur. All ten runs have 420 ordinary fixed ticks.

| Fixture | Distance | Field threshold | Active AI | Orders |
| --- | ---: | ---: | --- | --- |
| Near acquisition | 40 | Q/2 | Yes | BAC/ABC/ACB |
| Near matched boundary | 40 | Q | Yes | BAC/ABC/ACB |
| Distant nonurgent | 120 | Q | Yes | BAC/ABC/ACB |
| Disabled negative | 40 | Q/2 | No | BAC |

Q=65536. For the distant case extend the four synthetic rooms by
scaling only z by 3 (centers 0,120,240,360; portal planes 60,180,300).
The matched near-boundary case keeps the same strict field-of-view
threshold as distant: for the forward vector, facing=Q and the test
is strictly greater than field, hence visibility 1 when clear. No
acquisition/urgent stimulus occurs in either boundary fixture.
This separates the scheduling contrast from the acquisition contrast.

At every observed endpoint the independent door oracle, actual direct
RobotSight, robot public state, ship complete flight state, energy and
shields, robot shields and no projectiles are checked; no door blockage
from the ship or robot, no contact, no segment change, no path,
no cloak or render-fed stimulus. Actual AI is dispatched by normal
FlightSimulation::Advance, not an explicit UpdateRobot invocation.

## Near acquisition: effect persists beyond the permission difference

All three histories initially have blocked sight, visibility 0,
no memory. At tick 80 A opens. The robot observes 2/2 (current and
previous uncloaked visibility), logical Fire/Fire wake pose,
Watch intent, Contact stimulus, last_seen=(0,0,2621440), memory=8Q.
No projectile: Fire/Fire denotes logical state, not actual firing.
Alert/time and pose are separate; an exploratory over-strong oracle
requiring Fire/Fire at *every* subsequent tick failed. It was narrowed
to the actually documented wake and closing anchors; complete public
joints still participate in every prefix comparison. This was an
incorrect harness assumption, not a production failure.

| Tick | Order | A clear (geometry) | Visibility / previous | Intent | Memory raw | Alert raw |
| ---: | --- | ---: | --- | --- | ---: | ---: |
| 360 | all | 1 | 2/2 | Watch | 524288 | 88473 |
| 361 | BAC | 1 | 2/2 | Watch | 524288 | 87381 |
| 361 | ABC/ACB | 0 | 0/0 | Idle | 523196 | 87381 |
| 362 | BAC | 0 | 0/0 | Idle | 523196 | 86289 |
| 362 | ABC/ACB | 0 | 0/0 | Idle | 522104 | 86289 |
| 420 | BAC | 0 | 0/0 | Idle | 459844 | 22937 |
| 420 | ABC/ACB | 0 | 0/0 | Idle | 458752 | 22937 |

The memory oracle at every tick uses independently verified clear
permission and T(n)=floor(nQ/60):
memory = 0 before first acquisition, otherwise 8Q − (T(n)−T(last
clear tick)), within this experiment (no expiry reached). Last clear
tick is 361 vs 360. At 362 all current permissions have converged
and visibility/intent now agree, but memory differs by 1092 raw units
(one earlier tick). The difference persists to the measured 420
endpoint; no assertion that it persists indefinitely or produces a
later firing/path outcome. The separate alert clock agrees at the
anchors, and last_seen remains the real last acquired position.
All three near runs check since_check=0 and next_fire=−T(n) throughout
(no firing and no −8Q saturation reached).

## Nonurgent scheduling: actual sight is sampled, not continuously derived

Near matched-boundary control: at 40 units the geometry bit and
visibility 1/0 change together in every tick, with no stimulus or
memory acquisition. In particular on 361 BAC retains 1 and ABC/ACB
have 0, while all become 0 on 362. Distant matched-boundary case:
distance 120, slot 0, nonurgent, threshold Q/2 for since_check.
The guard returns at **equality** (since_check <= Q/2); the slot-zero
reset is 0. At this deterministic 60 Hz clock the first visit is tick
31, then 62,93,...,403 (13 anchors per order). Independent clock
and retained observation oracle: last visit k=31 floor(n/31);
since_check=T(n)−T(k); visibility uses the actual verified geometry
at k, not n, with initial 0. All ticks check previous visibility,
intent, no memory/alert acquisition and next_fire=−T(n).
This fixture does not test slot skew 1–3, urgency bypass or other
distance bands.

| Tick | A geometric clear BAC / ABC / ACB | Near boundary visibility | Distant retained visibility (all) | Distant since_check |
| ---: | --- | --- | ---: | ---: |
| 80 | 1/1/1 | 1/1/1 | 0 | 19661 |
| 93 | 1/1/1 | 1/1/1 | 1 | 0 |
| 341 | 1/1/1 | 1/1/1 | 1 | 0 |
| 360 | 1/1/1 | 1/1/1 | 1 | 20754 |
| 361 | 1/0/0 | 1/0/0 | 1 | 21846 |
| 362 | 0/0/0 | 0/0/0 | 1 | 22938 |
| 371 | 0/0/0 | 0/0/0 | 1 | 32768 |
| 372 | 0/0/0 | 0/0/0 | 0 | 0 |

At 361 the far nonurgent robot's actual geometry can differ while
the retained decision is identical. Even after all three masks
close, the prior Watch/visibility 1 persists through 371; only the
strict next visit at 372 updates it to Idle/0. The next-fire clock
continues advancing while the sight decision is deferred. This is
normal time slicing, not stale-data corruption. The door order
can be observable or missed entirely at this consumer depending on
the actual schedule and decision context. Disabled control keeps
initial awareness and logical joints even while the direct sight
test is clear (e.g. tick 80, 361); no AI visit claimed there.

## Reproduction and implications

[External observer](../../modern/tools/d1_native_tick_observer.cpp),
unchanged [compiler verifier](../../modern/tools/verify_d1_native_tick_observer.py),
trusted source export at the recorded revision:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan.
Check-only verified 82 blobs/43 sources; optimized and UBSan pass
with identical stdout. Ten cases × 420 endpoints × two fresh
independent prefix lanes = 8400 new state comparisons; 4200 bound
report comparisons. State includes the complete public RobotAwareness
record, path arrays, joints, robot motion, separate door/ship state
and direct geometric result. This is a narrow public projection,
not private RNG or all engine/renderer fields. Repeated reads and
ten reset epochs; nine local comparison mutations (current/previous
visibility, memory, last_seen, intent, joint goal, visit clock,
fire clock, direct geometry), no production mutations. 39 distant
visit anchors across three cases. Cumulative 24252 state / 11946 report
prefix comparisons and 76 mutations per build, with the #319 2520
directed-query sets counted separately. Direct geometry in the new
composite projection is not another independently counted prefix lane.

W11 actual ordinary AI decision/skip is now sampled as well as
W09 and W02/W03 external read/tick; families remain open. A future
checkpoint of a supported live robot must preserve or prove equivalent
reconstruction of retained sight, memories and visit eligibility;
instantaneous re-evaluation is not generally equivalent. The new
Win64 static checkpoint explicitly excludes both doors and active
movable/AI targets ([CheckStaticTargets](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/flight_checkpoint.cpp#L12-L25)
and [CheckStaticFlight](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/flight_checkpoint.cpp#L152-L158)).
No actual capture/restore, private workflows, original assets,
DOS/Windows executable gameplay, core patch or save-schema change.
Existing [research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) and DOS #42
remain open. Next isolate urgency bypass and object-slot visit skew,
then a real path/firing decision upon loss/reacquisition rather than
assuming a logical Fire pose creates a projectile.
