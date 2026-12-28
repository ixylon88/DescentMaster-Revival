# D1 continuation research: admitted boundary and first differing anchor

Continuation of [the persistence consolidation](D1_PERSISTENCE_CONSOLIDATION.md)
(PR #312). The [projection and case index](D1_CONTINUATION_PROJECTIONS.md)
joins every one of the 86 semantic groups with a proposed observation
mode, required semantic projection and earliest discriminating consumer.
The 15 previous witness families now have controlled stimuli, candidate
anchors, positive/negative controls and transitive known prerequisites.
This is a research protocol and independent abstract comparator, **not**
a native save schema, a target observer, a restoration implementation,
a full C/C++ member inventory or an editor admission change.

## 1. Evidence and compatibility scope

- Historical Registered DOS 1.5:
  [f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1),
  separate from the reproducible reference build and possible patch15a
  behavior fixes. See the [historical witness](D1_DOS_AI_BOUNDARY_WITNESS.md)
  and local build issue [DOS #50](https://github.com/ixylon88/Descent/issues/50).
- DMR baseline [5d59e1747ac29515a568343b65ef875e923bd296](https://github.com/ixylon88/DescentMaster-Revival/tree/5d59e1747ac29515a568343b65ef875e923bd296).
- Win64 dev [10e32b25afccf04f0cf88a85c9c6053f11809013](https://github.com/ixylon88/Descent-Win64/tree/10e32b25afccf04f0cf88a85c9c6053f11809013):
  [current owner inventory](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/docs/savegames.md),
  [flight clock and control](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/docs/flight-physics.md),
  plan [#177](https://github.com/ixylon88/Descent-Win64/issues/177);
  [#141](https://github.com/ixylon88/Descent-Win64/issues/141) and
  [#178](https://github.com/ixylon88/Descent-Win64/issues/178) remain
  separate observation/timing/FVI work.
- [Evidence manifest](D1_CONTINUATION_EVIDENCE.json): exact Git blob IDs
  for 32 pinned documents, source files and previous tooling. Source
  pins identify inputs, not an actual runtime binary or case.
  Runtime evidence remains tracked in
  [DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).

The present step adds **no independent historical DOS source defect**
and asserts no current port bug. Previously identified save-through
normalization, outgoing-clock leaks and other separate issues stay
independent. Nothing has been executed in the actual game engines.

## 2. First choose an admitted boundary

### Native first probe (proposed)

The initial positive trial is ordinary, stable single-player flight
after a **completed simulation tick**: no active C/C++ call frame,
recursive FVI call, partially performed sweep, control-handler stack,
or uncommitted gameplay action. A logically pending action whose owner
and phase are explicit is not the same as a suspended function. Do not
admit unsupported death/briefing/escape, transition, or network states
by default. A supported countdown in ordinary flight can be a planned
case; a terminal transition is a different admission decision.

In the inspected Win64 implementation, [FlightSimulation::Advance
146–192](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L146-L192)
latches inputs, adds elapsed nanoseconds multiplied by 60, and may enter
the fixed-tick loop zero, one or several times. The exact integer clock
comes from an authoritative tick count
([TimeAt](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.h#L86-L111)).
The ordinary path commits at
[355–364](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L355-L364):
appearance and pickup completion, cloak synchronization, pending input
consumed, ramps retained, accumulator debited and tick incremented.
The early finish paths use the separate finish_tick closure and
return/suspend (e.g. [278–288](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L278-L288)).
They are not an ordinary admitted checkpoint.

An ordinary outer Advance return is not proof that exactly one tick
was processed. A commit inside a catch-up loop can still have whole
ticks owed in the accumulator. Do not select an arbitrary point
inside Advance as a save hook. Start with a deliberately selected
one-tick outer call ending at the normal commit and a documented
remaining accumulator, no transition. A future adapter must prove
the actual boundary and commit count. Hold the resolved logical input
and observation stimulus fixed for a single-tick continuation trial;
separately vary host frame grouping, remainder and pending input
admission to research scheduler equivalence. Do not infer fixed
phase simply from wall-clock nanoseconds.

[FlushControls and Suspend, 70–86](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L70-L86)
are different: the former clears ramps and buffered presses/drop count
while retaining elapsed remainder; Suspend additionally clears
remainder and calls subsystem suspension/feedback clearing. Compare
like menu interaction against like menu interaction; focus loss is
an independent trial, not an invisible operation. No host elapsed
loading time enters the next logical tick.

### Historical v7 boundary (distinct experiment)

The [DOS observation boundary](D1_SAVE_OBSERVATION_BOUNDARY.md) shows that
the ordinary save hotkey is in the input phase, **not** at a completed
tick. [GAME.C 3954–4050](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3954-L4050)
places prior render/time calculation before ReadControls and GameTime
advance/object pass afterward; secondary/flare/drop actions can precede
snapshot, primary fire follows object movement ([4114–4123](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4114-L4123)).
During the save, [STATE.C 623–710](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L623-L710)
can render a thumbnail and normalize morphs in the running table.
The restored GameTime is not a proof of matching frame count, input
phase, ordered candidate cache or future allocation history.
[STATE.C 948–970, 1032–1043](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L948-L1043)
reconstructs links, signatures/free bookkeeping and explicitly rearms
weapon clocks. These already documented distinctions are not new
faults found in this PR.

Consequently record actual phase, raw GameTime/FrameTime/FrameCount,
scheduler and caller reach. Compare a save-through run with its
control *at aligned reached sites*, then cold and warm restores
from identical saved bytes. If the restored call is not aligned
with the intended continuation, report not-comparable or incomplete;
do not re-label it as the first native completed tick. Do not convert
DOS frame count into a Win64 tick number by dividing elapsed time.

## 3. Separate capture interference from restore error

For each admitted case, prepare independently repeatable starting
conditions and externally planned checkpoint/call anchors. The
following lanes are distinct:

| Lane | Operation | Compared against |
| --- | --- | --- |
| A (control) | matched menu/action and resume, no capture | B: effect of capture |
| B (save-through) | capture once, continue the same instance | A at identical phase; C/D at independently aligned moments |
| C (cold) | isolated candidate from the immutable capture, no outgoing live history | B before resumed dispatch and subsequent decisions |
| D (warm) | same immutable capture and base, candidate constructed with a deliberately different outgoing history | C at same reached sites; B where aligned |

For the native goal capture must not mutate live semantic state,
publish gameplay observations, consume RNG or complete a pending
action. For DOS, A and B may already differ due to the documented
writer; C vs B is the separate restore question. A restore that
happens to cancel a capture mutation is not a correct capture.
The warm/cold test holds the actual saved-byte identity (or exact
logical candidate input for the prospective native test), effective
resource/rule identity and actual resumed inputs fixed; only the
chosen outgoing-history variable is deliberately varied. Record any
additional observed differences; no arbitrary manufactured ambient
state in a real engine. B/C/D do not share live mutable references.

A failed validation must preserve the live session, pilot and last
good slot; a negative admission case has **no resumed tick** and is
judged by rejection and non-mutation. This is different from a
successful admission with no firing/movement branch reached.

### Ordered, externally identified checkpoints

| Anchor | Compare |
| --- | --- |
| P0, before the matched interaction | Case/base/profile/starting state and actual phase |
| P1, after the interaction/capture | A vs B: semantic state, observations/RNG/pending actions, external state unchanged |
| R0, constructed candidate before activation | B capture projection vs C/D where defined; verify identity, ownership, rule, phase and dependent values |
| T0, before the actual selected step | Actual resolved controls, previous observations and scheduling state |
| D, within the selected step | Reached guards; ordered decisions and consumed events; actual pre/post raw clocks, reference validity and ordered stream draws |
| T1, normal completed step | Resulting semantic state, identities, pending/committed events and exact commit count |

P0/P1 in A/B and R0 in C/D are not all the same call site. The plan
specifies which equivalent semantic projection is aligned at a
checkpoint. Capture effects are evaluated before restore effects; a
later common result must not overwrite an earlier differing state.
Tag internal native decision anchors in a documented execution order,
not the restore-stage number from the persistence matrix. For repeated
events (e.g. object visits or draws), capture the **actual ordered list**
and identity/occurrence provenance, never align by the nth element
alone or sort it into equality. For engine-specific actual caller
details use the existing observation contracts.

For the initial Win64 ordinary-step probe, the following are candidate
anchor locations from the *current source*, not implemented hooks:

| Reached family | Source boundary |
| --- | --- |
| Previous draw warning, flare/secondary/drop and pre-clock input | [195–208](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L195-L208) |
| Clock/pickup prelude, effect and door update, trigger countdown | [236–255](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L236-L255) |
| Player movement/route and exit early path | [260–288](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L260-L288) |
| Robot updates, boss handoff, reactor, projectile and factory steps | [291–327](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L291-L327) |
| Drops/grab, primary update, death/appearance and ordinary commit | [329–362](https://github.com/ixylon88/Descent-Win64/blob/10e32b25afccf04f0cf88a85c9c6053f11809013/src/core/flight_simulation.cpp#L329-L362) |

Precise inner sites, raw scalar types, guards and identity mappings
require future implementation review; do not make a new physics/FVI
call to manufacture a missing observation.

## 4. Context, projection and known prerequisites

Independently establish before comparison:

- case ID, anchor plan/alignment and declared evidence tier;
- exact build/toolchain/observer identity and compatible rules;
- effective loaded level/mission/resource hashes and rule identities,
  actual saved byte identity where applicable (not a filename);
- actual clock domain, capture/admission phase and expected commit count;
- resolved input stimulus/sequence and observation policy/request
  schedule, including before-first-render and multiple-tick cases.

For a **same-engine continuation** comparison, use the same build and
profile, not just same nominal version. A separate observer-off/on
experiment compares agreed semantic projections under an explicitly
qualified adapter build pair; the abstract same-build comparator is
not that experiment. Cross-engine comparisons require separately
defined alignment and projection; raw DOS frame cadence and Win64
fixed ticks are not interchangeable. An incompatible context is
incomparable, not evidence of a gameplay difference.

Distinguish two observation modes. In an injected-observation trial,
the provided logical observation records are controlled inputs; match
their identity/order/epoch and hash by construction. In a real
producer trial match the requested render/observation stimulus,
**not the resulting candidate list or drawn membership**. Those are
outputs to compare. Forcing the latter equal would conceal the very
divergence under investigation. A change in the actual render/AI
schedule is evidence, not grounds for assuming alignment.

The [projection table](D1_CONTINUATION_PROJECTIONS.md) covers all 86
groups and 15 witness families. It annotates each group with one
dominant comparison mode (the full semantic projection can contain
several independent value types):

- CONTEXT: separately verified identity/profile, not a mutable guess.
- CONTROL: external/envelope/non-interference checks; do not compare
  irrelevant host handles or stale unused bytes.
- GATE: explicit admitted/rejected phase and preservation on failure.
- CHOICE: open policy; compare only under an explicitly selected
  profile or resolved exclusion with consumer proof. Unknown policy is
  not a successful continuation of the whole scope.
- VALUE / IDENTITY / CLOCK: exact typed logical fields and qualified
  identities; preserve raw clock domains and reference status.
- ORDERED / EVENT: order, phase, actual emissions and pending versus
  completed actions; do not replay completed work on restoration.
- DERIVED: compare rebuilt value at R0 *and its reached consumers* at
  D/T1 against uninterrupted state. Candidate omission is not yet a proof.

Per family take its matrix-assigned groups and the case-specific
additional roots (e.g. W02 also covers active morph). Add common
context, input/clock, admission, capture/observation and RNG controls,
then close transitively over matrix prerequisites. The two independent
closure computations give 28–43 known groups per family; identities
are listed in the generated view. The extra roots are explicitly
selected research cases, not changes to prior matrix policy.
This is a conservative **known dependency closure**, not a proof of
all causal dependencies or a requirement to serialize all closure
groups. A discovered additional consumer extends the roots/closure;
a not-yet-established dependency or active unresolved CHOICE keeps
the affected scope incomplete. A whole-state equivalence claim
cannot be made from one family.

Use exact integer/enum/tag equality, no silent float conversion or
tolerance. Separately compare sets as sets (e.g. full drawn membership)
and ordered lists as lists (e.g. bounded Homing candidates) with
defined identities and provenance. Raw slots/signatures are local
diagnostics; stable generation/semantic identity must be independently
mapped. Do not conflate an explicit no-reference sentinel, free,
pending removal, inactive union field, known zero and unknown.
Non-consuming inactive fields are not read for convenience. For
nested FVI evidence use [observation v1](D1_VISIBILITY_OBSERVATIONS.md),
[capture points](D1_VISIBILITY_CAPTURE_POINTS.md) and
[caller observer](D1_VISIBILITY_CALLER_OBSERVER.md); this protocol
does not replace those validators or add a new interchange format.

## 5. Comparison result and first divergence

At an externally aligned anchor, record reach as reached, explicitly
skipped with guard, explicitly not applicable with reason, or unknown.
A missing anchor is unknown, never automatically skipped. Within a
reached anchor, known fields require qualified origin/provenance;
explicit inactive/no-reference status requires a corresponding reason
or sentinel semantics. Unknown fields cannot carry a fabricated value.
If both paths report an inactive value at a required-active field,
the evidence is incomplete. A reached/definitely skipped discrepancy
is a known branch difference. Two equal skipped target guards show
agreement of the guard, **not** successful execution of the target
consumer. Negative controls may explicitly designate an optional guard
instead of requiring its body to reach.

| Comparison outcome | Interpretation |
| --- | --- |
| incomparable | Independent contexts incompatible; do not compare payload |
| different | Known mismatch at one or more aligned observations, including reach/site/order; retain unknown coverage |
| incomplete | No known mismatch, but missing/unknown/unaligned field, unresolved required policy, missing required active field or non-complete export |
| not-reached | Required target explicitly skipped/not-applicable in both, no known difference or unknown gap |
| observed-equal | All required observations known/equal, target reach established, within declared nonempty planned scope only |

A malformed capture/plan is rejected before that lattice. A known
difference is not erased by an unrelated unknown. If an earlier
required observation is unknown, report the **first observed
different planned anchor**, but not a certified earliest differing
anchor. The model conservatively certifies earliest at anchor
granularity only for known earlier anchors in aligned planned order
and complete captures. It never certifies the order of multiple
fields within a checkpoint or identifies an unobserved first causal
operation. Reordered streams are diagnostic evidence, not a reason to
sort away the difference. Equal incomplete prefixes cannot pass.
A same-build matched-context requirement in the abstract model is
intentionally stricter than some prior cross-engine diagnostic cases.

For a fixed verified baseline B and admitted semantic state X,
let D/R be the prospective logical delta and restore functions.
Let F be the agreed simulation step with resolved input/control
stimulus I and observation stimulus O, and P the agreed projection.
The candidate obligations are

```text
P(X_after_capture) = P(X_control)                 (non-interference)
P(R_B(D_B(X)))    = P(X_at_capture)               (candidate projection)
P(F(R_B(D_B(X)), I, O)) = P(F(X, I, O))           (first step)
```

Equality is conditional on the explicit admission, clock/phase,
scope and rule policy. The first state projection alone is not
sufficient: compare the reached branch/ordered event trace and next
step as well. If a truly sufficient state projection is closed under
the deterministic transition and the **same condition** holds at
every subsequent reached step, induction gives trace agreement
for that continuation. A finite set of abstract/engine witnesses
does not prove closure, sufficiency, unbounded determinism, or
universal equality. A changed rule (such as an approved historical
bug correction) is a different profile comparison.

## 6. Reproduction and limits

The [verifier](../../modern/tools/verify_d1_continuation_protocol.py)
is Python 3 standard library only (local 3.12.16). Run from the
repository root:

```sh
python3 modern/tools/verify_d1_continuation_protocol.py
python3 modern/tools/verify_d1_continuation_protocol.py --render
python3 modern/tools/verify_d1_continuation_protocol.py --evidence-root /path/to/exports
```

The optional argument expects exact-byte exports from the pinned
manifest at group/path; no source or game data is embedded in the
public repository. The default invocation checks the previous
matrix join, mode/policy mapping, witness/anchor and dependency
closure, deterministic generated view, then the bounded data-free
fixtures. The existing persistence verifier remains authoritative
for its original structural writer-site/graph checks and runs
separately in CI.

Executed locally: 86 projection rows, 15 family plans, 28–43
known groups per closure; seven invalid-catalog mutations rejected;
35 comparison/negative-reach cases, 13 malformed abstract record
rejections, 1872 cold/warm isolated toy continuations, five candidate
mutations, one capture mutation and one incomplete-first-anchor
control. All 32 optional evidence blobs verified byte-exact.
The toy machine is deliberately invented (its random recurrence
is **not** either game RNG); it exercises removals, stable IDs,
dispatch order, RNG state, pending/consumed actions and clocks.
The abstract comparator has no production parser or file interchange
and does not authenticate context labels, observer coverage,
actual source reach or field validity. Nothing here executes native
Win64, an instrumented DOS build or retail executable. In particular
none of the 15 runtime families are closed, no actual cold/warm
legacy save has been loaded, and no new native schema or write
admission has been chosen.

## 7. Next bounded step

Agree an actual adapter and first private, locally executable
witness before adding production serialization. First implement or
prepare a read-only, narrow **completed-tick observation and
non-interference check** in the appropriate project, selecting a
stable ordinary first-step case with known resource identity,
matched control and explicit reach/commit. Compare capture-off/on,
then isolated prospective in-memory restore when available;
historical DOS #50 remains an independently staged first AI
boundary experiment. Keep private traces/fixtures local. Expand
only after the initial scope reaches its declared sites without
unexplained perturbations.
