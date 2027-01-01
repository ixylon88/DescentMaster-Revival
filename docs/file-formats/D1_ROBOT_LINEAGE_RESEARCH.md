# D1 generated robot death and multigeneration identity ledger (research r1)

Extends [generated ordinary robot research #379](D1_GENERATED_ROBOT_RESEARCH.md), [death owner #378](D1_STOCK_OWNER_RESEARCH.md) and [Win64 plan #177](https://github.com/ixylon88/Descent-Win64/issues/177). Restricted independent fragment, not a production save format.

## Source and experiment boundary

Execution uses the unmodified, Git-blob-pinned Win64 tree [646b775](https://github.com/ixylon88/Descent-Win64/tree/646b77547db36059791852702eb2c3c03190b715) (merged [#317](https://github.com/ixylon88/Descent-Win64/pull/317) dev 26033558c015187f3c4a4fb013836bd8592f4d8f). The same #378 source pin checks 203 actual compiler dependencies. Source anchors:
- [d1_robot_offspring.cpp:44–122](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_robot_offspring.cpp#L44-L122): random-before-allocation, reserved prefix, physical occupants, append-only logical ID and parent binding.
- [d1_robot_hits.cpp:151–260](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_robot_hits.cpp#L151-L260): hull-active flag, one kill notification, credit, delayed breakup and removal.
- [robot_checkpoint.cpp:117–187](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/robot_checkpoint.cpp#L117-L187), [266–347](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/robot_checkpoint.cpp#L266-L347), [456–468](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/robot_checkpoint.cpp#L456-L468): lineage/death validation, representable logical count vs live budget and restored hull-active state.
- [matcen_checkpoint.cpp:70–111](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/matcen_checkpoint.cpp#L70-L111), [194–197](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/matcen_checkpoint.cpp#L194-L197): capture every generated record (including dead), reconstruct released targets in append order.

Both lanes use an invented one-room corridor, stationary aim targets, artificial reserved prefixes 346 or 347, not actual commercial mines of those sizes. One root robot, type 0 in slot 1, plus types 1–6 forming a finite one-child chain. Type 6 is the leaf. The fixture uses deliberately artificial drag 1 (raw 65536) on nonmoving targets, to stop released velocity on the next step so that actual pilot shots can hit the next generation reproducibly. This is not a stock robot drag or independent motion model. All deaths result from actual weapon flight/collision, not manually edited shields, deaths, IDs or pilot values. Fixed contents request one child; pilot kills award 500 for root and 200+10*g for child generation g. No original HOG/PIG is needed or accessed.

Each phase compares the selected native state (identities, shield/death/hull flags, motion, selected awareness/pose, RNG, ledgers and effect association metadata) against a fresh restored receiver. Subsequent ticks compare that restored state with the ongoing flight. Drain actual kill and birth notifications once; check that a restored receiver emits neither a second kill nor a second birth. At each stage wait until the prior robot's blast and projectiles are gone before firing at the next generation. The experiment is sequential, not a simultaneous sibling or factory/gate run.

## Identity and capacity are different domains

Let P be the immutable placement prefix length, G the ordered append ledger length and H the number of active generated hulls. Logical IDs are P+i for i=0..G-1; the logical address extent is P+G. A death record identifies an ordinary robot even if its elapsed age is absent (hull removed); that ID is not a reusable physical-object place. The source validates generated count against the representable int logical range, and separately validates active generated hull budget. The availability calculation also includes the pilot, active shared shot/effect slots, delayed deaths, live added pickups and debris. Do not truncate or compact G when H decreases. Do not impose the DOS 350-object capacity on each native logical ID; conversely a valid ID does not imply a live hull or available physical place. A future general decoder still needs explicit byte/record/identity limits before allocating or resolving references. The restricted research decoder has a 32 KiB envelope and a finite six-child chain.

At the controlled breakup moment, only the immutable prefix, pilot, newly created blast and (for g>0) the dying generated hull occupy the budget before the child is appended; prior blast/shot slots have expired and no other dynamic owners contribute. Thus c=max(0,350-P-2-I(g>0)). P=346 admits each next child; P=347 admits the first child but not its child while the dying generated hull remains active. Removing the latter later does not retry the already consumed release. These are fixture-specific equations, not the general object-budget algorithm. RNG advances by three draws for each fixed request of one, including the first failed scattering attempt; the terminal leaf has no request and consumes no offspring RNG.

## Actual measured results

| Lane | Prefix | Created identities | Deaths | Peak sampled budget occupancy | Final reserved/active budget occupancy | Final logical extent |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| Chain | 346 | 346,347,348,349,350,351 | 7 | 350 | 347 | 352 |
| Blocked | 347 | 347 | 2 | 350 | 348 | 348 |

For both lanes the final generated hull count is zero. Final capacity occupancy includes the artificial prefix and pilot. Peak refers to measured checkpoint phases, not an independently measured continuous maximum. The actual engine allocation guard governs intervening ticks.

| Generation killed | Slot (chain) | Kill tick | Breakup tick | Removed tick | Blast expired tick | New slot (if any) | Score |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 1 | 7 | 21 | 36 | 141 | 346 | 1700 |
| 1 | 346 | 147 | 161 | 176 | 281 | 347 | 1910 |
| 2 | 347 | 289 | 303 | 318 | 423 | 348 | 2130 |
| 3 | 348 | 430 | 444 | 459 | 564 | 349 | 2360 |
| 4 | 349 | 572 | 586 | 601 | 706 | 350 | 2600 |
| 5 | 350 | 713 | 727 | 742 | 847 | 351 | 2850 |
| 6 | 351 | 856 | 870 | 885 | 990 | none | 3110 |

The seven kill notifications credit once, cumulative deaths increase from the entry total 7 to 14. Six birth attempts create six children; 18 offspring draws advance state 1 to 3535774167. At final tick 1050 all seven death records retain their IDs with absent ages and no hulls/effects; generated IDs 350 and 351 are both successfully restored after death. Shared blast effect IDs 0/1 can be reused with different robot associations; this is a distinct identity space.

The blocked lane's parent slot 347 dies at tick 147, reaches breakup at 161 and removal at 176, and the blast expires at 281. It requests one child, creates zero, and advances offspring state from 662824084 to 2516284547 just like a successful fixed request would. At final tick 341 it still has only one retained generated record, two death records, score 1910 and cumulative kills 9. There was spare capacity after removal and complete effect expiry but no late birth and no further RNG draw. This disproves both deriving RNG from created count and retrying an already consumed release simply because capacity becomes available.

## Restricted persistent encoding and validation

The independent Python decoder shares #379's RNG and canonical envelope helpers but derives the lineage and lifecycle closure separately. The basis digest binds this **specific** fixture recipe, source pin and adapter hash. Keep the clock and sparse pilot/root/RNG changes. Ordered generated child append records retain explicit type, parent, release origin and sparse current shields and motion. Derive target logical ID by array index, logical extent by list length, hull flag by the corresponding death record, level deaths by ledger size, and raw game time by the tick. Selected awareness/pose stays fixed in this stationary fixture; only compare its values, not a general AI state contract. Birth velocity is witnessed and checked for shape/phase; no independent integration of the native movement. Keep sparse delta semantics for the subset; the death ledger separately owns delayed breakup vs final removal. Blast slot/owner/age, shot count and budget occupancy are observed/checked, not a general encoded effect allocator. Notifications never create a second persistent birth/kill record.

Check preceding parent, parent type and breakup phase, child type chain, origin, permitted fixture motion, age and hull closure, exact once-only pilot ledger and independently computed random draws. No duplicate identity, no future/self ancestor, no deletion/reorder of retired ancestors. Decoder uses explicit 32 KiB bound and fixed fixture profile, never an arbitrary untrusted logical allocation. Native validation and independent fragment validation are different mechanisms.

Actual Linux native result: two flight lanes, 67 JSONL records; 1389 intervening ticks of selected equality (1049+340) and 40 measured fresh restores; nine kill reports, nine birth observations (including terminal no-request), eight native malformed-candidate rejections with selected no-mutation and successful valid retry. 40 independently persisted/read-back canonical fragments (40 distinct hashes, 217–1010 bytes), 27 independent malformed fragments rejected. Native negatives: wrong generation parent, self parent, missing generated death, parent before breakup, dead robot marked alive, erased ancestor, reordered ancestors and wrong blast parent. Independent negatives include retaining invalid death IDs, redundant IDs/hull/extent, removing a historical record, invalid phase, ledger over-credit and losing the failed-birth RNG. The default #379 scenario was freshly rebuilt and independently rechecked: 203 source dependencies, 35 prior files, 9 native and 27 independent rejections PASS. No general generated AI, simultaneous sibling death, factory or gate materialization, stock battle, disk activation in Win64, new DOS/Windows execution, editor write admission, or newly established historical DOS/Win64 bug.

[Reproduction](../../modern/tools/D1_ROBOT_LINEAGE_RESEARCH.md) · [German research addendum](../research/appendices/D1_ROBOT_LINEAGE_RESEARCH.md).
