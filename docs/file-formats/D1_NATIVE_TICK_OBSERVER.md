# D1 native ordinary tick: external read-only witness

**Scope note:** This records the #314 geometry-free experiment. The same
runner and manifest have since been extended in the [corridor witness](D1_NATIVE_CORRIDOR_OBSERVER.md);
use the #314 merge commit bc0cb16dbcc0eba8263a842b3c0e7dcd1cabe625
for the exact earlier 77-blob/360-prefix run.

Follow-up to [the continuation protocol](D1_CONTINUATION_PROTOCOL.md)
(PR #313), tracking [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) and
[Win64 #141](https://github.com/ixylon88/Descent-Win64/issues/141).

## Source and boundary

DMR research base
[6036a80d27e17a6e56bf4bf67349f4fb00bb4438](https://github.com/ixylon88/DescentMaster-Revival/tree/6036a80d27e17a6e56bf4bf67349f4fb00bb4438).
Win64 0.0.116, package 31 source,
[168901a8c828b7778c2eca6bf529c2859a42b497](https://github.com/ixylon88/Descent-Win64/tree/168901a8c828b7778c2eca6bf529c2859a42b497)
(merged #224). This is a new revision compared with #313.
The [manifest](D1_NATIVE_TICK_EVIDENCE.json) pins 77 exact Git blobs:
the CMake core source declaration, 42 implementation files and 34
headers. Verify every blob before compilation. Neither source copies,
private build packages nor the resulting executable are part of DMR.

The Win64 [research boundary](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/AGENTS.md#spielkern-regressionstests-und-forschung)
requires external tests via existing interfaces and separate research
branches for unavoidable internal measurements. There is deliberately
no change to Win64, its existing research branch or its workflows.

The public [flight scheduler](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/core/flight_simulation.cpp#L146-L190)
adds elapsed nanoseconds × 60; a tick consumes 1,000,000,000 scaled units.
The [ordinary commit](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/core/flight_simulation.cpp#L355-L364)
clears tap buffers, retains ramps and debits the accumulator before
incrementing the level tick. Early transition exits instead increment
and suspend (e.g. lines 278–288, 320–324, 348–352). Public
[Ticks, GameTime and State](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/core/flight_simulation.h#L84-L110)
are enough for a narrow external observation, not for identifying
every internal branch or asserting all-state equivalence.

The first positive fixture intentionally constructs a geometry-free
FlightSimulation with an artificial valid ship and no doors, triggers,
pickups, weapons, render list or other transition-capable systems.
There is no death or exit path in this fixture; check the public
Finished, Exit and Death status as well. **Only in this deliberately
restricted scope** does an exactly-one-tick return qualify for the
ordinary commit comparison. A general outer call, even if its tick
count advances by one, need not have completed the ordinary path.
The absence of subsystems is a fixture property, not evidence that
their internal values match or that a real mine may omit them.

## 1. Integer schedule and explicit reach

Let B = 1,000,000,000 scaled units, H = 60. Define the cumulative
host stimulus in integer nanoseconds

    E(n) = ceil(n B / H)
    elapsed(n) = E(n) - E(n-1)

from a freshly reset fixture. At tick n, the expected remainder is

    r(n) = H E(n) - n B

which is 20, 40, 0 for n = 1, 2, 3 and repeats. It is an **inferred
schedule invariant**, not a read of private pending_. The supplied
elapsed interval alternates 16,666,667 / 16,666,667 / 16,666,666 ns.
Every call checks the actual public before and after tick count;
if it differs from one, no ordinary sample is admitted. Raw 16.16
time is floor(n × 65536 / 60) and therefore has 1092/1093 increments.
The independent time check uses that integer relation.

The external driver supplies logical inputs and integer elapsed time,
not measured process time. Sampling overhead cannot become next
tick input in this experiment. It does not measure overhead in the
viewer or prove real-time presentation equivalence. There is no
polling of devices, sleep, sound consumption or render between
the calls.

## 2. External sample and controls

The [independent C++17 harness](../../modern/tools/d1_native_tick_observer.cpp)
copies the following through a const reference after Advance returns:

| Field | Observation |
| --- | --- |
| Level tick and raw game time | Public Ticks and GameTime |
| Position, linear and angular velocity | Exact signed fixed-point components |
| Orientation | All nine raw matrix components |
| Turnroll and segment | Exact integral owner values |

These are all current members of
[FlightState](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/src/core/flight_physics.h#L33-L40).
Equality is memberwise, not an object-memory comparison, pointer,
floating conversion, checksum or sorted object list. Nothing calls
a gameplay setter, constructs a render list, invokes FVI or drains
a queue for measurement. The sample array is bounded at 120 rows;
no per-tick export and no custom core callback. The C++ driver
performs its comparisons and prints only aggregate results.

For each of three input schedules, one observed instance advances 120
ticks, copies the sample and repeats the read. The capture-off
controls are intentionally **independently instantiated for each
prefix** n = 1..120. Perform exactly n matched advances, check their
tick counts, but otherwise do not read the projected state until the
last return. Compare that terminal sample to the observed instance
at n. Thus a difference that reconverges by tick 120 can still be
found at the earlier tested endpoint. These are endpoint comparisons
over separate executions, not a simultaneous unobserved trace and
not a guarantee against a difference within a tick or nondeterministic
rare behavior. Both arms still use public tick-count qualification.

The three stimuli are neutral input (with the specified artificial
ship), sustained translation with direction reversal and mixed
turn/heading/bank/cruise/stop controls. Require actual motion in the
two non-neutral cases. For each completed series mutate eight local
sample copies (tick, time, position, velocity, angular velocity,
orientation, turnroll, segment) independently; the comparator must
reject each. No game state is intentionally corrupted.

Separate scheduler controls:

- Zero elapsed and one 16,666,666 ns call: zero ticks, not admitted.
- FlushControls followed by one ns after that partial interval: one
  tick; the remainder is retained, independently of other input fields.
- Suspend followed by one ns after the same partial interval: zero
  ticks, not admitted. This checks elapsed behavior, not the contents
  of private tap buffers.
- One 100 ms call: six ticks, rejected for one-tick observation.
  With identical held input, compare its **endpoint** against six
  single-tick calls at the same accumulated elapsed time. No
  intermediate grouped-call state is observed.
- A 100,000,001 ns call after the grouped call: zero ticks, projected
  endpoint unchanged and not admitted. Explicit Reset returns clock
  and count to zero; reset is a separate epoch, not reverse time.

The existing [Win64 flight history probe](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/tools/diagnostics/flight_history.cpp#L221-L242)
compares synthetic corridor movement and optional existing reports
over 600 ticks. [Its report test](https://github.com/ixylon88/Descent-Win64/blob/168901a8c828b7778c2eca6bf529c2859a42b497/tests/flight_reports.cmake)
is broader and continues to own those reports. This witness isolates
the external projected-state read itself (both geometrically and
through independent capture-off prefixes). Reuse the existing
diagnostic fixture when expanding to geometry and gameplay
consumers; do not install a second game-core observer framework.

## 3. Reproducible local checks

[Compiler runner](../../modern/tools/verify_d1_native_tick_observer.py)
requires Python 3, a GNU-compatible C++17 compiler and a trusted
local checkout or source export matching the pinned Win64 revision.
Local tools: Python 3.12.16 and GCC 14.2.0 on Linux x86-64.
The runner checks blob IDs, verifies that the complete list of 42
implementation files agrees with the pinned CMake declaration,
copies only the checked inputs to a temporary directory, compiles
and links outside the checkout, and removes intermediates on exit.
No CMake, graphics SDK, game data, private GitHub Actions, or network
is required for this invocation. The private source is supplied
separately with authorized access.

From the DMR checkout:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/pinned-win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/pinned-win64 --jobs 6
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/pinned-win64 --jobs 6 --sanitize
```

Expected successful run: 77 exact blobs, 42 core sources, scheduler
controls passed, 120 independent prefixes per scenario (360 total),
repeat-read checks and 24 local sample mutation controls, ending in
`NATIVE TICK OBSERVER PASS`. The two compiler modes use -O2;
the optional mode adds undefined-behavior sanitizer and halts on
the first report. Source verification can run independently without
a compiler.

Executed locally against the exact manifest: --check-only, optimized
run, and optimized UBSan run all passed. Each compile/run completed
all 360 prefix comparisons and 24 mutations independently; no UBSan
report occurred. These are two builds of the same experiment, not
720 distinct gameplay scenarios. No local or public workflow is configured to retrieve
the private source.

## 4. Limits and next step

This is **host-native execution of the actual portable Win64 core**
under artificial input, not a full Windows game binary, real level,
DOS run, restore test, or a new native save format. The observer
has no direct access to private accumulator/ramp/tap fields, RNG,
door/reactor/robot state, selected targets, render candidates or
one-shot events. A passed projection does not close any of the
15 complete families from #313; W02/W03 gain only a bounded external read/clock control, not a
menu, input-buffer inventory or restore witness; W01 resource
admission is not exercised. No new historical DOS defect or
current Win64 defect is established.

Next: extend the same off/on method with one existing synthetic
corridor fixture (ordinary collision-free translation first,
then a reached wall contact). Include explicit reached/suppressed
movement outcome, stable identity and exact geometry provenance;
use only existing public interfaces and the existing report
implementation. If a necessary state cannot be observed outside
the core, mark it unknown and propose an isolated research branch
rather than adding diagnostic fields to production. Actual private
in-memory restore and the historical [DOS #50](https://github.com/ixylon88/Descent/issues/50)
witness remain separate.
