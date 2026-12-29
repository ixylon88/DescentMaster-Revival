# D1 native monitor transition continuation observer

[German research report](../research/D1_NATIVER_MONITOR_FORTSETZUNGS_BEOBACHTER.md) · [Previous flare witness](D1_NATIVE_FLARE_CONTINUATION_OBSERVER.md) · [Research backlog #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)

## Scope and pins

DMR base `20ef59b2d063d2919ea8634b2a342057a85b9915` (#331 merged; both public CI checks successful). Win64 dev `cb79b180e65251968997988c437ab9aaa9ce9da1` (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240) merged). Seven existing manifest blobs changed and effect_checkpoint.cpp was added; 88 exact Git blobs and 49 core translation units. Changed bytes fetched at the new pin; other blobs established by exact comparison of the two revisions and local byte checks. The upstream [monitor regression](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/tests/monitor_continuation_tests.cpp) and [documentation](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/continuation.md#monitor-transitions) were inspected, not executed in this external observer. Its [fix register](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/original-game-fixes.md#restoring-pending-effects) explicitly classifies EFX-01 as structurally avoided **in the native in-memory checkpoint**. File loading and legacy policy remain open.

## A. Same picture, different owners and destinations

Independently constructed three-room corridor with actual native player salvo (tick 1) and native collision. A starts in room 0 at (3,0,0), facing +z; B starts in room 1 at (3,0,40), facing −z. Both sides of the internal wall are solid. A deliberately opaque independent wall adapter calls native BreakOverlay on the actual contact face; it does not sample scene pixels, UVs or textures, nor instantiate the upstream scene adapter. All textures, definitions, sound IDs and timings are synthetic. Q=65536. Laser speed 60Q, lifetime 2Q. The shared transition uses four pictures 301–304, period Q/8, wall bitmap index 7, object index 5. All three original faces request that transition.

| Face | Segment / side | Original | Intermediate | Broken |
|---|---|---|---|---|
| A | 0 / 4 | 0x8008 | 0x8007 | 0x8002 |
| B | 1 / 5 | 0x8009 | 0x8007 | 0x8003 |
| C | 1 / 4 | 0xc00a | 0xc007 | 0xc004 |

Two independent runs hit A or B with two native laser bolts (first contact at tick h=19 in both). The first bolt breaks the monitor; the second does not create another monitor effect. In each run exactly one actual monitor flash (A clip 3/size 3Q or B clip 12/size 4Q), two ordinary weapon flashes (clip 1/size Q), one monitor cue (81 or 82). Separate source captured at contact, destroyed and loaded into independently constructed once-only and repeated-restore lanes; uninterrupted control never captures/restores. The repeated lane is replaced by a fresh owner after every boundary through h+121. Public flight/clock/ship, pilot resources/palette, projectiles, impacts, muzzle lights, five clip states, 16 wall and two object bitmap entries and all three overlays agree. Dead side/final fields after wrap are excluded because they no longer own a face. No replay of contact/launch reports on load.

At h+4 explicitly request destruction of the other original face through the public synthetic adapter (not an additional actual projectile contact or flash/cue). The busy clip remains owned by the first face; the other changes immediately to its own final overlay, and repeated destruction is rejected. At h+31 request C immediately after the first clip releases its owner. This is a controlled adapter call, not a native shot. C acquires the same clip with 0xc000 rotation bits and its own destination. Thus independent ownership, completion and a new transition reuse are witnessed; the renderer is not.

| Boundary | First face | Other face | C | Clip frame / raw remaining |
|---|---|---|---|---|
| h | 0x8007 | original | original | 0 / 8192 |
| h+4 | 0x8007 | final | original | 0 / 3823 |
| h+30 | 0x8007 | final | original | 3 / 0 |
| h+31 | final | final | 0xc007 | 0 / 8192 |
| h+61 | final | final | 0xc007 | 3 / 0 |
| h+62 | final | final | 0xc004 | 0 / 7100 |
| h+120 | final | final | final | all three initial flashes expired |

For age a in raw fixed units, period p, starting picture i and m pictures, independent oracle:
```text
k = (a == 0 ? 0 : floor((a-1)/p))
frame = (i+k) mod m
left = p-a+k*p
```
At exact zero the old picture remains. The next update crosses below zero, wraps and commits the owner's own rotated destination. The other four ordinary loops retain their absolute phase from the flight time, including object bitmap selection; they do not depend on monitor hits.

Seven isolated invalid candidates at h+4: missing rotation, destination of the other monitor, one raw unit of invalid age, same face in both active and completed maps, missing active source for a live monitor flash (pending cue removed to isolate flash validation), wrong cue ID and wrong transition clip. Candidate remains observably fresh, then accepts the original. The public sound queue is consumed at h+8: one actual cue with the correct room and ID; repeated restore after drain does not replay it. Compare through h+122. Reset of the completed repeated lane restores original material state. A/B each 369 comparisons, 125 successful loads, 7 rejected restores, 1 drained cue.

Validation boundary: monitor B uses deliberately distinct synthetic clip 12. An exploratory fixture used clip 5 and size 4Q, also the legal volatile-wall flash signature (ordinary impact size Q + 3Q). Removing its monitor source and pending cue was admitted by the alternative legal weapon-flash branch; that is not proof of an independently reachable port bug. The final fixture isolates monitor-source validation. This is not authentication of arbitrary plausible forged history or a claim that every monitor flash can always be distinguished from every weapon flash by those fields alone.

## B. Untouched, stopped and restarted loops

A fresh no-shot flight at tick 7 has no effect deltas or completed faces. Directly reconstruct ordinary loop clocks beyond 32 raw bits at ticks 3932159, 3932160 and 3932161 against the independent formula for all five definitions. This is a direct algebraic reconstruction, **not** a 65,536 second continuous run, no timer rollover in the real DOS executable inferred.

Stop the loop at wall bitmap 11/object slot 6 after tick 7; retain remainder and select picture zero. Capture and destroy source; load from fresh. Restart after tick 12 and compare frozen remainder followed by the independently advanced clock through tick 40. Recreate the loaded lane after each boundary. No contact or shot. 67 comparisons and 34 loads, plus three direct long-clock reconstructions.

## Source correspondence

- Native [collision dispatch](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_robot_hits.cpp#L361-L397) uses the struck side, optional monitor destruction flash and sound; [D1Effects::BreakOverlay/AdvanceClips](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_effects.cpp#L88-L136) preserves rotation, assigns one active owner, finishes a busy second face immediately, and wraps only below zero.
- [effect_checkpoint.cpp](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/effect_checkpoint.cpp#L10-L99) derives the baseline by absolute tick; saves only changed clips plus completed faces; validates original face, clip, destination, age and exclusivity, checks whether captured materials can be reproduced. [flight_checkpoint.cpp](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/flight_checkpoint.cpp#L123-L166) checks pending cue/flash sources under the stated conditions, and [stages restoration](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/flight_checkpoint.cpp#L276-L355) before applying live changes.
- Static historical pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`: [COLLIDE.C 809–842](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L809-L842), blob `a1f69c859ffda308c8f0b5a688f857d7c70c600c` installs the intermediate texture and one-shot owner/destination; [EFFECTS.C 130–179](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/EFFECTS.C#L130-L179), blob `2b05b12a8506c5c200b5621f901fef8e4170dad3` clears one-shot owner when resetting and finishes on a strict negative timer, preserving rotation; [STATE.C 726–755](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L726-L755) and [1007–1036](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L1007-L1036), blob `49acde87f394f336ab9167b3970d701ad7494204`, restore overlay but no corresponding active one-shot owner/clock. All three historical blobs checked byte-exact. Existing EFX-01 [DOS #95](https://github.com/ixylon88/Descent/issues/95); no new independent historical defect. This is static analysis, not a DOS executable reload.

## Reproduction and limits

From DMR root with exact pinned WIN_ROOT:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0: check-only PASS; optimized and fail-fast UBSan PASS, stdout byte-identical. All previous cases rerun; earlier stdout prefix matches #331 exactly apart from the first manifest count line. Earlier 47604 state / 23622 report comparisons / 220 prefix mutations, separate 38 NoClip / 2520 geometry sets unchanged. New 805 continuation comparisons, 284 successful loads, 14 rejected restores and two consumed cue records, plus three direct long-clock reconstructions. Cumulative 2139/678/34 plus three excluded captures. No complete witness group closure.

DIFF implication: derive unchanged loops from a wide absolute clock; persist actual active clip owner (face), remaining time, frame, orientation/destination and stopped clocks when they differ; independent completed-face map and actual pending effects/cues. The intermediate overlay alone is insufficient. Neither image identity nor room alone identifies a unique recoverable history. No file serialization, actual DOS or Windows runtime, real level assets, pixel/UV validation, audio playback or comprehensive validation claimed. No private workflow or engine changes. [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#184](https://github.com/ixylon88/Descent-Win64/issues/184) and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) stay open.
