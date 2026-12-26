# FVI field validity, native field lineage and bounded nested observations

Refs #54, #286, #289–#294; continues
[inner FVI boundaries](D1_INNER_FVI_BOUNDARIES.md).
The source-only DOS contract is the focus; the independently verified
portable Win64 fixture provides actual bounded observation evidence.
No DOS runtime result, new production observer, game patch, save
format or observation-v1 change. Win64 draft #185 remains untouched.

Pinned DOS [Registered reference f6fb1c30](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1)
and Win64 [dev ebd9561](https://github.com/ixylon88/Descent-Win64/tree/ebd9561782520c944d4ccf215f340132dc876221).
Related existing [Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178),
[DOS #36](https://github.com/ixylon88/Descent/issues/36) (FVI-04),
[#37](https://github.com/ixylon88/Descent/issues/37) (FVI-06),
[#39](https://github.com/ixylon88/Descent/issues/39) (FVI-05),
[#49](https://github.com/ixylon88/Descent/issues/49) (FVI-07) and
[#7](https://github.com/ixylon88/Descent/issues/7) (conditional visited bound).
No newly independent historical defect established here.

## 1. A field has several independent properties

For a field in a record at a defined boundary distinguish:

- **Availability**: observed value (actual captured data), not written
  by this invocation, or not captured/unknown. A destination may
  contain older or indeterminate bytes even when no write occurs.
  A source-only guarantee that an assignment is executed is not a
  measured value. Never read uninitialized bytes for diagnostics.
- **Meaning**: reported value, inactive for this result kind, unresolved
  sentinel, claimed input/fallback, located membership, or unknown/
  unqualified lineage. A raw zero can be a real coordinate or index,
  an inactive placeholder, or a stale byte pattern; -1 is not
  automatically a negative logical object ID. Storage initialization
  alone does not establish semantic validity.
- **Origin**: actual observed event, logical query/pass/visit and
  where possible the previously captured operand of an actual
  field-selection operation. A raw member at event t may originate
  with a different pass or candidate. A matching number alone does
  not prove which assignment wrote it.

The experimental decoded Win64 record exposes `availability` and
`meaning`; an observed raw value is accompanied by `observed_at`
and `source_event`. The latter refers to the observed operand event
when a qualified copy/retention is demonstrated, otherwise the direct
snapshot; it is **not** an instruction-level last-writer trace.
No raw value is emitted for an unavailable field. Native numeric hit
labels and decoded names both remain present; DOS numbers differ from
Win64, as documented in #294. `reported` does not itself certify
geometric correctness. A split-source result is evidence, not something
the adapter silently repairs. Source-only DOS rules instead give
destination-write obligations and semantic prerequisites, never
invented observed values.

## 2. Source-derived DOS destination-write matrix

[FVI.H:77–102](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.H#L77-L102)
defines the fields. [FVI.C:890–918](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L890-L918)
has a distinct bad-start return; [990–1001](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L990-L1001)
writes the ordinary result members after membership/retry.

| Destination | BAD_P0 return | Ordinary NONE/WALL/OBJECT return (if execution is defined) |
| --- | --- | --- |
| hit_type | Written, BAD_P0 | Written, original first-pass kind |
| hit_pnt | Written, input p0 fallback | Written: first selected point or later accepted retry point |
| hit_seg | Written, **claimed input** startseg | Written: located room or unresolved -1, with first/retry provenance |
| hit_side / hit_object | Both written 0, neither applicable | Written globals; side only applicable for WALL, object only for OBJECT, each requires actual winner lineage |
| hit_side_seg | Written -1, inactive | Written global; applicable to WALL only if side identity qualified |
| hit_wallnorm | **Not written** | Written global; for WALL prove it belongs to the selected wall |
| n_segs | **Not written**, even if requested | Written on fvi_sub entry regardless of FQ_GET_SEGLIST, may later change; only meaningful as requested logical count when extent is proven |
| seglist | **Not written**, even if requested | No writes without flag; otherwise a conditional logical prefix, not every physical slot |

On BAD_P0 the three initial global resets are not a complete
result initialization: side/object globals are reset before the guard,
but returned side/object are zero by a distinct assignment. A
nonnegative hit_seg here is only the claimed room, not proved membership.
Do not read normal/list/count at all on this exit; in particular
an initially zero-filled diagnostic object would disguise FVI-06.
[PHYSICS.C:749–783](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L749-L783)
shows the object-kind gate, debug-only bad-start warning and unconditional
player-list processing after the call. AI reads point/room and checks
object identity only inside the object-kind condition
([AI.C:1016–1024](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1016-L1024)).
The field contract extends the existing FVI-06 issue; it does not
establish an observed crash.

Ordinary [FVI.C:853–865,890–916](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L853-L916):
side/object reset to -1, but side-segment and normal are globals
not reset on each entry. They have static storage and can retain
an older value. Normal/side metadata and object index have separate
writes. [1166–1218](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1166-L1218)
saves/restores normal and object on a rejected non-NONE recursive
candidate; side/side-segment and alternate room do not share that
restore. NONE restores normal, not object. [1234–1259](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1234-L1259)
writes wall metadata on selected walls. Thus a field written into
the destination by the wrapper may be semantically unrelated to the
winning point. On retry the original kind persists, point/room may
come from the retry, and globals reflect the actual subsequent writes.
Track origins and validity, not merely kind-gated snapshots. These
are further qualifications of FVI-04/FVI-05, not independent defect
claims.

### Candidate return and path entries

[FVI.C:664–724](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L664-L724):
the sphere routine can return zero after writing the point in a
zero-length branch; other zero returns do not assign it. A zero
distance is therefore not a sufficient proof of either write or
geometric miss. Observe the actual return and only the point when
its write branch is witnessed. FVI-01/FVI-02 remain separately
tracked. Similarly a face test's rejected-result scratch cannot
be promoted to an accepted contact. Do not initialize scratch just
to make logging convenient.

[FVI.C:1047–1049](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1047-L1049) and [1284–1292](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1284-L1292):
the count is initialized to one independently of the flag; the
first path slot only if requested. A later branch can set logical
count zero even though a physical slot was written. An unrequested
list is not an observed empty list. A requested complete prefix
requires a witnessed count and each applicable slot's independent
write/transfer provenance. FVI-07's copy can extend beyond the
child's logical initialized prefix; do not read possibly indeterminate
entries in a diagnostic. At the first missing/tainted member preserve
only the known logical prefix and mark the suffix unknown. A written
physical slot outside the count cannot extend the list. Existing
path/cap defects #49/#7 are separate from trace storage limits.

### A misleading native counter

[FVI.C:914](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L910-L918), [1037–1053](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1037-L1053), and [1291–1308](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1291-L1308):
the outer wrapper resets fvi_nest_count once; fvi_sub captures its
entry value and increments it, with no corresponding decrement in
this routine. Thus the counter is an **entry ordinal**, not actual
recursion depth. The retry root is entered without reset, so its
captured counter is nonzero even at depth zero. On NONE with
unresolved room, the current branch suppresses the list when
cur_nest_level is nonzero. Record this actual condition separately
from diagnostic depth; this qualifies the retry/list case already
tracked in #39, without asserting a new independent runtime fault.
The independent source-only schedule model gives (counter, depth)
for root, child A, child B after A returns, then retry root:
(0,0), (1,1), (2,1), (3,0). Not executed DOS geometry.

## 3. Bounded nested records: independent scope IDs

Proposed local hierarchy (not a committed system-wide schema):

    fixture/capture case
      actual query (only when entry observed)
        actual first pass (only when first Visit observed)
          visit(root)
            descend -> visit(child) -> return
            child_result in parent
          root return -> first result
        located
        retry entry (if observed)
        actual retry pass (new root Visit, inherited visited prefix)
          visit(root) ...
        retry result + field application
        final result
      separate public observation / completion

The case/step anchor and native query ordinal remain outer metadata
for a future producer; scope IDs in this offline fixture are local
integers with a parent ID, start/end event indices and termination
reason. A pass ID is not a segment, object identity, game tick or
DOS entry counter. Use an iterative scope stack; no recursive
diagnostic parser or parent reconstructed from the visited list.
One event index is also the evidence key, scoped to the case.

The actual #294 sink logs descent after the engine adds the child to
visited, before recursive entry. Therefore a cutoff after descent has
a recorded attempted child but no manufactured child visit. A child
return belongs to its own frame; child_result is the caller's actually
received value. Match parent, child segment, ordinal/order, observed
normal return record and cap/abort path. A retry has a second pass and
root with depth zero but the carried visited count. A missing child
return is not a negative result, a fake normal return, or a rejected
candidate. The old partial fixture does not log every possible guard
or wall/texture branch; absence remains unknown except explicit
observations.

The projection stores a flat scope table with parent IDs and a flat
ordered event sequence (avoids deeply nested serialized containers);
each event includes raw integer operands. In an eventual hot-path
producer use a fixed preallocated sink, record validity/write
witnesses with each event, close scopes only at actual sites,
and report explicit capture-end/overflow separately. No I/O,
new queries, RNG sampling or extra mutable-state reads at sites.
Capacity is an observer limit, not a game query limit. An event
attempt beyond capacity marks loss; merely filling the last slot
exactly is not proof of loss. Never stop gameplay because diagnostics
filled. A complete case requires independent terminal/public evidence.

This research adapter accepts the pinned fixture's event vocabulary
and a per-case maximum of 8192 retained events (existing sink bound).
It is not a general untrusted-log reader, live DOS buffer, or production
serializer. The fixture has no actual sink overflow. A supplied
prefix-only projection refuses to certify public completion and
keeps all still-open scopes open, even if the last retained event
was a valid final result and only the independent public completion
is missing. Prefix cuts are deliberately modeled missing-suffix
controls; they are not observed DOS or Win64 buffer-loss events.

## 4. Actual Win64 evidence, with distinct scope/field validity

The #294 portable fixture was freshly compiled again in ordinary and
temporarily instrumented forms using the same source/tool checks.
The 24 public outcomes and callback counts agree byte-for-byte, and
the fresh raw TSV outputs match the retained #294 outputs byte-for-byte.
There are 1028 actual inner events and 206 scope records (including
case, query, pass and visit scopes). No Win64 tracked file was edited.

- Bad-start case: case/query, an observed bad_start and no actual
  pass. Actual public hit is Invalid, point fallback and claimed
  segment; the requested physical path is explicitly cleared.
  Contrast the DOS source-only not-written fields.
- Pilot Object index 0: first-pass room -1 is unresolved, located
  room 1 later. Normal initialized to zero is *inactive*, not a wall
  contact. Clear guessed target returns None; same outer Boolean
  does not imply the same internal hit.
- Mixed retry (oversized artificial sphere from #294): sequence 7
  first Wall, 8 located/unresolved, 13 retry None, 14 actual apply,
  15 final Wall. Final point and room are witnessed by event 13;
  retained type, normal and side by event 8. Source-event IDs are
  explicit operands, not inferred from equal values. The wall-retry
  control takes wall fields from the actual second pass instead.
- Three-room physical wall trace: visits 0,1,2 are nested with
  parent IDs, but the separately returned path is [0,2]. The inner
  log records path *counts*, not actual path entries. Do not fill the
  missing entries from visits. The fixture's empty path for a query
  not requesting one stays semantically inactive.
- Point query cap: 99 entered visits, one explicit algorithm-cap
  exit and 98 child-abort exits, all scopes closed when completed.
  Its inner default invalid point is inactive, the public fallback
  is separately observed. Complete capture of an algorithmic
  cap does not imply a diagnostic overflow.

Prefix tests cut before every one of the recorded events and again
after the last raw event but without the separate public boundary.
There are 1052 such projections (1028 events + 24 cases). They retain
identical already-observed event/scope IDs and closed ranges and never
invent an end or public result. Negative controls reject wrong parent/
child, premature return, wrong cap/abort, missing retry, mismatched
field assembly, invalid arity, wrong final/public hit, falsely complete
prefix, public result on prefix-only capture and an over-capacity
event sequence. No dangerous historical source path is executed.

## 5. Reproduction and evidence

Use separately supplied exact byte content at the pinned revisions;
no DOS original executable, assets, saves or private runs required.
The new tool imports the previously merged #294 original/diagnostic
builder and source manifest, avoiding a second instrumentation
implementation. It also checks additional DOS and Win64 source
anchors. Python 3.12.16; GCC 14.2.0, C++17 -O1 -Wall -Wextra
-Wpedantic -Werror for the two actual fixture builds.

```sh
python3 modern/tools/verify_d1_fvi_nested.py --win64 WIN64_ROOT --dos DOS_ROOT --output NEW_OUTPUT_DIRECTORY
# Optional independent re-projection only; does not execute native code:
python3 modern/tools/verify_d1_fvi_nested.py --win64 WIN64_ROOT --dos DOS_ROOT --prior-export PRIOR_294_OUTPUT
cmp PRIOR_294_OUTPUT/public.tsv NEW_OUTPUT_DIRECTORY/public.tsv
cmp PRIOR_294_OUTPUT/trace.tsv NEW_OUTPUT_DIRECTORY/trace.tsv
sha256sum NEW_OUTPUT_DIRECTORY/public.tsv NEW_OUTPUT_DIRECTORY/trace.tsv
python3 modern/tools/verify_d1_visibility_producer.py --self-test
python3 modern/tools/verify_d1_visibility_alignment.py --self-test
python3 modern/tools/verify_d1_visibility_observations.py --self-test
python3 modern/tools/verify_d1_input_time_state.py --self-test
# Existing #293 input/time fixture export (revalidation only)
python3 modern/tools/verify_d1_input_time_state.py --probe PRIOR_293_JSON
inkscape docs/research/figures/d1-fvi-field-validity.svg --export-filename=/tmp/d1-fvi-field-validity.png
inkscape docs/research/figures/d1-fvi-nested-prefix.svg --export-filename=/tmp/d1-fvi-nested-prefix.png
```

Local PASS 18 exact Git blobs, 168 anchors; fresh C++ pair;
24 completed projections of 1028 actual events into 206 scopes;
18 targeted field/scope checks, 1052 prefix cuts, 22 malformed-stream
rejections, 31 source-only DOS contract/path/counter model checks.
Existing #294 111 checks and 8 rejection controls repeated; 134
older producer/alignment/schema controls and 4 arithmetic controls
also rerun, 36 checks on existing #293 export (not regenerated).
The prior #294 re-projection was also executed before the final
additional public-result negative control. Fresh raw TSV SHA-256:
public `e44651cbf25c2189dc467beeb7141f25771406adbc588ffe40c50669f83ad31b`,
trace `6eb36f304cc8c1381cbd1f52645f4bf0ed4bf266cef84e47e1843449b9a1f950`.
JSON output is an optional local research artifact, not a production
schema or repository fixture. Both diagrams rendered and visually
checked in Inkscape 1.4.

Further DOS research: qualify actual DOS entry/exit/write-site
observation plan against source and target ABI, then develop a small
separately bounded DOS witness or controlled source reference case
that does not read unwritten data or alter game decisions. A real
DOS execution and timing/observer overhead remain untested. No new
save admission, native editor changes, Win64 branch changes or
logical-diff schema commitments.
