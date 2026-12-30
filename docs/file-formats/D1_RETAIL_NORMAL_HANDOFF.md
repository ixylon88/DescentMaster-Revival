# Registered DOS 1.5: normal-mine handoff after save/reload

Continuation of [#351](https://github.com/ixylon88/DescentMaster-Revival/pull/351)
and R1 in [runtime priorities](D1_HISTORICAL_RUNTIME_PRIORITIES.md),
tracked by [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)
and [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177).
DMR base `756eb5bd65c3b2474caec689cb8b9fe605ca415d` (both #351 public
workflows successful). Historical source pin
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; independently matched the
GAMESEQ.C, STATE.C, PLAYER.H and GAME.C Git blobs, and reviewed GAUGES.C.
This step is source analysis and a **synthetic, read-only evidence
checker**. No new retail execution. The final-mine evidence of #351
remains valid; it cannot establish a normal exit to a subsequent mine.
DOSBox and the Watcom tools are not available in this research environment.

## Normal exit is a different transaction from a final result

For an alive, single-player, non-secret successful exit (not a failed
escape or a between-level legacy save), the historical order is:

1. [GAMESEQ.C:1146–1196](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1146-L1196):
   credit the actual passengers to campaign rescued count **before** the
   result. On a non-last level, execute `DoEndLevelScoreGlitz(0)` before
   `AdvanceLevel`. The latter selects `Current_level_num + 1`, clears
   the destroyed-reactor flag and enters the next level
   ([1216–1278](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1216-L1278)).
   The Registered between-level save menu is disabled (1135–1144).
2. [1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107):
   compute bonus from the *outgoing* entry score, current score and ship
   before a refill. For skill `d` in 2–4 and nonnegative, representable
   arithmetic, skill = `100 * floor((score-entry)*(d-1)/200)`;
   shields = `floor(shields)*10*(d+1)`, energy = `floor(energy)*5*(d+1)`,
   passengers = `h*500*(d+1)`, full rescue = `h*1000*(d+1)` only if all
   hostages rescued. No final ship bonus (row not applicable).
   [GAUGES.C:1177,1221–1247](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1221-L1247)
   credits the settlement once and increases lives by the difference in
   whole 50,000-point thresholds. The result row reports the new score.
3. [GAMESEQ.C:931–969](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L931-L969):
   `LoadLevel` preserves the old player record across the physical level
   load. [1396–1513](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1396-L1513)
   initializes player positions, gauges, automap, reactor, AI, morphs,
   factories, effects and the new local objects. `StartLevel(0)` establishes
   live flight at the initial player position, restarts local controllers
   and schedules appearance ([1630–1675](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1675)).
4. [514–577](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L514-L577):
   set `last_score = score` **after** settlement, reset level kills,
   level time residue, passengers, keys, cloak and invulnerability and
   their timestamps. Count initially placed robots and hostages
   ([367–394](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L367-L394))
   in the new object table and add those local denominators once to
   campaign totals. The outgoing total robot count includes any earlier
   accounted creations; do not substitute the number of surviving robots.
   Energy and shields have a floor of 100, not an upper clamp; concussion
   ammo has a floor of `7-d`. Lives, inventory, laser/quad, starting level,
   accumulated score, total kills, rescue credit and campaign time survive.

![Normal exit settles the outgoing ledger before opening a fresh mine](../research/figures/d1-retail-normal-handoff.svg)

In contrast, an in-flight restore loads the same mine through
`StartNewLevelSub`, but then overwrites the initialized player with the
saved player ([STATE.C:874–903](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L874-L903)).
Thus the temporary initialization does not itself commit another copy of
that mine's initial denominators, refill, or replace the saved entry score.
The ordinary successful exit afterwards is a real transition; compare
these two distinct boundaries, not two identical initialization calls.

## Discriminating acceptance equations

Use one common in-flight slot C and two *independently observed* branches:
A continued without load; B a fresh DOS process loading identical C.
For each, X is the last outgoing control save (before crossing the exit),
S the actual non-final result screen, N the earliest practical save in the
new live mine. No further scoring, damage, death, pickups or robot births
between X and settlement, or prior to N in the new mine. This is a
controlled capture case, not a claim that saving is non-interfering.
The actual screen is independent input, not a score computed from X and
then passed to the checker as an observation.

| State / equation | Meaning |
|---|---|
| `entry_X = entry_C` | Original outgoing mine entry score survived. |
| `score_N = entry_N = S.total_score` | Settlement becomes the new entry base, so the next skill bonus does not reaward the preceding mine. |
| `lives_N = lives_X + floor(score_N/50000) - floor(score_X/50000)` | Actual settlement threshold crossing, not a new-ship reset. |
| `kills_total_N = kills_total_X`, `kills_level_N = 0` | No double credit or previous-local overwrite. |
| `robots_total_N - robots_level_N = robots_total_X` | One accounting step for the new mine; same outgoing total including any counted births. |
| `hostages_total_N - hostages_level_N = hostages_total_X` | One accounting step for the new denominator. |
| `rescued_N = rescued_X + passengers_X`, `passengers_N = 0` | Credit exactly once, then empty the transport. |
| `energy_N = max(100,energy_X)`, likewise shields | Refill floor applies **after** result arithmetic; above-floor energy/shields survive. |
| Independent resource count of new mine | Compare new local denominators to a separately validated resource-derived count when available; branch agreement alone is not independent. |

Across C and X, `total-local` kill and robot count projections must
remain constant, and earlier hostage aggregates must remain intact.
Across both N samples, initial counts should agree under the qualified
no-birth case; other campaign totals may differ. The two exit routes
need not produce identical scores or resource levels. Alternative wrong
baselines for the next mine are zero, previous entry score, old prebonus
score and applying the bonus twice. The direct absolute score/entry
checks reject these without relying on equality of manual flight paths.

### Clocks: preserve the ledger, not the illusion of a single clock

[GAMESEQ.C:687–702](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L687-L702)
adds the same `FrameTime` to both statistic residues and rolls at strictly
more than 3600 seconds. `time_total` plus `hours_total` therefore gives
campaign cumulative time within the non-wrapping domain. The local hour
byte, however, has the already tracked historical bug
[LVL-01 / DOS #83](https://github.com/ixylon88/Descent/issues/83): the new
level resets only its residue. For a short new-level capture, with no
old-level hour crossing after X, use **only N's fresh local residue** to
project prior campaign time `T_transition = T_total_N - time_level_N`.
The time omitted between X and actual transition equals `T_transition - T_total_X`,
which must be nonnegative and may be nonzero. Record the carried local
hour separately; do not silently repair it or enforce a zero hour in a
raw historical sample. A rollover between X and the boundary makes this
narrow check incomparable. [DOS #112](https://github.com/ixylon88/Descent/issues/112)
tracks the distinct signed-byte hour bound.

There is another reason not to require `delta GameTime = delta time_total`
for arbitrary captures. [GAME.C:3954,3984–4004](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4004)
updates statistics **before** `calc_frame_time`, then advances `GameTime`
using the newly calculated value. [1248–1263](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1248-L1263)
shows that `reset_time()` resets the timer reference, not `FrameTime`.
For complete uninterrupted ordinary loops indexed i=1..n with incoming
frame duration d0 and freshly calculated durations d1..dn, the two sums
are `sum(d0..d[n-1])` and `sum(d1..dn)`, differing by `d0-dn` (no wrap,
no replacement/reset of the clocks or interrupted loop). For arbitrary
boundary snapshots even that relation is not promised. The equal deltas
actually observed in #351 are therefore a fact about that run, not a
universal law. No new source defect follows merely from this scheduling
order; first-consumer timing comparison remains I2. The checker does not
use GameTime as either a campaign ledger or a mandatory equality.

## Minimal original-game observation request

Use an authorized, untouched Registered 1.5 executable/data set and copied
pilot directories. Prefer a later normal mine 2–26, skill 2–4, positive
entry and prior robot/kill/hostage counts. A natural starting state is
preferred. No editor mutation, cheats, save during the flight animation,
or secret/last-mine route. The demo/secret/failed escape cases are separate.

- Create common save in stable flight close enough to an accessible exit.
  Preserve exact bytes outside both runs; record its identity privately.
- A: continue. At the final safe point nearest the exit, save X_A. Do not
  reload it. Avoid intervening score, damage, pickups, deaths and births;
  record any deviation. Finish the normal exit, capture **the actual
  result screen**, confirm, capture next mine identity and write N_A
  immediately in stable flight with no gameplay action where practical.
- B: fresh genuine process, load exactly C. Repeat, preserving X_B, actual
  result screen B and N_B; record same conditions and differences. Do not
  reuse or consume A's copies. Neither pre-exit control is loaded.
- Document executable/data/pilot identity, exact route, shared C hash,
  time/profile and any deviation privately. If a separate resource-based
  count is available, record the new mine's initial robot/hostage count
  and its independent source. Otherwise mark that evidence unavailable;
  do not use a count from N as its own oracle. Both bonus screenshots and
  all five saves plus a small experiment note are required for the proposed
  complete offline comparison. A screenshot is not an internal tick trace.

If a control cannot be captured close enough or score/ship/counter changes
are unavoidable, still retain evidence but label affected rows incomparable.
`NOT AGREED OR NOT COMPARABLE` is not a classification of a game bug.
In particular, GAME.C:3999–4004 can perform powerup processing within the
end-level branch; the quiet transition restriction is substantive.
The capture itself can affect state; no extra saves should be inserted into
a future controlled no-save experiment. The tests do not require WSL2.

## Reproduction

[Read-only checker](../../modern/tools/verify_d1_retail_normal_handoff.py)
reads at most the fixed v7 prefix from each user-authorized save. Reuses
and parameterizes the #351 prefix parser; that checker retains its original
mine-27 defaults. No full resource analysis, save admission, file creation,
mutation, runtime instrumentation or actual gameplay. Mission name, version,
ordinary flag, level, player level, difficulty, cheat flag, pilot equality
and positive representable domains are checked; a matching prefix is not
proof of format, file validity, genuine provenance or single-player state.
The level and quiet-route assumptions must be corroborated by the run log.

```sh
python3 modern/tools/verify_d1_retail_normal_handoff.py --self-test
python3 modern/tools/verify_d1_retail_bonus_pair.py --self-test
# All arguments below are supplied from the private experiment;
# seven rows in order: shield energy hostage skill full-rescue total-bonus total-score.
python3 modern/tools/verify_d1_retail_normal_handoff.py \
  --level "$LEVEL" --difficulty "$DIFFICULTY" --common "$C" \
  --a-exit "$XA" --a-entry "$NA" --a-bonus $A_ROWS \
  --b-exit "$XB" --b-entry "$NB" --b-bonus $B_ROWS
# Optional independent resource count: --next-counts ROBOTS HOSTAGES
```

Full-rescue row omitted when not eligible means zero for this formula;
if eligible capture its actual value, and mark an unreadable row unknown
rather than inventing zero. Ship bonus is not among those seven rows.
The default new-entry statistic-residue capture window is 30 s (configurable
1–60); this is a research criterion, not a game timeout. Short captures
with a prior nonzero level-hour byte are checked against known LVL-01;
no new-level hour rollover in the bounded window. Score product/total and
life-award overflow are out of scope (known SCO-01 and other range issues).

Executed locally Python 3.12.16: two synthetic branches with distinct
bonus/hostage/count/clock outcomes, preserved historical hour carry,
absent independent counts and 29 rejected controls PASS (including wrong
and duplicate settlement, wrong lives, resets, counts, resources, flags,
clock boundary, wrong mission/version/pilot and header/mine/difficulty).
Original #351 checker self-test and private final-mine archive regression
PASS after the parameterization; its private files stay outside Git.
No actual ordinary-mine pair yet. The code is a research test oracle, not
an engine implementation. No new DOS bug or Win64 defect established.
Win64 #177 should retain separate campaign ledger and current-mine
baseline, commit settlement exactly once, then create the fresh mine;
do not infer previous totals solely from current objects or replay credit
on load. Existing LVL-01 remains in DOS #83 / Win64 #141 / #177.
