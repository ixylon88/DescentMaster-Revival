# Input and time at the committed simulation boundary

Refs #54, #289–#292; complements the
[caller producer](D1_VISIBILITY_PRODUCER.md) and
[external alignment contract](D1_VISIBILITY_ALIGNMENT.md).
Companion planning issue [Descent-Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177)
(differential saves) and [#97](https://github.com/ixylon88/Descent-Win64/issues/97)
(recorded controls). This is a research-side qualification and an
executed subset fixture, not a save format, save/restore implementation,
production tracer, real DOS/Win64 equivalence result or engine change.
Win64 PR #185 remains untouched until the reproducible-build work and
integration with dev are complete.

## Pinned sources and time domains

Win64 dev at
[`ebd9561782520c944d4ccf215f340132dc876221`](https://github.com/ixylon88/Descent-Win64/tree/ebd9561782520c944d4ccf215f340132dc876221):
[`flight_simulation.h`](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/flight_simulation.h#L75-L108)
and
[`flight_simulation.cpp`](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/flight_simulation.cpp#L148-L192).
Let n be the number of committed ticks. Raw fixed-point game time is

```text
T(n) = floor(65536 * n / 60)
dt(n) = T(n+1) - T(n)
P := P + 60 * active_elapsed_ns
while P >= 1,000,000,000:
    ... ordered simulation dispatch ...
    P := P - 1,000,000,000
    n := n+1
```

The implementation divides the tick before multiplication in TimeAt.
In one second: 44 steps of 1092 and 16 of 1093, sum 65536.
A normal call boundary has 0 <= P < 1e9. An intermediate committed
tick inside a catch-up batch can have P >= 1e9 until the batch finishes.
One call can execute zero to six ticks; an elapsed interval over 100 ms
or a finished flight suspends instead. A normal completed gameplay
tick commits at lines 356–360; terminal paths at 279–286, 319–322 and
348–350 increment via finish_tick and suspend, skipping some ordinary
tail work. Do not equate terminal and ordinary commit boundaries.

Win64 TimeAt is signed 64-bit 16.16, and the level tick is uint64.
The guard at 183–185 reserves an absolute-deadline interval of
32768 seconds before the signed-64 time limit. Its actual guard was
exercised in the test via the existing test-only FlightClockTest
friend (direct injected limit tick, no simulation of millions of
years). The clock formula crosses T(1966080)=2147483648 without
wrapping in Win64. This is the numerical signed DOS 32-bit boundary,
not a real DOS overflow experiment or a new bug finding.

In a tick:

| Boundary | Actual values / role |
| --- | --- |
| Dispatch entry, 186–188 | Native n, T(n), T(n+1), exact dt; neither native n nor D1Laser::frame_ assigns external experiment tick/anchor. |
| Secondary/flare/drop, 200–210 | Warn rendered robots; consume held/buffered request at T(n), not T(n+1). Record attempts and separately actual acceptance; failed action is not a successful input effect. |
| Controls, 224–237 | Six signed effective integer durations after ramp, analog mix, clamp and cruise; dead player uses zero controls, resets cruise. |
| Pickups / world, 238–289 | BeginTick(T(n+1)), wall/effect/trigger and ship physics; level crossing can terminate before AI. |
| Robot sight, 290–310 | MoveRobots uses observed dt and piloted radius; current pickup time has been set to T(n+1). Projectile update increments frame_ later (d1_laser.cpp:822). |
| Tail, 328–360 | Primary at T(n+1); pickup EndTick expires effects; committed ramp values, buffer clears, remainder decrement and n increment. |

The producer should record both before and after raw time at the actual
boundary, not derive an external anchor from either. A DOS frame,
presentation call, Win64 completed tick and native projectile counter
are four distinct notions; the last may not advance on an early exit.
A live/finished state and actual phase reach are part of the trace.

DOS Registered reference
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1):
[`MAIN/GAME.C`](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3969-L4049)
renders conditionally, then calc_frame_time (1254–1297: raw timer
difference, turbo and clamp to F1_0/150…F1_0/5), dead/control-center
phase, ReadControls or zero Controls, then GameTime += FrameTime.
Later object movement and AI follow. The fixed-frametime override is
debug-conditional; do not assume ordinary registered runtime is
fixed-60 Hz. [CONTROLS.C:218–267](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CONTROLS.C#L218-L267)
uses actual raw control durations and game time, not input device
poll timestamps; GAME.C:4049 consumes primary held state **or** down
count. Record DOS FrameTime, RealFrameTime, GameTime before/after,
native input fields and actual phase, never synthesize from FPS.
[STATE.C:667–668,871–872,1039–1043](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1039-L1043)
saves/restores GameTime but resets Fusion/weapon deadlines on restore.
This is already known historical save behavior, not a new DOS bug
claim. Do not copy that reconstruction policy into the differential
save without testing the next-tick outcome.

## Input witness is larger than a frame command

Win64 app
[`main.cpp:1632–1647,1699–1719,1751–1761,1772–1776,1880–1902,2101`](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/app/main.cpp)
polls once per presentation, including zero-/multiple-tick calls.
Weapon selections use GameTime() directly before Advance (also possible
without a simulation tick). Death continuation, reset, auto-level
changes and menus have explicit out-of-tick semantics. FlushControls
clears pitch/heading ramps and pending weapon taps but retains time
remainder and cruise. Suspend additionally drops pending time, calls
D1Laser::Suspend (Fusion warning/audio behavior) and clears pickup
sounds. Reset clears level clock and resets subsystems; player respawn
does not reset level time. Stop-cruise can mutate cruise in a zero-tick
Advance before its finished/stall guard. Do not invoke these transitions
silently just to serialize a live simulation.

Proposed *separate* witness layers:

1. Native poll/order: post-device-resolution FlightAxes (six signed
   keyboard axes, six raw analog values in 1/1024, held primary and
   secondary, flare edge, bomb count, cruise and stop-cruise), exact
   elapsed_ns and ordered between-tick actions (weapon selections,
   reset, suspend, flush or explicit gameplay option changes), success/
   failure and resulting mutation. Device-specific event timing and
   presentation remain contextual; a single poll may drive many ticks.
2. Actual tick entry: observed n, raw T(n)/T(n+1)/dt, held levels plus
   buffered requests and effective control durations after mixing.
   Record before/after action acceptance at actual sites; absence of
   invocation is unknown or an explicitly observed guard, not a zero.
   On catch-up ticks held fire may repeat but the buffered edge counts
   clear at the first normal completed tick. Record actual rendered
   publication consumed (see below).
3. External trial: plan defines unique step and semantic anchor,
   common canonical applied input fields (only fields with justified
   equivalence across engines). Retain engine-specific input fields and
   timing in sidecar; don't hash unrelated native input structs as if
   identical, or copy a planned digest into the witness. DOS control
   durations/counts must be separately matched. No common production
   input codec or actual DOS producer established by this study.

Capture must use the true internal MoveRobots boundary of each tick,
including catch-up steps. A caller stamp before the whole Advance
cannot truthfully stand in for all of its ticks. Early return may
leave a planned robot anchor missing. This provides a concrete
specification for the later integration of #185, without modifying it.

## Gameplay-visible publication is not just presentation

At the pinned Win64 revision:
[`object_order.cpp:39,103`](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/scene/object_order.cpp)
clears and records at actual publication;
[`d1_homing.h:69–86`](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_homing.h#L69-L86)
stores both a 50-entry ordered list (halve count at capacity) and a
350-slot drawn bitset.
[`d1_homing.cpp:102–150`](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_homing.cpp#L102-L150)
uses the order for homing; [d1_robot_evasion.cpp:33–45](https://github.com/ixylon88/Descent-Win64/blob/ebd9561782520c944d4ccf215f340132dc876221/src/core/d1_robot_evasion.cpp#L33-L45)
uses WasDrawn for the pending-warning consumer.
The actual tiny public-API fixture records 51 distinct invented slots:
ordered count 26 (0…24,50), drawn count 51 (0…50). Slot 49 is absent
from the ordered list but still drawn. These two components cannot
be collapsed to one lossless list. This is an intended bounded policy,
not a new historical or current game bug. It is an explicit
checkpoint dependency.

Record both components using stable object identities, plus publication
validity/epoch and any pending consumer state. Preserve order and
multiplicity of the list and the set's distinct membership. Do not
recompute a new render list on load unless proven equivalent at the
next consumer boundary (and distinguish no publication from an
observed empty publication). Actual publication may remain unchanged
over several catch-up ticks. The visual image, GPU resources and
optional save preview can remain separate.

## Consequences for differential save issue #177

Define a quiescent, ordinary completed **poll boundary** first (not an
arbitrary point during a tick or a partially completed catch-up batch).
A read-only capture at such a boundary still needs simulation- and
resumption-relevant state. Alternatively define a canonical replay-only
step boundary with **explicit preconditions** (no pending time/actions,
or separately retained queue) and test the policy. Do not call Flush or
Suspend to create unrecorded state changes during capture.

| State category | Proposed treatment (schema/rules to be versioned separately) |
| --- | --- |
| Immutable baseline | Resource/mission/level definitions and initial identity manifest. No duplication of unchanged bytes; reject incompatible resource identities. |
| Native simulation time | Store completed tick n as authoritative for fixed-60 rules; T(n) is exactly derivable under the same rules, may be a diagnostic cross-check. Keep every independently advancing timer/deadline and native counter not proved derivable. |
| Resumption scheduler | Raw scaled-ns remainder and pending discrete requests; keyboard ramps and cruise. Preserve or explicitly canonicalize only under a documented and proven resume policy. Keep gameplay-affecting settings separate from purely visual preferences. |
| Ordered gameplay state | Stable IDs, life/death/removed and appended objects, ordered references and random streams, independent weapon/powerup/door/AI deadlines. No assumption of default values if omitted unless baseline comparison establishes them. |
| Derived/consumer state | Preserve the last published ordered homing list **and** drawn set until their equivalence is proved by reconstruction. Retain warning/consumer state. A screenshot is not the publication. |
| Representation | Canonical compact versioned JSON in deterministic ZIP (planned, not implemented); exact signed/unsigned integer types and bounds; 64-bit raw values must not silently round through binary64. Preserve identifiers/order; derived fields may be omitted only after an equivalence test. |

For a defined rule profile R, complete state S and applied input I,
the acceptance property is next-step equality of authoritative state
and relevant observable effects between uninterrupted and fresh
restored instances, repeated over subsequent ticks. For a proposed
omission, run a paired test: if the result differs, that field (or an
equivalent sufficient representation) is required. Equality for a
limited fixture proves only that fixture, not completeness.

## Executed independent tests

- Exact 83 Win64 blobs (79 portable source/header/used fixture inputs,
  four inspected app/scene files) at the pinned dev revision and
  three DOS source blobs; 91 ordered source-line anchors were checked.
  KCONFIG.C text can be viewed but its delivered bytes did not match
  its Git blob, so it is excluded from exact source claims.
- GCC 14.2.0, C++17, strict warnings: real portable Win64 code compiled
  with the independent new C++ probe, using the existing test friend.
  Only selected temporal fields and pose are transferred in a
  data-free fixture, with an initially equivalent weapon fixture.
  No general restore implementation, private game data or engine edits.
- Actual result: reference tick 6, T=6553, P=480000000, pitch=408,
  heading=-816, cruise=30, all latches true (bomb count 10). With next
  8666667ns poll, reference and subset clone tick 7, T=7645, P=20,
  same pose. Omitting P leaves tick 6; omitting ramps changes rotation
  from [6250,-12527,0] to [4411,-8852,0]; omitting cruise changes the
  next position from [-293,66,16301] to [-233,98,14998] in raw fixed units;
  omitting tick changes the native time to 1092.
- An actual buffered primary tap after 8ms (0 completed ticks) fires
  at the next tick when restored with the buffer: 1 salvo, 2 bolts,
  energy 6504448 vs initial 6553600 (difficulty-1 cost 49152).
  Drop only the latch: 0 salvos/bolts, energy unchanged, same tick/time.
  No other weapon/gameplay subsystem is claimed restored.
- Actual 51-vs-26 publication witness and explicit zero-tick cruise,
  pause/flush/suspend/reset behavior. Python 3.12.16: four independent
  arithmetic/checksum controls; 26 observed-fixture checks and 10
  rejected contradictory records; 134 unchanged producer/alignment/v1
  controls passed. Diagram rendered and visually inspected.

Reproduction from a fresh research checkout; separately obtain exact
source revisions above. The source verifier accepts detached files
preserving their byte content or full checkouts; manifest lists all
required files. No KCONFIG.C bytes required.

```sh
python3 modern/tools/verify_d1_input_time_state.py --source-files WIN64_ROOT DOS_ROOT
python3 modern/tools/verify_d1_input_time_state.py --self-test
g++ -std=c++17 -O1 -Wall -Wextra -Wpedantic -Werror -I WIN64_ROOT/src -I WIN64_ROOT/tests \
    WIN64_ROOT/src/core/*.cpp modern/tools/probe_d1_win64_input_time.cpp -o /tmp/d1-input-time
/tmp/d1-input-time > /tmp/d1-input-time.json
python3 modern/tools/verify_d1_input_time_state.py --probe /tmp/d1-input-time.json
python3 modern/tools/verify_d1_visibility_producer.py --self-test
python3 modern/tools/verify_d1_visibility_alignment.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --self-test
inkscape docs/research/figures/d1-input-time-checkpoint.svg --export-filename=/tmp/d1-input-time-checkpoint.png
inkscape docs/research/figures/d1-render-publication-state.svg --export-filename=/tmp/d1-render-publication-state.png
```

No production Win64 worktree or draft changes; no new confirmed DOS
bug, new Win64 bug claim, real mission, DOS run or executable delivery.
Next: qualify actual inner FVI entry/result sites and producer phase
stamps; integrate production input/time acquisition into #185 only
when the Win64 reproducibility work is ready.
