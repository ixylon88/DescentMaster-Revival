# D1 bounded visibility observation records, version 1

[Research PR #288](https://github.com/ixylon88/DescentMaster-Revival/pull/288)
continues the [restored visibility context](D1_RESTORED_VISIBILITY_CONTEXT.md)
and [FVI visibility contract](D1_AI_FVI_VISIBILITY_CONTRACT.md).
This is a read-only diagnostic interchange proposal for supplied observations,
not a new DGSS format, native Win64 save schema, replay engine, ray tracer,
or production write rule. It supplements Win64
[#97](https://github.com/ixylon88/Descent-Win64/issues/97) (differential flight),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141) (timing),
[#177](https://github.com/ixylon88/Descent-Win64/issues/177) (native differential saves)
and [#178](https://github.com/ixylon88/Descent-Win64/issues/178) (FVI audit).
No actual engine hook, DOS capture or cross-engine comparison is delivered here.

## 1. Observation context and schedule alignment

A trace is a strict UTF-8 JSON object with the following fields:

| Field | Meaning |
| --- | --- |
| schema | Integer 1, independent of any game or save revision |
| case | Externally assigned comparison case |
| alignment | Explicit observation plan/anchor namespace |
| profile | Comparable simulation/arithmetic rules profile |
| resources_sha256 | Lowercase 64-hex digest supplied by the observer of a matched resource manifest (mission, level bytes, gameplay resources) |
| implementation | Source/build/observer label; may differ across compared traces |
| events | Ordered observation records, at most 512 |

The first four comparison-context values (case, alignment, profile,
resources_sha256) must agree; differing implementations are permitted.
An incompatible context gives **incomparable**, not a gameplay divergence.
The digest and alignment are supplied evidence, not proof by this tool
that resources or scenarios really match. Establish them independently
before comparison; do not identify a repacked archive with altered gameplay
data solely by filename. The synthetic example uses an invented digest
and labels, not the hash of an actual level.

The key of a record is (tick, anchor). Tick is an externally aligned
nonnegative logical simulation tick, not wall time, GameTime, or the
render counter. An anchor is a unique externally planned ID for a
specific call/guard observation at that tick, not an array index or
automatic alignment by call ordinal. Plan anchors before capturing,
including repeated calls, and do not silently relabel missing or extra
calls. An absent key is unknown history. It is not proof the call was
skipped. Compare order of supplied records at a tick only if the
key sets match; this is observation order, not a reconstruction of
execution order for skipped or unknown calls.

For replay, compare uninterrupted and restored runs on the same input and
logical-tick plan; preserve raw GameTime/FrameTime/FrameCount separately.
A changed render/cache schedule is evidence, not grounds for assuming
that two actual calls were aligned. If a call site differs at an aligned
anchor, report the site mismatch and do not compare its call payload.

## 2. Record and evidence fields

Keys are fixed; use JSON null for an unavailable observation. All raw
integers are exact signed 32-bit values, not normalized floats or inferred
wall-clock seconds. A vector is three raw signed integers. Identifiers are
bounded ASCII labels (alphanumeric plus dot, underscore, colon and hyphen;
the literal unknown is reserved). Tick is nonnegative. The validator
rejects malformed schemas, duplicate JSON keys or anchors, booleans as
raw integers, out-of-range integers, and invalid enum/shape combinations.
Input is capped at 1 MiB per file, 512 events, 256 visit observations
per call. These are diagnostic tool bounds, not engine limits.

| Event field | Meaning |
| --- | --- |
| anchor, tick, site | Plan key and actual site: ai-sight, homing-acquire, homing-retain, other-visibility |
| reach | reached, skipped, unknown |
| guard | Required supplied guard label for skipped; otherwise null |
| clock | game_time, frame_time, frame_count independently observed or null |
| source, candidate | Current object reference observations; null if unavailable |
| query | p0, p1, start_segment, radius, flags; each raw value or null |
| visits | Ordered observed first/retry segment/side events and coverage, or null |
| result | Raw return fields with independently captured origin, or null |
| ai_label | Actual 0/1/2 label for an AI sight call, or null |

For skipped or unknown reach, the call-specific fields must be null; clock
may be known. An explicit skipped guard differs from an unknown reach,
and reached vs skipped is a definite schedule discrepancy.
Missing does not mean skipped, and two missing records do not mean equal.

### Object references

Each non-null reference observation has slot, signature, logical_id, type,
status. The first, second and fourth are raw captured integers or null;
logical_id is an externally assigned current-object identity only for
live/pending status, or null. Status is live, pending, vacant, invalid,
no-reference or unknown. The checker does not dereference an engine array.
A supplied vacant/invalid/pending status is separately surfaced as a
reference finding, even if the other trace lacks that anchor.
Pending is not by itself invalid, and reference findings are not save
validation failures. A no-reference sentinel may be a valid absence.
Unknown historical identity is not invalid current identity.

Raw slot and signature equality across original/restored runs does not
prove logical continuity (and raw values can differ for an explicitly
aligned logical object). Compare the externally supplied logical_id as
a separate label. The observer remains responsible for establishing
that mapping and current eligibility. A missing logical ID remains
unknown; do not infer it from the slot.

### Ordered visit evidence and result lineage

A non-null visits object has coverage (complete or prefix) and entries.
Each entry records pass (first/retry/unknown), segment, directional side,
mask and gate (pass/block/not-evaluated/unknown). Segment, side and mask
can be null; a present side is 0 through 5. This is the sequence of
supplied observations of the declared capture points, not necessarily
the FVI final segment-list return or a complete swept geometric path.
The observer must define where visits are captured in the alignment plan.
Complete means the observation sequence is certified complete at those
capture points; a prefix certifies only its start. Identical prefix tails
remain unknown. A different shared entry is definite raw evidence;
if a certified complete sequence is shorter, length differs. A shorter
prefix cannot establish a different length.

Result is an observation of each of the following fields:
hit_type (none/wall/object/bad-p0), hit_object, hit_segment, hit_side,
side_segment, point, normal. Each is a cell with value (raw value or null)
and origin (first, retry, live, unknown). An absent value must have unknown
origin; a known raw return value can still have unknown origin. Do not
derive origin from hit_type, infer all result fields came from the
winning candidate, or silently normalize inactive fields. The comparison
is of raw observations, including possible stale/inactive values, not a
claim that every field is semantically consumed. The consumer's actual
AI label is separate. A real observer should capture which fields were
consumed and why in a future schema extension if needed; v1 does not
infer this.

These decisions follow the source contract at historical revision
[f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1):
[AI.C 1010–1035](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1010-L1035),
[FVI.C 895–1001](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L895-L1001),
[FVI.C 1055–1208](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1055-L1208),
[LASER.C 458–483](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L458-L483).
Robot sight and homing do not have identical query policies;
raw flags, effective radius, current endpoint and result provenance
must be observed rather than assumed.

## 3. Comparison lattice

For a matching context and aligned observations, every supplied field
comparison yields equal-known, different-known, or unknown. A known raw
difference is never erased by unrelated unknown fields. Overall:

| Status | Predicate |
| --- | --- |
| incomparable | comparison context differs |
| different | at least one known observation differs |
| incomplete | none differs, but at least one observation is unavailable or unaligned |
| observed-equal | all compared fields known and equal for the supplied nonempty observations |

The report lists paths of different, unknown and same observations plus
reference findings. The sum of per-field labels is not a probability.
Even observed-equal means equality within the given capture scope,
not gameplay equivalence, correct game semantics, absence of bugs, or
an authorization to mutate a save. Missing non-applicable fields may
conservatively yield incomplete; no-claim is preferable to false equality.
A single known raw difference may reflect an intentional profile difference
not covered by the caller's profile label, normalization policy or inactive
field differences; investigate its semantic relevance separately.

A toy example: a known side mask changes from 6 to 2 before an AI query.
If the result origin is missing, the comparison still reports the mask
difference, but origin remains unknown. Two equal returned points with
different first/retry origins are also distinguishable. A missing call
record with the other call reached is incomplete, not proven skipped.
Actual trigger/geometry reachability is outside the checker.

## 4. Reproduction and limits

Python 3.12.16; no dependencies beyond the standard library:

```sh
python3 modern/tools/verify_d1_visibility_observations.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --example > example.json
python3 modern/tools/verify_d1_visibility_observations.py --compare example.json example.json
```

Local: 49 synthetic comparison/schema controls passed; the generated
invented JSON also passed the real file-reader/compare CLI
(observed-equal). The command gives 0 on a valid report (including a
difference or incomparable state), 2 on invalid input. Inspect status,
not just exit code. This is a local comparator, not a runtime tracer.
No protected data, no actual engine replay, save edits, production C89
integration or original/port reproduction. New instrumentation should be
separately reviewed, read-only and opt-in.

## 5. Retrospective backlog reconciliation

Both existing German research volumes were reviewed for explicit
historical defect, bounds and compatibility findings, with targeted
source rechecks and issue bodies/comments. At the review start the DOS
repository contained 39 bug-labelled non-PR issues: 36 #9–44 plus
#4, #5, #7. The current Win64 issues/PRs snapshot had 182 entries
(47 non-PR). Checked individual cross-links in the DOS bodies and
Win64 #150/#156/#175/#176/#178/#182 bodies and comments. #5 is already
fixed in DOS patch15a and has a linked Win64 correction/verification
(#114/#96). #7 is provisional and already linked from and to #178.
#4 is provisional, with its previously missing port audit now linked.

This is a retrospective of documented findings, not an exhaustive audit
of every original source file or actual Win64 implementation. Newly
tracked source findings below are independent of prior #287 defects.

| ID / old research | Source-qualified issue | DOS | Win64 |
| --- | --- | --- | --- |
| EXP-01 / #173 | Ownerless radial wall effect reaches robot-parent filter without qualified parent. Old report also documented static Registered-DOS binary evidence; no original runtime outcome. [FIREBALL.C 152–195](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L152-L195), [1259–1274](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1259-L1274). | [#45](https://github.com/ixylon88/Descent/issues/45) | [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| EXP-02 / #168 | Negative radial weapon lifetime can dispatch in controller, return, then dispatch in outer updater before cleanup guard. [LASER.C 911–920](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L920), [OBJECT.C 1917–1996](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1917-L1996), [FIREBALL.C 274–303](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L274-L303). | [#48](https://github.com/ixylon88/Descent/issues/48) | [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| EXP-03 / #167 | Disappearance effect uses lifetime <= 0, generic retirement uses < 0; exact zero followed by negative time can request the effect again if retained. [POWERUP.C 194–216](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/POWERUP.C#L194-L216), [OBJECT.C 1917–1996](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1917-L1996). | [#47](https://github.com/ixylon88/Descent/issues/47) | [#183](https://github.com/ixylon88/Descent-Win64/issues/183) |
| DW-05 / #126 | Active-door admission does not enforce required capacity/reserve before append; independent of wrong timer destination and iteration. [WALL.H 108](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.H#L108), [WALL.C 462–466](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L462-L466), [561–565](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L561-L565), [619–635](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L619-L635). | [#46](https://github.com/ixylon88/Descent/issues/46) | [#182](https://github.com/ixylon88/Descent-Win64/issues/182) |

The old #167 and #168 observations are now explicitly source-level
duplicate-request bugs: event requests and actual successfully created
effects are different. EXP-02 is a same-update dual-dispatch error;
EXP-03 is across-update equality boundary behavior, conditional on
retention and a later positive update. No game timing incidence,
actual duplicate explosion or crash measured here. DW-05 does not
establish that a retail level reaches capacity; the failed invariant is
source-level. Each DOS issue has bug label and separate patch15a fix
criteria. No edits to historical/dev behavior.

Additional audit-only items were routed without falsely classifying
them as confirmed retail bugs:

| Research | Item | Follow-up |
| --- | --- | --- |
| #160–161 | Duplicate sound-map PIG serialization; second-copy precedence and layout compatibility. DOS #4 remains provisional. | [Win64 #184](https://github.com/ixylon88/Descent-Win64/issues/184), [DOS #4](https://github.com/ixylon88/Descent/issues/4) |
| #152–155 | Morph source initialization; LOD override initialized length vs capacity (no growing texture counts in inspected registered resource chains). | [#184](https://github.com/ixylon88/Descent-Win64/issues/184), related #176 |
| #165 | Egg initial radius comes from a different selector than visible child model; already preserved by Win64 #103. Intent/correction separate. | [#184](https://github.com/ixylon88/Descent-Win64/issues/184) |
| #167–169, #177, #179–180 | Nonweapon expiry overlaps weapon metadata; Smart ancestry and delayed target slot references; unproved ordinary reachability of wrong identity/termination. | [#183](https://github.com/ixylon88/Descent-Win64/issues/183), [#138](https://github.com/ixylon88/Descent-Win64/issues/138) |
| #172–173 | Axis-dependent rotation attenuation, omitted wall-effect history at save; separate compatibility/state question. | [#183](https://github.com/ixylon88/Descent-Win64/issues/183), #177 |
| #180, #254 | Homing reacquisition result local rather than persisted track_goal, last-hit slot semantics. | [#141](https://github.com/ixylon88/Descent-Win64/issues/141), #138 |

Earlier FPS/phase behavior, comment discrepancies (#8), numerical holds
and conditional FVI list bound (#7) are not fresh bugs by default.
D2 bomb-counter bug is already Win64 [#67](https://github.com/ixylon88/Descent-Win64/issues/67),
not a D1 patch15a issue. No new confirmed port fault or actual port audit
execution is claimed. Preserve independently supported behaviors until
separate compatibility decisions are made.

Rechecked targeted historical source anchors from seven exact detached
source blobs; run:

```sh
python3 modern/tools/verify_d1_retrospective_findings.py --source-files SOURCE_FILES
```

Full checkout mode --source checks the pinned revision but was not run
in this PR. Local: 7 blobs, 64 ordered anchors, 14 abstract checks.
Independent historical binary evidence belongs to prior #167/#168/#173
reports and was not rerun. No simulation of original game or private data.
