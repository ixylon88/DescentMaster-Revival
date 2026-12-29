# D1 native reactor and countdown continuation observer

[German research report](../research/D1_NATIVER_REAKTOR_FORTSETZUNGS_BEOBACHTER.md) · [Previous monitor witness](D1_NATIVE_MONITOR_CONTINUATION_OBSERVER.md) · [Research backlog #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)

## Scope and pins

DMR base `405b01a8d39197ce53e735daa9e46d4e8615aa18` (#332 merged, both public CI checks successful). Unchanged Win64 dev `cb79b180e65251968997988c437ab9aaa9ce9da1` (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240)); same 88 [manifest](D1_NATIVE_TICK_EVIDENCE.json) blobs and 49 core translation units. The upstream [reactor regression](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/tests/reactor_continuation_tests.cpp), blob `bdbd81ec97cf483566508a40c00b3f30f9adb9c2`, was read, not executed here. This independent fixture uses its own geometry, weapon definitions, trigger order, starting phase, clock and audio delivery cadence. In-memory checkpoint only; no file save/load claim.

Four-room corridor; ship (3,0,8), room 0; level-two reactor (3,0,36), room 1, radius 2Q, two oppositely facing mounts; Q=65536. Open portal between rooms 0/1 permits a native sight query and actual projectiles. Two locked door pairs beyond the reactor (1/4–2/5, 2/4–3/5), nonautomatic, duration Q/2 and 5Q/4, four and seven frames. Ordered destruction links `[(3,5),(1,4)]`; synthetic open cues 62 then 61. Concurrent ordinary trigger clock Q/3. No other robots, generators or pickups. Synthetic primary projectile speed 90Q, strength 150Q each, energy 2Q, lifetime 2Q; reactor weapon speed 8Q, strength Q, lifetime 2Q, cue 75. Two physical player bolts per salvo, no direct damage injection. Cases skill 4 with wreck, skill 2 without wreck (two different whole configurations; not an isolated comparison of the wreck flag at fixed difficulty). Fire input ticks 11/52 or 13/57 respectively.

Separate independently initialized source and uninterrupted control run to actual sight and negative firing timer at tick 2. Capture and destroy source; once-only and repeatedly fresh lanes load. Every admissible completed boundary is captured and the repeated lane rebuilt from scratch, including the interval between a generated event and its consumption; control never captures/restores. Compare public ship/flight/exit, pilot resources/inventory/palette, entire live projectile/impact identities and fields, muzzle lights, reactor damage/hull/fire clock and both random streams, countdown random/display/audio state, door phases/time/frames/passage and pending door cues, ordinary trigger time, terminal outcome. After each native tick drain combat and reactor stereo records. Separately drain countdown cues only on multiples of five ticks (or terminal), within the viewer's stated bounded delivery cadence, and reload after each nonempty countdown drain. No actual playback or rendered picture. Fresh diagnostic observers receive no replay; accumulated repeated-lane shot/hit/spark/opening report counts agree with the continuous lane.

## A. Native combat and linked doors

| Boundary | Skill 4, wreck | Skill 2, no wreck |
|---|---:|---:|
| Restore before imminent first volley | 2 | 2 |
| First native hostile bolt: mount 1, slot 0, reactor owner | 3 | 3 |
| Reactor shields reach exactly zero, still active | 27 | 29 |
| Strict negative destruction, shields −9830400 (−150Q) | 68 | 73 |
| Countdown timer at destruction (raw) | 1092 | 1091 |
| First actual attached wreck flash | 78 | absent |
| Score at destruction | 5000 | 5000 |

The first pair leaves exactly zero shields (still active, no countdown or score), the next actual hit crosses below zero. Both linked doors begin in order [1,0] in the destruction tick; pending cue order 62,61,30 (hit),31 (destruction). They reach final frames 3 and 6, both directions passable, inactive scheduler by 90 ticks after destruction. Score awarded exactly once; no robot kill increment, no duplicate linked actions despite repeated loading. Skill 4 produces 238 actual wreck spark reports, none for the no-wreck case. The first spark retains its attachment and the wreck random state 2111915288. Both runs exhibit nonzero ship shake; flight state matches on the next ticks and across the full whiteout.

At destruction reject eight isolated checkpoint mutations per case: wrong placement, wrong mount count, alive shields paired with destroyed clock, reordered immutable links, +1 raw invalid timer, unreachable voice cursor 112, siren cursor in the future, premature detonation cursor. Fresh candidate remains observably unchanged and accepts the original. The tests do not authenticate every otherwise plausible history.

## B. Two distinct clocks: generated vs. consumed countdown events

Let h be the destruction tick, n a completed tick, and T(n)=floor(nQ/60). The independent oracle derives:

- Raw timer t = T(n)−T(h−1)−1, including the destruction tick's first update.
- Limit L=(50−5d)Q, seconds displayed L/Q−floor(t/Q) for nonnegative t.
- Latest voice = 114 from t>=Q; 113 from t>=L−12.75Q; then 109 through 100 at t>=L−9Q through L respectively (numeric cue IDs only, no audio content).
- Siren spacing s=floor(65Q/100)=42598; indices k>=8 when a multiple k*s is reached for the first time and t<L. The individual centre flash has raw size 10k, age 0 on the specific boundary, position the centre of room 1. This is a raw fixed-size value, not 10 world units. Count 39 (skill 4) and 54 (skill 2).
- The detonation becomes due at t>=L. White=floor(16(t−L)/Q). White exactly 64 is still live; strictly greater than 64 ends the failed escape and debits one life. The two-draw LCG composition gives an independent countdown random-state check at every reached tick (modulo 2^32); rotations are compared between continuous and loaded flight, not independently predicted per component.

| Boundary | Skill 4 (30 s) | Skill 2 (40 s) |
|---|---:|---:|
| First initial voice becomes due | 128 | 133 |
| First initial voice consumed | 130 | 135 |
| First siren consumed | 380 | 385 |
| Warning cue 113 consumed | 1105 | 1710 |
| Zero and detonation become due | 1868 | 2473 |
| Zero then detonation consumed | 1870 | 2475 |
| White first equals 64 (still live) | 2108 | 2713 |
| White >64: failed escape | 2111 | 2716 |

Both streams deliver ordered voice IDs [114,113,109,108,107,106,105,104,103,102,101,100], with gain 3Q, and detonation cue 33 at gain Q after zero. The initial cue ID does not change with difficulty; no statement about heard words in the game. Every siren cue 32 has gain 3Q. The consumer sees each due event under the bounded five-tick cadence; the current cue state is not a historical queue for arbitrarily long viewer stalls.

Crucial valid counterfactual: take the first-voice checkpoint before delivery and set only its delivered cursor to the already reached cue state. Load a fresh flight. All compared public world values are equal, but the next countdown sound retrieval is silent in this alternative; the normal pending checkpoint yields voice 114 at the next consumer visit. This is a meaningful, valid different output history, not a corrupted checkpoint. One such alternative per case, separately counted inside the loads/comparisons. Once a cue is actually drained, another fresh restore remains silent. On terminal whiteout, fresh capture is rejected (two excluded captures, not part of rejected restores), and another Advance call cannot debit a second life. No attempt to load a finished game.

## Historical and native source correspondence

Static DOS pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; four blob-exact sources:
- [COLLIDE.C 1089–1138](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1089-L1138), `a1f69c859ffda308c8f0b5a688f857d7c70c600c`: player source, strict negative threshold and destruction/score.
- [CNTRLCEN.C 196–229](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L196-L229) and [249–340](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L249-L340), `80259ab3d1787269773990d02fe7a8bcfcc8f119`: wreck effect gate, ordered links, sight frame modulo 8, fire timer and conditional second shot. DOS uses shared random draws and FrameTime.
- [FUELCEN.C 786–851](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L786-L851), `8af10e2644805f1dd41a73df71b24198d386c0bd`: countdown uses **RealFrameTime**, two direct random rotation impulses each reached frame, threshold sounds, raw siren sizes, strict whiteout. No assumption that historical real-time cadence or shared RNG is numerically equal to native fixed ticks/owned streams.
- [STATE.C 735–749](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L735-L749) and [1016–1030](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1016-L1030), `49acde87f394f336ab9167b3970d701ad7494204`: **unlike the omitted monitor owner, the historical reactor timer is saved in Station[]**, along with destruction flag, cached seconds, ordered links, hit/seen/fire and dead-object index. The Win64 consumer cursor is a port-specific state; DOS calls sound at crossing rather than deferred delivery. The earlier RNG/continuation limitations from #311 remain. Existing RCT-01 [DOS #94](https://github.com/ixylon88/Descent/issues/94) concerns the alternative size-mismatch level reader, not this reached in-memory countdown; no new independent historical defect.

Native pinned [reactor behavior](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_reactor.cpp#L36-L232), [trigger/countdown](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_triggers.cpp#L131-L180), [delivery state](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_triggers.h#L49-L75), [reactor checkpoint](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/reactor_checkpoint.cpp#L10-L95), [flight tick dispatch](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/flight_simulation.cpp#L312-L329). The native restoration binds the known immutable baseline, reconstructs the countdown clock in isolation from the completed flight tick and exact elapsed timer, checks cursor reachability, and discards reconstructed impulses (the stored ship has already received them). It does not rerun destruction/score/linked door actions. The live reactor firing and wreck streams still need distinct mutable random states.

## Reproduction and limits

From DMR root with exact pinned WIN_ROOT:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0: check-only PASS; optimized and fail-fast UBSan PASS, stdout byte-identical. Prior stdout prefix including manifest count is unchanged from #332. New skill-4 case: 6380 comparisons, 2162 successful loads, 8 rejected restores, 12 voice/39 siren/1 detonation cues, 102 ticks with an undelivered cue. Skill 2: 8209 comparisons, 2781 successful loads, 8 rejected restores, 12 voice/54 siren/1 detonation, 132 ticks with an undelivered cue. Total 14589 comparisons, 4943 loads (two valid alternative cursors), 16 rejected restores, 24 voice/93 siren/2 detonation cues; two terminal captures rejected separately. Cumulative 16728/5621/50 plus 5 excluded captures. Previous 47604 state / 23622 report comparisons / 220 prefix mutations, separate 38 NoClip / 2520 geometry sets and three direct wide-clock reconstructions unchanged. No entire witness group closure.

DIFF implication: keep the actual target state, linked doors and their order, live projectile/attachment identities and pending combat records; derive countdown display and its private random stream from valid timer+tick+baseline, persist the separate delivery cursor, and never reapply the past ship impulses or scoring actions. Existing [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#141](https://github.com/ixylon88/Descent-Win64/issues/141), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) stay open. No DOS/Windows executable run, actual assets, renderer, audio playback, boss handoff, exit-before-whiteout race, arbitrary external data or file serialization. No engine/schema changes or private workflows.
