# Native level settlement, hostage credit and pilot handoff

[Research PR #343](https://github.com/ixylon88/DescentMaster-Revival/pull/343) continues [#342](https://github.com/ixylon88/DescentMaster-Revival/pull/342) (merged, both public workflows successful) and [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301). DMR base `c4602e10eed82fc166a97cefc7b06cbc468338d8`. Win64 pin remains [0.0.118-13 / 7775e595a38558481e8e6347fb2cc49b171618a6](https://github.com/ixylon88/Descent-Win64/tree/7775e595a38558481e8e6347fb2cc49b171618a6), same [89-blob / 50-core-source manifest](D1_NATIVE_BOSS_EXIT_EVIDENCE.json); no silent upgrade of prior evidence. This is a data-free portable core run and separately a static application/DOS source review; not a licensed stock-mine load, historical DOS execution, Windows application, audio playback or save-file test.

## 1. Three different hostage counts

A placed hostage is not a rescued campaign passenger. Historical [COLLIDE.C:1367–1380](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1367-L1380) assigns ordinary score before rescue, [HOSTAGE.C:340–377](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HOSTAGE.C#L340-L377) increments passengers aboard, and the placement is marked for removal. [GAMESEQ.C:533–575](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L533-L575) fixes the level denominator at entry, accumulates the campaign denominator, clears aboard; [1147–1159](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1159) credits campaign rescues on success, before secret notice and bonus. [SCORES.C:409–426](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SCORES.C#L409-L426) computes integer rescue ratio 100*rescued/total (zero for zero denominator). A death can clear passengers without refunding ordinary points or restoring the removed placement. Thus independent mine-local identities, aboard count, campaign saved count and original denominator must not be reconstructed from one another.

### Native actual contact and continuation

Twelve synthetic rooms with centers 40Q apart, Q=65536, two hostage placements at (0,0,5Q) in room 0 and (15Q,0,45Q) in room 1, each radius 2Q. No weapons fired, no enemies. Pilot radius Q, mass 3Q, drag 1 raw, initial velocity +20Q along z, shield 125Q, energy 80Q, 12 concussion, difficulty 4, entry 49,000, three lives. Native fixed tick input ns=ceil(n·10^9/60)−ceil((n−1)·10^9/60). Normal or secret trigger on room 0 side 4. In both runs actual contact at tick 7: score 50,000, lives 4, aboard 1, first placement removed, second present. Never-loaded vs freshly reconstructed control: 61 paired ticks per route; restore every completed tick 7..60 (54 per route). Removed slot 0, hostage kind and last-rescue timestamp T(7) identified; before draining the pickup feedback, two additional independent restores each deliver one pending hostage cue exactly once. After draining each lane, 108 regular restores do not replay the cue. In both routes a missing removed-slot mutation is rejected before publishing the candidate's clock/pilot or removing its hostage; valid retry succeeds.

At tick 61 the actual crossing commits Normal or Secret, and terminal capture is refused; another Contact on the still-present passenger is refused, another flight Advance cannot modify the settled pilot. Credit then computed through the real core `CalculateBonus` and `AddPoints` (not advancing UI): skill 1,500, shields 6,250, energy 2,000, hostages 2,500, no full rescue, total 12,250. New pilot score 62,250, four lives, 100Q energy floor, 125Q surplus shield, 12 missiles. New synthetic pickup owner initializes its own placements including reused local indices, no old boarding or feedback, entry score 62,250. Historical and Win64 built-in route: level 10→11 or 10→−1. No actual campaign archive load.

## 2. Formula, credit and final level

In ordinary single player, let d=0..4, m=d+1, B score at entrance, S current score, H aboard, H0 initially placed, L lives. On the bounded non-overflowing domain, historical [GAMESEQ.C:1059–1107](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1059-L1107):

- Shield: 10m floor(shields/Q), energy: 5m floor(energy/Q).
- Hostage: 500mH. Full rescue: 1000mH exactly when H=H0 (zero hostages also gives a zero-valued full-rescue row).
- Skill: zero for d≤1; otherwise truncate ((S−B)(d−1))/2 towards zero, then round towards zero to hundreds.
- Ship award: 10000L only at final level with nonzero L, independent of difficulty. Cheats suppress the awards; the reserved final row may remain.
- Total A is the sum; credit S'=S+A. In [GAUGES.C:1177–1246](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L1177-L1246), extra ships are the difference of integer score/50000 quotients. Ordinary credit has HUD feedback, aggregate bonus credit does not post the ordinary increment notice; both use the extra-life sound if available.

Native pure calculation vs independent bounded integer oracle: 15,120 cases (five difficulties, normal/secret/final slot, cheat predicate, lives 0/1/3, hostage denominator 0/2 with every valid aboard count, raw fractions around 0/1/100/200Q, six score differences). Some deliberately boundary-valued inputs (negative fractional raw resource or zero lives) are not asserted reachable in normal play. 7,014 cases grant additional lives, 9,491 in aggregate. Pilot unchanged by preview. Dedicated final case entered at score 0, current 49,000, lives 5, 2/2 hostages, energy/shield 100Q and d=4: skill 73,500, resource 7,500, hostage and full rescue 15,000, ship 50,000, total 146,000; score 195,000 and eight lives after credit. Do not recalculate ship bonus from post-credit life count.

### Failed escape and game over

Historical [GAMESEQ.C:1336–1387](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1336-L1387): debit one life, if zero DoGameOver returns before bonus; otherwise destroyed center branch clears H, energy, shield before bonus and uses normal route, including return from secrets. Ordinary points and possible skill bonus survive; current-level denominator does not change. At the final level with spare lives, AdvanceLevel invokes the ending before scoring, and ship bonus still uses surviving lives. This is the explicit control flow, not by itself a new logic defect. Ordinary death without destroyed center instead resets the ship within the same mine.

Three isolated flights with the countdown pre-latched at start (not a physical reactor); trigger in room 10, pilot velocity +6Q, otherwise same placement/ship. Actual pickup at 21 and whiteout at 2044. With entry 49,000 and initial lives 1 or 3, pickup adds an extra ship, failure then debits it, leaving respectively 1 or 3; aboard/energy/shields zero, score 50,000. Skill-only nonfinal bonus 1,500, next score 51,500; final-level calculation on same pilot yields 11,500 or 31,500 before credit. With initial 48,000 and one life, pickup yields 49,000, no extra ship: GameOver at 2044, no route or bonus, no repeated debit, terminal capture refused. No assertion that resources at historical GameOver are cleared as in failed-survivor branch. Outgoing terminal flight owners cannot be saved by this narrow checkpoint admission.

## 3. Destination, ownership and campaign statistics

Historical [MISSION.C:382–384](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MISSION.C#L382-L384) and [GAMESEQ.C:1216–1273](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1216-L1273): built-in 10→−1→11, 21→−2→22, 24→−3→25; failed escape uses normal destination, final and GameOver end the route. Win64 `NextLevel` represents no route as zero; 185 checked cases across 7/27 normal slots and three secrets, five route inputs, including explicitly unsupported secret choices. Not a DOS custom mission parser or claim of matching invalid-route assertions. `PlayerForNextLevel`: 320 cases across skills, resource/minimum fractional boundary, concussion counts 0/3/7/18. Minimum 100Q energy/shield, concussion floor 7−d; keep surplus, weapon inventory, score, kills, lives; clear keys, cloak/invulnerability clocks, aboard, old player signature and terminal flags. Fresh owner takes post-bonus score as its baseline. Failed route already resets loadout through LoseLife; next-level floors applied only after score calculation.

### Application path (static review, not re-executed)

At this pin `level_results.cpp:105–125` derives placed robot/hostage and signed route from archive metadata; actual archive lookup may refuse a missing destination. Lines 130–205: Begin computes score preview, GameOver bypasses bonus, secret and failed notices precede bonus, registered ending before bonus, Advance calls AddPoints once via awarded latch. Lines 208–215 consume confirmed destination once; no actual new level can take ownership twice from this object. Asset-free fallback uses separate transition rules. [main.cpp:1983–2024](https://github.com/ixylon88/Descent-Win64/blob/7775e595a38558481e8e6347fb2cc49b171618a6/src/app/main.cpp#L1983-L2024) creates results after escape, plays the available extra-life cue if commit changes lives, shows separate ending. [main.cpp:2197–2222](https://github.com/ixylon88/Descent-Win64/blob/7775e595a38558481e8e6347fb2cc49b171618a6/src/app/main.cpp#L2197-L2222) finishes campaign statistics exactly at successful handoff or final confirmation; uses zero saved on Failed/GameOver and previously retained aboard on successful routes. [high_scores.cpp:26–43](https://github.com/ixylon88/Descent-Win64/blob/7775e595a38558481e8e6347fb2cc49b171618a6/src/scene/high_scores.cpp#L26-L43) accumulates original counts and active flight ticks and calculates ratios. Historical denominator is accumulated upon level entry; Win64 defers it until settlement/handoff. A mid-mine save requires the campaign accumulator and distinct current-level denominator; the deferred count must not be counted twice or lost. The historical time counters versus Win64 completed flight ticks and outgoing escape effects remain a comparison question (#141/#8), not a newly measured discrepancy. Existing upstream bonus/progression test sources contain result-page/fade/score/ending and level-clock tests; not run by this portable observer.

## 4. SCO-01: remaining-ship byte range

[Descent #111](https://github.com/ixylon88/Descent/issues/111) (bug, planned patch15a) and [Win64 #256](https://github.com/ixylon88/Descent-Win64/issues/256). Duplicate searches for lives, score, 255, extra life and SCO-01 in both repositories did not identify this issue. Historical [PLAYER.H:221](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L221) documents unsigned-byte lives; both score paths at GAUGES.C:1212–1218 / 1241–1246 and [POWERUP.C:387–388](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L387-L388) increase it without a capacity guard. With representable precondition 255 and +1 ship, remaining lives become 0 instead of staying positive. A later historical death decrements before checking zero, so can wrap to 255. This is a source-proven unsigned-byte contract defect conditional on that precondition; stock-campaign reachability and real DOS execution are not established. No immediate crash asserted.

Win64 0.0.118-13 deliberately retains the byte conversion in `d1_pickups.cpp:137–148,189–191`. Native boundaries: 254+1→255; 255+1→0 on score threshold; 254+2→0 across two score thresholds; direct extra-life contact at 255→0, object consumed; zero-life decrement rejected by LoseLife (accounts for death-side structural difference). Separately signed score INT32_MAX+1 gives defined INT32_MIN in Win64, and quotient difference is applied to the byte; historical signed overflow is not defined by the C source and is not reproduced as a DOS runtime fact. Do not bundle the separate score-range policy into SCO-01. Saturation at 255 with layout unchanged is a proposed targeted policy, not implemented. Audit should distinguish original compatibility and optional/1.5a correction.

## 5. Evidence and reproduction

Historical revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; exact source blob IDs:
| Path under MAIN | Git blob |
|---|---|
| GAMESEQ.C | 5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f |
| COLLIDE.C | a1f69c859ffda308c8f0b5a688f857d7c70c600c |
| GAUGES.C | 5774cc26686d6fd18f9719e20b3ff9336fcbb138 |
| HOSTAGE.C | c34c58e98688c523d6d5a994913a22fb5b362da3 |
| PLAYER.H | a5c8dd4d9a9d9036637b49c754f66189bec873dd |
| SCORES.C | e829ff93aef45d599981a840ccedd635fac4003f |
| MISSION.C | 77031f721dc714b97e40dc70b3a9dbf1499f9d11 |
| POWERUP.C | d28b300527063ab5170b2d694f3ea2f33791c67a |

Additional static Win64 evidence, same pin; not compiled in the portable observer:
| Path | Git blob |
|---|---|
| src/scene/level_results.cpp | 92d98ee87fb39e5da7e3dc2319bb863a712c6502 |
| src/scene/level_results.h | 918b63a2bda58ac3985e0db92333c2d061180d6d |
| src/scene/high_scores.cpp | 630c320fcc919616104fbb2bcecdbecede7d738c |
| src/scene/high_scores.h | 72a1fca2d0d79904e4373560e8904f00de43432d |
| src/app/main.cpp | d9a7f2977cb45bb9ed08b1331f5b4c243b26b054 |
| tests/bonus_tests.cpp | c8e7064b4949daa5b91f934105f48bb5e5cdedd7 |
| tests/progression_tests.cpp | 49432200dd27f8964d936334d88ead9fdd24e3d5 |

Verify each read-only blob with `git hash-object PATH` on checkout at the stated commit. Observer [source](../../modern/tools/d1_native_level_settlement_observer.cpp), shared [verifier](../../modern/tools/verify_d1_native_tick_observer.py). From project root with authorized exact Win64 source tree (no private assets required):
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --series settlement --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --series settlement --win-root "$WIN_ROOT" --jobs 8 > optimized.log
python3 modern/tools/verify_d1_native_tick_observer.py --series settlement --win-root "$WIN_ROOT" --jobs 6 --sanitize > ubsan.log
cmp optimized.log ubsan.log
```
GCC 14.2.0, Linux x86-64, optimized and fail-fast UBSan PASS, stdout byte-identical:
```text
bonus cases 15120 additional-life cases 7014 total awards 9491 final pre-credit case 1; boundary cases 6
route cases 185 resource handoffs 320
normal pickup 7 exit 61 restores 54 rejected 1 cues 1 score 62250 lives 4 next 11
secret pickup 7 exit 61 restores 54 rejected 1 cues 1 score 62250 lives 4 next -1
failed initial lives 1 pickup 21 exit 2044 lives 1 score 51500 final bonus 11500
failed initial lives 3 pickup 21 exit 2044 lives 3 score 51500 final bonus 31500
game over pickup 21 exit 2044 score 49000 lives 0; no bonus
LEVEL SETTLEMENT PASS
```
All six previous series check-only passed against their own prior exports; not rerun. No engine/schema/format change and no private Actions. No new capture permission for the end-level owner. For [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), keep mine-local object collection state, boarding, campaign totals, entry score, current score, independent feedback cursor and settlement/route commit distinct. The next research step is ordinary death/respawn, retained objects and the clock/score/pilot reconciliation across successive visits, then historical campaign-statistic and time accounting.
