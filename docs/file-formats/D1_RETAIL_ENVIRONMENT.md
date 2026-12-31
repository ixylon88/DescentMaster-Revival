# D1 registered 1.5: R4 environment continuation

Research PR #358, 31 December 2026. Refs [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177), [#182](https://github.com/ixylon88/Descent-Win64/issues/182), [#183](https://github.com/ixylon88/Descent-Win64/issues/183).
Prerequisites: [R2b](D1_RETAIL_POST_RESPAWN_HANDOFF.md), [runtime priorities](D1_HISTORICAL_RUNTIME_PRIORITIES.md). Historical source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`. Registered 1.5, stock mine 1 (285 segments), Hotshot, DOSBox, single-player; audio/network disabled as reported. Eight separate processes, 30 v7 save snapshots. Evaluation of the delivered repeat, not a new game run; the earlier interrupted series is not counted.

## 1. Independent evidence and identity

The read-only checker verifies 103 R4, 12 R2b and 307 supplemental payload entries against their respective manifests (422 entries); the supplemental catalog links the two primary archives by digest and payload count. All 30 observation rows independently decoded and matched, including individual wall faces, side-to-wall table references, player position segment, score, lives, flags, live key/hostage records and passenger count. The reactor is intact in all 30 saves, with the same snapshot object identity. The two key anchors and four within-R4 byte-exact copies are:

| Destination process | Exact source |
|---|---|
| nopass | R2b common C (also supplemental R2b/A/C) |
| gate | supplemental R2b/A/L1 |
| redcopy | red/acquired |
| return | after/rest |
| hload | gate/first |
| hback | gate/first |

The red and after seeds are independent anchors, not byte-linked to the earlier key acquisition or an immediately preceding death in the delivered archives. The after seed records one life and an already acquired key; the reported post-respawn setup is not a controlled death pair. Do not infer the death transition from that seed alone. All eight input logs checked for selected ordered screenshot markers, equivalent reported steering for the second hostage and no shot on the reverse grate route. External input tokens are not simulation ticks.

## 2. Source-derived projection

- [STATE.C:708–733](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L708-L733): object, wall, active-door, trigger arrays and six side records per segment. Wall layout [WALL.H:170–190](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L170-L190); 24 bytes, four 32-bit values then type/flags/state/trigger/clip/keys, trailing padding ignored. Active door: 16 bytes, part count, front/back wall indices and signed 16.16 time. Only used part indices are interpreted.
- [WALL.H:113–142](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L113-L142): blasted=1, opened=2, auto=16, closed=0, opening=1, waiting=2, closing=3; red key=4. [WALL.C:232–250](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L232-L250) uses flags for passage, not hit points alone.
- [POWERUP.C:441–454](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L441-L454), [PLAYER.H:183](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L183), [POWERUP.H:152](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.H#L152), [OBJECT.H:243–247](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L243-L247).

The chosen faces (segment, side) are (30,4)/(201,5) for red door and (208,4)/(209,5) for grate. Each resolved via its saved side-to-wall reference; both faces have matching semantic wall fields apart from identity. This is a local check, not an independent full mine topology or texture-resource validation.

## 3. Red door

| Capture | Player segment | Key flag / red key objects | Flags / state on each face | Active doors |
|---|---:|---|---|---:|
| nopass/blocked | 30 | 0 / 1 | 16 / 0 | 0 |
| red/acquired | 193 | 4 / 0 | 16 / 0 | 0 |
| redcopy/retained | 193 | 4 / 0 | 16 / 0 | 0 |
| after/closeup and rest | 29 | 4 / 0 | 16 / 0 | 0 |
| return/through | 39 | 4 / 0 | 18 / 2 | 1 |

Private screenshot review: nopass shows RED ACCESS DENIED after attempted passage; red shows RED ACCESS GRANTED and key disappearance. Score stays 1,300 at acquisition and fresh reload; key is not re-created. after shows an opening after firing, then narrowing and fully closed before rest. return loads that exact closed state, opens, narrows (b/c/cc), fires again (d), narrows briefly (e/f), then widens (g–k), passes (passing/clear). The last save independently contains WAITING/OPENED on both faces and one active record, one part, matching wall indices, waiting time 186,579 raw (about 2.85 s). Not a measurement of the reversal instant or proof that a save made midway through closing restores residual time exactly. The source [WALL.C:420–476](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L420-L476) reuses the active entry and transforms elapsed time on reopening, and [WALL.C:820–896](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L820-L896) routes key checks. Only the closed-to-interaction reload and subsequent reopening are qualified.

## 4. Grate and hostages

| Capture | Grate HPS, each face | Blasted bit | Passengers / live hostage objects | Score |
|---|---:|---:|---|---:|
| gate/grate | 100 | 0 | 0 / 2 | 400 |
| gate/blast | 60 | 0 | 0 / 2 | 400 |
| gate/clear | 10 | 1 | 0 / 2 | 400 |
| gate/first | 10 | 1 | 1 / 1 | 1,400 |
| gate/both (A) | 10 | 1 | 2 / 0 | 2,400 |
| hload/both (B) | 10 | 1 | 2 / 0 | 2,400 |
| hback/beyond | 10 | 1 | 1 / 1 | 1,400 |

The residual HPS is not an error: [WALL.C:375–415](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L375-L415) subtracts damage on both faces and blasts below `WALL_HPS / n`, not only at zero; [WALL.C:340–355](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L340-L355) sets both blasted bits. Do **not** derive passage or destruction solely from HPS. Both sides retain 10 HPS after fresh load and reverse passage, without firing again (segments 213 → 208 → 111 → 112). Pictures independently show the intact grate, open passage, first rescue, rescues in both branches and return through the open passage.

Source [COLLIDE.C:1364–1377](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1364-L1377) credits and removes a rescued hostage; [HOSTAGE.C:340–357](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/HOSTAGE.C#L340-L357) increments passengers. The first object disappears and the second retains slot/signature/type/id/segment until collected; A and B have identical relevant endpoint projections (segment 215, 2 passengers, no remaining hostage object, score 2,400, two lives). No whole-state or coordinate equality required. Reverse branch independently retains first passenger, remaining hostage object and score. Campaign rescued count is still zero throughout; no exit or settlement in this trial. Positive passenger settlement H/T remains a separate experiment.

## 5. Implications and reproduction

For Win64 differential saves, persist logical world-object removal plus key/hostage player ownership and resulting score; publication must not replay the pickup event. Distinguish destroyed state from residual HPS, paired identity from presentation, and active-door phase/time from a held animation image. A reconstructed stable state must permit the same legal follow-up interaction, not merely look similar. Do not collapse all wall types into a single open boolean. A symmetric positive case neither demonstrates nor disproves the previously identified asymmetric wall defects. No new independent historical defect, no current port implementation claim.

Run the checker as documented in [tools](../../modern/tools/README.md#r4-retail-environment-continuation). Python 3.12.16; optional Pillow 13.0.0 private contact sheet reviewed manually. All archives, 30 observations, exact seeds, eight in-memory negative controls passed; no private data, individual digest, screenshot or pilot identifier published. Scope: normal stable key, door, grate and hostage continuation; no factory, active-phase reload/reversal timing, exact tick/position, asymmetric failure, bonus, secret exit, instrumentation non-interference or complete save admission claim.
