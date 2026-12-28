# D1 native ordinary tick: portal and wall-contact witness

Continuation of [the first external tick witness](D1_NATIVE_TICK_OBSERVER.md)
(PR #314). This step reuses the actual Win64 portable core, the existing
artificial corridor and the existing diagnostic accumulator. It is not
a change to collision behavior or the save format.

The exact evidence manifest and executable proof below describe the merged
[PR #315](https://github.com/ixylon88/DescentMaster-Revival/pull/315) at
b597f7712d3d0788a60c8be58c949f80b2e2b5b3. The current manifest and
runner have since been extended; see [the moving-door witness](D1_NATIVE_DOOR_OBSERVER.md).

## Source and context

DMR base
[bc0cb16dbcc0eba8263a842b3c0e7dcd1cabe625](https://github.com/ixylon88/DescentMaster-Revival/tree/bc0cb16dbcc0eba8263a842b3c0e7dcd1cabe625).
Win64 0.0.116 package 31 source,
[168901a8c828b7778c2eca6bf529c2859a42b497](https://github.com/ixylon88/Descent-Win64/tree/168901a8c828b7778c2eca6bf529c2859a42b497)
(merged #224; #225 was open when work began). Do not use the unmerged
application changes as evidence about this pinned build. The 42 core
implementation files and 34 headers of #314 are unchanged. Add
[tests/collision_fixtures.h](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/tests/collision_fixtures.h)
(85f59a58d791c275d4e591fe2d4fd99549f386ed) and
[src/scene/movement_report.h](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/scene/movement_report.h)
(41198d24c019f9e8b012766834a8b8e530d521d7). The updated
[manifest](D1_NATIVE_TICK_EVIDENCE.json) pins 79 exact Git blobs including
the CMake declaration. No source copies or private game files are committed.

The existing [Win64 flight history probe](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/tools/diagnostics/flight_history.cpp#L221-L242)
already uses Corridor(2), radius five and optional ObserveShipMovement.
The new independent prefix experiment extends that observer strategy,
not the production implementation.
[FlightSimulation::Advance](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/core/flight_simulation.cpp#L260-L278)
dispatches StepFlight; it calls a bound movement observer only when
the returned wall count is nonzero or the movement was rejected.
The scene report adds counts and counts rejected moves, and is cleared
when ResetShip notifies it. It is **not** a source of wall normals,
contact points, individual FVI passes, material, impulses or time of impact.
A zero count with a report bound means no reported outcomes in this scope;
an unbound report has no values, not zero totals.

## 1. Three artificial reached cases

The reused corridor has two adjacent cubes, x/y in [-20,20],
z in [-20,20] and [20,60] with an open reciprocal portal at z=20.
The player is a sphere of radius 5, initially with identity orientation,
in local segment 0. Ship parameters are mass 3, drag 1/16, thrust 12,
rotational thrust 1/4 and wiggle 0 (the supplied values are artificial).
No doors, pickups, triggers, enemies, weapons, audio, renderer or
transition owners are installed in the fixture. The explicit local segment
index is meaningful relative to this exact synthetic geometry, not an
identity valid across arbitrary mines. Tick qualification remains as in
#314: exact public tick increment by one, integer stimulus, no terminal state.

| Case | Initial center and velocity (logical units) | Controls, 120 ticks | Positive/negative reach requirement |
| --- | --- | --- | --- |
| Clear portal traversal | (0,0,18), (0,0,8) | Forward 1 for ticks 1–12, then 0 | Segment 0 -> 1; zero reported wall contacts and rejected moves |
| End wall | Same initial state | Forward 1 throughout | Portal crossed before first contact; previous z < 55, first contact endpoint z = 55 in segment 1 |
| Side wall | (14,0,0), (8,0,3) | Right 1 throughout, forward 1 for ticks 1–12 then 0 | Previous x < 15, first contact endpoint x = 15 in segment 0; subsequent positive z displacement |

The selected boundary is the center at wall-minus-radius: 60-5=55 for the
end wall, 20-5=15 for the side wall. These are geometric expectations
for axis-aligned features and the supplied trajectory, not reported
contact face/normal IDs. The first attempted clear case used continuous
forward input; it really crossed the portal at tick 7 and contacted
the end wall at tick 49 (z=55). This was a **failed fixture assumption**,
not a demonstrated engine defect. Preserve that input as a positive
wall-contact case; use a 12-tick thrust pulse for the clear negative case.

## 2. Compare capture and report binding independently

For each case use three controlled lanes with fresh geometry and identical
fixed inputs and elapsed schedule. A retains 120 samples and repeats each
read after Advance. B and C each start a new instance for every prefix n
from 1 through 120; read the projected state only at the endpoint.

| Lane | Report bound? | Reads | Compared |
| --- | --- | --- | --- |
| A | Yes | At every qualified tick and repeated | Raw ship projection + cumulative wall/rejected counters |
| B | Yes | Endpoint only | A versus B: same ship projection AND same counters |
| C | No | Endpoint only | A versus C: same ship projection; counters not available |

The ship projection is the exact current FlightState members and tick/time
from #314. Off/on report binding and intermediate reading are different
questions. A/B preserves the same diagnostic callback, isolates the effect
of reading its counts along with the ship state. A/C also tests whether
merely binding the report has an observable effect on the selected
state at each endpoint. All lanes qualify actual tick count; none calls
additional collision queries, changes any inputs from a report or
interprets absence as a value. B's independent cumulative counts
at consecutive prefixes make the first reported contact tick testable
without asserting that any inner FVI data was exported.

Require monotone counters within the epoch and no rejected movements in
all three selected cases. First contact is the first tick with positive
delta in the cumulative count; multiple contacts per tick are allowed
by the source contract. Check repeat reads, reject changed local wall
and rejection counters, and check reset restores the exact sampled
start/zero totals as a separate epoch. The count of ticks with contact
and the sum of contacts are reported separately.

## 3. Committed velocity versus transient contact response

[Win64 ship_movement.cpp](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/core/ship_movement.cpp#L65-L111)
removes a wall-normal component for sliding, then reconstructs final
velocity from the whole tick's net displacement. This matches the
historical source distinction studied in #258,
[PHYSICS.C 1027–1030](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L1027-L1030).
For these two positive-axis first-contact displacements, check the
following independent integer calculation (no engine math helper):

    Q = 65536
    dt = time_after - time_before
    reciprocal_raw = floor(Q * Q / dt)
    committed_component_raw = floor((p_after - p_before) * reciprocal_raw / Q)

The narrow independent computation is for the bounded positive
displacements in these fixtures; it is not a general signed wrap oracle.
At the first reached contact, the final normal velocity component need
not be zero: the ship travelled a nonzero distance before reaching the
plane. It is the net displacement-derived committed velocity, not the
temporary slide vector, a measured impact impulse, or evidence that the ship
penetrated the wall. The unchanged historical behavior is explicitly
recorded in the port source. The raw sample and independent arithmetic
are a native port witness; the actual DOS runtime response remains
unmeasured here.

## 4. Local reproduction and results

Use the extended [existing C++ harness](../../modern/tools/d1_native_tick_observer.cpp)
and [compiler runner](../../modern/tools/verify_d1_native_tick_observer.py).
The runner now verifies both additional headers and includes the pinned
fixture directory when compiling. It retains all #314 geometry-free
checks. Python 3.12.16, GCC 14.2.0, GNU-compatible C++17, Linux x86-64.
Supply an authorized local source tree/export matching the revision above:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/pinned-win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/pinned-win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/pinned-win64 --jobs 8 --sanitize
```

The expected extended run verifies 79 blobs with 42 core sources;
three geometry-free cases from #314 (360 independent prefix
comparisons, 24 mutations), three corridor cases (360 independent
bound prefixes and 360 independent unbound prefixes, 720 ship
comparisons and 360 counter comparisons, six counter mutations and
three reset controls); separate scheduler controls; independent
first-contact integer velocity checks; final NATIVE TICK OBSERVER PASS.
The two builds are repeated experiments, not distinct gameplay cases.
The checked-only invocation and both optimized -O2 and optimized UBSan
invocations passed locally; no UBSan report occurred. Both builds
returned identical aggregate and first-contact sample results:

| Case | First segment change / contact tick | Contact count / ticks | Rejected moves |
| --- | --- | --- | --- |
| Clear | segment 0 -> 1 at 7; no contact | 0 / 0 | 0 |
| End wall | segment 0 -> 1 at 7; contact at 49 | 22 / 22 | 0 |
| Side wall | first contact at 4 in segment 0 | 117 / 117 | 0 |

First-contact arithmetic in raw 16.16 units (both dt=1093,
reciprocal_raw=3929521):

| Normal axis | Previous center -> committed center | Previous velocity -> committed velocity | Independent result |
| --- | --- | --- | --- |
| End wall z | 3564788 -> 3604480 | 3820412 -> 2379921 | 2379921 |
| Side wall x | 965440 -> 983040 | 1161703 -> 1055291 | 1055291 |

On the side at first contact, raw z also progressed 33637 -> 51936,
raw vz 895058 -> 1097203, with further tangential displacement on
later ticks. The counts coincide with the number of positive
contact-delta ticks in these particular cases; that is not a
general one-contact-per-tick contract. No unbound report totals
were inferred.

## 5. Boundaries and next step

No DOS source bug or Win64 defect is established by this witness.
A geometry-free comparison alone would not have established the
reachability or report semantics above. We have not implemented a
save/restore, measured the actual Windows viewer or rendered levels,
or certified the entire observable state. This extends the narrow W02/W03 external read/tick control and
provides geometry/movement groundwork for W06/W09; actual ordered
object dispatch, doors and pickup contact W04 are not tested. No
full witness family is closed. No private CI or game
packages are involved. The backlog remains in
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
and [Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141).
DOS reference runtime work remains separate under
[DOS #50](https://github.com/ixylon88/Descent/issues/50).

Next: preserve the same three-lane method and add a single stateful
geometry owner (an ordinary moving door), with explicit opening/closing
phase, actual traversal eligibility and state at the following tick.
Do not infer a doorway's live state just from immutable geometry or a
contact count. No production capture or restore implementation is
approved by this step.
