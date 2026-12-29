# D1 native blast-wall continuation observer

[German research report](../research/D1_NATIVER_WANDEXPLOSIONS_FORTSETZUNGS_BEOBACHTER.md) · [Previous witness](D1_NATIVE_LIVE_CONTINUATION_OBSERVER.md) · [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)

## Evidence and scope

DMR base `1fa7ef82dccbfc232c26482e0ec73e6ee857c821` (#329 merged); unchanged Win64 dev `bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00` (0.0.118-03, [#238](https://github.com/ixylon88/Descent-Win64/pull/238)). All 87 [manifest](D1_NATIVE_TICK_EVIDENCE.json) blobs (48 compiled implementation units) verified; upstream [continuation describes its own wall tests](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/docs/continuation.md#blastable-walls). This is a separate observer, not execution of that upstream test. No new pin or engine implementation. Do not include open #239.

[Door capture/restore](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/door_checkpoint.cpp#L43-L115) captures damage by pair/strike face/HP, optional elapsed and conditional held frame; pending explosion IDs are a separate ordered list. Older explosions precede younger ones; ties retain input order. [Door progression](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/d1_doors.cpp#L81-L133) marks the pair before its effect, [updates it](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/d1_doors.cpp#L258-L267), and [flight dispatches the effect](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/flight_simulation.cpp#L248-L254). [Launcher](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/d1_laser.cpp#L638-L677) queues a sound on first advancement, consumes random values in order, and emits fireballs and radial damage/impulse. [Flight validation](https://github.com/ixylon88/Descent-Win64/blob/bd0cba9a7bf43fa0de0a5e895bbe72dfda54dd00/src/core/flight_checkpoint.cpp#L219-L251) checks the fixed-clock span, sound count and, in its restricted owner case, flash source; restores prepare the door owner before committing it (281–315). The observer tests a selection of these checks, not all invalid states.

Synthetic three-room corridor; ship at (3,0,28) in segment 1, ordinary live flight, no additional weapons fired, robots, pickups, reactor or triggers. Each tested connected pair has 100Q HP, five pictures, one-second explosion, Q=65536. Controlled damage uses public D1Doors::Contact from the reverse face (not projectile travel); actual FlightSimulation::Advance runs every subsequent tick. Reference never captures/restores; source destroyed and fresh owners created from identical artificial definitions. No replay. Compare public ship/flight/clock, pilot/inventory/palette, projectiles/lights/effects (including ordered effect positions, sizes, ages), door status, permissions and attachment eligibility. Observer callbacks bound only on candidates; require no replay. Sound queues are consumed separately.

## Independent arithmetic

For age A at completed boundary (clamped to Q), the independent integer count is

```text
N(A) = floor(32 * floor(A*A/Q) / Q)
size(i) = 0x48000 + floor(0x90000*i/32), i=0..31
```

With the break just after tick 1, effect births follow increments of N from tick 2 onward through tick 61. The observer derives the ordered stream by birth tick, supplied wall order, and increasing index; age includes the birth tick; remove at age >=2Q. Checks segment (strike side), clip 2, size, age, stationary velocity and no attachment, and count at every tick. Actual positions, impulses and damage are compared to the unbroken experimental control rather than reimplementing its RNG or geometry. All sizes/clocks below are raw Q16.16 unless a tick or integer count is indicated.

## A. Damage history and held picture

After tick 1, staged damage 80Q leaves 20Q HP, frame 3, closed paired passage, no attachment release and no active explosion; capture/restore at this boundary. Damage of one raw unit now breaks it. A separately initialized direct control receives 80Q+1 at once. Both break with HP 1310719, reverse face (segment 1 side 5), time zero, both passages open and attachment eligibility true; staged frame 3 versus direct frame -1 (baseline). Capture from the restored staged candidate and replace it again, including five further reload boundaries. Staged and direct gameplay projections match throughout; only the held logical picture differs before the strict 3Q/4 threshold.

| Tick | Wall age | Staged / direct picture | Live fireballs | Shield (both) |
|---:|---:|---:|---:|---:|
| 1 | 0 | 3 / -1 | 0 | 6553600 |
| 12 | 12015 | 3 / -1 | 1 | 6487543 |
| 46 | 49152 | 3 / -1 | 18 | 6079738 |
| 47 | 50244 | 4 / 4 | 18 | 6079738 |
| 61 | 65536 | 4 / 4 | 32 | 6048719 |
| 180 | 65536 | 4 / 4 | 0 | 6048719 |

Observe through tick 182. Restore the partial damage, the newly broken state, and at ticks 46, 47, 61, 120 and 180: 7 successful loads, 188 explicit continuation comparisons (including checks immediately after loads), one pending sound delivered once. The result requires retaining the non-derived held frame for visual equivalence while it is relevant; no renderer or physical flare was exercised. Passage and release eligibility are not derived from visible texture.

## B. Ordered simultaneous explosions

Two walls, pair 1 far then pair 0 near; damage each by 80Q+1 after tick 1, reverse faces. Both ages zero, no fireball or sound yet. The reference and separate source have ordered list [1,0]. Load a once-only and a repeatedly reloaded candidate (every completed boundary through tick 181), and a valid counterfactual differing **only** by pending IDs [0,1]. Its public projection equals the reference before advancing. The first two effects occur in segments 2 then 1 versus 1 then 2; the near-wall position also differs when matched by identity. First ordered effect, ship motion and shield divergence all occur on tick 12. The correct loads agree with the continuous reference at every observed boundary.

| Tick | Live fireballs (both) | Shield [1,0] / [0,1] | Ship z [1,0] / [0,1] |
|---:|---:|---:|---:|
| 12 | 2 | 6373066 / 6487543 | 1841591 / 1836010 |
| 46 | 36 | 6325836 / 6217837 | 1928844 / 1878907 |
| 47 | 36 | 6325836 / 6217837 | 1929952 / 1881734 |
| 61 | 64 | 6200972 / 6141464 | 1954784 / 1917459 |
| 180 | 0 | 6200972 / 6141464 | 2016322 / 1951472 |

The same RNG state alone is insufficient: assignment of draws to wall faces is determined by the ordered list; pressure and subsequent position diverge. Do not sort the schedule by pair ID. This is a valid alternate history, not a bug in Win64's restore. Both effects expire; two pending cues survive, deliver once in order, and restoring a drained checkpoint does not replay them.

Five invalid restores: missing pending ID, duplicate ID, last frame held before delay, sound queued at age zero, and one raw unit added to the tick-12 wall age (not a completed fixed-clock span). Fresh observable projection/callback counts remain unchanged; valid retry succeeds, including the age case. 547 comparisons, 186 loads (one valid counterfactual, one valid age retry, final post-drain load included), 5 rejected restores.

## Historical source cross-reference (static only)

Original DOS pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`:
- [WALL.C 330–357](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L330-L357), blob `1112ebf08c652a60a7de5b42269fd1e0400de4f9`: release stuck objects, mark both blasted, delay final picture when exploding, allocate effect.
- [FIREBALL.C 1141–1180, 1185–1278](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1141-L1278), blob `8dcc41ebacbeb04e8ae41509917326d725779b84`: ten slots, first-free allocation, link sound at initiation, ascending slots; strict >3/4 picture, quadratic fireball count, two random draws for positions, every fourth radial. DOS slot ordering is not equated to Win64 insertion order or its RNG.
- [STATE.C 713–755, 972–1036](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L713-L755), blob `49acde87f394f336ab9167b3970d701ad7494204`: wall records, active doors, triggers and surface textures saved/restored, but not the wall-explosion scheduler. This is existing **WST-01 [DOS #88](https://github.com/ixylon88/Descent/issues/88)**, not another bug. The native witness demonstrates causal importance, not the exact DOS reload outcome. WST-03 [DOS #89](https://github.com/ixylon88/Descent/issues/89) concerns the independent slot-capacity failure; not exercised.

Each historical blob was byte-verified at its pin. No DOS execution or assertions about released levels.

## Reproduction and limits

From DMR root, with the exact source tree at WIN_ROOT:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0: check-only PASS; optimized and fail-fast UBSan PASS, stdout byte-identical. All prior cases rerun; prefix totals still 47604 state / 23622 report comparisons / 220 mutations; 38 NoClip and 2520 geometry sets separate. New 735 continuation comparisons, 193 successful loads (one alternate), 5 rejected restores, 3 cue records across reference cases; previous 132/50/10 and 3 excluded captures retained separately. Total continuation 867/243/15; 3 excluded captures. Counts are not assertions of complete coverage or fuzzing.

No file format, baseline identity, serialization, renderer, audio playback, physical attached flare, real DOS/Windows session, multi-owner source reconstruction, or shared DOS allocation test. No private workflow, original assets or engine edits. Extend W02/W03 and W08/W11 only for this subset. Keep [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) open. Next: independent live attached-flare continuation after the relevant upstream PR is merged and pinned; wall release eligibility here is not that witness.
