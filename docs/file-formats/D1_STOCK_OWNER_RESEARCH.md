# D1 Registered: rescue, feedback, clock and ordinary robot-death owners (research r1)

Extends [pilot and placement r1](D1_STOCK_PILOT_PLACEMENT_RESEARCH.md) and the [86-group classification](D1_LOGICAL_DIFF_CLASSIFICATION.md). Related native work: [Win64 #317](https://github.com/ixylon88/Descent-Win64/pull/317), [#177](https://github.com/ixylon88/Descent-Win64/issues/177). This is a restricted persistent research fragment, **not** a production save format or editor write permission.

## Native sources and identity

The native capture compiles unmodified Win64 sources at 646b77547db36059791852702eb2c3c03190b715, whose tree is identical to merged dev 26033558c015187f3c4a4fb013836bd8592f4d8f. Source identity is checked before compiling and against actual compiler dependencies afterwards (204 files). Relevant owners: `src/core/flight_checkpoint.cpp` (CheckRescue, CheckFeedback, CheckRobotTimeline), `flight_simulation.h/.cpp`, `robot_checkpoint.cpp`, `d1_robot_hits.cpp`, `d1_pickup_feedback.cpp` and the existing `tools/diagnostics/save_mine_probe.cpp`. The external adapter uses real Flight capture, advance, restore and feedback consumers.

The stock lane resolves the exact Registered HOG/PIG and entry recipe, retaining original ordinal-to-slot identity. All 30 mine bases are independently resolved; only mine 1 is executed. Contacts are controlled approaches to original ordinals 13 (shield), 34 (hostage), 2 and 6 (shield and energy). A separate **invented one-room corridor** uses an ordinary robot in slot 1, entry score 1200, entry total kills 7 and a 500-point robot. This is not a recorded stock-mine battle.

## Owner contract

| Owner | Representation and authority | Do not infer from |
| --- | --- | --- |
| Clock | exact tick and fractional nanosecond accumulator remainder; raw Q16.16 game time derived | elapsed wall time alone, HUD time |
| Latched input | existing input bits and queued secondary drops | current host input |
| Rescue | optional last rescue time on the elapsed simulation tick lattice, consistent with rescued passengers | score, removed hostage slot alone |
| Feedback | added-score sum and its timer, message timer, ordered messages, pending pickup sounds and ordered selection events | pilot points, rescue timestamp, sound already delivered |
| Ordinary death | unique original robot slot, optional elapsed death age; absent age in retained record means removal completed | vacant slot or one-shot kill notification |
| Pilot and placement | prior r1 contract, exact sparse pilot overlay and verified slot removals | transient notifications or guessed resource identity |

For clock tick n, fractional remainder r and integer nanoseconds d, n' = n + floor((r + 60d)/10^9), r' = (r + 60d) mod 10^9. Game clock T(n) = floor(65536n/60), raw fixed-point seconds. Require 0 <= r < 10^9, bounded tick, valid lattice timestamps and elapsed ages consistent with an earlier tick. The rescue record is not a countdown. Timers are separate and range-checked. A nonzero score display ages with ticks; the zero-added score timer is retained in the observed implementation. Feedback order and unconsumed events are significant, even at unchanged simulation time. Only pickup/selection pending sounds are in this fragment; combat sound cue/id metadata was observed separately, without spatial/gain serialization or audio playback.

The death record uses a verified ordinary slot, unique identity and an age consistent with the fixture's breakup/removal thresholds. Native kill reports are transient, not saved authority. The cumulative pilot count and score change once; neither repeated restores nor consumption of the report credits them again. Full generated/boss/terminal death and animation/collision closure are not admitted by this model.

## Actual observations

Raw fixed-point values, not rounded display seconds:

| Stock phase | Tick | Remainder | T(n) | Rescue time (hostage only) | HUD message timer | Ordered pending sounds (shield / hostage / pair) |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| Entry | 1 | 999999980 | 1092 | absent | 0 | empty |
| Contact | 2 | 40 | 2184 | 2184 | 196608 | [80] / [91] / [81,80] |
| Delivered and reloaded | 2 | 40 | 2184 | 2184 | 196608 | empty |
| Subtick (+1 ns) | 2 | 100 | 2184 | 2184 | 196608 | empty |
| Next (+16666666 ns) | 3 | 60 | 3276 | 2184 | 195516 | empty |

Hostage: pilot score 0 -> 1000, passengers 0 -> 1, added-score timer 131072 -> 129980 at tick 3. Shield and energy contacts have zero added score, but retain timers 131072 (single) and 262144 (pair). In pair order, energy precedes shield. A delivered queue does not replay after reload; HUD remains. The fresh restored receiver and original are compared at each selected continuation point.

| Synthetic phase | Tick | T(n) | Robot slot 1 death age | Pilot score / total kills |
| --- | ---: | ---: | --- | --- |
| Before | 1 | 1092 | no record | 1200 / 7 |
| Killed, then report drained | 7 | 7645 | 1092 | 1700 / 8 |
| Breakup | 21 | 22937 | 16384 | 1700 / 8 |
| Removed, then reloaded | 36 | 39321 | absent age, retained record | 1700 / 8 |

Actual weapon fire causes death in the controlled fixture; original report drain yields one 500-point kill, restored flight reports none. Breakup and removal are witnessed, not inferred from a fabricated score ledger.

## Restricted persistent encoding and validation

The independent Python verifier recomputes pilot/placement and clock values, validates shapes, type/range, timestamp lattice, rescue and death consistency, builds a canonical JSON envelope with the profile discriminator, prior core, and owner projection. No repeated game-time authority; only tick and remainder are encoded. 22 individual files (16 stock, 6 synthetic), 380–1052 bytes, each read back independently; the selected native display/pilot fields and time are matched. Same-state delivered/reloaded and removed/reloaded files are byte-identical where appropriate. This is selected logical reconstruction, not C++ loading these files or constructing a complete candidate from disk.

Native 20 controlled rejections: invalid remainder, HUD timer range, negative sound (each stock lane), four rescue inconsistencies (missing, off-grid, missing passenger, future), four death inconsistencies (off-grid, wrong slot, duplicate, inconsistent kill count), and three nonfresh receiver guards. All 17 malformed-candidate checks reject on a fresh receiver and then allow a valid retry on that receiver; three nonfresh guards separately check no mutation. The live original is unchanged by rejection. Independent decoder adds 19 negative controls including canonical encoding, owner validity, feedback and death. No new historical DOS bug is established; do not treat these validation controls as defect evidence.

The next gate is extending the independent candidate to additional owners while preserving one authority per semantic group, then native disk activation and exact continuation. Whole HOG/PIG hash admission and all other gates of #377 still apply. The selected owners are not a complete simulation, and no new Windows or DOS execution was performed.

[Reproduction guide](../../modern/tools/D1_STOCK_OWNER_RESEARCH.md) · [German research addendum](../research/appendices/D1_STOCK_OWNER_RESEARCH.md).
