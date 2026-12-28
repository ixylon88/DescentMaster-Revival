# D1 native ordinary tick: active-door ordering after retirement

Continuation of [the native door obstruction witness](D1_NATIVE_DOOR_OBSTRUCTION_OBSERVER.md)
([#317](https://github.com/ixylon88/DescentMaster-Revival/pull/317), merged
1bb525dde9120a0d0cdb2460bd87068782814440, both public workflows successful).
An actual host-native witness of the already identified historical
DW-04 behavior, and a counterexample to reconstructing the active
door sequence solely from the previously observed public projection.
No production behavior or save-format change.

> The manifest below describes the original #318 experiment and is preserved at
> [the merged #318 revision](https://github.com/ixylon88/DescentMaster-Revival/blob/12d6a78b3c54a1b9ae3b477477ce2d4b162509db/docs/file-formats/D1_NATIVE_TICK_EVIDENCE.json).
> The current manifest and observer have advanced; see
> [direct geometric and movement consumers](D1_NATIVE_DOOR_CONSUMER_OBSERVER.md)
> for the re-pinned reproduction and observed feedback.

## Source and context

DMR base 1bb525dde9120a0d0cdb2460bd87068782814440.
Win64 0.0.116 package 32 at
[212bc8345cfb77edfb2eb236fd8de74a76585491](https://github.com/ixylon88/Descent-Win64/tree/212bc8345cfb77edfb2eb236fd8de74a76585491),
identical to dev at experiment start. The unchanged
[manifest](D1_NATIVE_TICK_EVIDENCE.json) verifies 80 exact Git blobs
and 42 core implementations. No new dependency on private members.
[Open](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L199-L211)
appends the definition index of a previously inactive ordinary door;
[Advance](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.cpp#L252-L300)
iterates the active sequence and erases an entry on retirement without
revisiting its old index. The final source comment explicitly calls
out the historical skip. [The public header](https://github.com/ixylon88/Descent-Win64/blob/212bc8345cfb77edfb2eb236fd8de74a76585491/src/core/d1_doors.h)
exposes Status(id), Permissions and ActiveCount, but not active order.
The observer reads only these existing public values and the other
already established projection fields.

Historical source pin f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
local MAIN/WALL.C verified again against GitHub blob
1112ebf08c652a60a7de5b42269fd1e0400de4f9.
[WALL.C:948–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L948-L970)
has the increasing dispatcher index;
[561–565](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L561-L565)
compacts/decrements on closing completion, and
[619–627](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WALL.C#L619-L627)
has the analogous nonautomatic opening completion. This is the existing
[DW-04 / DOS #42](https://github.com/ixylon88/Descent/issues/42) and
[Win64 #182](https://github.com/ixylon88/Descent-Win64/issues/182)
finding, not a newly identified independent DOS defect. The local
native results below establish compatible ordinary-door closing
behavior in the port; the DOS executable has not been run, and the
targeted 1.5a fix is not implemented. DOS's linked-part cases DW-02
and DW-03, the opening-retirement path, and the array-tail bounds
are separate from the measured closing scenario.

## Fixture, order and observation

Four artificial axis-aligned cubes from the existing Corridor(4),
three reciprocal portals at z=20,60,100 and three **independent,
ordinary automatic doors**. Stable definition identities are A=(0,4)
and (1,5), B=(1,4) and (2,5), C=(2,4) and (3,5).
All have six frames, flags 16, key-none 1 and distinct synthetic
opening/closing cue identifiers 15/16, 17/18, 19/20. The ship is
stationary at segment 0 center z=0 with radius 5. All axes neutral;
no ship movement or other blockers, contacts, transitions, robots
or actual visibility queries. There is no linked multi-part door.

Nine data-free cases, each 420 ticks:

- All six permutations of opening A/B/C, duration Q=65536 for all.
- Three mixed duration cases: A and C have duration 2Q, B duration Q.
  Orders BAC, ABC, ACB place the short door B at the beginning,
  middle and end of the sequence, respectively.

The definition / geometry order is A,B,C in every case. The declared
initial stimulus is three calls to public Trigger(id,4), in the
specified order, before tick 1 (not real trigger-volume passage).
The common explicit ClearSounds before tick 330 removes previously
queued presentation requests in all lanes and cases, including all
three opening and all three first closing cues. This controlled
stimulus is not a read, not a claim about presentation playback.
It makes the observed pre-retirement projection comparable across
different activation histories even including the cue list.
No further owner mutation is injected.

Read the public tick/time and full ship projection, each complete
DoorStatus in stable definition order, entire paired permission
table, active count and ordered pending cues. Report comparison is
separate (ship contacts/rejections and activation count). No private
active sequence is read. Independent prefix lanes as in #317: bound
read-every-tick, bound end-only, unbound end-only. Setup and the queue
intervention are identical for all lanes of the same case. Repeated reads
and public Reset to the pre-trigger state are checked.

## Arithmetic and reached milestones

T(n)=floor(n Q/60), delta(n)=T(n)-T(n-1). Due to carried waiting time
all doors enter Closing at tick 301 (only the front initially);
all first closing advances/cues at 302. A short door's frame
interval is floor(Q/6)=10922, long door's floor(2Q/6)=21845.
For each door use its own independently specified expected skipped
tick set S and expected retirement tick r. The closing elapsed
oracle is

    u(n)=T(min(n,r))-T(301)-sum(delta(s) for s in S and s<=min(n,r)).

Frame is 5-floor(u/q), clearance remains until frame < 3, retired
at frame <= 0. The separate per-door algebra does not implement
the production compaction loop. The skip sets below are the
source-derived test hypotheses, independently checked against all
actual sampled ticks; every omitted advance must preserve the
complete status and both permission bits. Before 301, opening/waiting
and the inherited clock are checked independently as in #316/317.
No hidden loop index or sequence is inferred as a directly read value.

### Six equal-duration activation histories

Tick 350: all three doors have raw time 53521, frame 1, each paired
permission false, count three, and the queue empty. Even the whole
observed projection is identical across all six activation histories.
On tick 351, the first active entry retires, and the middle entry
is skipped while the third is updated and retires.

| Initial activation order | Survives tick 351 (missed update) | Time A, B, C at tick 351 |
| --- | --- | --- |
| ABC, CBA | B | 54613, 53521, 54613 |
| ACB, BCA | C | 54613, 54613, 53521 |
| BAC, CAB | A | 53521, 54613, 54613 |

At tick 351 active count is one, only the survivor remains Closing
in frame 1, and all permissions remain false. Tick 352 updates the
survivor and retires it, so all six whole projections reconverge
(raw times 54613 for each). The same count and the same set of door
statuses, keyed correctly by stable identity, were insufficient
**before** tick 351. Which identity survives depends on the active
order rather than the definition sort order.

105 direct matching cross-history projected state/report comparisons
at ticks 330–350 (five other histories against ABC, 21 endpoints each).
At tick 351 there are four different state projections from ABC and
one equal, all reports equal; at ticks 352–420, 345 matching state
and report comparisons confirm reconvergence.

### Mixed duration: removal at beginning, middle and end

B retires at tick 351 in all three cases. A/C are still Closing
and passable. The first skip set depends on B's initial position;
at tick 401 the order of the surviving two also matters.

| Initial order | Skip(s) at 351 | Permission A/B/C at 361 | Skip(s) at 401 | A/B/C retirement ticks |
| --- | --- | --- | --- | --- |
| BAC (B first) | A | 100 | none (C removed last) | 402 / 351 / 401 |
| ABC (B middle) | C | 001 | C (A removed first) | 401 / 351 / 403 |
| ACB (B last) | none | 000 | C (A removed first) | 401 / 351 / 402 |

At tick 361 without a miss, a long door's elapsed value is 65536,
frame 2, passage denied. With a missed delta(351)=1092, elapsed
is 64444, frame 3, still passable. Both clear the same threshold
3*21845=65535; a missed update defers revocation by one tick in
these reached cases. All permission pairs are false at 362.
In ABC, the second missed update at 401 leaves C at raw time 107042,
and it is still active at 402 (108135); C retires at 403 (109227).
In BAC, A receives the 401 update because C is removed at the
end of the sequence. In ACB B's initial removal at the tail skips
no entry. The permission patterns above are actual values of both
reciprocal sides, not a modeled visibility trace or a claim that a
robot or ship passed through a door during that interval.
42 matching direct cross-history state/report endpoints before
divergence (two histories compared to BAC at ticks 330–350).
At tick 361 both other permission tables differ from BAC; report
totals agree. All nine cases have zero contacts/rejections and
three activations (initial stimuli only).

## Continuation consequence

Let P be the observed projection and F the one-tick native update.
For equal-duration histories ABC and ACB, at tick 350,
P(x)=P(y), including every publicly sampled status keyed by door ID,
all permissions, active count, pending cues, ship, tick/time and report.
With identical neutral tick input u, P(F(x,u)) differs from P(F(y,u))
at tick 351: B vs C remains active. Thus there is no general
deterministic next-projection function of the sampled projection alone
for these reached states. The mixed-duration cases strengthen this to
different passage masks, not merely an invisible elapsed field.

This is evidence that logical differential continuation must preserve
or reconstruct equivalent gameplay-relevant **ordering** as well as
membership and per-door state. Sorting by wall identity or persisting
only the set/count of active doors is not justified by the observation.
It does not establish a serialization layout, insist on a raw vector,
or certify in-memory restoration. A deliberate compatibility-versus-fix
choice (DOS 1.5a #42, Win64 #182) remains distinct from the question
how to represent a given behavior accurately.

## Reproduction and limits

Unchanged [local compiler verifier](../../modern/tools/verify_d1_native_tick_observer.py),
trusted Win64 source tree at the pinned revision:

```sh
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --check-only
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8
python3 modern/tools/verify_d1_native_tick_observer.py --win-root /path/to/Win64 --jobs 8 --sanitize
```

Local Linux x86-64, GCC 14.2.0, C++17 -O2 and fail-fast UBSan.
Each nine-case build tests 7560 new state and 3780 new report prefix
comparisons (9*420*2 and 9*420), with the oracle at every observed
tick, repeat reads, nine additional public resets and five local
mutation controls (swap stable identities, third-door timer, later
portal permission, active count, cue order). Totals with #314–317:
13680 state and 6660 report prefix comparisons, 60 mutation controls
per build; cross-history comparisons separately counted above. Both
optimized and UBSan runs pass with identical reported raw values.

No actual historic gameplay, private workflow, game package, engine
or save-schema change. W02/W03 external read/tick and W09 ordinary
multiple-door dispatch further sampled. Remaining W09 work includes
nonautomatic opening retirement in the portable port's supported
scope, linked-door handling (not currently assumed supported), other
blockers and actual movement/visibility consumers of a divergent
mask. Next: a reached native consumer of the differing door permission,
distinct from inferring visibility from mask or save data. Actual
restoration and original DOS runtime remain open. Refs
[DMR #301](https://github.com/ixylon88/DescentMaster-Revival/issues/301),
[Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#182](https://github.com/ixylon88/Descent-Win64/issues/182),
[DOS #42](https://github.com/ixylon88/Descent/issues/42),
[DOS #50](https://github.com/ixylon88/Descent/issues/50).
