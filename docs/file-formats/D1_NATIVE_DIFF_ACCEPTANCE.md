# Native Win64 logical-delta disk acceptance

**Proposed acceptance catalog, 1 January 2027.**
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) remains
the implementation plan. This document refines its unfinished baseline/
mutable-state, schema, ZIP/JSON persistence and menu gates after
[research #366](D1_RUNTIME_COMPLETION_MATRIX.md). It does not choose a
final member layout, change the existing in-memory implementation,
or approve a disk save writer or loader.

Source snapshot: [Win64 dev f5be91e9302c](https://github.com/ixylon88/Descent-Win64/tree/f5be91e9302cc7b711e10be7facfbd93a47e1446),
[owner inventory](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/docs/savegames.md),
[continuation tests](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/docs/continuation.md).
Disk persistence is open; prior actual in-memory tests are useful
oracles, not proof of disk decoding, archive admission or transactions.

## 1. Logical DIFF, not a binary patch

Let B be the initial logical mine constructed from the checked effective
mission, level, rules and context; X the admissible logical state at a
completed tick. Let D_B be the encoder of changes against B, and R_B the
constructor/rebuilder applied to a delta. With same resolved commands U
and required logical observations O, the target from
[persistence consolidation](D1_PERSISTENCE_CONSOLIDATION.md) is:

```text
R_B(D_B(X)) ≡ X
for observed n ≥ 0:
  Obs(F_B^n(R_B(D_B(X)), U, O)) = Obs(F_B^n(X, U, O))
```

Equality is of the agreed semantic projection, including actual ordered
decisions/events and the first reached consumer, not native pointers,
host timestamps, raw padding or visual pixels. If rule profiles differ,
the trials are incomparable: a deliberate fix is not a persistence error.
Coverage declarations are required for every one of the
[86 semantic groups](D1_PERSISTENCE_MATRIX.md) and
[15 W families](D1_CONTINUATION_PROJECTIONS.md).
A derived value is allowed only after its first relevant consumer agrees
in positive and discriminating negative controls.

For a map of baseline IDs B and live IDs X, use disjoint conceptual sets
of baseline IDs removed, retained-and-changed and new identities. Absence
of an operation is unchanged; explicit zero is a value; removal is a
tombstone. New lifetime/identity is not the previous object in a reused
slot. Apply each delta against the verified **initial mine**, never
another loaded slot or outgoing flight; no dependency on a chain of
older saves. A second load of the same immutable bytes into a different
session must rebuild the same admitted state, not apply the delta twice.
Keep gameplay-relevant ordering (e.g. I6 free slots 30,20 versus 20,30)
as independent logical values, even if unordered record keys are
canonicalized for deterministic encoding.

## 2. Staged disk admission gates

Each gate is a proposed test milestone. Current memory evidence is cited
as a starting oracle, not accepted disk evidence. Gate names are logical
test identifiers, not proposed JSON keys.

| Gate | Expected behavior | Independent negative control / acceptance |
| --- | --- | --- |
| D00 | Pin rule profile, schema version, admitted completed-tick phase and resource baseline; inventory all 86 groups by retain/baseline/derive/external/gate with code owner, exact units, identity domain and first consumer. Support only deliberately admitted ordinary single-player flight initially. | Reject unknown/unsupported schema/rules, unresolved group in a supported state, death/escape/briefing or network and mid-call/owed-tick boundary without publishing a state. No unsupported save accepted by default. |
| D01 | Validate actual loaded input bytes: current level SHA-256, full selected mission incl unvisited secret, effective gameplay PIG tables/masks, selected rules (including mask-altering mode). HOG/PIG whole hashes diagnostic. Use identical loader buffers for decode/identity; construct validated B. | Repack unique HOG, opaque recolour or equivalent RLE may be EquivalentInputs within current conservative identity; changed secret level, mask, prefix, slot or rules must refuse; missing/higher-priority damaged resources do not silently fall back. Do not infer identity merely from filenames. |
| D02 | For sparse baseline changes, explicit removals, updates incl valid 0 and creations with stable identity, exact motion, clocks, refs, ordered lists, prove reconstructibility and no implicit stale data. Validate uniqueness in correct domain and reference semantics (dead attribution distinct from dereference). | Delete/reuse same numeric slot with new ID, dangling live reference, duplicate ID or conflicting operations, missing required value, wrong baseline, bad capacities/counts; reject or explicitly encode legal dead attribution, never attach to new occupant. Preserve ordered free/collision/dispatch candidates. |
| D03 | Versioned JSON in deterministic ZIP (planned): canonical ordering of unordered data; exact integer roundtrip incl signed/unsigned extrema of declared domains, finite bounds and exact fixed-point values. Schema and simulation rules independently versioned. Optional thumbnail is not authoritative. | Unsupported version/unknown required fields, duplicate JSON members, fractional/overflow integers, malformed/truncated archive, duplicate/colliding member names, unsafe paths, unsupported compression, excess declared/actual size/depth and bad integrity. Bounded decode before owner construction. Decide extension/unknown field policy, reject ambiguity; do not silently coerce to default or require a final schema now. |
| D04 | Capture at normal admitted commit, no gameplay mutation: match same menu-open/resume control with/without save, and optional thumbnail on/off. Compare prior draw publication, map, RNG, pending effects, morph and weapon/clock state; distinguish separate focus-loss policy. | Capture while morph pending, pending charge/bolt/press and prior Homing list; extra render, stream draw, consumed event or altered remainder must be detected. Mid-Advance/unsupported phase refused. |
| D05 | Complete file write to a staged destination, check output/close and reread/validate, then publish. Reader stages independently, validates all owners and rebuilds before single live-state activation. File identity isolation for save, pilot, settings, high score. | Inject open/write/close/validation/replacement failure and late malformed member; keep previous good slot, live flight, external bytes and respective confirmation untouched; report exact step; valid retry succeeds, no ticks on rejection. Cancel save/load/overwrite has no writes. Document platform-specific interruption/recovery guarantee, not universal atomicity/durability. |
| D06 | First real disk trial below: fresh process and unrelated warm session read identical immutable save with independent decoder checks; compare tick 0 and actual next reached decisions through original tick 40. | Deliberately omit/reorder one relevant logical value and reject/detect first divergent consumer rather than round-trip through shared faulty encoder/decoder; repeated loads do not accumulate. |
| D07 | Progressive disk W01–W15 trials below, use native known in-memory observations as fixture oracles. Compare exact ordered projections at actual consumed sites. | Each feature's discriminating control must fail or explicitly reject; distinguish skip, not reached, unsupported and mismatch rather than calling missing evidence a pass. |
| D08 | Actual later-mine campaign roundtrip: saved mine-entry/current score, live/earlier ledger, level/campaign clocks, rescue/death/route denominator, successful exit and one settlement. Pilot progress and highscore independent. | Later-mine wrong entry score or omitted completed ledger divergence/rejection, ordinary death with intact reactor, cancel/confirm, loaded branch differing in prior profile/skill; no double award or earlier unlock rollback. Secret/final/countdown phases only after separate positive/negative admission. |
| D09 | Independent DescentMaster reader/editor conformance: inspect valid base+delta with no linked implementation, edit permitted logical values only, preserve unedited data/unknown optional fields under explicit policy; independent Win64 reload. | Full Map example below, wrong resource, ambiguous schema, invalid reference, out-of-range value, stale write/version and rejected edit must preserve original bytes. Editor preview/read != validation != write permission. No DOS v7 to native conversion assumed. |
| D10 | Product gate: exercise actual menus with supported slot selection, overwrite, cold/warm load, cancellation/report/retry, optional thumbnail, and supported campaign; record deterministic package/transport on tested platforms and measure size, save/read/stage times and peak memory. | New slot and overwritten slot, file/env failure, unsupported state, moved installation and restore of older good slot. No UI success before validated commit; no new advertised OS/phase/format compatibility without matching tests. |

D05 is two separate transactions. A save must not alter the live logical
state; constructing a candidate does not grant pilot progress or score.
An accepted file load is a single *logical* activation, independent of
file-system atomic replacement. Pending logical events may be emitted
exactly once at their actual new trigger; consumed launch sound/effect
and host audio buffer are not replayed. A temporary file that validates
does not by itself prove power-loss safety.

## 3. First disk roundtrip: deliberately narrow

Start with the pre-existing three-room native checkpoint comparison
([#226](https://github.com/ixylon88/Descent-Win64/pull/226), tick 40
horizon) at a supported completed tick, using synthetic or otherwise
authorized input data. Require a nontrivial but independently checkable
delta: at least a changed exact scalar, removed placement, new identity
and one active cross-reference/ordered state, with untouched baseline
records omitted. Actual first fixture can be split into small cases if
the current three-room anchor cannot reach all of these conditions.
Do not invent a successful case from in-memory tests.

Use the [continuation protocol](D1_CONTINUATION_PROTOCOL.md) anchors:

| Lane | Operation | Acceptance at actual anchors |
| --- | --- | --- |
| A | Same menu/open/resume without capture | P0/P1 no extra ticks, draw/stream/event publication |
| B | Capture/encode/verify/write, continue | Exact logical P1 and actual continuation against A; record byte hash of committed file |
| C | Destroy source / fresh process, read same file, build candidate | At R0 compare B capture projection before activation; T0/D/T1 actual guards, outputs, events, raw clocks, next allocation/draw, selected state through tick 40 |
| D | Read identical bytes after deliberately different unrelated play | C vs D independent of outgoing clocks, score, weapon/pool/draw/stream history; repeated restore also equals C |
| E | Refuse mutated archive or injected late failure, retry original | No candidate activation, no resumed tick, no changed original slot or external files; retry matches C |

Use an independent recorded semantic projection and mutation fixtures,
not the same encoder/decoder roundtripping to its own values alone.
Exact byte identity on repeated writing is only claimed for equal
logical input plus declared deterministic metadata/options/tool versions;
byte equality alone cannot prove continuation. Compare first divergence
with anchor, group, expected/observed value, owner and actual call;
use no new forced gameplay calls. Keep host frame partition/focus loss
as separate inputs with explicit scheduling expectations.

## 4. Next-consumer disk evidence

After D06, each W family receives its own admissible case and
negative/incomparability control. The prior 86-group projections and
closed dependency memberships are unchanged. Where the source test lacks
a disk counterpart, the row is still planned.

| Family | First actual disk acceptance stimulus / expected result | Discriminating control |
| --- | --- | --- |
| W01 | Matching baseline/rules admits; D01 effective identity and current reads agree. | Changed unvisited secret, gameplay mask or rule rejects before construct/tick. |
| W02 | Menu/capture/thumbnail with active morph; no extra owner advance, draw, exploration or RNG. | Compare no-save control and deliberately altered observation; morph must not complete from writing. |
| W03 | Completed tick with remainder and ordered pending taps; next accepted input applied exactly once, same clock/deadline. | Zero and multi-tick host calls separate; focus loss vs menu, incoming elapsed time not loading time; wide-clock boundary from I6. |
| W04 | Uncollected and tombstoned placed pickup, live drop, hostage and protection deadline; same legal pickup and credit. | Reuse slot, collected item cannot recur, equality and one raw unit past expiry. |
| W05 | Pending flare/primary/secondary deadline, alternating ports/plane and active Fusion; first blocked/eligible shot, fee/cue/charge preserved. | Changed outgoing weapon history, rejected cooldown consumes no resources or draws; blocked muzzle accepted phase as rule specifies. |
| W06 | Ordered free slots, collision tie candidates, generation and marked-dead sweep; next real allocation/dispatch matches. | Same set with reverse order, stale-generation reference, full pool and invalid conflict. |
| W07 | Pending versus consumed drop/debris/expiry/attachment, active explosion; exactly-once release and real next quota. | Already committed release, quota at full, derive live debris incl pending; no duplicate sound or award. |
| W08 | Homing initial goal vs lock, Proximity strict age/owner, Smart/Mega split, flare/impact shared slot. | Stale ID, exact threshold and one unit past, last free slot, blocked/no-draw, repeated restore. |
| W09 | Ordinary moving door before/after reversal, paired passage, active blast/eclip, stuck flare; compare actual ordered transition with next crossing. | Obstruction and linked-side/invalid target separately qualified; display-only equality not sufficient. |
| W10 | Ordinary reactor countdown and actual settlement where admitted; separate boss vs physical reactor, past/current ledger, death/respawn only as future event. | Unsupported terminal phase reject without commit; wrong entry score, doubled award, missing profile, cancelled score commit. |
| W11 | Active robot route/cursor and joint state, awareness, cloak memory and first reached guard. | Invalid cursor/rule, empty path, independent replan; first consumer sees no outgoing owner state. |
| W12 | Shot before first new render uses correct prior ordered candidates and full drawn set; automap survey separate. | Same set different order, thumbnail would publish different data, full-map display does not explore. Actual draw schedule tracked. |
| W13 | Live boss gate refusal/success, cooldown/retry, cloak/hit/jump; upcoming death and countdown only in admitted phase. | Insufficient capacity/overlap, changed clock/rule; reject unsupported terminal state, no replayed cue. |
| W14 | Pending creation/morph and cap full; restore phase, quota and identities; actual next admission or release. | Save must not finish morph; full quota, invalid owner, freeing slot, repeated restore. |
| W15 | Each native stream's exact state and actual next draw/consumer, palette/tint coupling; I6 random and cooldown flare. | Same seed different draw history; independent streams, rejected shot consumes no draw; wrong state changes next legal result. |

D08 needs a later-mine case even if a small synthetic roundtrip passes.
Use existing later-mine in-memory settlement, campaign and profile
comparisons and R1/R2/H/T/R3 as independent historical semantic anchors.
No claim of retail-to-native frame parity; a fixed native logical rule can
deliberately differ from DOS (I5/I6). No feature is admitted merely
because its family appears here.

## 5. Independent editor and cost gates

Use the already documented [tick 61 Full Map example](https://github.com/ixylon88/Descent-Win64/blob/f5be91e9302cc7b711e10be7facfbd93a47e1446/docs/savegames.md#independent-editor-check):
mine-entry flags 1024 remain, current flags 1024 → 1536 (mask 512),
energy 49152 raw, selected primary 2, next plane horizontal, two live
Plasma bolts unchanged; survey and pending/consumed cue independent.
Read/write the actual versioned archive independently, then compare
60 subsequent ticks of the unchanged gameplay projection (the intended
map flag difference excepted) and next actual shot. This is currently
an in-memory example, not existing editor support for native files.

The reason to use logical deltas is efficient and reliable storage
without shipping raw mutable runtime memory or unchanged resources.
Evaluate three fixtures: untouched mine, sparse changed mine, dense
late mine. Report uncompressed logical bytes, archive bytes, distinct
changes/tombstones/new IDs, retained ordering/owner state, peak
validation/construction memory and read/write/activation elapsed time
with versions and test sizes. Show unchanged baseline state omitted
rather than compressed as a full dump. Compare against a separately
measured full logical snapshot with same semantics, not an arbitrary
memory blob. No predetermined compression ratio, time budget or
platform guarantee is imposed; after measurement choose and document
a cost ceiling appropriate to supported machines. Never drop a value
read by a future consumer to meet a size target.

Keep the two projects' actual readers, validators, fixtures and
comparators independent (Win64 AGENTS.md). Shared prose, expected
semantic values and authorized inputs are appropriate; sharing a codec
or implementation would hide common bugs. The initial Win64 acceptance
does not depend on DOS 1.5a release or changes to DGSS. Later schema/rule
migration, DOS import, custom missions, unsupported phases and network
remain separate. No new tests of actual disk or game execution were
performed in developing this catalog.
