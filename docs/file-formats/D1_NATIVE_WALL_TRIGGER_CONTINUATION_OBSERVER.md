# D1 native wall-trigger continuation observer

[German research report](../research/D1_NATIVER_WANDTRIGGER_FORTSETZUNGS_BEOBACHTER.md) · [Previous reactor witness](D1_NATIVE_REACTOR_CONTINUATION_OBSERVER.md) · [Research backlog #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301)

## Scope and pins

DMR base `6394984147d3353e546470c3245d2c54865047c3` (#333 merged, both public CI checks successful). Unchanged Win64 dev `cb79b180e65251968997988c437ab9aaa9ce9da1` (0.0.118-05, [Win64 #240](https://github.com/ixylon88/Descent-Win64/pull/240)); 88 [manifest](D1_NATIVE_TICK_EVIDENCE.json) blobs and 49 core sources. The upstream [trigger regression](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/tests/trigger_continuation_tests.cpp), blob `c48ba3cf571d89ff56475386727a7814a5460d7b`, was read, not executed. This independent witness uses live flight, a different synthetic switchboard, two baseline visibility states, combined actions, a remote automatic locked door and an independent timer oracle. In-memory checkpoint, not a save-file implementation.

Five-room linear corridor, room boundaries z = −20,20,60,100,140,180; Q=65536. Ship starts (3,0,15) in room 0. Mass 3Q, drag Q/16, thrust 6Q. Fixed forward input at ticks 1–125, reverse 126–280, zero 281–450, forward 451–600, zero to 640. Only geometry-blocking portal is the remote automatic locked door 2/4↔3/5 (duration Q/2, four frames, initial flags 24, key 2, synthetic open/close cues 54/55). The other switch portals are geometrically open independent of their visibility flags.

| Wall ID | Segment/side | Opposite | Trigger | Initial flags/type |
|---:|---|---:|---:|---|
| 0 | 1/5 | 1 | 1 | 0 / illusion |
| 1 | 0/4 | 0 | 0 | 0 / illusion |
| 2 | 2/5 | 3 | none | 32 / illusion |
| 3 | 1/4 | 2 | 2 | 32 / illusion |
| 4 | 3/5 | 5 | none | 24 / door |
| 5 | 2/4 | 4 | none | 24 / door |
| 6 | 3/4 | none | 3 | 0 / illusion |

A = forward crossing 0→1 triggers id 0, control walls + illumination ON + illumination OFF + one-shot + ON (1|16|32|128|512). Links in order (3,4), (2,4), (1,4). The first target has no opposite wall record: both illumination operations defer just that target; valid later links still execute. Door action opens the closed door; illumination ON runs before OFF, so OFF wins. Reverse A uses ordinary illumination-ON trigger 1 (16|512) with links (2,4),(1,4). B = forward 1→2 uses trigger 2 (16|32|512), same two links, but its opposite wall has no trigger. Reverse B has no trigger. Trigger 3 has flags 0x8000|16|32 and no links; triggers 4–6 have only ON and no source faces. Raw timer baseline in ID order: 3300, 0, floor(2Q/3), INT_MAX, Q/2, −17, Q.

## A. Actual crossing, pair identity and passage

| Tick | Actual movement/event | Cleared ON IDs | Door hidden | B hidden | Door passable | Cumulative activations / deferrals |
|---:|---|---|---|---|---|---|
| 21 | A 0→1; open cue 54 | 0,1 | yes | yes | no | 1/2 |
| 104 | B 1→2 | 0,1,2 | no | no | yes | 2/2 |
| 174 | B 2→1 | 0,1,2 | no | no | yes | 2/2 |
| 255 | A 1→0 | 0,1,2 | no | no | yes | 3/2 |
| 323 | Automatic close cue 55 | 0,1,2 | no | no | yes | 3/2 |
| 504 | A 0→1 again; open cue 54 | 0,1,2 | yes | yes | no | 4/4 |
| 584 | B 1→2 again | 0,1,2 | no | no | yes | 5/4 |

Separate initialized source and uninterrupted control fly until tick 21. Capture and destroy source. Once-only and repeatedly fresh lanes load without diagnostic report replay. Every completed boundary through 640 is captured and rebuilt in the repeated lane, before each audio retrieval and again after each nonempty sound retrieval. Compare public flight/pilot/palette/projectile/impact state, exact trigger flags/timers, all wall flags, door phases/time/frames/passage and active count, sound records. Both wall directions agree, including independent door passage bit 2 and hidden bit 32, across hidden/closed, hidden/open and visible/open periods. The second actual opening at tick 504 is a non-idempotent **repeat activation despite the cleared ON bit**, not a replay by restoration. No renderer or sound playback.

Minimal trigger delta independently checked at every captured boundary. Store the ascending cleared IDs 0,1 or 0,1,2, not a second copy of immutable flags. Visibility delta uses the *lower wall ID* and its exact face, not the linked face: first A stores (4,3,5,hidden=true) only, B was already hidden. B/reverse A store (2,2,5,hidden=false) only, because the door is now at its visibility baseline. A again stores only id 4. Both initial visibility states thus have evidence for omission and reappearance. Door phase and physical passage belong to the door owner, not to the hidden delta; never replay trigger commands to reconstruct the world.

Reject 13 isolated invalid restores: missing trigger owner, count mismatch, each missing pair member, unordered and duplicated cleared IDs, unreachable cleared id 4, noncanonical opposite face, unreachable source A visibility, baseline-equal B visibility, baseline-equal door visibility, wrong saved face segment, invalid launcher free-slot list. The fresh candidate remains observably unchanged (including empty reports/audio) and accepts the original. Two separately excluded captures: direct extra trigger-clock Advance inconsistent with completed flight tick, and a mismatched door-side visibility copy changed via the public adapter. Reset restores baseline. These are owner/domain checks, not authentication of all otherwise plausible histories.

## B. Actual unpaired source and timer reconstruction

Separate five-room flight starts in room 3 at (3,0,134), velocity (0,0,10Q), forward through tick 60. The actual 3→4 crossing at tick 19 reaches trigger 3 without an opposite wall record; only id 3 is cleared. Its unknown high flag bit survives. No linked actions, no illusion delta, no deferred report. Capture/destroy independently advanced source and repeatedly restore through tick 80. The direct supplied path [3,4,3] with identical start/end room is separately ignored, including no flag/time/state change or report; this is a dispatch control, **not** an observed physical out-and-back route within one tick.

For a fixed completed tick n, T(n)=floor(nQ/60). For initial raw timer a<0, leave a unchanged. For a>=0, k is the first completed tick such that T(k)>a; timer = a−T(min(n,k)). At exactly zero one more subtraction is due; the resulting negative residual is retained. The independent oracle searches for this first strict crossing by binary search rather than using the engine's ceiling formula. Example: a=3300 gives 24 at tick 3, −1069 at tick 4; a=Q/2 reaches zero at 30 and −1092 at 31. Every fixture tick compares all seven timer values. Five additional direct owner reconstructions, not actual long flights:

| Completed tick | INT_MAX timer residue |
|---:|---:|
| 1966079 | 1092 |
| 1966080 | −1 |
| 1966081 | −1 |
| 3932160 | −1 |
| 1966080000 | −1 |

Preserve other immutable flags, including unknown high bit; restore timer values from the immutable baseline and wide completed tick instead of storing seven independently editable timer values. The test is for native fixed-tick arithmetic, not arbitrary DOS FrameTime sequences.

## Historical and native source correspondence

Static DOS pin `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; four blob-exact sources:
- [SWITCH.C 323–341](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L323-L341), [348–405](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SWITCH.C#L348-L405), `c752a53f2208c51776da8f4852ba421546bbb9f4`: ordered action flags, actual player dispatch without ON test, clears opposite trigger with no sentinel test; countdown subtraction while nonnegative. Absent opposite wall is checked separately.
- [WALL.C 765–802](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L765-L802), `1112ebf08c652a60a7de5b42269fd1e0400de4f9`: paired illumination assumes reciprocal records.
- [OBJECT.C 2007–2023](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2007-L2023), `abecf7abceb472073d56a69375a301185520a731`: dispatch on actual physics route only if final room differs.
- [STATE.C 713–755](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L713-L755), [972–1036](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L972-L1036), `49acde87f394f336ab9167b3970d701ad7494204`: DOS-v7 saves wall records, active door records and trigger records (including time). Different representation from native differential reconstruction; no claim of historical frame-exact reload.

Native pinned [trigger actions](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_triggers.cpp#L104-L129), [activation and crossing](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/d1_triggers.cpp#L180-L236), [trigger checkpoint](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/trigger_checkpoint.cpp#L10-L115), [door projection](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/door_checkpoint.cpp#L18-L56), [flight tick](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/flight_simulation.cpp#L250-L280), [staged restore](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/src/core/flight_checkpoint.cpp#L276-L355).

No new independent historical defect. TRG-01 [DOS #90](https://github.com/ixylon88/Descent/issues/90) deliberately compatible (the ON bit is not an enable gate), TRG-02 [DOS #92](https://github.com/ixylon88/Descent/issues/92) guarded when opposite wall has no trigger, TRG-03 [DOS #87](https://github.com/ixylon88/Descent/issues/87) diagnosed unpaired target skipped before later valid links. These match the pinned [original-fix register](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/original-game-fixes.md#trigger-pairs-and-reactor-links) and [one-shot compatibility section](https://github.com/ixylon88/Descent-Win64/blob/cb79b180e65251968997988c437ab9aaa9ce9da1/docs/original-game-fixes.md#one-shot-trigger-compatibility). No inferred DOS crash or stock level reachability. Existing DOS tickets retain patch15a policy/acceptance; native research does not close them.

## Reproduction and limits

From DMR root with exact pinned WIN_ROOT:
```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root "$WIN_ROOT" --jobs 8 --sanitize
```

Linux x86-64, GCC 14.2.0: check-only PASS; optimized and fail-fast UBSan PASS, stdout byte-identical. Prior stdout prefix including manifest count is unchanged from #333. Main case 1864 comparisons, 627 successful loads (including valid retry and material-exclusion setup), 13 rejected restores, 2 open/1 close cues, 2 excluded captures. Single-sided source 124 comparisons, 63 loads. Total 1988/690/13, plus 2 separately excluded captures, 5 direct long-clock reconstructions and 1 direct same-room dispatch control. Cumulative 18716/6311/63 plus 7 excluded captures; previous 47604 state / 23622 report comparisons / 220 prefix mutations, separate 38 NoClip / 2520 geometry sets and three earlier wide-clock reconstructions unchanged.

Existing [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182) and [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301) stay open. No entire witness group closure. No actual DOS/Windows executable or stock asset use, rendering/audio playback, simultaneous multi-portal physical path within one tick, player exit/secret exit, generator/damage trigger or file serialization. No engine/schema changes or private workflows.
