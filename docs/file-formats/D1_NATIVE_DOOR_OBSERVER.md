# D1 native ordinary tick: automatic door and actual passage

Continuation of [the corridor witness](D1_NATIVE_CORRIDOR_OBSERVER.md)
(PR #315, merged b597f7712d3d0788a60c8be58c949f80b2e2b5b3).
This is an external, data-free experiment, not a change to an engine,
a save format or a restoration algorithm.

The one-tick split phase measured here is specific to unobstructed
closing. [The next witness](D1_NATIVE_DOOR_OBSTRUCTION_OBSERVER.md)
reaches a much longer split when the doorway is obstructed, as well
as actual back-side contact reversal. The existing observations
remain unchanged.

## Source and context

DMR base b597f7712d3d0788a60c8be58c949f80b2e2b5b3.
Win64 0.0.116 package 32,
[212bc8345cfb77edfb2eb236fd8de74a76585491](https://github.com/ixylon88/Descent-Win64/tree/212bc8345cfb77edfb2eb236fd8de74a76585491)
(merged #225). The comparison with the package 31 pin of #315 changes
the package declaration, continuation documentation and tests, not the
previously used core files or headers. The new
[manifest](D1_NATIVE_TICK_EVIDENCE.json) verifies 80 exact Git blobs
(42 implementation files, CMake declaration and 37 headers), including
the additional existing [DoorActionReport](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/app/wall_action_report.h).
The continuation tests introduced in #225 concern other owner groups;
they were inspected, not run as part of this externally compiled probe.
Historical reference remains the DOS source pin
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1; no new DOS runtime evidence.

[FlightSimulation::Advance](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/flight_simulation.cpp#L246-L278)
advances doors before flight movement. Real wall contact can activate
an eligible door during movement. [D1Doors::Open and QueueSound](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L189-L210)
set the active entry, front, phases and cue; [Advance](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L240-L300)
owns the elapsed time, frame, paired permission flags and removal.
A completed tick may already contain the result of a contact activation
without an opening-time increment. No separate call to Open or Advance
is injected by the observer.

## Fixture and independent comparisons

Three artificial cubes from Corridor(3), with reciprocal walls at
(0,4)/(1,5), portal z=20. The paired ordinary door has six frames,
duration Q=65536 (one logical second), key-none 1, automatic flag 16
and artificial opening/closing cue identifiers 15/16. The negative
control also sets locked flag 8 (flags 24). The start center is
(0,0,14), velocity (0,0,8), sphere radius five; same artificial ship
parameters as #315, wiggle zero. Forward input for ticks 1–75,
then neutral input through tick 420. No level assets, linked doors,
robots, weapons, other wall owners, visibility queries or presentation.

Each completed tick must advance the public count once, with cumulative
raw clock floor(n*65536/60). A reads both reports and the state every
tick (twice at each endpoint); B is a fresh report-bound run for each
prefix with read only at its endpoint; C is a fresh unbound run for
each prefix with state read only at its endpoint. The exact same
integer host-time and input stimuli are used. State compares A/B and
A/C: full public FlightState and count/time, both phase labels/flags,
door time, hit points, frame, front, entire permission table, active
count, and pending cue vector in order (face segment/side/flags/keys,
identifier, opening bit). Separate A/B report compares wall contact
count, rejected move count and activation count. C has no report
rather than a zero-valued report. The sound list is read, never drained:
these are queued requests, not played sounds. No claim is made about
private state, wall normal/TOI, actual rendering or an arbitrary
multi-door active-list order.

## Exact reached milestones

Both the optimized and optimized UBSan builds produced identical
values. Raw fixed-point values are preserved below.

| Tick | Ordinary automatic door endpoint | Raw evidence |
| ---: | --- | --- |
| 4 | First actual contact; both Opening, still blocked, one activation and opening cue | time 0 |
| 44 | Both faces first passable, frame 3 to 4 | time 42598 to 43690 |
| 54 | Both Waiting; frame 5, still passable | retained time 54613 |
| 56 | Ship center crosses segment 0 to 1 | z 1309361 to 1353223 |
| 305 | Front Closing, rear Waiting; still passable | previous time 327680, new time 0; no close cue yet |
| 306 | Both Closing, first close cue | one tick after phase transition |
| 335 | Both faces block again; frame 3 to 2 | time 31676 to 32768 |
| 355 | Both Closed, active entry removed | inactive status still reports time 54613 |

At tick 420, the automatic ship remains in segment 1, with 12 total
wall contacts, zero rejected moves, one activation and two ordered
pending cues (owner face 0,4). The locked control also reaches actual
contact at tick 4, with 22 total contacts and zero rejected moves;
it does not activate, move the door, change permissions, queue a cue
or leave segment 0 in any of the 420 ticks.

### Independent boundary arithmetic

With integer per-frame duration q=floor(Q/6)=10922, the opening frame
is floor(time/q). Passability first requires frame > 3, i.e. time
>= 4q=43688. Enter Waiting at frame >= 5 (5q=54610), but the native
implementation intentionally carries the existing elapsed time
(source comment explicitly identifies the historical DOS write to the
wrong active-list entry). Hence 54613 remains at the first Waiting
endpoint. Waiting begins closing only at time > 5Q=327680, not at
equality, resetting the clock and updating the front phase alone.
In this reached unobstructed trajectory the next tick queues the close
cue and synchronizes the phases. The closing frame is
5-floor(time/q); permission is revoked at frame < 3, i.e. time
>= 3q=32766. The entry is erased at frame <= 0, i.e. time >= 5q.
The inactive status's time is an observed leftover, not an active timer.

The permission pair can therefore agree while phase labels differ.
The opening flag, phase label, animation frame, physical passage,
pending sound and active-list membership cannot be substituted for
each other. In particular the ship crosses twelve ticks after the
permission first becomes true, not at the permission transition.
The first Waiting tick to first Closing tick is 251 ticks, not the
nominal five seconds from Waiting entry. This is measured in the
portable Win64 implementation; it is not a new independent DOS defect
or a demonstration of a real DOS or Windows level. The existing
audit/history remains the place for the historical carry behavior.

## Reproduction and limits

From DMR root, supply the trusted Win64 source tree at the above pin,
with exact Git blob bytes (no game data needed):

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and -O2 with UBSan fail-fast:
all pass, same reported values. 840 independent fresh prefix endpoints
per bound/unbound lane give 1680 new projected state comparisons,
840 report comparisons, repeat-read controls, 25 detected mutations
of local records (13 automatic, 12 locked), and two reset epochs
for movement/report controls. Public FlightSimulation::Reset returns
the complete sampled door state, pending cues, ship and report counts
to their initial values; this is a reset, not save restoration. Including
#314/#315: 2760 state comparisons, 1200 report comparisons and 55
record mutations per build. No source mutation, instrumentation in
production, private workflow or game package.

Only the external W02/W03 read/tick scope and W09 ordinary single-door
subcase advance. No complete observation family is closed; W09 still
needs closing obstruction, contact reversal, linked/multiple-door
ordering and visibility consumption, and actual in-memory restore
remains untested. No native save admission follows from this witness.
Refs [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) and
[historical DOS #50](https://github.com/ixylon88/Descent/issues/50).
