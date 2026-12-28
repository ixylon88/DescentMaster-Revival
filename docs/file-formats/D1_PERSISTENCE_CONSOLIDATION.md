# D1 persistence consolidation: owners, validity and continuation

This research consolidates the earlier independent studies through PR #311.
It is an **inventory of semantic state groups**, not a new binary or JSON
schema, implementation order for a production serializer, byte-level
admission rule, or exhaustive proof about all engine globals. The first
machine-checked index is the [persistence matrix](D1_PERSISTENCE_MATRIX.md);
the [TSV](D1_PERSISTENCE_MATRIX.tsv) is its reviewed source. The original
technical documents retain authority for exact ranges, predicates and
source findings.

## Evidence pins and scope

- Historical Registered DOS 1.5: [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
  Regular single-player, in-level DGSS v7 writer. The historical between-level
  reader and optional multiplayer branches are distinct; they are not new
  admitted save boundaries.
- Previous research: [DescentMaster-Revival dev at b4700911a2d154984ca1e8971a8c1790c9037f63](https://github.com/ixylon88/DescentMaster-Revival/tree/b4700911a2d154984ca1e8971a8c1790c9037f63).
- Win64: [dev at 10e32b25afccf04f0cf88a85c9c6053f11809013](https://github.com/ixylon88/Descent-Win64/tree/10e32b25afccf04f0cf88a85c9c6053f11809013),
  particularly the evolved [savegame inventory](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/docs/savegames.md)
  and its [initial version](https://github.com/ixylon88/Descent-Win64/blob/ea8851c5017eb2a060605445e12e2b98d4f0ce8d/docs/savegames.md).
  The plan remains [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177);
  timing/observations [#141](https://github.com/ixylon88/Descent-Win64/issues/141);
  historical runtime work [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
  Declared port owners and the current inventory are evidence of design
  responsibilities, not completed capture/restore.

The [evidence manifest](D1_PERSISTENCE_EVIDENCE.json) records the exact
Git blob IDs for 54 inputs (including both Win64 inventory revisions,
current owner declarations, previous detail references and the two
historical writer files). The new synthesis creates no further
independent DOS source bug. Existing bug and audit issues are not
closed, merged, or reclassified by the inventory.

## 1. Separate four questions

For each semantic group, ask:

1. **Identity/ownership and validity:** what owns it, when does it have a
   meaning, and which reference domain is used? A dormant union, free slot,
   sentinel, absent target and valid zero are different cases.
2. **Historical encoding:** does a v7 record actually contain it?
3. **Historical restore:** is it loaded unchanged, normalized, rebuilt
   from the base, ignored or inherited from the outgoing session?
4. **Proposed continuation:** can a future Win64 delta rely on the base,
   retain the state, derive it with evidence, omit external state, or
   reject/open a policy question?

Historical state is not a minimal sufficient statistic for the future.
A raw field may be overwritten, and a field absent in v7 may be causal.
For instance, stored object links are overwritten while path allocation
history and last draw observations are omitted. An equivalent restore
must preserve actual future decisions, not simply agree on visible poses
or file bytes.

### Encoding and restore classes

| Encoding | Meaning |
| --- | --- |
| HEADER | Historical file envelope/preview metadata. |
| RAW | Written directly or as a member of a packed record; not necessarily live. |
| MIXED | Group includes more than one historical representation or implicit state. |
| BASE | Acquired through verified level/resources, not a mutable snapshot record. |
| ABSENT | No direct saved representation for this semantic group. |

| Restore | Meaning |
| --- | --- |
| READ | Metadata parsed, no gameplay-continuation claim. |
| OVERLAY | Stored data applied to the constructed base; per-member qualifications still apply. |
| NORMALIZE | Replaced, reset or otherwise transformed by save/restore. |
| CONSTRUCT | Derived/initialized during level construction. |
| REBUILD | Reconstructed from other state after/around overlay; may not preserve history. |
| AMBIENT | Not restored; outgoing process state or prior producer can matter. |
| MIXED | Multiple restore behaviors/conditional consumers; examine detail reference. |
| IGNORE | Inactive/scratch/external for this purpose; not a file rejection rule. |
| NA | No corresponding admitted historical case. |

The two axes are deliberately independent. For instance, raw object
links fall under REBUILD, and an absent path frontier under NORMALIZE.
Neither means those bytes are necessarily corrupt.

### Proposed policies (not approved implementation)

| Policy | Meaning |
| --- | --- |
| BASELINE | Require exact effective baseline and rule context. No mutable duplicate needed where identity is verified. |
| RETAIN | Candidate prerequisite for continuation; compare by logical identity against the base; unchanged values need not occupy delta records. |
| DERIVE | Candidate for omission only after deterministic reconstruction and next-tick equivalence are established. The tick-to-time formula is an arithmetic witness, not a whole-engine proof. |
| EXTERNAL | Separately validated envelope or non-logical host/diagnostic data, not in the continuation comparison. External side effects must not repeat. |
| GATE | Reject/explicitly defer unsupported transitions or mid-call capture; not an instruction to serialize a suspended C/C++ stack. |
| CHOICE | UI/feedback scope needs an explicit rule (preserve or neutralize); if any value feeds gameplay, account for it before omission. |

65 RETAIN rows do not imply 65 mandatory sections or a fixed number of
bytes. One row may contain several independent logical fields and policy
details; two rows may refer to a single historical byte range. The six
DERIVE rows are *candidates*, not six proven safe omissions.

## 2. Historical writer coverage and limits

The [normal writer](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L593-L768)
has 46 direct fwrite sites (both preview alternatives counted), plus the
[AI writer](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3792)
with 18. The primary ledger assigns each of these 64 sites exactly once.
A single raw-array write covers many logical fields; the additional
rows reference the appropriate semantics, not duplicate byte writes.
This is source-site coverage, not execution coverage; the loops, branch
alternatives, packed ABI, header variants and per-member layout remain
in the existing format reference. The older conversion writer and
between-level construction path are outside this direct-site count.

The [restore code](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L855-L1065)
constructs a level, overlays the stored values, reconstructs object
membership and signature/free bookkeeping, and rearms a subset of
weapon clocks. It reads difficulty/cheats after level construction;
the previous findings RST-01/02/03 remain independently tracked.
A future native restore need not repeat this ordering.

Crucial contrasts, not new bugs:

| Historical example | Consequence for the proposed delta | Existing tracking |
| --- | --- | --- |
| Stored slot/signature but reconstructed segment chain/free order | Identity, membership, allocation and evaluation order are separate | [#261](https://github.com/ixylon88/DescentMaster-Revival/pull/261), [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177) |
| Stored AI path spans/pool but omitted frontier/GC epoch | Rebuild path ownership only after subsequent allocations agree | [DOS #15](https://github.com/ixylon88/Descent/issues/15) |
| Stored debris records but reset count | Candidate derivation from occupied pending/live debris; verify limit | [DOS #65](https://github.com/ixylon88/Descent/issues/65) |
| Save finishes active morph, thumbnail invokes render | Capture must not mutate simulation or publish gameplay draw history | [#259](https://github.com/ixylon88/DescentMaster-Revival/pull/259), [#309](https://github.com/ixylon88/DescentMaster-Revival/pull/309) |
| Stored wall texture but no wall blast/eclip/attachment phase | Retain pending action and owner, not inferred time from picture | [#310](https://github.com/ixylon88/DescentMaster-Revival/pull/310) |
| Stored GameTime/energy but not flare phase, warning clocks or Fusion charge | Stable clocks/phase and pending versus completed actions are necessary | [#311](https://github.com/ixylon88/DescentMaster-Revival/pull/311), [DOS #98](https://github.com/ixylon88/Descent/issues/98), [#102](https://github.com/ixylon88/Descent/issues/102) |
| Raw local AI record but missing event queue and render history | Rebuild only with matching reached-phase evidence; represent already consumed vs pending separately | [#263](https://github.com/ixylon88/DescentMaster-Revival/pull/263), [#264](https://github.com/ixylon88/DescentMaster-Revival/pull/264) |

## 3. Logical baseline and equivalence

Let B be the verified initial level, effective resource identities and
rule version. Let X be the logical state at an admitted boundary. A
delta against B can be expressed conceptually as a map by stable
identity (not a raw-memory difference):

- absent operation on a baseline identity = unchanged;
- explicit removal = tombstone (object absent);
- changed value = an exact logical value including valid zero;
- new identity = addition, even if its type and slot match an old one.

A live stale reference to an old generation is not redirected to a new
occupant of the same slot. A dead owner might still carry attribution
rather than a currently dereferenceable object. Preserve the chosen
semantics of that reference domain. Lists whose order influences
dispatch, admission or ties are logical state, distinct from canonical
serialization order. An immutable input may be physically repacked:
the baseline is the effective loaded content and rules, with archive
hashes separately diagnostic.

For admitted X and identical subsequent resolved inputs I and required
external observations O, our candidate property is

```text
R_B(D_B(X)) ≡ X
for n = 0,1,... within the tested continuation:
    Obs(F_B^n(R_B(D_B(X)), I, O)) = Obs(F_B^n(X, I, O))
```

Here D and R are conceptual delta and restore operations, F the
simulation update and Obs the agreed observation projection. No
implementation is supplied. Include gameplay events, identity/lifetime,
ordering, raw clock domain, first random decisions and pending action
transitions. Exact trace equality is scoped to the same rules, resolved
inputs and actual observation schedule. A renderer-dependent
observation can be supplied as an input or made an explicit logical state
producer; do not silently assume pixel-independent equivalence.
The comparison should identify the **first** divergent decision, not
just the final position. Deliberate bug fixes or changed rules have a
separate compatibility policy.

### Proposed restoration stages

The matrix's dependency edges are between groups, not between live
game objects. Cycles among live references are allowed only after the
owner directory exists and the specific invariants admit them.
Dependencies on equal-stage groups must be resolved first.

0. Validate envelope/phase, mission, effective baseline, rule identity
   and supported policy; no live side effects.
1. Construct candidate owners and set scalar/global values, including
   clocks, flags, random stream states and raw logical values.
2. Register stable identities/occupancy and bind local resource/side
   references; do not infer a live owner from a reused index.
3. Link ordered collections, pending actions, cross-owner references
   and prior semantic observations. Validate owner and phase.
4. Rebuild only approved derived values from those restored owners.
   Recheck shape, identity and branch-specific prerequisites.
5. Apply explicit feedback/host policy separately: do not replay
   committed events, start observers empty; reconstruct only intended
   persistent emitters. Do not let preview capture change the gameplay
   observation or automap. Preserve live state and last good slot if
   any validation fails.

Only after independent candidate validation may the running session
be replaced and the next tick admitted. This is a dependency proposal,
not a serialization dependency graph or sequence of legacy API calls.

## 4. Win64 crosswalk (current source responsibilities, not completed restore)

| Matrix owners | Pinned current declarations / inventory |
| --- | --- |
| Context / Flight / Player | [progression](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_progression.h), [flight](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.h), [pickups](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_pickups.h) |
| Objects / Weapons | [laser and shared projectile/impact state](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_laser.h), [Fusion](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_fusion.h), [Homing](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_homing.h) |
| AI / Factory | [robot AI](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_robot_ai.h), [boss cycle and separate transient audio](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_robot_boss.h), [matcen](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_matcen.h) |
| World / Effects | [doors](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_doors.h), [triggers](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_triggers.h), [effects](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_effects.h) |
| Reactor / transitions | [reactor](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_reactor.h), [death](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_death.h), [endlevel](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_endlevel.h) |
| Observation / Feedback / Global | [Homing observation](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_homing.h), [automap](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/scene/automap.h), [random](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/d1_random.h), [evolved inventory](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/docs/savegames.md) |

In the current Win64 inventory, reports (e.g. previous impact totals,
factory/boss/exit diagnostics) and emitted sound queues are expressly
not logical continuation state. A pending simulation action which will
produce a future event is different from a diagnostic queue describing
one already executed. Independent RNG streams and retained draw
observations are required until a proven alternative is agreed. The
matrix includes DOS-specific source history and candidate port
responsibilities; there is no assertion of a one-to-one mapping for all
fields. A native Win64 not-yet-supported transition may be gated while
ordinary DOS-v7 reading remains unchanged.

## 5. Reproduction, witnesses and next step

Python 3 standard library only. From the repository root:

```sh
python3 modern/tools/verify_d1_persistence_matrix.py
# Regenerate readable matrix after intentional TSV changes:
python3 modern/tools/verify_d1_persistence_matrix.py --render
# Optional: exact source exports, outside repository, at group/path:
python3 modern/tools/verify_d1_persistence_matrix.py --evidence-root /path/to/exports
```

Export **the pinned revision** for each manifest entry, preserving exact
bytes; use group/path beneath the supplied root. The optional pass
checks every manifest blob using Git's blob hash construction and
enumerates the actual fwrite sites in the two historical files. No
download or private assets are needed for the default public CI
invocation. Source hashes are historical evidence identity, not a
requirement that later revisions of earlier documentation remain
unchanged. The default pass checks relative research links, exact
rendered output, unique row IDs, owner/witness coverage, writer site
assignment, policy/stage enums, prerequisites and absence of dependency
cycles, plus eleven invalid-catalog mutations. Python 3.12.16 used
locally; no third-party package.

The bounded logical models checked 28 baseline/tombstone combinations,
120 ordering permutations (96 change the equal-distance winner if
canonical record sorting replaces dispatch order), 3 admitted
pending/consumed cases, 6000 exact tick-to-time arithmetic identities
and 97 abstract RNG cases. The recurrence used is intentionally not an
engine RNG. These are illustrative counterexamples/checks; they test
neither native serialization nor the two engines.

All fifteen [witness families](D1_PERSISTENCE_MATRIX.md#deferred-witness-families)
remain open as engine continuation experiments. Existing source findings,
host-native synthetic tests and earlier user reloads retain their
narrower evidence tier. First next decision: turn the grouped inventory
into a bounded **admission and continuation test protocol**, with
per-group compare projections and dependency closure, including a
cold/warm legacy restore witness and a data-free in-memory native
candidate. Do not choose a full field schema, container encoding, or
implement a native serializer before the implementation owner/audit
and the actual in-memory boundary have been agreed. DOS issue #50
and research #301 remain the route for historical runtime evidence.
