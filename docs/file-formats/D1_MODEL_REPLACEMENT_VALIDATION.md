# D1 registered DOS PIG: dying and dead model references

**Historical scope:** the later [nonpolygon explosion union check](D1_EXPLOSION_TARGET_UNION.md) additionally classifies the physical Dead slots, including undeclared capacity. The earlier polygon requirements and reported historical measurements remain unchanged.

Increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #157](https://github.com/ixylon88/DescentMaster-Revival/pull/157),
after [inner weapon model validation](D1_INNER_WEAPON_VALIDATION.md).

## Fixed layout and policy

Let T be the first byte after the variable model payloads, already
verified as directory offset minus 6640. The declared model count
N is bounded by 85. Serialized integers in this DOS layout are
signed 32-bit little-endian. The capacity of each replacement table
is 85, independent of N.

| Offset from T | Bytes | Field |
|---:|---:|---|
| 0 | 160 | gauge bitmap indices |
| 160 | 340 | dying model IDs |
| 500 | 340 | dead model IDs |
| 840 | 420 | object bitmap indices |
| 1260 | 420 | object bitmap pointers |

For each source m in [0,N), each replacement must be -1 or in [0,N).
Zero is a valid ID, and -2 is not another sentinel. Validate both
tables for declared sources even in the absence of an active save
object, just as model descriptors are checked independently of the
save. Values in unused source slots are not interpreted by this step.
Self and mutual references alone are not invalid: these tables are
single-step lookups, unlike the recursive/iterative LOD selection.

The C89 code reads 8N additional logical bytes (maximum 680), using
a four-byte scratch buffer and bounded seeks over unused capacity.
It does not introduce an allocation, metadata field, or a new file
pass. Both paths through the subsequent object texture tables retain
the same end offset T+3040; the bitmap translation and directory
checks are unchanged. Invalid input fails the metadata read, clears
the public result and yields the existing PIG metadata diagnostic.

## Consumers and why bounds alone are insufficient

Pinned source: videogamepreservation/descent at
f6fb1c30a06725b403dfa7db4b251ecea1c3efc1.

- [BM.C, 85–87, 153–165](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L153-L165):
  declares/loads both tables after gauges and before object bitmaps.
- [BMREAD.C, 425–426](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L425-L426),
  [1334–1356](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1334-L1356),
  [1466–1468](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BMREAD.C#L1466-L1468):
  initializes -1 and assigns concrete model IDs for destroyed object
  and dying player variants. Exit model bookkeeping is separate.
- [FIREBALL.C, 919–950](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L950):
  the explosion selects d = Dying[m] when present, otherwise m.
  If n(d)>1 it creates debris for roots 1 through n(d)-1, then sets
  the parent's part mask to one; if n(d)=1 the previous mask remains.
  [Debris creation, 323–350](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L323-L350)
  selects the current model, one part bit and the parent's texture
  override. The deletion helper reads Dead[current]; a present link
  changes only the model ID and sets the destroyed flag, otherwise
  the player becomes invisible or a nonplayer is marked for removal.
- [Immediate and delayed start, 954–1018](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L954-L1018):
  an allocation failure may call the deletion helper before any dying
  selection. A successful immediate explosion selects the dying model
  only for polygon-rendered non-debris objects, then calls deletion.
- [Delayed stages, 1033–1132](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1033-L1132):
  the saved explosion object's spawn and delete timers drive calls
  against its target. The delayed spawn checks the polygon renderer
  without the immediate branch's debris exclusion. Its delete stage
  can run later, on the then-current model.

Thus for a polygon object with original mask p the normal path
has p' = 1 if n(d)>1, else p'=p. A subsequent dead link e=Dead[d]
does not reset p'. A direct failure path uses e=Dead[m] and mask p.
The ordinary part-mask bound (p' < 2^n(e)) and the applicable
whole-model versus partial-model override limits must be evaluated
in the selected context; they are not implied by a valid ID.
A replacement can also alter debris geometry and model initialization.
Do not equate replacement references with LOD links.

Importantly, the deletion helper itself does not test render_type
before accessing the polygon render union (940–941). A malformed
saved explosion target can therefore require a caller-specific
source-index/union check even when these tables are sound. This PR
does not interpret all dormant render unions or prove reachability,
transition compatibility, debris safety, exit/other producers,
network behavior, or repeated lifecycle actions. Those are separate
follow-up checks; no complete resource validation or write gate is
claimed.

[Research illustration](../research/DESCENT_TECHNIK_UND_MATHEMATIK.md#pr-157) ·
[Tests and reproduction](../../modern/tools/D1_MODEL_REPLACEMENT_VALIDATION.md).
