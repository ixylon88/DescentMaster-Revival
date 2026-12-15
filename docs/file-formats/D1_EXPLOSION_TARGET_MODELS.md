# D1 DGSS v7: scheduled polygon explosion model transitions

**Historical scope:** the later [nonpolygon explosion union check](D1_EXPLOSION_TARGET_UNION.md) additionally classifies the physical Dead slots, including undeclared capacity. The earlier polygon requirements and reported historical measurements remain unchanged.

Increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #158](https://github.com/ixylon88/DescentMaster-Revival/pull/158)
after [replacement table bounds](D1_MODEL_REPLACEMENT_VALIDATION.md).

## Activation and snapshot scope

The 264-byte saved object record uses these offsets (little endian):

| Offset | Width | Field |
|---:|---:|---|
| 4 | 1 | object type (255 = unused) |
| 10 | 1 | control selector (2 = explosion) |
| 12 | 1 | renderer (1 = polygon) |
| 13 | 1 | flags (bit value 2 = should be dead) |
| 158 | 4 | signed spawn threshold |
| 162 | 4 | signed delete threshold |
| 166 | 2 | signed target index |
| 188 | 4 | polygon model ID |
| 252 | 4 | polygon part mask |
| 256 | 4 | signed texture override |

The explosion sequencer clamps lifeleft at zero, so a nonnegative
threshold may activate the respective stage; any negative threshold
is inactive. The existing structural object validation bounds the
target (not self, within saved object count). This increment shares
that stage selection instead of decoding it twice. It excludes unused
and should-be-dead explosion sources from its draw-transition pass:
the ordinary object movement loop skips those flags. The previous
structural checks are not weakened for flagged sources.

The new model check is confined to the current live, unflagged
RT_POLYOBJ target of a saved scheduled explosion, with the usual
current-object resource checks already complete. In particular a
nonpolygon or already marked/unused target is **not** certified safe;
its union, lifetime, identity and possible slot reuse are outside the
draw check. Do not apply a model-ID predicate to an arbitrary dormant
render union. No speculation about an unscheduled future explosion is
needed. A direct delete stage and a spawn stage are accumulated
independently per target. If both are scheduled, conservatively check
both from the saved starting state; no timing ordering is inferred.
Repeated or intervening object mutations are not simulated.

## Selected draw states

Let m be the initial model, p its part mask, v its override and
n(m) its root count. Let D and E be the dying/dead arrays (absent
is -1 on disk). Define P(m,p,v) as the existing current polygon
draw predicate:

- a declared model with 1..10 roots; p < 2^n(m);
- v=-1: independent ordinary model list, plus the potential inner
  weapon model check for the actual OBJ_WEAPON selector;
- otherwise v within declared level textures and the model's
  partial-list (p!=0) or whole/LOD-list (p=0) capacity flag.

A delete stage requires P(E[m],p,v) if E[m] is present. If absent,
no new polygon draw is selected.

For a scheduled spawn stage, choose d = D[m] when present, else m.
Set q = 1 when n(d)>1, otherwise q=p. The delayed secondary
explosion can leave this object drawable until deletion or call the
deletion helper immediately if allocation fails. Check P(d,q,v)
and, if present, P(E[d],q,v). The target's type and inner model
selector remain the same. In the multi-root case, each new debris
object receives the selected model and one part bit, with the same
override. For these limited checks, verifying n(d) and the parent
partial-list capacity also proves each debris bit/list capacity:
every bit 2^i for i=1..n(d)-1 is below 2^n(d); a nonzero mask
always takes the same partial-list capacity route. Debris are not
weapons. This does not prove successful creation, radius/position,
animation, physics, or further debris explosions.

The direct path can differ. With four initial roots, mask 8,
two dying roots and one dead root, the spawn path resets the mask
to 1 and passes on the dead target; direct deletion preserves 8
and fails on that same one-root model. If there is no dying link
but the current model has multiple roots, the explosion still
resets the mask. Conversely a one-root dying model preserves p.
Cycles do not imply recursive model traversal at either stage.

## Streaming implementation and limits

Keep encoded dying/dead link summaries in the PIG metadata using
two 85-byte arrays, zero for absent/undeclared and target+1 for
present references. This adds 170 logical metadata bytes without
additional resource reads or heap allocation. Keep the ordinary
and replacement draw prerequisites in one helper.

During the existing object scan, mark spawn/delete target indices
in two 44-byte bit sets. After validating object records and
attachments, read each marked target record at most once (at most
350 records, 264 bytes each), then restore the original stream
position. No target reread or additional seek for snapshots with
no scheduled stages. Preserve the target record's end offset in
the existing resource status with section "explosion target model".
No new write paths or authorization.

Pinned public source f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:
[OBJECT.H selectors and flags](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L248-L295),
[OBJECT.C movement](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2034-L2059),
[FIREBALL.C debris](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L323-L350),
[explosion and deletion](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L950),
[delayed stages](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1033-L1132),
[OBJECT.C normal polygon draw](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L640-L674).

The deletion helper reads the model field even without a polygon
renderer guard. Target identity/liveness, nonpolygon/model union
index and resulting nonpolygon fields, timer ordering/repeated
actions, unscheduled immediate explosions, producers and numeric
geometry need further research. No full runtime-safety claim.

[German research](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-158) ·
[Reproduction and results](../../modern/tools/D1_EXPLOSION_TARGET_MODELS.md).
