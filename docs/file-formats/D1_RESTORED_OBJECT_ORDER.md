# D1 DGSS v7: reconstructed segment-object order and collision ties

Research increment for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #261](https://github.com/ixylon88/DescentMaster-Revival/pull/261),
after [#259](D1_SAVE_OBSERVATION_BOUNDARY.md) and
[#260](D1_RESTORE_TEMPORAL_STATE.md). Extends the local sphere arithmetic
of [#249](D1_PLAYER_OBJECT_SPHERE_CONTACT.md) and builds on the
[slot lifecycle and signature findings of #177](D1_EXPLOSION_TARGET_UNION.md#slot-identity-signature-reconstruction-and-index-only-explosion-targets-pr-177).
Scope: ordinary supported registered DOS in-level load, bounded
single-player, local candidate scan. No full FVI/physics simulation
or production validation changes.

## Pinned source

Revision [`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The witness checks the prior 13 blobs and two additional source
blobs (Git objects and working copies).

| Source | Blob | Evidence |
|---|---|---|
| [OBJECT.H 236, 402–418](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L402-L418) | `8eba158be8a009a3813251c8ef04caabeb542788` | 350 slots; separate links, segment, arena position, size |
| [SEGMENT.H 185–195](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/SEGMENT.H#L185-L195) | `9633bb7e7126795d6759d87bd241d204ccf155a5` | Segment list head |
| [STATE.C 707–710, 728–735](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L707-L735) | `49acde87f394f336ab9167b3970d701ad7494204` | Raw object table; side data, no segment object heads |
| [STATE.C 926–970](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L926-L970) | same | Clear heads; reset objects; read table; clear next/prev/segnum and relink occupied slots in ascending order |
| [OBJECT.C 1185–1234, 1863–1871](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1185-L1234) | `abecf7abceb472073d56a69375a301185520a731` | Head insertion; unlink/relink |
| [OBJECT.C 1052–1067, 1246–1285, 2034–2069, 2126–2143](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1052-L1067) | same | Rebuilt free suffix, LIFO release, increasing slot visits, reset unused slots |
| [FVI.C 666–723, 835–849](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L666-L723) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Vector-sphere distance, raw 1 sentinel, radius sum |
| [FVI.C 1022–1093, 1187–1212, 1230–1237](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1022-L1093) | same | Strictly smaller distance wins; local list before walls/recursion |
| [FIX.ASM 1163–1250, 1327–1330](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1250) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` | Rounded integer root, then shifted eight bits |
| [LASER.C 143–174](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L143-L174) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Nonweapon pair not related by laser ancestry |
| [COLLIDE.C 1978–2020](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1978-L2020) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Player/robot collision enabled |
| [PHYSICS.C 728–749, 961–999](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L961-L999) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | FVI use and chosen-object dispatch; conditional ignore/retry |

## Three different orders

1. **Physical array / object update**. Index is the slot identity;
   the ordinary movement pass visits occupied, unflagged records
   in increasing index order after the pending sweep, subject to
   mutations during the pass. Loading does not rearrange existing
   occupied record indices. Do not equate this visit order with
   the order of segment-local collision enumeration.
2. **Per-segment linked list**. Each record stores signed next/prev
   (+6/+8) and segnum (+14) in its 264-byte disk representation.
   During regular play, object insertion (including entering a new
   segment) puts that object at the front of the segment list.
   The historical list order therefore need not agree with slot
   order. DGSS writes all records but does not independently
   serialize the segment head fields. The supported loader clears
   all segment heads, saves each segnum, clears next, prev and
   segnum; for every non-OBJ_NONE record calls obj_link in ascending
   slot order. Each call inserts at the head. Thus immediately
   after the ordinary rebuild, a segment with occupied slot set
   S has exactly the descending enumeration sorted(S, reverse=True).
   This includes pending occupants (they are not free), even
   though the collision scan skips them. Empty records are not
   linked; stale free-record segnum and links are discarded.
3. **Free-list allocation order**. #177 already established LIFO
   normal release and ascending free suffix after special_reset_objects,
   including slots beyond the saved prefix. A synthetic occupied
   set {0,2,4,5,7} can have free-stack order 3,1,6,... after ordinary
   release of 6,1,3. Following reconstruction the next free slot
   is 1 instead of 3, **before** any new sweeps or allocations.
   This can affect future array-visit order indirectly. The signature
   high-water calculation and its limitations are covered in #177;
   the present result does not assert normal stale parent signatures
   collide with freshly assigned signatures.

The restoration rule is about derived segment links, not attachment
chains (+16 and explosion control union), which have their own
structural checks. The core already evaluates saved segment IDs
rather than the stale next/prev links for the snapshot contact
profile. Do not turn old order into a strict file acceptance
condition or rewrite it to make it look like the loaded order.
We still preserve all unedited bytes and check occupied segment
indices against installation geometry.

## Strict local minimum

For the starting segment's FQ_CHECK_OBJS pass, FVI visits the
segment head and successive next fields, skips pending death,
self, ignored, related and disabled pairs; it applies the relevant
object-specific radius and attack-type rules. The reached sphere
primitive returns d in raw 16.16. Within our bounded nonnegative
domain, closest_d starts at INT32_MAX. A nonzero d strictly less
than closest_d updates the winner; equal d does not. Thus for
the processed, eligible candidates with 0<d<INT32_MAX, choose the
first occurrence of the minimum. No eligible distance returns
no local winner. This does not model negative/overflowed or
unqualified arithmetic and does not guarantee a final hit:
walls/portal recursion, later FVI validation and the response may
change the result. The ordinary physics path dispatches the returned
object index to collide_two_objects if HIT_OBJECT survives, and
may retry with an ignore-list update if its conditions are met.
It does not dispatch all equal-distance objects simultaneously.

Strictness alone proves that permuting candidates cannot change
the minimum raw distance, but can change the winning identity
when at least two eligible candidates share that minimum. If
there is one unique minimum and identical inputs, its slot is
independent of this local list order.

## Exact fixed-point plateau

Let Q=65536. Give a local player sweep A=(0,0,0), B=(10Q,0,0).
Supply two eligible nonattack robot targets, each radius Q with
mover radius Q (sum R=2Q). No nearer wall/recursion, no other
intervening mutation; the actual geometry/resources and movement
reachability in a real level are deliberately not supplied.

For S=(5Q,y,0) with y>=0, projection s=5Q and perpendicular
length y are exact on this axis. The D1 sphere routine obtains

    n = 4Q - floor(y*y / Q)
    k = nearest_integer_sqrt(n)
    d = 5Q - 256*k

The last step is the coarse DOS fixed-square-root rule from #249,
not a floating-point exact sphere intersection. In the interior
moving branch, the root k=443 holds exactly for

    442*443 < n <= 443*444

which implies

    65494 <= y <= 65935

(442 integer offsets, inclusive). Every one yields raw d=214272
and point (214272,0,0). At y=65493 or 65936 the result is 214016
or 214528 respectively. The sign of the perpendicular coordinate
does not matter in this symmetric setup. All these points are
inside the finite sweep and the supplied radii are qualified.
In exact continuous geometry the positive entry distance
5Q-sqrt((2Q)^2-y^2) is strictly increasing for 0<y<2Q.

| Slot | Center, fixed units divided by Q | Raw returned d |
|---:|---|---:|
| 2 | (5,+1,0) | 214272 |
| 5 | (5,-65935/65536,0) | 214272 |

Slot 2 has smaller absolute perpendicular offset, hence earlier
exact continuous entry, but both have the same historical returned
distance. Synthetic segment 0 originally has chain 2→7→5→0
(slot 2 has reentered; 7 is pending, 0 is the mover);
segment 1 holds slot 4. Slots 1,3,6 are holes. After load, chain
0's enumeration becomes 7→5→2→0, segment 1 remains 4.
Both chains are consistent with the same occupied indices,
segment IDs and positions. The local collision scan skips 7
and 0; therefore it visits (2,5) before vs (5,2) after
reconstruction. The winning local candidate changes 2→5 at
the **same raw distance**. With both targets supplied as eligible,
the strictly nearer real geometric candidate is no longer the
first returned raw tie. This is not a claim about a stock level,
reachability of a particular gameplay configuration, observed
modified damage, or guaranteed final collision outcome.
An additional raw-1 sentinel example uses two supplied axial
overlaps with centers Q and Q+100, R=2Q, both report 1 and A.
Those also tie even though the centers differ; a raw 1 is not
uniquely distinguishable as that sentinel in all circumstances.

## Reproduction

From repository root, git, Python 3 (tested 3.12.16),
GCC-compatible compiler (tested GCC 14.2.0) and separately
obtained original checkout at pinned revision (set
ORIGINAL_SOURCE to its path):

```sh
B=$(mktemp -d)
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c -o "$B/math.so"
python3 modern/tools/verify_d1_restored_object_order.py --source "$ORIGINAL_SOURCE" --library "$B/math.so"
python3 modern/tools/verify_d1_restored_object_order.py
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_normal.c modern/tests/test_d1_normal.c -o "$B/normal-tests"
"$B/normal-tests"
```

Expected: 15 source blobs and files matched. Eight synthetic packed
record excerpts plus count (2116 bytes, not a complete or valid
DGSS). 442 plateau values plus two adjacent boundaries, two
asymmetric candidate comparisons and two raw-1 overlaps:
448 comparisons with the existing C89 primitive when supplied,
reusing the independent #249 integer oracle. Also 6000 paired
local reductions across permutations of three supplied slots,
five raw distances, eight eligibility masks: 228 change winner
identity and only on equal minima; every raw minimum is invariant.
This finite constructed matrix is not a probability/sample
of actual game outcomes. Existing normal suite: 112 checks,
0 failures. Pure Python witness also passed. No original runtime
or actual save tested, no new rule or production code, no port
changes. Next: distinguish preserved attachment topology and
runtime bookkeeping from segment chains, particularly subsequent
mutation and cache consumers. The eventual full validation remains
independent of exact engine replay.
