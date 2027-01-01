# D1 I6 — signed time, capacity, resources and process state

This completes the scheduled I6 packet review under [research #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), following [I5](D1_I5_NESTED_OBSERVATIONS.md). It is an offline review of supplied private evidence, not another DOS run, a Windows gameplay test or authorization to change the DOS format.

## Provenance and reproducibility

Historical source: `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. I0 reference source `dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac`, research `6c8e276c5858486366aece2051455518288ad5e9`, experiment checkout `01ef2ff74fb410b65e70b702272f0219043c19e6`; copied I0 RESULT/SOURCE/WITNESS reports are checked against the earlier inputs. I0 baseline executable SHA-256 `bcac1725cc9b20a6e78b1fbbdebad795c7a0c335ba225a5fe66322e261d2cf66`. External retail endpoint digest `7940375a9e5ed4d097842290523b14edff984235d43f1f71a6db6e223bcf940e` (Registered 1.5). Common HOG digest `83d76ff0c46bb2e7348a49bdd287ad764abeda0d851bfb16b42c1ede93b21052`; PC PIG digest `093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe`. These are identities from supplied manifests, not executable or asset binaries rehashed in this checkout. I0 is a source-built historical reference with compatibility changes; neither use of I0 nor a synthetic port replay establishes retail instruction identity.

Producer source pin [Win64 `4b028a1043459f6028e64f5a22d1a9e62a171fb8`](https://github.com/ixylon88/Descent-Win64/tree/4b028a1043459f6028e64f5a22d1a9e62a171fb8). Detailed route recipes, sources, timing, native test commands and limits are in its [DOS comparisons](https://github.com/ixylon88/Descent-Win64/blob/4b028a1043459f6028e64f5a22d1a9e62a171fb8/docs/dos-comparisons.md) and [fix register](https://github.com/ixylon88/Descent-Win64/blob/4b028a1043459f6028e64f5a22d1a9e62a171fb8/docs/original-game-fixes.md). Node 24.24.0, Python 3.12.16, Linux x86_64, emulators 8.5.3, pngjs 7.0.0, UTC, reads_per_ms=8. The review uses Python 3.12.16 only. The original captured data remain private; the repository contains no slot, screen, waveform, executable or asset.

| Private I6 packet / producer PR | Routes | Retail runs | I0 runs | Manifest payloads | Prior matching files | Negative controls |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Clock [#297](https://github.com/ixylon88/Descent-Win64/pull/297) | 10 | 20 | 30 | 574 | 7 | 24 |
| Door [#298](https://github.com/ixylon88/Descent-Win64/pull/298) | 16 | 32 | 48 | 877 | 10 | 26 |
| Reactor [#299](https://github.com/ixylon88/Descent-Win64/pull/299) | 9 | 18 | 27 | 550 | 14 | 29 |
| Boss [#300](https://github.com/ixylon88/Descent-Win64/pull/300) | 13 | 26 | 39 | 718 | 15 | 16 |
| Detonation [#301](https://github.com/ixylon88/Descent-Win64/pull/301) | 5 | 10 | 15 | 410 | 11 | 22 |
| Slots [#302](https://github.com/ixylon88/Descent-Win64/pull/302) | 11 | 22 | 33 | 621 | 13 | 19 |
| Mixed [#303](https://github.com/ixylon88/Descent-Win64/pull/303) | 19 | 38 | 57 | 1062 | 22 | 20 |
| Resources [#304](https://github.com/ixylon88/Descent-Win64/pull/304) | 7 | 14 | 21 | 403 | 59 | 29 |
| Sound [#305](https://github.com/ixylon88/Descent-Win64/pull/305) | 21 | 63 | — | 723 | 4 | 25 |
| Random [#306](https://github.com/ixylon88/Descent-Win64/pull/306) | 7 | 21 | — | 256 | 34 | 24 |
| Total | 118 | 264 | 270 | 6194 | 189 | 234 |

The first eight groups have two independently started retail runs without an instruction observer and two I0 observations plus a blind I0 control per route. Sound uses two retail host-mixer recordings plus a blind retail run; Random uses two retail read-only instruction observations plus a blind retail run. Consequently 534 runs include 180 unobserved retail runs in paired groups, 84 retail-only runs and 270 I0 runs. These are counts of archived executions, not 534 distinct physical trajectories or 534 freshly executed tests. Blind vs observed comparison is within engine/configuration/route; never require raw I0 and retail clocks or screenshots to be byte-identical across engines.

The [independent verifier](../../modern/tools/verify_d1_i6_boundaries.py) checks bounded ZIP member sets and manifests without extraction, exact repeat and common blind files (including saves and screenshots), normal exit, 544 DGSS output projections, independent raw weapon, reactor, final detonation, capacity and mixed occupancy checks, all 15,945 random steps in the first observed set, and sound timeline extents. It verifies 72 producer Python blob IDs before running the ten pinned archive checkers with their exact predecessor arguments and ten mutation test suites. See [tool instructions](../../modern/tools/README.md). Local result: `I6 INDEPENDENT PASS 6194 manifest payloads {'ref': 270, 'retail': 264} 544 DGSS output projections`. All 189 prior-file checks and 234 producer archive mutation controls pass. No fresh native C++ execution, guest execution, Windows soak, raw PIG comparison or waveform matching to original source samples in this review. Producer native test and PIG match results are separately attributed.

## Absolute time and relative phase

Let Q=65536, B=2^31, and the observed signed machine representation be

`signed32(x) = ((x+B) mod 2^32) - B`.

The mathematical boundary B/Q=32768 s=9 h 6 min 8 s, assuming accumulation from zero without reset or restore. A positive absolute deadline T+d can cross B *before* T does. This function describes the observed machine result; signed overflow in C is not defined by this equation.

### Clock — early weapon deadlines and bounded expiry

The ordinary arrival comes from I2/R2b. EDGE edits only the 4-byte GameTime at offset 5049 to B−80500; TIMERS/BOTH additionally edit effect flags and the two corresponding start times. Each cold resume uses its own engine's unchanged edge-idle slot.

| Independent action | Ordinary | Near signed boundary | Cold negative idle resume |
| --- | ---: | ---: | ---: |
| Laser: live bolts / energy | 2 / 99.5 | 40 / 0 | 2 / 99.5 |
| Flares: live flare objects / energy | 1 / 99 | 2 / 98 | 1 / 99 |

Both executables produce the same endpoint counts. I0 shows the absolute deadline going negative while current time is positive and repeated creation at the same timestamp; in retail the 40 bolts share one birth timestamp. The 30-second cloak/invulnerability controls test strict expiry; only I0 exposes individual requests 161 and 163. No full nine-hour session or crash was observed. This is observed misbehavior already rooted in [DOS #29](https://github.com/ixylon88/Descent/issues/29); [Win64 #175](https://github.com/ixylon88/Descent-Win64/issues/175) and its fix register describe the signed 64-bit level-tick clock from 0.0.112. Keep relative short durations, preserve historical DGSS raw representation, and make any import/rebase policy explicit. The observed energy per DOS salvo (0.5) differs from the earlier Win64 overflow fixture (2); compare counts and applicable weapon profile, not those costs as if they were identical inputs.

### Door — a relative timer survives the sign change, but DW-01 remains

The I4 opening save is 25,822 units into the red door's active cycle. Shift only GameTime to B−13,107 / B−131,072 / B−318,242 to cross during opening, waiting or closing. Both engines finish all ordinary/shifted cycles and all six fresh active-save reloads per engine. I0 supplies 1,782 settled door states, six crossings and both faces. Retail endpoints independently bound the wait reset by 5Q < reset <= 5Q+13107. The total active age includes opening; the first transition to closing can make front and back disagree for one step. The [wrong-record write in WALL.C](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L601-L635) is DW-01 ([DOS #44](https://github.com/ixylon88/Descent/issues/44), [Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182)); not a second GameTime failure. Win64 retains the historical wait convention unless an explicit correction is selected. Linked/blocked doors remain untested here.

### Reactor — one award, two timing domains

Both executables save the lethal hit at −B, increase 1800 to 6800 once, and reopen to 39 seconds on a negative cold load without repeat destruction/credit. Both exit faces passable: retail frame 9, I0 frame 10, consistent with different door elapsed durations. I0 observes 90 states, four crossings (impact, displayed second, volley). On the lethal tick the station advances with real frame time (first stored timers 19391 vs 15587); simulation/door clock is capped at 13107. The station timer starts at −1 and includes the lethal step; exit motion begins on the next step. Do not equate frame number, game clock, station time or screen animation. Nothing here proves another clock defect.

### Boss — relative ages preserved, absolute deadlines misordered

Mine 27, same I4 cloaked and dying saves. Shift GameTime and boss timestamp words 0,1,2,6 (and 8 when dying) together; preserve intervals, flags, player clocks and resources. The 13-word tail starts at file size−976. Let age = (T−T_death) modulo 2^32 near the measured boundary.

- Ordinary live: cloak stays active with a new helper. PRE (B−196608): cloak end negative while T positive; in I0 first step decloaks, both endpoints exposed before seven seconds. EDGE (B−13107): I0 resets jump/gate clocks to −B, no jump or helper in the interval; both endpoints show reset clocks and no helper. Do not ascribe I0's exact room traversal to retail.
- Ordinary death roll starts at age 376186; the first step reaches 389293, below 6Q=393216. Both ordinary saves still roll; I0 starts the countdown on step two.
- EARLY (B−15000): absolute deadline negative, countdown 30 already at age 389293 (5.940 s, 3923 units early).
- LATE (B−18000): positive deadline is skipped when current time becomes negative; negative cold restart still rolling at retail age 465608 (7.105 s), I0 454876 (6.941 s). This is a lower bound on delay, not a proof of permanent stall.
- BOTH (B−13107): clock reaches −B on step one; countdown starts normally on step two in I0.

Sources [AI.C:2409–2440](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2409-L2440) and [2480–2528](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2528). The same root clock/domain defect is covered by DOS #29 / Win64 #175; regress these consumers separately. The producer's portable boss check retains relative ages with wide timestamps, reports 175 launcher restores across 135 measured states. No new native replay in this review; historical signed save import remains unresolved.

### Detonation — phase and credit do not depend on sign

Accelerated countdown source is the unchanged retail I6 Reactor result, modified on a disposable copy to shorten the countdown and set shields to 200. GameTime alone selects boundary placement for the five derived routes. I0 confirms 292 countdown steps; first negative step may coincide with displayed zero, white value 63, terminal white value 65, or first new-mine clock. At computed 64 the ship survives; 65 is the terminal step, followed by timer −1, cleared palette, one life lost and one skill award. Both guests' five routes reach mine 2 with 10,200 points = 6800+3400, entry score 10,200, one life, 100/100 supplies, seven campaign kills, zero current-mine kills. The old seconds field −4 does not make the *new* reactor active. The native producer replays the measured intervals and last live tick restoration; this does not prove a continuous nine-hour or all-level run. [FUELCEN.C:809–852](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L809-L852), [GAMESEQ.C:1305–1385](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1305-L1385).

## Object admission, reclamation and restore identity

### Slots

The disposable camera fillers change only the object table/count of the I6 Clock ordinary result. At 348/349/350 live records I0 grants 2/1/0 objects to one salvo; both binaries charge 0.5 even at full table or after all new objects are reclaimed. Idle charges zero. The same save has an uninterrupted second salvo granting slots 30,20 in I0 and a cold start granting 20,30; signatures 1352/1353 vs 1350/1351. These are deterministic differences of reconstructed free-list and signature state, not evidence that the game confuses identities in this route. At 329 records but highest 349, one new bolt is removed; at exactly 330 contiguous, both removed; these expose the index-sensitive guard and cleanup, not only occupancy. A slot of type 255 is empty even with previous payload; highest-index trailing records may disappear. A final save alone cannot distinguish failed creation from creation then release.

[OBJECT.C:1246–1285](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1246-L1285) and [1052–1068](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1052-L1068). Separate original energy/admission policy from a deliberate improved-port policy; no new DOS bug from the charge alone. Win64 uses separate projectile pools and an in-memory checkpoint preserves free order; [#250](https://github.com/ixylon88/Descent-Win64/issues/250) is a previously fixed distinct capacity issue, not reopened by this result.

### Mixed — actual OBJ-01/OBJ-02 boundaries

D=debris, B=ordinary fireball, P=protected pending-deletion fireball, F=flare, L=laser. At 331 live objects DBFL removes D; LFBD removes L; BDFL removes B; PDFL removes none. With four excess objects DBFL needs three steps (DB/F/L), reversal LFBD one. The shrinking deficit truncates the scan before the candidate list ends; source [OBJECT.C:1289–1379](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1289-L1379). Both DOS endpoints confirm the order-dependent survival; only I0 exposes each step. After crowded save the I0 next allocations are 114,113 live vs 111,112 cold. The independently preserved first saves agree within each engine.

The quota counter is *not* the number of live debris records after restore: [STATE.C:928–970](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L928-L970) calls [reset_objects](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2126-L2143), which zeroes the count, then relinks without recounting. Starting with 15 pieces I0 records counter 0, followed by −8,−12,−14,−15 while remaining pieces fall 15,7,3,1,0. Retail endpoints independently confirm object cleanup, not the hidden counter. No new debris creation at negative count was exercised. The source flaw is [OBJ-02, DOS #65](https://github.com/ixylon88/Descent/issues/65), Win64 [#177](https://github.com/ixylon88/Descent-Win64/issues/177); [OBJ-01, DOS #70](https://github.com/ixylon88/Descent/issues/70), Win64 [#183](https://github.com/ixylon88/Descent-Win64/issues/183). Existing fix register qualifies these as structurally avoided in current live/in-memory port behavior. Persistence remains open; 1.5a needs target regressions (complete candidate list by priority; recount live pieces after successful restore, test subsequent creation). Synthetic stationary layouts establish reachability from controlled saved states, not frequency in normal play.

## Resources, sound and RNG

### Resources

I6 Clock source; seven cold routes including mode crossover. I0 measures 904 resident logical IDs in either layout. Default/full: 904 distinct images, 1341630 used bytes; low: 587, 876750 bytes, saving 464880 bytes (34.65%). Capacity 2097152 in tested configuration. Current launch option selects layout, not the saved slot. Preserve logical texture index separately from resident storage alias; do not persist pointers, cache offsets or transient flush flag. Source [PIGGY.C:834–950](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PIGGY.C#L834-L950), [STATE.C:1060–1065](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1060-L1065).

The producer's PIG/native decode coverage includes 1555 bitmaps and 584 texture entries. The supplied catalog/trace checker confirms 317 aliases, 54 changed 64x64 masks, 18 in texture table. Producer composed comparison: 17/47 different clip-frame source masks, 202/526 side/frame pairs, e.g. segment 91 side 5 clip 3 frame 1: 324 full-image holes become opaque with substitute 1360→1359. No live shot across the altered mask was tested; classify as compatibility *candidate* (Win64 uses full images), not proof of retail collision failure. Track under [Win64 #184](https://github.com/ixylon88/Descent-Win64/issues/184) and [#178](https://github.com/ixylon88/Descent-Win64/issues/178). Full raw PIG reconstruction was not rerun here.

### Sound

Only Registered retail host mixer, music disabled. Of 21 routes, ten audible; default/full laser and flare matched IDs 13,23; low both 16; cold reload already flying projectiles opens wall pair 30/31 without a new shot, plays door cue 142 unless muted; cold idle remains closed and silent. Low-memory launch recordings match byte for byte. Restored projectile is causal input to a *new* door event, not an instruction to replay the old launch cue. Producer waveform matching against four PIG source effects reports minimum normalized similarity 996233 ppm; optional all-98 scan finds same winner. The review checks archived recordings/metadata, manifest, repeat and blind controls; without an independent PIG file, source matching is an attributed producer result. Neither hardware equivalence nor unique internal retail caller nor absence of quiet overlap follows. Output sample offsets are independent of game time. [DOS #4](https://github.com/ixylon88/Descent/issues/4) remains a provisional duplicated-table finding; low-memory substitution itself is intentional behavior and no newly defective sound mapping has been shown. [Win64 #184](https://github.com/ixylon88/Descent-Win64/issues/184) covers precedence/resource modes.

### RNG — one saved state is not one continuation

The retail-only instruction observation checks each of 15945 draws per observed set from seed 1 by the unsigned recurrence

`s[n+1]=(1103515245*s[n]+12345) mod 2^32; r=(s>>16)&32767`.

No reseed, including after reloading the same original DGSS in the same process. Player/Gametime rewind, energy restored; process PRNG word keeps advancing. The same ordinal 1805/value 23559 can supply palette fade or laser offset on different routes. Flare life is `5Q+4(r−16384)`, checked against birth and remaining life in five saved flares (four distinct initial lifetimes): fresh 341504, idle/laser warm 322472, warm flare 389324, longer idle 374276. A sixth flare exists only before the second load. Even prior idle alone changes the next result. [GAME.C:2153–2168](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2153-L2168), [LASER.C:409–410](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L409-L410), [LASER.C:1124–1127](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L1124-L1127), [STATE.C:667–668 / 871–872](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L667-L668). Save limitation, not a new DOS crash or a source defect relative to a documented deterministic DGSS promise. A deterministic *new* native format must persist every independently owned random stream state, not just seed, number of shots, global draw count or time. The port's in-memory checkpoint retains separate stream states; disk roundtrip remains [#177](https://github.com/ixylon88/Descent-Win64/issues/177). Cross-engine RNG equality is not claimed.

## Consequences for DescentMaster and the Win64 DIFF plan

Prefer logical baseline + changed state at a completed tick; every persisted field requires a live owner, an identity, first-read rule and boundary policy.

| Domain | Required decision for new continuation | Do not infer from legacy DGSS |
| --- | --- | --- |
| Clocks | Wide absolute epochs; relative phase ages and station real/simulation distinctions; bounded and explicit import policy | A negative raw value is necessarily corrupt, or one global rebasing rule is safe |
| Objects | Stable IDs, live occupancy, return order and generation/signature state (if affects deterministic next allocations); explicit quota invariants and pending removal | An empty slot's stale union bytes are live; count equals maximum index; final absence means creation failed |
| Resources | Identify canonical mission/source resources and selected gameplay-rule/material projection; derive transient caches from it | Resident byte offsets and aliases are persistent identities; idle screenshots prove collision equivalence |
| Audio | Retain logical pending event/one-shot delivery state only as necessary to avoid duplicate/omitted cues; distinguish playback from simulation | New event is old effect replay; hardware sample position is game time |
| RNG | Full state for each logical stream; restore before first consumer; explicit ordering and separate presentation streams where intended | Equal slot, game time, visible state or initial seed guarantees equal future |

Keep DGSS parsing lossless for valid historical sentinels and raw signed fields; do not edit unsupported state merely to normalize these observations. Native DIFF format not yet approved/implemented. Scope remaining: untested FVI consumers, linked and obstructed doors, low-memory live shot, random stream roundtrip and resource-mode policy, true continuous timed soak, and separate regression runs of the actual 1.5a patches. No newly established independent historical source defect requiring a duplicate issue in this packet; strengthen #29, #44, #65, #70, preserve #4 as provisional and track the additional audit candidates above.

## Archive integrity fingerprints

SHA-256 of private ZIP containers, not of individual copyrighted assets. The verifier prints these for independent comparison; ZIP repackaging may change the container digest but not the manifest payloads.

| I6 archive suffix | SHA-256 |
| --- | --- |
| Clock | `9122783a2402916825ababa63be9e88f051bda2ec6f5bbaebd61e89b12d03fe8` |
| Door | `958d929bce4f38b92b3e70029fec752ffc059c30726932eefed7bb129fdeacec` |
| Reactor | `8e65099571168172ca580a28f025acda86b2fed84eaf9e02bb131df523fda826` |
| Boss | `4721339126a711c8928f773ce75cf8c099f98d367afc2955be46128fa4d6166c` |
| Detonation | `f0589199c48e61cf663d3416d179189a63a7991be19d74f4c3044d7c1339911f` |
| Slots | `3ef140040bb2eb30ee63a03be1f50c45764b2cdaa1c0f8d06baa7c0b376eb472` |
| Mixed | `52f03f9507c5fe01061887c885830c754bf34e05cbfa3e0dcc409bb18429fcc6` |
| Resources | `a55d0b57a1d450cbcd90df24d1f809a3cb9994a4007a89eca5d5ae90acd3625e` |
| Sound | `a9b94a9af0437f2395ed81632743801eef98da160e0d243fd2e115940a3aaba0` |
| Random | `912b0bc724ab9d77c1390c371bffd13cfc0d00b308a3ef6df891a242093b73b9` |
