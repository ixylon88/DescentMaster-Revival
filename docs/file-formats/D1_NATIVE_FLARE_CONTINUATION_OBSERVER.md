# D1 native wall-bound flare continuation observer

[German research report](../research/D1_NATIVER_FACKEL_FORTSETZUNGS_BEOBACHTER.md) · [Previous wall witness](D1_NATIVE_BLAST_WALL_CONTINUATION_OBSERVER.md) · [Research backlog #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)

## Scope and pins

DMR base `e0806bcf3bc56c0ed15c4a1876c6e06cf868bc2c` (#330 merged, both public CI checks successful). Win64 dev `fc413a82a5bb7033458589d714df9eaafa4f3b25` (0.0.118-04, [Win64 #239](https://github.com/ixylon88/Descent-Win64/pull/239) merged). Exactly five of the 87 [manifest](D1_NATIVE_TICK_EVIDENCE.json) blobs changed (CMakeLists, d1_laser.cpp/.h, flight_checkpoint.cpp, robot_checkpoint.cpp); 48 core translation units. Changed bytes fetched at the new pin; other blobs established by the exact prior pin and GitHub commit comparison and their local bytes checked again. The upstream [flare regression](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/tests/flare_continuation_tests.cpp) and [continuation notes](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/docs/continuation.md#attached-flares) were inspected, not executed as part of this external observer. The Win64 [fix register](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/docs/original-game-fixes.md#restoring-pending-effects) explicitly classifies WST-01 and RST-04 as structurally avoided **in the native in-memory checkpoint**. File loading is still open; do not broaden the classification.

The observer uses a separately constructed four-room corridor, actual player flare input and native flight/projectile/collision/update functions (no artificial bolt injection). Ship position (3,0,2), segment 0. Room 1 spans z=20 to 20+1/8; radius of flare 1/4. Portal 0→1 remains intrinsically open; closed keyed door at 1/4 ↔ 2/5, separate closed door at 2/4 ↔ 3/5. The fixture uses synthetic primary speed 20Q, flare speed 96Q, life 4Q before actual random addition, light 2Q, flash clip 3/size Q, door duration Q, 6 frames. Q=65536. Door requests use public Trigger from the reverse face at completed boundaries, not a physical switch traversal. No extra robots, pickups, reactor or triggers owner, no game assets.

Compare through actual CaptureCheckpoint/RestoreCheckpoint, independently initialized continuous reference (never captures/restores), separate source destroyed before first load, once-only and repeatedly fresh lanes. Public flight/clock/ship, pilot resources/inventory/palette, all bolt identities/fields, effects, muzzle lights, wall phase/timer/flags/frame, paired masks and release eligibility. Observer callbacks bound to each fresh owner, no replay of prior events. Pending stereo combat records consumed separately. Scalar projectile light checked independently at each reached flare boundary for each lane.

## A. Two simultaneous attached flares

Fire on ticks 1 and 22; actual collision hits on ticks 12 and 33. At both hits the centre is still in segment 0 at raw z=1302528 = (20 + 1/8 − 1/4)Q, while the actual hit face is segment 1, side 4. Flare slots 0 and 2, logical shot IDs 1 and 2: a separate contact flash is created between the two launches. Identical location, different remaining life and light phase. Capture from the independent source at the first contact (tick 12), destroy it, load twice; then replace the repeated candidate at every completed boundary through 154.

The farther unrelated door is triggered immediately after tick 44 and moves on 45. Both attached flares keep their face and life progression. Trigger the actual door from its reverse face after tick 58: eligibility true but passage still closed, both projectiles remain attached in the captured boundary. Tick 59 clears the owner segment, retains stationary side 4, caps life to Q/4. Both survive **exactly zero** at tick 74, retire on tick 75. Two earlier contact flashes survive the flares and expire separately on ticks 132 and 153. Their independent age is time since birth boundary, zero on contact; remove at age >=2Q. The oracle checks count, clip, size, segment, z, age, stationary velocity and no attachment at every boundary; full effect identity/position is compared to the reference.

| Tick | Slot 0 life / light | Slot 2 life / light | Contact flashes |
|---:|---:|---:|---:|
| 12 | 250853 / 279054 | — | 1 |
| 33 | 227916 / 278000 | 206533 / 282952 | 2 |
| 45 | 214808 / 271464 | 193425 / 280784 | 2 |
| 58 | 200609 / 281222 | 179226 / 271934 | 2 |
| 59 | 16384 / 54046 | 16384 / 49062 | 2 |
| 74 | 0 / 21278 | 0 / 16294 | 2 |
| 75 | absent | absent | 2 |
| 132 | absent | absent | 1 |
| 153 | absent | absent | 0 |

All numeric life, light and coordinate values are raw Q16.16. For an admitted live flare, independent scalar light evaluation uses historical phase constants P and arithmetic:

```text
L(slot,t,life) = 2 * (min(2Q, life) + ((t XOR P[slot mod 16]) mod 16384))
P[0] = 0x1234, P[2] = 0x2468
```

Even at equal position and life, light differs by slot; at life zero the phase can still be nonzero until deletion. This is not a rendered lighting or vertex accumulation test or an equivalence of DOS and Win64 allocator indices.

Four ordered launch/contact sound records (23,27,23,27) survive repeated restores and are drained at tick 44. Two ordered door-open records (33,31) are drained at tick 60; no replay after drain and restore. Actual contact callbacks at 12 and 33 only, fresh observers after the first capture receive only the second; the repeated lane's cumulative callback deltas agree. Both actual reverse door requests generate their single callback, no replay. At the second contact, reject five isolated variants modifying only the second flare: guessed centre as owner of open portal, missing owner with long life, missing side, nonzero velocity, duplicate live projectile slot. Initial public state remains unchanged on same candidate; valid retry succeeds. Validation of every possible plausible but false attachment is not claimed.

436 explicit continuation comparisons, 146 successful loads, 5 rejected restorations and 6 ordered cue records. Comparisons immediately after loads and independent prefix checks are distinguished; the latter are not included in continuation totals.

## B. Short life, natural expiration and next slot generation

Separate continuous normal and late-release controls plus a separately constructed source. Single actual flare fired at tick 1. At tick 235 the live attached flare has raw life 7278 (less than Q/8), slot 0, shot ID 1. The source is captured and destroyed; two fresh candidates restore. Late control and its candidate open the actual door, with another restore before the next projectile tick. Life decreases by each native fixed clock step, is never lengthened to Q/4. The unreleased control and restored counterpart naturally expire at tick 242; a genuine primary salvo that tick reuses slot 0, now shot ID 2, laser, no contact side, life 131072. The late-release controls have no surviving flare at that boundary either.

Reload the replacement salvo, then open its old flare's door only in that lane, reload again. Correct owner flags, door state and callbacks are preserved. For twelve ticks before any new bolt reaches the door, both primary bolts agree with the closed-door control, including slot 0 life 117965 after the twelfth tick. The two door states deliberately differ; this final comparison is bolt-only. This is actual reuse, not forced slot assignment. 31 comparisons and 5 successful loads. No claim about consumption of audio in this second case.

## Source correspondence

- Native [actual collision branch](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/src/core/d1_robot_hits.cpp#L361-L397): distinguish centre hit.segment and actual hit.side_segment; store side and owner, zero velocity. [Attachment release](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/src/core/d1_doors.cpp#L145-L154) is per pair and phase/flag. [Projectile lifetime and release](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/src/core/d1_laser.cpp#L773-L792) decrements first, removes negative, caps remaining life on release and retains the side; [light](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/src/core/d1_laser.cpp#L378-L389) depends on the slot. [CheckAttachment](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/src/core/robot_checkpoint.cpp#L48-L68) distinguishes flying/stationary/released, checks actual surface, not centre; [flight checkpoint](https://github.com/ixylon88/Descent-Win64/blob/fc413a82a5bb7033458589d714df9eaafa4f3b25/src/core/flight_checkpoint.cpp#L121-L153) distinguishes legal weapon flashes and wall-explosion sources, claims unique pool indices.
- Static historical pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`: [PHYSICS.C 919–935](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L919-L935) blob `604b1fbc8448004ef84a8854af2d1d0951a66397` calls registration using wall contact face. [WALL.C 973–1002, 1028–1048](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L973-L1048) blob `1112ebf08c652a60a7de5b42269fd1e0400de4f9` keeps separate wall/slot/signature table and assigns Q/4 on release (not native min cap); both faces processed at 581–590. [STATE.C 707–755, 929–1036](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L707-L755) blob `49acde87f394f336ab9167b3970d701ad7494204` persists objects/level state but not attachment table. [LIGHTING.C 231–236, 311–315](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LIGHTING.C#L311-L315) blob `dc7628e5833f6f0a1dcc5793ffb68687eff8cf63` formula depends on object number and game clock. All named historical blobs verified. **RST-04 [DOS #91](https://github.com/ixylon88/Descent/issues/91)** is existing persistence defect; separate [COL-01 #53](https://github.com/ixylon88/Descent/issues/53) and [COL-02 #54](https://github.com/ixylon88/Descent/issues/54) concern live cleanup, not new bugs. No exact DOS reload or shipped level claim. Do not equate assignment to native Min or allocator slot numbering.

## Reproduction and limits

From DMR root with exact pinned WIN_ROOT:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0: check-only PASS; optimized and fail-fast UBSan PASS, stdout byte-identical. All previous cases rerun; earlier stdout prefix matches #330 exactly; 47604 state / 23622 report comparisons / 220 prefix mutations, separate 38 NoClip / 2520 geometry sets unchanged. New 467 continuation comparisons, 151 successful loads, 5 rejected restores, 6 consumed cue records in case A. Cumulative 1334/394/20 plus 3 excluded captures. No complete witness group closure. No file serialization, DOS import, actual game asset/Windows execution, renderer, audio playback or comprehensive geometry/source validation. No private workflow or engine changes. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183) and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) stay open. Next live monitor transition (EFX-01) after the engine checkpoint supports it and its merged revision is pinned.
