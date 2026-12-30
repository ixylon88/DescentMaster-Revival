# Native campaign ledger across ordinary deaths, secret route and Game Over

## Claims and pinned evidence

DescentMaster base: `f39c17619e73eb9e58f9b8e3ddfbd3b7ab913802` (PR #345).
Historical Descent source: `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Win64: `cf34a118567678d3c78c9bd954da8fd0b68d8a0f` (0.0.118-14).
The [manifest](D1_NATIVE_CAMPAIGN_EVIDENCE.json) adds the actual
`ScoreProgress` implementation and 18 transitive headers to the 89-blob
respawn-AI evidence. It verifies all 108 blobs and the same 50-core-source
CMake graph. Section garbage collection links the real portable score
functions without unrelated menu rendering. No extracted game assets,
DOS executable, Windows GUI, archive loading, high-score file writing or
campaign snapshot file is used. The coordinator is a synthetic observer
of the native owners, not a replacement application.

## Historical and port owners

- [GAMESEQ.C:479–510](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L479-L510)
  initializes the campaign at New Game; [533–575](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L533-L575)
  sets the entry score, clears the level time component, local deaths and passengers,
  and adds initial robot and hostage counts at entry. Level hours remain
  incorrectly retained (existing LVL-01 / [DOS #83](https://github.com/ixylon88/Descent/issues/83)).
- [687–703](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L687-L703)
  increments both time fields, including exploded-player time, with strict
  rollover when the remainder is greater than 3600Q. Q = 65536.
  [GAME.C:3954–4003](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4003)
  updates statistics before calculating the next FrameTime and before the
  endlevel branch. Thus outgoing endlevel frames contribute (previous-frame
  interval; do not infer exact DOS elapsed seconds from a Win64 trace).
- [COLLIDE.C:1245–1269](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1245-L1269)
  increments both single-player robot death counters on the lethal transition,
  regardless of player score credit. Initial population and deaths are
  different quantities; generated robots may make their ratio exceed 100%.
- [GAMESEQ.C:1147–1159](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1159)
  credits aboard hostages only on success; [1336–1392](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1392)
  distinguishes loss of life, ordinary same-mine respawn, failed escape and
  Game Over. Game Over on the last life does not award the level bonus.
- [SCORES.C:273–282,409–427](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L427)
  produces final score, signed starting/ending level, difficulty, integer
  percentages and total seconds. Ratios divide only for positive denominator.

Win64 [high_scores.cpp:26–51](https://github.com/ixylon88/Descent-Win64/blob/cf34a118567678d3c78c9bd954da8fd0b68d8a0f/src/scene/high_scores.cpp#L26-L51)
accumulates initial denominators, rescued numerator and ticks at settlement.
The pilot retains cumulative kills and score. Result computes
`min(32767, floor(100*n/d))` for positive d, zero otherwise, and
`min(INT_MAX, floor(ticks/60))` seconds. It keeps the subsecond remainder
across levels. The signed level numbers preserve secret slots.
[main.cpp:2197–2222](https://github.com/ixylon88/Descent-Win64/blob/cf34a118567678d3c78c9bd954da8fd0b68d8a0f/src/app/main.cpp#L2197-L2222)
calls Finish after confirmation, then returns a next mine or exits.
Finish itself is additive, not idempotent. This is a static application
path observation, not an exercised result-screen integration claim.

## Native sequence

Skill 4, synthetic corridor fixtures, entry 24,000 points and three lives.
The first mine reuses the established ordinary-death fixture (one placed
robot, two placed hostages, generated factory robot, reactor fire, door).
The first hostage is contacted and the real shot kills a robot; the cargo
is lost when the player dies. In the first death interval the reactor and
ordinary bolts remain. Death #2 begins 11 ticks after the first continue,
as in #344; for this experiment turn off new enemy fire at that lethal
boundary and wait 330 ticks after the second explosion before continuing.
Apply forward thrust after tick 707 to reach an actual secret exit. This
is a deliberately controlled route, not a claim about a stock level.
The next two new native owners use the carried pilot and independent
placement lists, a normal exit in secret -1 and a triggered countdown and
last-life failed escape in level 11. No direct mutation of a live pilot
to force death or exit. Result metadata is supplied by the observer from
its known synthetic placements, not a real archive or DescribeLevel call.

| Event | Local tick | Score | Lives | Cumulative robot deaths | Committed ticks |
|---|---:|---:|---:|---:|---:|
| Entry 10 | 0 | 24000 | 3 | 0 | 0 |
| Death 1 lethal / explosion / continue | 119 / 240 / 245 | 25123 | 2 | 1 | 0 |
| Death 2 lethal / explosion / continue | 256 / 377 / 707 | 25123 | 1 | 1 | 0 |
| Secret exit 10, bonus credited | 768 | 34223 | 1 | 1 | 768 |
| Normal exit -1, bonus credited | 61 | 46723 | 1 | 1 | 829 |
| Game Over 11, no bonus | 2044 | 47723 | 0 | 1 | 2873 |

Continue cannot debit twice; both respawns retain the clock, kills and
points without resurrecting the removed hostage. Each new mine takes a
new entry score, local flight starts from zero, total score/kills/lives
carry. Finish has not been called during either death. First settlement
credits 0/2 rescues, second 1/4, final 1/6; displayed percentages 0,25,16.
Robot death ratio 100% in all three rows (one initial robot, one death).
The final row reports first 10, last 11, 47 full seconds, 47723 points.
The final contact still added 1000 points even though the passenger was
lost and no level bonus followed.

## Escape accounting and boundary witnesses

At the successful normal exit in mine -1, start the actual D1Endlevel
with a synthetic valid exterior route. Advance 748 escape ticks until
Finished; repeated Advance on the terminal flight cannot advance its
61 ticks. After settling that mine, FlightSimulation-only total is 829
ticks, 13 seconds. Including the measured escape time would be 1577
ticks, 26 seconds. This is a direct owner-level measurement plus static
application call-site evidence, not a Windows-rendered or DOS comparison.
[main.cpp:1946–1984](https://github.com/ixylon88/Descent-Win64/blob/cf34a118567678d3c78c9bd954da8fd0b68d8a0f/src/app/main.cpp#L1946-L1984)
advances the independent escape owner. Its ticks are not passed to either
Finish call. [Win64 #262](https://github.com/ixylon88/Descent-Win64/issues/262)
tracks the discrepancy, including paused pages and missing/skipped sequence.
The DOS timing is intentionally not simulated by adding these native ticks.

Independent native boundary tests:
- 59+1 ticks in different committed mines yields 1 second, not 0.
- Zero denominator returns zero; 3/2 yields 150%, not capped at 100%;
  328/1 clamps 32800 to 32767. Signed level -1 displays S1.
- 128 hours produces 128:00:00; extreme seconds clamp to INT_MAX.
- A repeated Finish increments the same denominator and tick sum twice,
  confirming that exactly-once ordering belongs to the coordinator.
- Two actual projectile kills at tick 8 with initialized cumulative
  counter 32767 or 65535 produce respectively 32768 or 0, while local
  deaths = 1 and score = 1123 in both cases. This is not a stock campaign
  reachability claim. [Win64 #261](https://github.com/ixylon88/Descent-Win64/issues/261).

## Distinct historical source defects and disposition

| ID | Historical condition and source | Win64 disposition |
|---|---|---|
| SCO-02 | [PLAYER.H:253–254](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L253-L254), [INCLUDES/TYPES.H:35](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/INCLUDES/TYPES.H#L35): signed byte hours. At 127 hours + a remainder >3600Q the increment cannot represent 128. Exactly 3600Q is still retained by the strict comparison. With two's-complement narrowing the total can become negative; actual DOS compiler result not measured. [DOS #112](https://github.com/ixylon88/Descent/issues/112), distinct from LVL-01. | Structurally avoided in ScoreProgress via uint64 ticks and explicit seconds clamp; [#141](https://github.com/ixylon88/Descent-Win64/issues/141). |
| SCO-03 | [PLAYER.H:243–248](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L243-L248), COLLIDE.C:1263–1264: signed-short death counters cannot represent 32768; source condition, no retail reachability proved. [DOS #113](https://github.com/ixylon88/Descent/issues/113). | uint16 total_kills avoids signed boundary but wraps at 65536. Native witness; checkpoint validation also narrows entry+deaths. [#261](https://github.com/ixylon88/Descent-Win64/issues/261). |
| SCO-04 | [SCORES.C:273–282](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L273-L282), 415: direct narrowing of positive ratio to signed short, even with representable input counters (328/1 -> 32800). Values >100 are legitimate. [DOS #114](https://github.com/ixylon88/Descent/issues/114). | Structurally avoided via widened product and signed-short clamp, native tests [#261](https://github.com/ixylon88/Descent-Win64/issues/261). |

The historical conversions are implementation-defined, not proof of a
crash, fixed compiler behavior, or a normally reachable retail state.
Each issue calls for an independent targeted patch15a correction with
save/score ABI compatibility explicitly considered. No implementation
change in this research PR; no changes to historical or dev DOS sources.

## Differential continuation contract

A campaign snapshot must distinguish committed ledger C from the active
mine's local progress L. Store or deterministically reconstruct the
campaign entry slot and last committed slot, committed ticks including
fractional seconds, initial robot/hostage sums for committed mines,
committed rescued count, active mine entry score and initial counts,
cumulative pilot score/deaths/lives, active flight ticks, removed hostage
slots and aboard survivors. Loss of ship preserves L except the
documented selective reset; loss of mine consumes L once. A successful
escape credits passengers; a terminal failure contributes time and
initial denominator but not passengers. Avoid counting the current
denominator twice: DOS counts it on entry, Win64 on Finish.
Separate escape ticks from play and paused menu time; explicit future
accounting policy (#262). Do not reconstruct ledger from a rounded
percentage or high-score seconds. No terminal/death/escape capture
admission or file-format extension implied. See [#177](https://github.com/ixylon88/Descent-Win64/issues/177)
and historical comparison backlog [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).

## Reproduce

From repository root, with trusted exact pinned Win64 source tree outside
the editor checkout, Python 3 and GNU g++/GNU linker (tested GCC 14.2.0,
Linux x86-64):

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --series campaign --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --series campaign --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --series campaign --jobs 8 --sanitize
```

All 108 hashes verified; 50 actual core sources and one scene implementation.
Both executions produce `CAMPAIGN PASS`, identical observer output, including
the trace above; fail-fast UBSan reports no diagnostic. The larger manifest
is independent; all nine previous series passed check-only on their respective pins (not re-executed). The SVG was rendered with Inkscape and visually checked. Source
analysis is pinned separately from execution. No private GitHub Actions,
real DOS/Windows playback, render, audio or new persistence test claimed.
