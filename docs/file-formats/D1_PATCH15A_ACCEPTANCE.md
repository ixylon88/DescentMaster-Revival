# DOS 1.5a: release and individual patch acceptance

**Proposed acceptance plan, 1 January 2027, after research #366.**
[Release tracker (DOS #129)](https://github.com/ixylon88/Descent/issues/129).
This derives tests from the [R/I completion matrix](D1_RUNTIME_COMPLETION_MATRIX.md),
not a patch implementation or a release authorization. No new DOS run,
source change or defect is established here.

## 1. Three comparison targets, not one

| Target | Pinned input | Role |
| --- | --- | --- |
| Historical | [f6fb1c30a067](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1) | Source evidence; original bytes unchanged |
| Reference | [dc623d634c5f](https://github.com/ixylon88/Descent/tree/dc623d634c5f53f3d0a6b959f19ba69cf97fa3ac) | Reproducible 1.5, compatibility-only toolchain adaptations |
| Existing patch series | [eb75e1ff01e6](https://github.com/ixylon88/Descent/tree/eb75e1ff01e6b3b7f266c096edd20606cd6fbbe9) | Candidate base; version label and grate repair already included |

Follow the pinned [DOS development workflow](https://github.com/ixylon88/Descent/blob/eb75e1ff01e6b3b7f266c096edd20606cd6fbbe9/docs/development.md#patch-workflow):
fresh short-lived branch from current patch15a, named patch under patches/,
registered order and digest in build_dos.py / SOURCE.json, patch README
row, separate PR against patch15a. Do not edit the uppercase historical
engine tree or generated build directory as the permanent fix.
Open PR [DOS #8](https://github.com/ixylon88/Descent/pull/8) is
comment-only and independent; re-read the branch before creating any fix.

Run the pinned reference A, current series B and B plus one proposed
fix C with the **same qualified input**. For a reached defective predicate
f, A must expose the expected historical failure or qualify it by
source/target evidence; B establishes current behavior, C satisfies the
corrected oracle. For an unaffected control u, compare B and C:
same observable results at aligned reached sites. A and B can already
differ (grate fix); retail executable R is a fourth, immutable external
reference when available. Model tests, actual DOS-target harnesses,
I0 instrumented source-built observations and retail external runs
are separate evidence tiers. Do not deliberately execute an invalid
array access to prove a source-level defect.

## 2. Individual patch acceptance

All rows below are **planned**. A fixed issue requires the candidate's
own regression, not a passed historical archive review. Q = 65536
raw units for one second where a Q16.16 clock is used. Each row has
an independent oracle and unaffected controls; use issue detail for
exact source and target predicates.

| Case | Issue / historical anchor | Defect trial and corrected oracle | Unaffected / rejection controls |
| --- | --- | --- | --- |
| P01 | [DOS #127](https://github.com/ixylon88/Descent/issues/127), I1-C | Serialize empty, 1, 18 and 19-byte valid title (20-byte field including NUL), after differing prefill/history. Meaningful bytes and terminator identical; unused suffix all zero; DGSS field offsets [8,28) and following thumbnail/payload unchanged. | Read pre-existing valid DGSS with arbitrary post-NUL bytes without auto-rewrite; bound overlength input under explicit old UI policy; normal and supported legacy branches separate. No claim of private-data disclosure. |
| P02 | [DOS #44](https://github.com/ixylon88/Descent/issues/44), I4/I6 door | Ordinary automatic door at final opening frame: on entering WAITING reset **that active record** to zero; test 5Q-1, 5Q and first greater reached unit under documented original strict guard; actual WAITING duration depends only on wait advances, not opening. | Variable FrameTime, two unrelated active records with distinct timers, reverse, manual/nonautomatic, stable and active reload; linked/blocked cases separately qualified. No per-frame reset of closing time or change to traversal. |
| P03 | [DOS #65](https://github.com/ixylon88/Descent/issues/65), I6 mixed | Restore 0, 2 and 15 occupied debris incl pending deletion. Recount live/pending occupied records once after successful restore; drain groups 8/4/2/1 from 15 → 7 → 3 → 1 → 0. Test actual admission at configured cap-1/cap and refill after a deletion, repeated cold and warm restore. Counter equals counted occupancy, nonnegative; not a new cap. | Failed candidate/read must not publish count; untouched other object types, same deletion order, no new record from recount. Old negative counter was I0 observation (retail endpoints only); no historical refill witnessed. |
| P04 | [DOS #70](https://github.com/ixylon88/Descent/issues/70), I6 mixed | Two eligible debris for deficit two; permutations DBFL/LFBD and protected-first PDFL from I6; test all four priority passes, protected delayed fireballs, late candidates, no eligible and insufficient capacity. Expected marks = min(requested deficit, distinct eligible records), chosen in existing class priority and within-class order, not shrinking scan prefix. | Already marked/live protected records, zero deficit, enough available slots, high index versus occupancy, retain deferred deletion and no double mark. Preserve ordering, not necessarily every historical erroneous survivor. |
| P05 | [DOS #35](https://github.com/ixylon88/Descent/issues/35), I5 movement | Analytic A=(0,0), B=(2,0), C=(6,4), effective r=5: line root 3 beyond length 2, no finite hit; I5 real bounded case is separate. Test exact feasible root before/at/after endpoint, effective radius, first candidate/actual caller; beyond endpoint never becomes start hit. | True initial overlap, inward exact contact (FVI-01 separately), tangent/ordinary valid hit, no broad-phase admission, object filters and retry. Preserve documented endpoint/tie policy, not change unrelated geometry. |
| P06 | [DOS #36](https://github.com/ixylon88/Descent/issues/36), I5 sight | Closer winner and farther rejected recursive wall, reverse order, equal-distance tie. All applicable fields of returned hit (point, distance, room, side, side-room, normal and typed object/list) come from the actual selected record; recheck independent squared distances and actual downstream consumer. | No wall/object fields inferred when invalid; preserve strict closest/tie and traversal, retry policy separate (#39). I5 exposed 18 mixed-wall returns but no sight difference; no assertion of historical contact damage. |
| P07 | [DOS #49](https://github.com/ixylon88/Descent/issues/49), I5 motion | Logical child lengths 0, 1, equal/less/greater than visited index; advancing copy index and destination remaining bound both hold. Copied prefix contains only available child entries; test zero capacity, exactly full, one spare, canaries/inactive poisoned tail; separately qualify returned path [15,24] vs exploration/wrapper append. | No unsafe historical overread executed (only omitted copy observed). Preserve unaffected NONE path, path order, final segment handling and consumer at real movement retry; no save layout change. |
| P08 | [DOS #128](https://github.com/ixylon88/Descent/issues/128), I3 motion | Same valid moving in-mine DGSS, cold menu and warm in-game restore; compare final admitted state before first positive dt. Velocity equals saved vector; exercise nonzero thrust, rotational velocity and rotational thrust when legal, raw components and first matched consumer; source-cleared components beyond measured velocity are untested historically. | Neutral input, stationary fixture, ordinary fresh game/new ship/respawn, supported between-level initialization keep reset semantics. Do not force historical unequal warm/cold frame times equal or change unrelated timers. |
| P09 | [DOS #29](https://github.com/ixylon88/Descent/issues/29), I6 clock/boss | For each reached absolute deadline and elapsed consumer establish declared clock domain, equality rule and legal range; coherent shifts near INT32_MAX, crossing and cold negative saved clock, each with normal-clock control. Weapon 2/40/2 and flare 1/2/1 witness the old fault; candidate reproduces lawful normal eligibility/energy, boss cloak/gate/jump/death and relative door/reactor/expiry decisions at equivalent logical elapsed times. Include deadline crossing earlier than GameTime, delayed update, repeated level/save/demo restore. | Defined arithmetic at every reached consumer, no blanket rejection of negative legacy time or silent narrowing. PIT, FrameTime, RealFrameTime and player counters remain separate. Choose and document representation/rebasing/legacy encoding **before** coding; preserve legal v7 or explicitly review format change. A one-consumer fix cannot close the global issue. Controlled placement is not a continuous 9 h soak or crash evidence. |
| P10 | [DOS #5](https://github.com/ixylon88/Descent/issues/5), existing grate fix | Retain documented level 21 controlled probe, two views and three positions: opaque post hides drone only at affected pose; openings show it; logical tracking and room assignment unchanged. | Initial and across-join reference PCX byte equality; no level-specific rule, no meaningful homing candidate reorder; no new fix needed merely to retain prior regression. |

Suggested initial fix sequence (not a release decision): P01 metadata,
then P02/P03 single-owner accounting, P04/P05/P06/P07 separately
bounded logic, P08 restore boundary, P09 broad clock contract after
inventory/compatibility work. P10 is cumulative. Data-loss and bounds
risks in the other tickets can supersede this sequence. Never bundle
P05/P06/P07 or multiple independent bugs into one fix just because
they share a source file.

## 3. Complete issue triage snapshot

The [issue inventory](D1_PATCH15A_ISSUE_INVENTORY.tsv) records all 121
issues carrying the bug label in the DOS repository at this cutoff
(120 open, one closed), with mutually exclusive routing groups.
It is an issue-index snapshot, **not** a count of confirmed retail
failures. Source-only, debug, possible historical format redundancy
and conditional legacy cases occur in this inventory. Each original
ticket remains the authority for its own details.

| Group | Count | Review focus before selecting scope |
| --- | ---: | --- |
| runtime-anchored | 9 | P01–P09 direct/qualified evidence, each fix separate |
| known-grate | 1 | P10 cumulative regression, #5 closed |
| investigation | 2 | #4 sound-map redundancy and #7 suspected visited-list limit: qualify, preserve formats, no automatic patch |
| other-target | 3 | #21 EDITOR, #30 debug alternate traversal not reached in NDEBUG, #67 debug assertions; correct only applicable target, no retail bug claim |
| network | 10 | #71–#80: network-only call/owner/route identity; NETWORK compiled but normal reference uses -nonetwork; test actual supported target or record defer/scope. Do not imply full historical network functionality (missing original low-level sources). |
| ai-clock | 22 | Path and goal admission, owner, behavior vs mode, probability/arithmetic, factory counts and boss destination; exact boundaries/negative sentinels, selected actual callers and unchanged ordinary routes. |
| query-world | 14 | Remaining nested FVI validity, doors/list, effect timing: isolate geometry and winner/phase, prove actual consumers or controlled target predicate. FVI-08/09 stock DOS contact remains open. |
| object-lifetime | 15 | Generation, attachment, free-list, deferred destruction, ownership and radius: stale slot vs new occupant, no-object sentinel, zero/full capacity and single release. |
| restore-world | 15 | RSP/RST/wall/trigger/reactor/morph: separate admission, old/new clock/rule/profile, paired/null/one-shot targets and effect ownership. #82/#94 conditional format paths require explicit support/reject rather than ordinary retail claims. |
| weapon-feedback | 15 | Cooldowns, phase, dispatch, warning/HUD, audio, score/invulnerability and offspring: exactly-once events, true reached guards, unchanged default rule and presentation. |
| campaign-score | 8 | #111–#118: signed/unsigned bounds, life/score/count/clock, invalid score table and failure reporting; no silent wrap, correct normal ledger and file identity. |
| file-safety | 7 | #119–#125: independent save, pilot, migration and configuration failure contracts below. |

Before release, decide for **each** ticket: Accepted fix with its PR and
target tests; deferred with reason and trigger; different target; investigation
with missing evidence; or deliberate compatibility choice. Retain the current
status in GitHub until its own acceptance is satisfied. The snapshot is not
a milestone assigning all 120 open issues to the first 1.5a release.
Prioritize data loss, out-of-bounds/lifetime and correctness risks over
presentation-only behavior; defer a selected high-risk item only with
explicit documented rationale. No blanket fix promise.

## Failure contracts outside the nine runtime witnesses

| Case | Issue(s) | Decisive positive / fault trial |
| --- | --- | --- |
| F01 | [#119](https://github.com/ixylon88/Descent/issues/119) | Valid occupied slot; fail open, short write, flush/close, stage validation and replacement. Prior valid bytes remain recoverable, report failure, clock resumes; successful replacement rereads complete candidate. |
| F02 | [#120](https://github.com/ixylon88/Descent/issues/120) | Valid header/mission but deterministic late read failure; reject before live/session/profile publication, no resumed tick; then valid retry. RST-09 transient zero field alone is not an observed consumer failure. |
| F03 | [#121](https://github.com/ixylon88/Descent/issues/121), [#124](https://github.com/ixylon88/Descent/issues/124), [#125](https://github.com/ixylon88/Descent/issues/125) | Pilot and config separately stage/reread/replace with every output and close failure, status per file. One success never erases other failure; no cross-file atomicity assumption. |
| F04 | [#122](https://github.com/ixylon88/Descent/issues/122), [#123](https://github.com/ixylon88/Descent/issues/123) | v4 multi-slot embedded migration with conflict, partial conversion, retry; never destroy only copy. EOF with errno=0, I/O error, complete read distinct. No partial profile publication. |
| F05 | [#115](https://github.com/ixylon88/Descent/issues/115)–[#117](https://github.com/ixylon88/Descent/issues/117) | Valid/malformed table, missing/new, write/close/delete failures and explicit confirmation; prior valid table retained, no silent fallback to writable empty state. Recheck R3 cancellation/commit. |

Use disposable synthetic files and controlled fault injection, never
a user's profile. DOS filesystem operations cannot be assumed atomic or
power-loss durable; document tested replacement/recovery window, backups
and results of interruption tests if such a guarantee is advertised.
A success status requires the stated persistence contract, not just
a successful open. Read compatibility must be proved using prior supported
valid data without implicit rewrite; unknown/unsupported formats remain
separate. These are source findings, not new retail file failure evidence.

## 4. Cumulative release decision

- G1 **Provenance**: verify source/patch order/toolchain flags and digests,
  independent fresh reference and cumulative build directories; exact
  generated source and package manifest. Match binary hashes under
  controlled inputs where reproducibility is promised; otherwise record
  unresolved difference, never silently label independent builds identical.
- G2 **Scope**: review entire bug inventory; every selected patch links
  failing/qualified predicate, candidate result, unaffected controls, file
  and rule compatibility, and residual target limitations. No issue closed
  on research evidence alone.
- G3 **Target**: run existing data-free packed ABI, startup, graphics and
  synthetic harness checks, then selected actual DOS/Retail-derived
  private tests on matching resources. Record exact execution target,
  emulator/cycles and raw clock/step provenance. No Actions dispatch
  required; use local WSL2 where available.
- G4 **Accumulation**: retest all accepted earlier patches, P10 grate,
  normal flight, active save/restore, death/respawn, door/trigger,
  campaign settlement, independent profile files. If a repair intentionally
  changes an outcome, document its rule and scope rather than expecting
  universal reference equality.
- G5 **Release**: explicit remaining issue decisions, reproducible artifact
  identity and release notes; verify prior build/backup recovery and supported
  legacy save behavior. No commercial assets or private traces in distribution
  or repository. If a required gate is blocked (e.g. unavailable DOS target),
  the proposed fix or release is not accepted yet.

This plan does not require waiting for a Win64 disk format or repeat
all 735 archived captures. Use selected source/target fixtures first and
request only the retail experiments necessary to settle a concrete claim.
