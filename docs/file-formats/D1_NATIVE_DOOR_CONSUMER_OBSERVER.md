# D1 native ordinary tick: consumers of divergent door permissions

Continuation of [the active-door order witness](D1_NATIVE_MULTI_DOOR_OBSERVER.md)
([#318](https://github.com/ixylon88/DescentMaster-Revival/pull/318), merged
12d6a78b3c54a1b9ae3b477477ce2d4b162509db; both public workflows successful).
An actual geometric and physical consequence of the existing DW-04
finding, not a new independent historical defect or a restoration test.

## Source and scope

DMR base 12d6a78b3c54a1b9ae3b477477ce2d4b162509db.
Win64 0.0.116 package 33, [9f4135f76572b06c3481f4b6dd842a01cac829f1](https://github.com/ixylon88/Descent-Win64/tree/9f4135f76572b06c3481f4b6dd842a01cac829f1),
identical to dev at experiment start, with [#226](https://github.com/ixylon88/Descent-Win64/pull/226)
merged. The [evidence manifest](D1_NATIVE_TICK_EVIDENCE.json) advances
from package 32 to 82 exact Git blobs and 43 portable implementations.
The six changed/new blobs in the selected graph are:

| Path | Git blob |
| --- | --- |
| CMakeLists.txt | 9b5574567025a80ccdecdc626766dd11788b56f6 |
| src/core/d1_laser.h | a0bdfaca3c3f62ed2bcccca1fadf10fdf2f54dc7 |
| src/core/flight_checkpoint.cpp | 445acaa4278e6aacf851d380b6282d5c8f9effa5 |
| src/core/flight_checkpoint.h | 2addadc0801f0e753ba450b9718473eadcc8cd22 |
| src/core/flight_simulation.cpp | f87d4fcfa5f59e417f2ba72bc4d5d4f8c7faf6ad |
| src/core/flight_simulation.h | c433f1eaa3e78f1b43972c9d14d0534a9b6e1168 |

Door, collision and physics implementation blobs are unchanged.
All previous observer experiments are rerun at the new pin.
The new [CheckStaticFlight admission](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/flight_checkpoint.cpp#L152-L158)
explicitly excludes bound doors. This work does not call checkpoint
capture or restoration, test that API, or extend its admission boundary.

Historical source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; seven local
DOS source blobs rechecked against that commit:

| Source | Git blob |
| --- | --- |
| MAIN/WALL.C | 1112ebf08c652a60a7de5b42269fd1e0400de4f9 |
| MAIN/FVI.C | b80747581e13ce2c2af220b410a66d2cd896d925 |
| MAIN/PHYSICS.C | 604b1fbc8448004ef84a8854af2d1d0951a66397 |
| MAIN/LASER.C | 4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 |
| MAIN/AI.C | 85a092e4844ff0f3ff17405438052a91883ce876 |
| MAIN/CNTRLCEN.C | 80259ab3d1787269773990d02fe7a8bcfcc8f119 |
| MAIN/GAME.C | a8b96b8c0dab275761f8e181b8dd225f85a4e19d |

In DOS, [FVI.C:1153–1168](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1153-L1168)
selects traversal through WID_FLY_FLAG or a qualifying transparent wall;
[PHYSICS.C:735–755](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L735-L755)
dispatches movement FVI,
[LASER.C:458–478](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L458-L478)
dispatches object visibility, and
[AI.C:992–1030](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L992-L1030)
combines FVI with a field-of-view test; [CNTRLCEN.C:278](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L278)
uses that player visibility function. [GAME.C:4017](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4017)
dispatches the wall frame phase. Historical relationships are static
source evidence, not a claim that the DOS executable produced the
native numbers below. The defect identity remains
[DW-04 / DOS #42](https://github.com/ixylon88/Descent/issues/42)
(expected fix in patch15a) and [Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182).

## Stationary histories: direct native queries of live permission

Reuse the three mixed-duration histories BAC, ABC, ACB from #318:
four axis-aligned cubes, three independent automatic doors, short B,
long A/C, explicit triggering before tick 1, queue consumed before
tick 330, no moving or obstructing ship. At each of the 420 completed
ticks, query adjacent centers (0,0,40i) in both directions for each
of A/B/C, using the live native permission table. The plane coordinates
are z=20,60,100. No texture/transwall adapter, no other physical objects.
A synthetic eligible target contact of radius 5 is passed only to
the robot and reactor geometric queries.

Actual public [D1Collision methods](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/d1_collision.cpp#L503-L565):

- TraceSight: point cast, no target objects.
- ObjectVisible: raw radius 0x10, transwall option, no objects.
- RobotSight: radius Q/4 (Q=65536), transwall option, nonmelee,
  target contact eligible at object index 0.
- ReactorSight: point wall query with target-contact adjustment.
- Sweep: radius 5Q, actual geometric sweep and segment path.

These are real geometric consumer routines, not substitute formulae.
They do not dispatch AI, FOV/aim/fire decisions, homing, reactor AI,
renderer, object lifetime, or a full gameplay object simulation.
The independent mask oracle from #318 is evaluated first. For an open
portal, all three Boolean queries are true; both casts report no hit,
the exact target and its segment, with Sweep path [from,to]. For a
closed portal, all three Boolean queries are false; both casts report
a wall, originating segment and side (4 forward, 5 reverse), inward
normal, and exact hit coordinates: point z=plane, sphere z=plane±5
(negative forward, positive reverse); Sweep path [from]. These
expectations hold for all six directed bundles at all observed ticks.
Full point and sphere hit fields, all visibility bits and path are
compared across repeated reads and independent replay endpoints.

| Tick | BAC | ABC | ACB |
| --- | --- | --- | --- |
| 360 | 101 | 101 | 101 |
| 361 | 100 | 001 | 000 |
| 362 | 000 | 000 | 000 |

Each bit denotes the actual two-sided geometric permission, and in
this isolated fixture also the three visibility results and clear
radius sweep for that portal. For example, forward A at 361 has clear
target z=2621440 (segment 1) under BAC; under ABC/ACB the point stops
at z=1310720 and sphere at z=983040 (segment 0). The reverse blocked
sphere stops at z=1638400 (segment 1). The stationary histories
converge in permission at 362, not necessarily every timer or phase.

## Independent actual flight stimulus

A separate run per mixed order starts the ship in segment 0 at raw
position (0,0,982784) = (0,0,15Q−256), stationary, radius 5Q. Each
uses the same three initial trigger calls and queue consumption before
330. There is no overlap or movement through tick 360; native SpherePokes
is false at the A face. Set forward input to 1 **only** on tick 361
and restore neutral input at 362, with no post-setup injected contact
or door action. Timing is identical to #318. In actual
[FlightSimulation::Advance](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/flight_simulation.cpp#L248-L270),
door advance precedes StepFlight, so the resulting mask is consumed
by the movement in that tick; the next door update sees the moved ship.

Measured raw Q16.16 values (contact/activation counts are cumulative,
including three setup triggers; all segments 0, rejected movements 0):

| Order | Tick | Ship z | Ship vz | A elapsed | A phase | A permission | Contacts | Activations |
| --- | ---: | ---: | ---: | ---: | --- | ---: | ---: | ---: |
| BAC | 360 | 982784 | 0 | 63352 | Closing | 1 | 0 | 3 |
| BAC | 361 | 987150 | 262023 | 64444 | Closing | 1 | 0 | 3 |
| BAC | 362 | 991226 | 244619 | 64444 | Closing | 1 | 0 | 3 |
| ABC/ACB | 360 | 982784 | 0 | 64444 | Closing | 1 | 0 | 3 |
| ABC/ACB | 361 | 983040 | 15363 | 65536 | Opening | 0 | 1 | 4 |
| ABC/ACB | 362 | 983278 | 14283 | 66628 | Opening | 0 | 1 | 4 |

For BAC, movement at 361 passes the radius-offset plane (not the
portal center plane) with no wall contact. Native SpherePokes is true
at 361 and 362. The 362 pre-movement obstruction freezes all observed
A door status values including elapsed 64444/frame 3 and both side
permissions. The stationary BAC A would instead become blocked at
362. The ship still has velocity at 362 despite neutral input.

For ABC/ACB, advancement at 361 first closes passage A at elapsed
65536/frame 2. Positive wall contact through native movement activates
A again; [Contact/Open](https://github.com/ixylon88/Descent-Win64/blob/9f4135f76572b06c3481f4b6dd842a01cac829f1/src/core/d1_doors.cpp#L113-L211)
changes both phases to Opening, uses complementary time 2Q−65536 =
65536, and enqueues the opening cue ID 15 for front (0,4). Permission
and frame are still blocked. At 362 opening advances to 66628/frame 3
but remains blocked; contact and activation counts remain unchanged,
and the cue remains pending. The 238 raw units beyond the radius-offset
plane are within the native 250-unit tolerance, with SpherePokes still
false. None of these actual flight runs crosses the segment center
boundary; the direct clear Sweep result above is a path of a query,
not a claim of ship traversal.

Thus divergent ordering can feed back through actual movement,
contact-driven reversal, and a later obstruction decision. The
stationary mask differences are not merely display metadata.

## Reproducibility and boundaries

Use the [observer](../../modern/tools/d1_native_tick_observer.cpp)
and unchanged [compiler verifier](../../modern/tools/verify_d1_native_tick_observer.py)
with a trusted export of the exact Win64 pin above:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan.
Evidence verification, optimized and UBSan runs pass, with identical
stdout. Stationary cases: 2520 independently replayed endpoint query
sets (3 histories × 420 endpoints × 2 lanes), each six directions,
each direction five distinct native routines; repeated queries also
leave the measured state/report unchanged. Seven local comparison
mutations cover point hit type, sphere position, object/robot/reactor
bits, sweep path and reverse segment; none is a production mutation.
Moving cases: 2172 new state and 1086 new report prefix comparisons
(3 × 362 × 2 and 3 × 362), repeated reads and three reset epochs.
Including the previous cases: 15852 state and 7746 report prefix
comparisons, 67 local mutation controls per build. Query sets counted
separately, not as additional state/report prefix comparisons.

W02/W03 external read/tick and W09 ordinary multiple-door feedback
are further sampled; W06 geometry is sampled at direct consumer
boundaries, not full AI execution. No new independent DOS defect,
no real DOS/Windows gameplay, no original resources, no private
workflows, no engine patch, no save-schema design/implementation or
actual restoration. Preserve or prove equivalent reconstruction of
result-relevant active order for a future restoration; no claim that
storing order alone is sufficient. Next: reach an actual scheduled
AI consumer with controlled visibility and retained decision state,
rather than treating a direct RobotSight result as a full AI tick.
See [research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182), and DOS #42.
