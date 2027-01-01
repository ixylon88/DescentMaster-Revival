# D1 three-room native reconstruction from logical authority

Follow-up to [#372](https://github.com/ixylon88/DescentMaster-Revival/pull/372),
the [A/P projection](D1_THREE_ROOM_PICKUP_PROJECTION.md),
[field contract](D1_THREE_ROOM_FIELD_CONTRACT.md) and
[logical-delta acceptance](D1_NATIVE_DIFF_ACCEPTANCE.md).
Research tracking: [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301);
port plan: [Win64 #177](https://github.com/ixylon88/Descent-Win64/issues/177);
[Win64 #309](https://github.com/ixylon88/Descent-Win64/pull/309)
reviews all 86 groups, including the derived pilot-radius cache.

## Direction of evidence

The previous experiment restored native checkpoints and independently
reconstructed abstract logical overlays; these were separate paths.
Here the independently reconstructed values actually enter the native
restore path. For each admitted anchor s, the independent Python
validator computes D = make_delta(B, S), then R = rebuild(B, D),
where B is the unplayed logical basis and S is the projected control
state. It verifies R = logical(S). The native adapter receives R,
not S as a native checkpoint, and must construct a FlightCheckpoint
without copying a played checkpoint from the reference run.

The typed TSV interchange is an expanded authority map, not a disk
format, not a serialized delta, and not a size comparison. It has a
version and explicit A/P profile; phase order, duplicate names, exact
types, integer widths, sizes and complete consumption are required.
Recipe fields, observations, derived membership and selector mirrors
are excluded; the receiver uses the registered recipe and freshly
constructed immutable definitions. Entry values must agree with the
fresh recipe. Ordered allocation slots and reference identity are
preserved, not normalized. Private timer, palette, robot path/joint,
bolt, draw and cue values are reconstructed explicitly. The active
weapon selection comes from the authoritative pilot inventory.
Fixed fresh wall/lava state is retained for these lanes only; this
does not qualify an inverse for dynamic walls or arbitrary mines.

The candidate is constructed fresh while an unrelated outgoing flight
has already advanced four ticks. The native restore is applied only
to the candidate. A failed decode or native validation cannot replace
the outgoing flight; rejected candidates are checked against their
pristine projection. After successful native restore, the authority
read back must equal R before swapping the active recipient.
Separate execution of the actual remaining dispatch phases then
compares the complete projected state with the uninterrupted oracle.
The oracle is regrown using actual native dispatch, never supplied
as a played checkpoint to the inverse.

## Executed isolated native and independent checks

Source: Win64 commit
`9e5f9c170830d58f0566a850b975109b0a899019` (#309) and research
input commit `4996bc7977ec665bbdcd38489fd8d8004d3245fa` (#372).
121 pinned native files and six research inputs; no native input
file changed from the previous Win64 pin. Linux g++ 14.2.0 (C++20)
and Python 3.12.16; see the [reproduction guide](../../modern/tools/D1_THREE_ROOM_NATIVE_RECONSTRUCTION.md).
Both original native projection streams were byte-identical to #372.

| Executed result | A | P | Total |
|---|---:|---:|---:|
| Actual restore from separately rebuilt authority | 41 | 42 | 83 |
| Complete suffix through tick 40 | 41 | 42 | 83 |
| Native full-state comparisons (immediate and every suffix phase) | 861 | 903 | 1764 |
| Independent Python immediate and endpoint readbacks | 82 | 84 | 166 |
| Expanded typed authority rows | 37671 | 38896 | 76567 |
| Rejected native transactional inputs | 13 | 16 | 29 |
| Independent comparison mutations rejected | 3 | 3 | 6 |

The native comparison counts are triangular because every anchor is
restored and every remaining phase is compared, including zero-tick
phases. Python separately reads the actual immediate and endpoint
projections and compares them against the original native control
stream, validates the schema, and independently checks reconstructed
authority. For P it checks placed membership, palette and cue phases:
the blue placement is removed, red remains present, and a pending
cue can be delivered once but an already delivered cue must not replay.

Negative inputs cover missing or incorrectly typed fields, out-of-range
integer/clock, invalid boolean, inconsistent entry state, owner/target,
duplicate pool slot, draw extent, redundant selection, injected radius
cache, cross-recipe admission and (P) wrong tombstone ID/slot and
inconsistent flag. The active identity and full projected state remain
unchanged. These are targeted controls, not exhaustive fuzz coverage.

## Radius: physical definition versus derived cache

The physical pilot radius comes from the registered fixture recipe
(one FIX unit = 65536), not from a saved transient cache.
`observation.pilot_radius` is absent from the interchange and is
explicitly rejected if injected. Immediately after restoration the
fresh cache is zero while the uninterrupted oracle has 65536.
It remains zero across any intervening zero-tick phases. The first
normal tick rebuilds 65536 and every subsequent comparison is exact.
The sole permitted difference is therefore that specified cache
value at that specified phase, not a generic omission of radius fields.
A restore at the final tick has no further tick in the tested suffix.
This supports the decision in Win64 #309 to omit the cache from
persistent authority; it does not license omitting the physical radius
or prove every other prospective derived cache safe to omit.

## Scope and next gate

No DOS engine run, original mine/assets, production Win64 save file,
persistent codec, editor read/write path, or general 86-group load
admission is performed. This is native execution of the deliberately
small registered synthetic A/P recipes in an isolated research fixture.
No new independent historical DOS bug is established; no existing
audit or patch ticket is closed by this work.

Next: define a bounded versioned research disk envelope containing
the registered basis identity and canonical logical operations rather
than expanded TSV, with independent decoding and explicit rejection
of ambiguous, corrupt, excessive and incompatible records. Stage and
validate the on-disk bytes before activation, then use the same
native restoration/continuation gate. Keep the disk trial lanes and
editor read-only validation independent of any later write admission.
