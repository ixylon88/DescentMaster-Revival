# D1 generated ordinary robots: origin, append order, movement and random continuation (research r1)

Extends [rescue/feedback/clock/death owners #378](D1_STOCK_OWNER_RESEARCH.md) and the [86-group classification](D1_LOGICAL_DIFF_CLASSIFICATION.md). Related native plan [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177). Only a synthetic child-release research fragment: not general factory, boss, AI, complete-save or editor admission.

## Native sources and identity

Native execution uses the unmodified Win64 tree at [646b775](https://github.com/ixylon88/Descent-Win64/tree/646b77547db36059791852702eb2c3c03190b715), identical to merged [#317](https://github.com/ixylon88/Descent-Win64/pull/317) dev 26033558c015187f3c4a4fb013836bd8592f4d8f. The #378 source pin checks every selected Git blob before build and the 203 actual compiler dependencies afterwards.

Source anchors (at this pin):
- [d1_robot_offspring.cpp:28–127](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/d1_robot_offspring.cpp#L28-L127): roll, release, failed allocation consumption, live budget, append identity and transient notifications.
- [robot_checkpoint.cpp:117–187](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/robot_checkpoint.cpp#L117-L187), [272–347](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/robot_checkpoint.cpp#L272-L347): earlier broken-up parent, contents identity and sibling limits, life/death records, generated live budget; generated references resolve against the candidate.
- [matcen_checkpoint.cpp:70–111](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/matcen_checkpoint.cpp#L70-L111), [143–225](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/matcen_checkpoint.cpp#L143-L225): separate Child, Factory, Gate source variants and append order; children do not count as materialized factory/gate production.
- [flight_checkpoint.cpp:349–400](https://github.com/ixylon88/Descent-Win64/blob/646b77547db36059791852702eb2c3c03190b715/src/core/flight_checkpoint.cpp#L349-L400): staged fresh launcher restore including random streams.

## Field authority

| Semantic owner | Differential contract | Not the same as |
| --- | --- | --- |
| Immutable placement prefix | Baseline, including reserved non-robot slots | Active robot count |
| Existing robot dynamic state | Sparse overlay on its stable placement ID (here slot 1 shields) | Repeated type/model, spawn position |
| Generated identity | Ordered append ledger, logical slot = prefix length + index | Current live slot count, effect slot, birth report |
| Generated source | Tagged source variant; Child requires earlier broken-up parent, resolved child type, release room and release position | Latest position or mere type ID |
| Generated dynamic state | Current shields, motion (position, velocity, angular velocity, orientation, turnroll, segment), awareness including path and joint state | Immutable release origin and resource-owned type/model |
| Death ledger | Ordered stable robot IDs, optional elapsed lifecycle phase; absent elapsed is removed hull | Discarded generated identity, transient kill event |
| Random streams | Independent exact 32-bit offspring/item/factory values, omit only if equal to initial value | Number of actually created children |
| Allocation and reports | Active generated hulls, delayed death effects, live drops and other pool occupants affect budget. Birth report is transient, not an append operation to replay. | Total retained identities or factory quota |

The native ledger keeps generated identities after hull removal (source-derived, not exercised for a generated child in this run). Existing parent removal is witnessed. Never reuse an earlier logical robot ID because a physical object place is available. The morph data and factory/gate source variants, cross-owner effect allocator, full moving/animated robot AI and death of a generated child need additional gates.

## Independent calculation of a failed birth

The Watcom stream state is unsigned 32-bit: s' = (1103515245*s + 12345) mod 2^32, r = (s' >> 16) & 32767. Fixed contents request n without a count draw. A nonfixed nonzero contents count first consumes a probability draw; success consumes another draw to choose a count of 1..n. For a request q and a nonnegative available capacity c, created = min(q,c). Each scattering attempt consumes three draws **before** its allocation guard; the first failed attempt then stops the loop. Thus scatter draws = 3*min(q,c+1). The total additionally includes zero, one or two count/probability draws.

A logically empty generated-object difference can therefore coexist with a nonempty random-state delta. In the actual controlled release step, the reserved prefix, one pilot and one blast consume the budget. The native source also accounts for used projectile/effect slots, live generated hulls, pending breakup, added pickups and debris. The simplified witness equation c = max(0,350-prefix-2) is valid only for this fixture; do not use it as a general capacity formula.

## Executed controlled lanes

One invented one-room corridor, actual weapon flight against slot 1, entry score 1200, total kills 7. Parent awards 500 points, child type 1 begins with four shield units. Five separately constructed lanes; 347 and 348 are deliberately reserved artificial prefix lengths, **not commercial mines with that many objects**. No HOG/PIG is needed or read.

| Lane | Prefix | Contents | Requested | Created | Draws | RNG after breakup |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| Fixed | 2 | fixed 2 | 2 | 2 (slots 2,3) | 6 | 2516284547 |
| None | 2 | probability 0/16, max 8 | 0 | 0 | 1 | 1103527590 |
| Random | 2 | probability 16/16, max 8 | 2 | 2 (slots 2,3) | 8 | 2633739833 |
| Partial | 347 | fixed 2 | 2 | 1 (slot 347) | 6 | 2516284547 |
| Pressure | 348 | fixed 2 | 2 | 0 | 3 | 662824084 |

All start at seed 1; item and factory random streams stay at 1. Four independent native helper-only capacity probes (requested 3, capacities 0/1/2/3) consume 3/6/9/9 draws, independently verified. These probes are not combat runs.

Each flight captures before (tick 1), killed (7), release (21), reload (21), parent removed (36), suffix (66), suffix reload (66). The parent death age at ticks 7 and 21 is 1092 and 16384 raw Q16.16, then absent. The native restored flight and original match selected state every intervening tick: 14 pre-release + 45 post-release steps per lane. At breakup native event reports agree; fresh reload of a post-release checkpoint does not emit a new birth notification. No additional birth or credit occurs. Score 1700 and total kills 8 stay constant. The children move while their origin and logical slot are invariant (for example fixed child slot 2 origin [0,0,655360], suffix position [32322,-763443,204738]). The fixture has no active robot guns, paths or animated models; exact awareness and joints are observed, not a demonstration of general AI evolution.

## Restricted persistent fragment and validation

The independent Python decoder calculates the fixture basis digest (including the source pin and adapter hash), tick/time, parent/entry-pilot overlays, death-age and release counts, RNG progression, and child identity/shape. Only the ordered child records need an append order, not a redundant slot field. Encode origin, type, parent, exact selected motion, current shields, awareness and joints; reconstruct derived logical IDs, clock time, initial random values, parent and pilot fields independently. Strictly limited to the five profiles and the measured ticks. Validate one-room geometry and fixture constraints, and no mismatched death or RNG state. This is not an independent physics integrator; current motion values come from the native observer and are independently validated/read back. Shot/effect metadata is observed only, not a complete persistent effects owner.

35 canonical JSON files (25 distinct SHA-256 values, 220–2035 bytes); every file is independently decoded against its selected native snapshot. Nine native malformed fixed-lane candidates (self/nonrobot parent, invalid origin room/type, different sibling origin, excess children, excessive shields, invalid path, missing parent death) are rejected on fresh receivers, with selected no-mutation comparisons and successful valid retry. 27 independent malformed fragments fail, including omitted RNG after an unsuccessful allocation, redundant identity/time, corrupt lineage and invalid motion/AI/pose. No game files or public test asset dependencies beyond pinned project sources.

The default #378 build and verifier were rerun with the shared helper: 204 native dependency blobs, 22 prior fragments, 20 native and 19 independent rejections PASS.

No new historical DOS defect or Win64 implementation defect established. No new DOS or Windows execution, no native disk activation of these research JSON files, and no editor write admission. The current research is a local Linux execution and scope-qualified format study. The whole baseline policy of #377 remains mandatory for future commercial-mine files.

[Reproduction](../../modern/tools/D1_GENERATED_ROBOT_RESEARCH.md) · [German research addendum](../research/appendices/D1_GENERATED_ROBOT_RESEARCH.md).
