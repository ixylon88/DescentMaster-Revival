# D1 native ordinary tick: closing obstruction versus contact reversal

Continuation of [the native door witness](D1_NATIVE_DOOR_OBSERVER.md)
([#316](https://github.com/ixylon88/DescentMaster-Revival/pull/316), merged
1274043d57ba90cb6df3aa8118d3317baa61a080). Here the portable core is
executed, not merely a model of its door timer. No production source,
game data, save schema or restoration path is changed.

The next study, [active-door ordering](D1_NATIVE_MULTI_DOOR_OBSERVER.md),
measures multiple ordinary simultaneous doors and the historical skip
after retirement; the single-door cases below remain unchanged.

## Source and context

DMR base 1274043d57ba90cb6df3aa8118d3317baa61a080.
Win64 0.0.116 package 32 at
[212bc8345cfb77edfb2eb236fd8de74a76585491](https://github.com/ixylon88/Descent-Win64/tree/212bc8345cfb77edfb2eb236fd8de74a76585491)
remains identical to dev when the experiment starts. Unchanged
[manifest](D1_NATIVE_TICK_EVIDENCE.json), 80 verified exact Git blobs,
42 core implementation files. Both public CI workflows of #316
completed successfully (separate from the local experiment).

- [D1Collision::GetMasks and SpherePokes](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_collision.cpp#L203-L261):
  radius, signed plane distance and raw tolerance 250.
- [D1Doors::Contact](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L109-L128)
  distinguishes key/lock/hostile eligibility.
  [Open/Trigger](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L189-L234)
  reuse the active entry and complement elapsed time on eligible
  closing contact; Trigger opens only a closed door.
- [Advance](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L240-L300):
  for automatic closing, obstruction returns to the next active entry
  before close cue, time increment, frame and phase update.
- [FlightSimulation::Advance](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/flight_simulation.cpp#L243-L274):
  wall advance precedes StepFlight, which can dispatch a positive
  wall impact via [ship_movement.cpp](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/ship_movement.cpp#L87-L106).

Historical static reference (same DOS pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1):
verified three existing local source blobs against GitHub independently:
MAIN/WALL.C 1112ebf08c652a60a7de5b42269fd1e0400de4f9,
MAIN/COLLIDE.C a1f69c859ffda308c8f0b5a688f857d7c70c600c,
MAIN/GAMESEG.C 8d58e7ec4decb4ea60e936fcca00799379361b96.
[WALL.C:641–753](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L641-L753)
tests nonzero-radius objects in the connected pair before closing,
and returns before sound/time/animation on obstruction.
[WALL.C:420–477](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L420-L477)
complements elapsed time using the requested side's clip and replaces
the recorded front/back ownership; already Opening or Waiting is a no-op.
[WALL.C:880–893](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L880-L893)
and [COLLIDE.C:654–665](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L654-L665)
form the eligible player collision path.
[WALL.C:950–969](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L950-L969)
updates only the front phase on the Waiting/Closing boundary.
[GAMESEG.C:596–615](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEG.C#L596-L615)
contains the planar mask test (tolerance 250 at line 224).
These are source correspondences, not paired DOS runtime measurements.
Known linked-door issues DW-02/DW-03 and active ordering DW-04 remain
distinct; no new independent historical defect is established.

## Fixture, deterministic stimulation and oracle

Reuse the three-cube #316 corridor, reciprocal ordinary automatic door
(0,4)/(1,5), portal z=20, radius five, duration Q=65536, six frames,
key-none, flags 16, artificial cue IDs 15/16; same ship params
(mass 3, drag 1/16, thrust 12, rotational thrust 1/4, wiggle 0).
**Different setup from #316:** construct a stationary ship and explicitly
call the existing public Trigger(0,4) once before tick 1 to normalize
the initial opening phase/time. This is a declared fixture stimulus,
not a reached trigger-volume crossing. No direct opening, advancement
or contact is injected after setup. In one control, ClearSounds before
tick 60 is the only further external owner stimulus; it is identical
in each independent lane, not part of observation.

| Case | Initial center / segment | Nonzero forward inputs | Cue handling |
| --- | --- | --- | --- |
| Early obstruction | (0,0,14) / 0 | +1 ticks 100–103, -1 ticks 330–335 | No drain |
| Late obstruction | Same | +1 ticks 304–307, -1 ticks 330–335 | No drain |
| Back contact/full | (0,0,30) / 1 | -1 ticks 332–345 | No drain |
| Back contact/drained | Same | Same | Clear before tick 60 |

All other axes are neutral, all 420 ticks per case use the integer
host-time schedule of #314. Only the ship, one door and geometry are
installed (no other objects or presentation). No segment change or
rejected move is admitted by the new oracle. The selective pulses were
chosen to reach the variants; a first exploratory run identified the
milestones, which are then independently checked with raw clock and
geometry arithmetic on **every** tick. They are not universal timing
predictions for arbitrary mines.

Let T(n)=floor(n Q/60) and delta(n)=T(n)-T(n-1).
The wall test takes the position at the **previous** completed tick.
For this planar portal, the signed distance minus radius is less than
-250 precisely when z>15Q+250 (segment 0) or z<25Q-250 (segment 1).
The test independently checks this predicate against SpherePokes on
each observed endpoint. Wall phase/timer update precedes movement.
Consequently entry or exit of the blocking region during movement can
affect closing only on the following tick. It is not a rejected flight
or contact by itself.

Waiting is reached at tick 50, time 54613; tick 300 has time 327680
and remains Waiting. At 301 the strict >5Q test transitions the front
to Closing and resets time to zero, independent of obstruction (the
Closing branch has not yet run). For a freeze interval [a,b], let
c=min(n,retired_tick) where applicable. For c>=301 the expected
closing elapsed value is T(c)-T(301) minus
T(min(c,b))-T(a-1) when c>=a. The oracle computes animation frame
5-floor(elapsed/floor(Q/6)), retire at <=0 and paired permission at
frame>=3. Freeze requires the previous endpoint's geometric predicate;
it also preserves the whole door status, permission table, active
count, ordered pending cues and accumulated reports.

## Reached results

Optimized and optimized UBSan runs agree exactly.

| Endpoint | Early obstruction | Late obstruction |
| --- | ---: | ---: |
| Ship enters blocking region | 105 | 309 |
| Front Closing / rear Waiting | 301 | 301 |
| First closing advancement and close cue | 343 | 302 |
| Frozen closing ticks (inclusive) | 302–342 (41) | 310–341 (32) |
| Frozen raw time | 0 | 8738 |
| Last tick where previous position still blocks; current position clears | 342 (z=978112) | 341 (z=971138) |
| First resumed advancement | 343 (time=1092) | 342 (time=9831) |
| Both faces block passage again | 372 | 363 |
| Inactive, both Closed | 392 | 383 |

Neither obstruction case reports a wall contact or new activation.
Both retain one active entry and the permission pair during the freeze.
The early case retains split Closing/Waiting phases at endpoints 301–342;
it is **not** generally a one-tick discrepancy (that was true of the
unobstructed #316 trajectory). The late case freezes the already
synchronized Closing/Closing phases and an existing close cue without
issuing a new cue upon resumption. GameTime continues in both cases,
whereas the door clock stops.

### Actual reversal from the back side

The unobstructed door becomes impassable at tick 331 (time 32768,
frame 2). The ship moves toward the portal from segment 1. Its
previous z at tick 344 is 1657132, and the contact endpoint at tick
345 is z=1638400 (25Q). No geometric obstruction is observed in this
case; approach reaches the blocked wall. The wall advance on 345 uses
delta(345)=1093, so closing time becomes 46967+1093=48060
**before** the flight impact. Reversal then sets opening time to
max(0,Q-48060)=17476, not Q-46967. Both phases become Opening,
front identity changes from (0,4) to (1,5), active count remains one,
the animation frame is still one, and passage is still blocked.
The report moves from zero to one wall contact and from one setup
activation to two. At 346 the second wall contact does not reactivate
the already-opening door.

The permission pair becomes true again at tick 369, raw time 43690.
At 379 the door is Waiting with time 54613, and the ship remains in
segment 1. The input pulses do not drive a second passage. Frame,
phase, owner identity and permission are deliberately separate.

### Pending sound versus logical activation

The existing headless queue limits pending cues to twice the number
of door definitions (two here). In the undrained run, the initial open
and first close cues fill it; reversal still activates the door but
does not append a third cue. In the otherwise identical run clearing
the opening cue before tick 60, the first closing cue and later
opening cue (back-side face 1,5) fit, in that order. The two runs match
in every other projected field and all report totals at all 420
endpoints, i.e. 420 separate cross-case state and report comparisons.
This measures an explicit consumption intervention against an
undrained headless queue, not audible playback, a newly observed
production audio defect, or a recommendation to serialize queued cues.

## Non-interference, reproduction and limits

Three independent lanes per case as in #316: bound observed reads at
every tick (including repeated endpoint reads), bound fresh prefixes
read only at the endpoint, unbound fresh prefixes read only at the
endpoint for state. Both native state and report comparators are
unchanged; the queue-independent cross-case comparison discards only
local copies of cue vectors. Setup and the explicit drain at tick 60
are the same in all lanes of the relevant case. The bound/unbound
comparisons include the full cue list and do not drain it while reading.
Additionally, public Reset returns every sampled field and reports
to the pre-trigger initial state in each case.

Run the existing [local compiler verifier](../../modern/tools/verify_d1_native_tick_observer.py)
from DMR with a trusted source tree at the Win64 pin:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Actual Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan:
80 exact blobs / 42 core sources, optimized and sanitized PASS with
identical output. Four cases, 420 independent bound and 420 independent
unbound prefix comparisons per case: 3360 new states, 1680 new reports;
with #314–316, 6120 state and 2880 report prefix comparisons per build.
Separate cross-case check 420 states and reports, four new resets,
and the existing 55 local mutations still pass (no new mutations
claimed). The old comparator covers all projected owner fields.

Advance the narrow W02/W03 external read/tick and W09 single ordinary
door/ship contact scope only. Remaining: other blocking object types,
multiple/linked doors, active order and visibility consumption, actual
saved/restored state and real historical DOS execution. The discovered
cases do not imply that raw phase, timer and sound vectors must all be
persisted; a future differential restore must prove next-tick
equivalence of any reconstructed field. No native save admission or
complete W-family closure. No private workflow, game package or
production modification. Refs [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) and
[historical DOS #50](https://github.com/ixylon88/Descent/issues/50).
