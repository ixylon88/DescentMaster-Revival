# D1 native live continuation: ordered doors and buffered controls

Follow-up to [blast credit and capacity](D1_NATIVE_BLAST_CREDIT_OBSERVER.md)
(#328). DMR base `3eec7e708c7858047a8c3c9ec2b13c017e073d37`.
New native pin
[`bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00`](https://github.com/ixylon88/Descent-Win64/tree/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00)
(Win64 [#238](https://github.com/ixylon88/Descent-Win64/pull/238)
merged). The [manifest](D1_NATIVE_TICK_EVIDENCE.json) still contains
87 exact blobs / 48 implementations, nine blobs changed since the
previous pin. Changed bytes fetched and verified against the new
revision; unchanged bytes established by the previous verification and
commit comparison. The existing external observer now invokes the
real public in-process CaptureCheckpoint/RestoreCheckpoint interface.
It does not create an alternate restore function or a file format.
All previous observer cases rerun.

The new cases use synthetic immutable level recipes, no PIG/HOG,
no actual DOS/Windows gameplay, rendering or audio playback. A
continuous reference never calls capture or restore. The source is
separate and destroyed before loading. A fresh candidate is rebuilt
from the same recipe; the repeated lane is destroyed and recreated
at each selected boundary. Neither candidate replays old inputs.
Reports belong to the new runtime and are not accumulated from the
old one. Only public getters and the public trusted checkpoint value
are used; no private fields, object memory layout or binary equality.

## A. Ordered active doors, stationary ordinary AI

Reuse the four-room equal-duration automatic door fixture from the
[active-door observer](D1_NATIVE_MULTI_DOOR_OBSERVER.md), now with
the admitted ordinary weaponless Still robot at slot 0, pilot in room
1 and no input or weapon fire. Q=65536. Initial doors activated in two
orders: A,B,C (IDs 0,1,2) and C,A,B (IDs 2,0,1).
Advance the separate source and continuous reference through tick 350
with the same integer-nanosecond 60 Hz schedule and the common
cue clearing at tick 330. Before destroying the source, capture and
assert that the public flight/door/robot projection and movement/door
report are unchanged. The saved ordered active list is exactly the
insertion permutation, with three changed doors and one live robot.

At tick 350 three restored lanes start in the same public projection:
one load, repeated load, and a deliberately counterfactual checkpoint
with the first two active IDs swapped. A valid permutation is not a
malformed record: it is a different logical state with equal values
for individual doors. Actual results:

| Original order | Alternative order | Survivor at tick 351 (original) | Survivor at tick 351 (alternative) |
|---|---|---|---|
| A B C | B A C | B | A |
| C A B | A C B | A | C |

In the original two cases the last active door retires at tick 352.
At every endpoint 350–356 the correctly loaded lanes match the
continuous public projection, including stable per-door fields,
paired permission masks, active count, retained sound list, ship
motion, live robot motion, awareness/path fields, joints, geometric
sight, shield and bolt count. Both alternative runs are equal
before dispatch and differ in the survivor identity immediately after
the next tick. The robot's sampled visibility at that particular
tick is 0 for both orders: no AI visibility discrepancy is claimed
from this particular swap; the door state itself differs.

The single-load lane first rejects four malformed trusted values on
the same fresh candidate: remainder 1e9, duplicate active ID,
duplicate free projectile slot, mismatched live robot slot. Each
rejection preserves its initial public sample and empty report;
the original valid value can then be loaded into that candidate.
Restoring into the already-running instance is also rejected.
Neither valid load replays previous movement/door activation
callbacks. 40 continuation endpoint comparisons, 18 successful
loads (including two counterfactuals), 10 rejected restores in
the two cases, and two causal permutation controls. The repeated
post-load endpoint comparisons are included in 40.

Historical DOS source at
[`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1):
[WALL.C 548–564](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L548-L564)
compacts the active array at retirement, and
[948–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L970)
increments the loop index after dispatch. The observed Win64
retirement-order dependency is compatible with that source behavior.
[STATE.C 714–720](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L714-L720)
saves the active count and ordered array;
[998–1001](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L998-L1001)
reads back that sequence. Thus original save logic explicitly carries
the order (not a proof of runtime save/load equivalence). Both source
blob IDs checked independently: WALL.C
`1112ebf08c652a60a7de5b42269fd1e0400de4f9`, STATE.C
`49acde87f394f336ab9167b3970d701ad7494204`.
This restates the known active-door behavior, not a new DOS bug.

## B. Partial tick, pending input, actual projectile emission

Independent open two-room corridor; no robot, door, pickup or other
resource owners. Synthetic valid definitions: primary 2Q energy,
wait Q/4, speed 2Q, life 2Q; Concussion ammo cost one, radius
effect Q, clip 4; flare nominal Q energy, life 4Q, light Q. Difficulty
1 gives actual primary cost 3Q/2 and flare cost 3Q/4. Zero gun offsets.
Initial resources: 100Q shield/energy and six Concussion rounds.

The prefix drives primary and nonzero pitch/heading for 20 ms (one
completed tick, two live primary bolts); then a 2 ms call holds primary,
secondary and flare taps without a further tick. At the capture:

- Tick 1, two live bolts and nonzero retained pitch/heading.
- Pending primary/secondary/flare all set; scaled remainder 320000000.
- The source is destroyed; two fresh runtimes load the original
  checkpoint. A separate fresh runtime loads a counterfactual
  checkpoint with the three pending fire flags cleared. All public
  values agree before the pending input is dispatched.

The independent accumulator arithmetic is in units of ns × 60:

| Operation | Remainder (raw) | Committed tick |
|---|---:|---:|
| 20 ms | 200000000 | 1 |
| +2 ms with taps | 320000000 | 1 |
| +11333333 ns | 999999980 | 1 |
| +1 ns | 40 (after subtraction) | 2 |

The control and candidates all stay on tick 1 one nanosecond before
the boundary. The repeated lane is destroyed and restored exactly
there, with the taps still set. One nanosecond later:

| Public result | Original taps | Counterfactual stripped taps |
|---|---:|---:|
| Live bolts | 4 | 2 |
| Concussion rounds | 5 | 6 |
| Energy (raw) | 6406144 | 6455296 |

The difference is one missile and one flare (3Q/4 energy); primary
is still on cooldown. The matched lanes agree for the later identical
inputs through tick 30, including another actual primary fire request
at tick 20. Compare raw tick, time and ship motion, all public pilot
resource and inventory fields, visible palette colors, complete
public projectile/impact fields and muzzle lights, not hidden palette
implementation details. No launch or impact history is replayed by
a newly built observer. A common final destructive read of the combat
queue returns the same four spatialized cues in order for the three
reference/matched runs; a second read is empty. No actual sound output
or inspection of unrelated HUD/pickup report queues.

92 state comparisons, 32 successful loads (including the stripped
counterfactual), four cues. The exact counterfactual shows why a
checkpoint containing only position, inventory and completed tick
would not be a sufficient continuation. Scaled remainder and logical
pending taps travel together; the old DOS variable-frame model is
not assigned these new scheduler fields.

## Admission boundary

Separate actual controls reject capture before any completed tick,
during a real synthetic lethal robot-shot death (tick 1) and during
its ghost phase (tick 122). The corresponding public projections
remain unchanged. This is the intended restricted live-flight
contract, not proof of death-state restoration. No proof of every
rejected input, arbitrary untrusted serialization, baseline identity,
effects beyond tested owners, or atomic publication of a running
game. The caller must construct the same fresh identified baseline.
The distinct presentation/report owners are not silently included.

Native pinned source:
[flight_checkpoint.h](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/flight_checkpoint.h),
[flight_checkpoint.cpp 255–329](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/flight_checkpoint.cpp#L255-L329),
[door_checkpoint.cpp](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/door_checkpoint.cpp),
[robot_checkpoint.cpp](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/robot_checkpoint.cpp),
[flight_simulation.cpp 153–205](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/flight_simulation.cpp#L153-L205)
and [d1_laser.cpp 41–44, 361–435](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/d1_laser.cpp#L361-L435).
The native [continuation documentation](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/docs/continuation.md)
describes the existing broader native test suite; we use the
independent observer here rather than asserting execution of those
separate test binaries.

## Reproduction and follow-up

Linux x86-64, GCC 14.2.0, same
[verifier](../../modern/tools/verify_d1_native_tick_observer.py) and
[observer](../../modern/tools/d1_native_tick_observer.cpp):

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

All prior cumulative prefix comparisons remain 47604 state / 23622
report / 220 local mutations per build, plus previous controls
(38 NoClip and 2520 geometric sets separately). New continuation
comparisons 132, successful loads 50 (including 3 counterfactual
loads), 10 rejected restores, three excluded captures. These are
not added to prefix totals. No new historical defect or DOS bug
issue. [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182) and
[#141](https://github.com/ixylon88/Descent-Win64/issues/141)
remain open. W02/W03, W08/W11 bounded extension; next independent
restore of damaged and actively exploding walls across their ordered
effects and pressure waves, then other admitted owners. Death states,
DOS runtime comparison, file format and publication remain separate.

Executed: exact manifest check PASS, optimized PASS, fail-fast UBSan
PASS, byte-identical combined output. SVG rasterized and visually
checked. No new engine or save-format changes.
