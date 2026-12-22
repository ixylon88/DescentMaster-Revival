# D1 DGSS v7: preserved attachments and reconstructed debris bookkeeping

Research increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #262](https://github.com/ixylon88/DescentMaster-Revival/pull/262),
following [#261](D1_RESTORED_OBJECT_ORDER.md).
Scope: ordinary supported registered DOS in-level load and subsequent
normal create/delete operations. No production changes, no full game
or renderer simulation, no new file acceptance condition.

## Pinned evidence

Original [revision f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The witness verifies all ten Git blobs and actual working copies.

| Source | Blob | Evidence |
|---|---|---|
| [STATE.C 688–710](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L688-L710), [926–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L926-L970), [972–1065](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L972-L1065) | `49acde87f394f336ab9167b3970d701ad7494204` | Raw object table; reset, read, relink; no later debris recount |
| [OBJECT.H 236–299](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L236-L299), [369–376](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L369-L376), [402–418](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L402-L418) | `8eba158be8a009a3813251c8ef04caabeb542788` | Selectors, flags, distinct object and attachment fields |
| [OBJECT.C 765–786](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L765-L786), [1052–1067](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1052-L1067), [1185–1203](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1185-L1203) | `abecf7abceb472073d56a69375a301185520a731` | New fireball position; free-list recount without debris recount; relink |
| [OBJECT.C 1238](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1238), [1394–1409](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1394-L1409), [1477–1488](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1477-L1488), [1533–1556](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1533-L1556), [2126–2143](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2126-L2143) | same | Signed debris counter, quota, increment, decrement, reset |
| [OBJECT.C 2247–2307](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L2247-L2307), [1831–1859](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1831-L1859), [1901–1953](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1901-L1953), [1994–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1994-L2005) | same | Chain operations; pending sweep; independent position and lifetime |
| [SEGMENT.H 185–195](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SEGMENT.H#L185-L195) | `9633bb7e7126795d6759d87bd241d204ccf155a5` | Separate segment head |
| [RENDER.C 809–873](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L809-L873), [1543–1578](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1543-L1578) | `83d8e3e4c33ca012fd803dc96d1255f62f14b2a7` | Attached children skipped as roots; issued immediately after parent render |
| [FIREBALL.C 147–169](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L147-L169), [321–383](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L321-L383), [919–934](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L919-L934), [1023–1043](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FIREBALL.C#L1023-L1043) | `8dcc41ebacbeb04e8ae41509917326d725779b84` | Simple fireball MT_NONE, independent life; debris creation and expiration |
| [VCLIP.C 79–99](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/VCLIP.C#L79-L99), [OBJECT.C 465–504](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L465-L504) | `745a6a8e598ff47c359384b3a690ea209380f383` (VCLIP.C) | Geometry submitted using child's position, not parent's transform |
| [MENU.C 417–445](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L417-L445), [515–524](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MENU.C#L515-L524) | `5c2ebafe2c577f505324e5400514c130441f1e21` | Detail-dependent limits 2,4,7,10,15 |
| [CONFIG.C 242–257](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CONFIG.C#L242-L257), [368–373](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CONFIG.C#L368-L373) | `63dae315f34a849d44fb6688bd3d945e8ebc57e6` | External detail configuration |
| [COLLIDE.C 1308–1328](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1308-L1328) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Robot impact fireball attached after successful creation |

## Two simultaneous topologies

A packed 264-byte record stores the following distinct signed 16-bit
indices and an activation flag:

| Offset | Meaning | Restore |
|---:|---|---|
| +6,+8 | Segment next/prev | replaced by reconnection |
| +14 | Segment ID | read, cleared, linked to same segment |
| +16 | Head of attached fireballs | retained |
| +13 (byte), bit 0x10 | OF_ATTACHED | retained |
| +168,+170,+172 | Explosion union parent, prev, next | retained |
| +166 | Explosion union scheduled-delete target | separate from attachment |

The ordinary loader reads all records, clears the segment lists,
rebuilds them by ascending slot visits with head insertions, and
reconstructs the free list. It does not rebuild attachment links.
It separately overwrites the alternate-texture member; the witness
models only segment fields and is not a byte-for-byte full loader.

In normal attachment creation the new fireball becomes the list
head, the prior head's previous link is repaired, and the child
stores the parent's slot and OF_ATTACHED. The ordinary segment
list membership remains independent. A local fixture has parent
2 in segment 0, children 5,3,7 in that attachment order, of which
5 is in segment 1 and 7 is pending. Restoration rebuilds segment
0 from 2,9,3,4,7,6,0 to 9,7,6,4,3,2,0 and segment 1 remains 5.
The attachment chain 2:(5,3,7) does not change.

An attachment is **not a scene-graph transform** in the reached
ordinary fireball paths. A random position near an object, or a
weapon/robot impact position, is used at creation; the new simple
fireball has its own world position, segment, size, lifetime
and MT_NONE. A subsequent move of the parent does not by itself
move that fireball. The ordinary renderer excludes OF_ATTACHED
objects from independent render lists; when the parent reaches
do_render_object, it invokes render_object for the parent and then
each child in attachment-list order. It does not recursively call
do_render_object for the children. The child's own position is used
for the bitmap or rod. The child may be in a different segment
(e.g. the impact point or parent's later move); no same-segment
requirement should be invented. This is a relative render-call
order, not a guarantee of visible pixels, screen position, all
visibility/clipping conditions or that the parent is rendered.
Pending children stay in the chain until deletion; draw_fireball
also checks the child's positive remaining life. The attachment
does not extend the child's lifetime.

On ordinary deletion of an attached child, its neighbors or
parent head are repaired and its next/prev links cleared.
Crucially attach_parent is **not** erased; OF_ATTACHED is cleared,
so this parent field is no longer active. When the parent itself
is deleted, the ordinary path detaches all its children before
releasing the slot; it does not delete those children merely
because the parent disappears. The independent object's lifetime
and pending flag still apply. The exceptional missing-parent/head
branch in obj_detach_one clears just OF_ATTACHED and returns;
it is not a general repair procedure for corrupted saves.

Our existing C89 structural helper already checks bounded active
heads, parent/neighbor bijection and sibling-list membership,
including pending occupied objects, and ignores inactive attachment
union fields. See [registered validation](D1_REGISTERED_VALIDATION.md#object-control-and-attachment-references).
It deliberately does not require the same segment or a historical
sort order. The new witness tests that helper, not new production
logic; it does not claim general recursive hierarchy validation
or geometric reachability of synthetic records.

## Debris: a lost signed counter, not a lost record

OBJ_DEBRIS is type 8. Normal successful debris creation checks
the counter C=Debris_object_count against M=Max_debris_objects
before geometry and object allocation; it increments C only
after successful creation. Deleting any occupied type-8 slot
decrements C, even if it is already pending or no longer has
CT_DEBRIS. Marking it pending is *not* a deletion. Debris lifetime
and explosion paths are separate. M comes from the detail settings
(list 2,4,7,10,15, including custom debris detail), not from DGSS
object count. Actual free slots, valid position and other create
conditions still constrain allocation.

With S saved occupied type-8 records, reset_objects(1) sets C=0
before reading the records. special_reset_objects reconstructs
num_objects and the free suffix, not C. No debris recount occurs in
the ordinary load path. Thus normally immediately following this
raw restore N=S and C=0 (N counts occupied type 8 including pending).
For subsequent successful creates a and actual deletes d, with no
further reset or unrelated mutation of types/counter:

    N = S + a - d
    C = a - d
    N - C = S

This invariant follows because both N and C change by the same
unit per create/delete. Marking a piece pending does not modify
either. The nominal quota test C < M therefore becomes N < M+S.
With fixed M, the effective quota-only saturation is M+S, limited
additionally by available array slots and the other creation
prerequisites. A negative signed C is possible if deletions exceed
new successful creates. It can persist even after every original
piece has expired, since the offset S is invariant.

Concrete example with unchanged M=4, S=3 (one pending), ordinary
pre-save C=3, and enough free slots; all quota-permitted creation
attempts below are supplied as otherwise successful:

| Event | Uninterrupted N,C | Restored N,C |
|---|---|---|
| Initial occupied set | 3,3 | 3,0 |
| Pending piece actually deleted | 2,2 | 2,-1 |
| More debris formed until quota blocks | 4,4 (2 new) | 7,4 (5 new) |
| All pieces later removed | 0,0 | 0,-3 |
| Fill again | 4,4 | 7,4 |

The discrepancy is not simply a few extra pieces during loading;
it can remain during subsequent normal operations until the
counter is reset again. This is a source-derived defect candidate
and a conditional arithmetic witness, not a measured gameplay
frequency, confirmed port defect or assertion about the actual
number of pieces formed by a particular robot. A model explosion
requests separate submodel debris and can fail for other reasons.
A lower detail setting after save also changes M independently;
therefore demanding N<=M of a disk snapshot is not justified.
No new validation rule and no editor normalization of these fields.
A port that intentionally fixes the counter could count occupied
type-8 slots, including pending, in the restore pass; this is a
possible compatibility/extension decision for separate work, not
a change or test of Descent-Win64.

## Reproduction and bounded evidence

From repository root, use Python 3 (3.12.16), Git and GCC-compatible
compiler (GCC 14.2.0 tested); supply separately obtained pinned source:

```sh
B=$(mktemp -d)
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
python3 modern/tools/verify_d1_restored_attachments.py --source "$ORIGINAL_SOURCE" --library "$B/object.so"
python3 modern/tools/verify_d1_restored_attachments.py
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object-tests"
"$B/object-tests"
```

Ten pinned source blobs; ten packed partial records plus count
(2644 bytes, no complete DGSS). Six permutations of three children
x eight pending masks = 48 restore cases; each has all eight
possible detach subsets (384) and full parent deletion (48).
Before/after restore, each subset, parent removal and six malformed
active chains: 534 comparisons against existing C89 record/list
checks. The Python-only run tests the declarative positive witnesses
and quota algebra; the intentionally malformed fixtures' rejection
is checked in library mode. In the quota witness five limits,
five supplied capacities and all admissible initial counts and
bounded subsequent occupancies give 325101 states, 646112
successful elementary transitions, no machine-overflow domain.
These are constructed states, not game data or a probability model.
The existing C89 object suite: 12883 checks, 0 failures.
No actual DGSS/installation data, original game or port runtime
tested in this increment. Next: render-derived targeting/danger
caches and their consumers across a save/load boundary, separating
persistent identity evidence from newly generated render histories.
