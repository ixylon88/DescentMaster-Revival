# D1 death, rescue and campaign settlement — restricted research r1

Extends [reactor/escape #384](D1_REACTOR_ESCAPE_RESEARCH.md) and [stock owner](D1_STOCK_OWNER_RESEARCH.md). Source pin: [Win64 646b775](https://github.com/ixylon88/Descent-Win64/tree/646b77547db36059791852702eb2c3c03190b715); historical [DOS f6fb1c3](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1). The actual test executes the pinned native Win64 core and scene result owners on Linux, not a DOS binary. No original assets or game level data are used. Current Win64 dev was checked against the pin: trigger, death, bonus/result and scoring owners retain the tested logic. The actual build stays pinned.

## Authority and transaction boundary

| Owner | Persist or derive | Constraint / first consumer |
|---|---|---|
| Immutable mine-entry identity | Signed level route, resource/placement recipe, difficulty and entry pilot | Entry score is the bonus baseline, never current score. Prior completed ledger is not current mine progress. |
| Pilot and hostages | Current score, lives, supplies, inventory, keys, carried count; consumed IDs and last rescue tick | Contact earns 1000 per hostage immediately. Carried is not campaign-rescued. Keep feedback and object consumption separate. |
| Physical reactor and countdown | Previous contract, raw clock phase, independently accumulated time | First negative reactor shield credits 5000; zero not yet destroyed. |
| Player death | Death phase and active effect/ship state only as runtime evidence here | Native active death and terminal flight reject live checkpoint capture. Do not repair them into a live checkpoint or admit the audit lane. |
| Flight exit result | Normal, secret, failed, game-over are distinct terminal outcomes | A dead pilot must not bypass the ordinary life and passenger settlement. A failed escape with lives remaining retains score, zeros energy/shield and clears passengers; last life has no bonus or successor. |
| Result transaction | Original entry score, terminal current pilot, mine population, prior ledger and escape duration | Award once, commit ledger once, take successor once. Menu animation time contributes nothing to play time. |
| Next mine | Signed destination, settled pilot after minimum supply restoration and cleared per-mine state, completed ledger | Fresh entry score is the settled score; first new-mine pickup changes current score only. |

Sources: [flight and death](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/flight_simulation.cpp), [deaths](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_death.cpp), [pickup](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_pickups.cpp), [bonus](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_bonus.cpp), [route/entry](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_progression.cpp), [result](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/scene/level_results.cpp), [ledger/high score](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/scene/high_scores.cpp), [campaign checkpoint](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/scene/campaign_checkpoint.cpp).

## Independent arithmetic

At difficulty d=4, Q=65536, entry score S0=12500, the test verifies the exact signed integer rules: shield bonus 50 floor(shields/Q); energy 25 floor(energy/Q); carrying h hostages gives 2500h; full rescue of all H=2 grants another 5000h. Skill uses wrapped signed-32 arithmetic for 3(S−S0), divided by 2 with truncation toward zero, then rounded toward zero to the hundred. Final level with nonzero lives grants 10000 per remaining ship **before** an extra life from the award. The score is a signed-32 wrapped sum; a 50000 boundary crossed by the award yields an extra life. No result award on game-over. This test exercises non-cheat, registered progression, not all overflow, difficulty or cheat variants.

The completed ledger advances (first,last,robots,hostages,rescued,ticks) once: first stays unchanged, last becomes the signed current level, static robot/hostage counts accumulate, rescued increases only for normal or secret success, and ticks increases by measured flight ticks plus only a completed normal exit's native fly-through ticks. The high-score ratio truncates 100*count/total, and seconds truncate ticks/60. Last-life failed mine contributes its population/time, not a bonus. Prior ticks=179 make accidental use of the current mine clock or double commit detectable.

## Measurements

Invented five-room corridor, actual contact on tick 1 (one or two hostages), real lasers at 1/31 scoring at 42 after zero shields at 12. Live positive candidate capture/restoration at ticks 1,3,12,42,60,99 (also 1842 and 2079 before late death). Two matching restored candidates cross a controlled boundary at tick 100; death trials use controlled lethal input, not a claim about natural combat. A normal escape actually advances D1Endlevel for 439 ticks; the measured duration is supplied to the arithmetic verifier (not an independent geometric simulation). Paired menu progression uses invented glyphs/assets, with repeated confirmation/commit/next calls. No renderer or sound perception test.

| Outcome | Flight ticks | Escape ticks | Pre-bonus points | Award | Settled points | Lives | Total rescued (prior 3) | Prior+current ticks | Next |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---|
| Normal, all rescued | 100 | 439 | 19500 | 34400 | 53900 | 4 | 5 | 718 | 11 |
| Secret, partial rescue | 100 | 0 | 18500 | 20400 | 38900 | 3 | 4 | 279 | -1 |
| Death, acknowledge at explosion | 220 | 0 | 18500 | 9000 | 27500 | 2 | 3 | 399 | 11 |
| Fatal whiteout during tumbling | 2085 | 0 | 19500 | 10500 | 30000 | 2 | 3 | 2264 | 11 |
| Last-life death | 220 | 0 | 18500 | 0 | 18500 | 0 | 3 | 399 | none |
| Final normal (level 27) | 100 | 439 | 19500 | 64400 | 83900 | 4 | 5 | 718 | none |

Death starts 100; explosion at 220; acknowledgment cannot be repeated. Late death starts 2080 and the whiteout exceeds 64 at 2085, settling before explosion. Boarded passengers are lost but earlier pickup points remain. The first new mine tick in all four valid successor cases actually picks up another hostage and changes score by 1000; entry score and completed ledger stay fixed. Normal exit's 439 ticks count only once, extending the existing correction [Win64 #262](https://github.com/ixylon88/Descent-Win64/issues/262) (fix #266); this is not a new time-accounting bug.

## TRG-04: dying secret-exit asymmetry (quarantined)

DOS [`SWITCH.C` L284–373](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L284-L373) normal exit passes through [`ENDLEVEL.C` L410–422](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ENDLEVEL.C#L410-L422), which checks dead/should-be-dead; secret directly calls PlayerFinishedLevel. During early death, [`OBJECT.C` L1697–1825](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1697-L1825) retains the player hull and residual velocity until ghosting, and [`OBJECT.C` L1994–2015](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1994-L2015) can dispatch movement trigger crossings. The secret branch bypasses ordinary death accounting and uses the rescue/level completion path in [`GAMESEQ.C` L1147–1353](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1147-L1353). Conditional historical source defect; no claim of stock-mine reachability or retail DOS observation.

In the native matched test, both restored poses are identical at tick 99 (segment 0, z=20Q−Q/64, velocity z=24Q), followed by identical lethal damage and actual movement into segment 1 at tick 100. Both pilots have raw shields −1, one passenger, three lives and death stage Tumbling. Normal exit refuses (clock advances); secret exit accepts (destroyed cleared, raw timer retained). The result pays 14600, including 2500 rescue and −50 shields, ending at 33100; rescue counter advances to four and slot −1 begins with all three lives and at least 100 shields. The ordinary death transaction is never reached. This is measured in the pinned native port. The dead-secret successor is **not** admitted as a positive research fragment even though the native successor checkpoint itself succeeds.

Separate tracked [DOS bug #130 / TRG-04](https://github.com/ixylon88/Descent/issues/130) (target patch15a) and [Win64 audit #324](https://github.com/ixylon88/Descent-Win64/issues/324). No behavioral fix is introduced here. Regress both living and dying matched crossings before any correction; investigate original geometry separately.

## Evidence and bounds

202 pinned dependencies, 2822 observed step records (paired after first live cut; controlled crossing and result probes separate), 38 drained live cuts plus four valid successor first cuts = 42 persisted restricted fragments, six native invalid restore rejections, eleven dead/terminal capture refusals, 294 independent observation-bound malformed-fragment rejections. Six ordinary results and one separately quarantined result. The decoder independently verifies arithmetic and phase, then compares explicitly preserved owners to the measured reference; it does not constitute a general standalone product decoder. It omits derivable fixture time and live-only phase defaults, not arbitrary terminal/death state. No original DOS/Windows session, real mine continuation, general edit authorisation, native disk activation or new write permission.

Refs [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#262](https://github.com/ixylon88/Descent-Win64/issues/262), [#324](https://github.com/ixylon88/Descent-Win64/issues/324), [DOS #130](https://github.com/ixylon88/Descent/issues/130). [German research addendum](../research/appendices/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md) · [reproduction](../../modern/tools/D1_CAMPAIGN_SETTLEMENT_RESEARCH.md).
