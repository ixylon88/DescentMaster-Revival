# D1 Registered v7: initial player object sphere contacts

[PR #249](https://github.com/ixylon88/DescentMaster-Revival/pull/249),
follow-up to [PR #248](D1_PLAYER_SPECIAL_FACE_CONTACT.md) and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

This increment qualifies the vector-to-sphere arithmetic and the
first **recorded nonweapon** candidate subset of the local player's
initial exact maximum ordinary frame (13107 raw). It is not a continuous
two-body simulation, a complete object scan at runtime, or a hit response.

## Source evidence

Pinned DOS source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
The optional probe verifies seven earlier mask source files and six
additional blobs and working files. The [ordinary contact contract](D1_PLAYER_ORDINARY_FACE_CONTACT.md#source-evidence-and-scope)
contains the original rounded integer root proof.

| Source / lines | Exact Git blob | Evidence |
|---|---|---|
| [FVI.C 658–708](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L658-L708), [835–848](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L835-L848), [1054–1093](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1054-L1093) | `b80747581e13ce2c2af220b410a66d2cd896d925` | Vector-sphere routine, radius reductions, candidate filters and nonzero return test |
| [FIX.ASM 1163–1250](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1250), [1327–1330](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1327-L1330) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` | long_sqrt, fix_sqrt = integer root followed by left shift eight |
| [VECMAT.ASM 519–624](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L519-L624), [660–695](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L660-L695) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Rounded magnitude, normalization, saturating dot |
| [ROBOT.H 136–173](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/ROBOT.H#L136-L173), [BM.C 137–140](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/BM.C#L137-L140) | `348df42c7122178906a5cd9ca2f56ad3f080a4d8`, `07f0c5dc309cbe5afad84d82c0836b707683d99e` | Raw Robot_info attack_type, PIG table read |
| [COLLIDE.C 1978–2033](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1978-L2033), [LASER.C 143–173](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L143-L173) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c`, `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Collision pair table, weapons' relation and time predicate |
| [STATE.C 943–971](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L943-L971), [OBJECT.C 1185–1203](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1185-L1203) | `49acde87f394f336ab9167b3970d701ad7494204`, `abecf7abceb472073d56a69375a301185520a731` | Rebuild per-segment object chains, head insertion |
| [PHYSICS.C 630–749](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L630-L749) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Initial query with object checks, empty ignore list |

## From two spheres to a ray

![Radius sum, closest point, coarse root and special return](../research/figures/d1-player-object-sphere.svg)

For this individual sweep, the target center S is fixed, while the
mover's center travels from A to B. The source adds reduced mover
radius and reduced target radius, then tests a single sphere of
that combined radius R. The original size is the saved size (object
raw +66). The selected target robot's declared PIG row (486 bytes,
byte 297, table starts at 38444 in the Registered layout) supplies
attack_type. **Any nonzero byte** selects (size*3)/4, with checked
signed *3 before /4. For player/player each radius is halved
separately before the sum. Other modeled nonweapon pairs use full
radii. Negative sizes, unsupported arithmetic or combined sum beyond
signed32 hold; do not silently clamp. Other movers and cooperative
weapon reductions are not applied by this reader.

For Q=65536, D=B-A, w=S-A, M=rounded vector length(D),
u=normalized D, s=dot(u,w) (one wide accumulation, signed shift,
original saturation). The algorithm preserves the order:

- If M=0, compute rounded length(w), write A, return that
  distance if strictly less than R, else 0. Coincident centers
  therefore return zero even when R>0.
- If s<0 return zero without evaluating M+R.
- Otherwise check signed M+R; if s>M+R return zero.
- X=A+fixmul(u,s), d=rounded length(X-S). No clamping of s here.
  If d>=R (including an exact tangent), return zero.
- On the reached interior branch separately form
  `n=floor(R²/Q)-floor(d²/Q)` with checked signed shifted products.
  The radius-square boundary is exactly
  `floor(sqrt((MAX32+1)*Q-1))=11863283` raw. The next raw value
  yields 2147483936 rather than a signed result; the boundary itself
  yields 2147483574. This is not a blanket radius bound: the branch
  can return before the squares.
- The original `fix_sqrt(n)=256*nearest_integer_sqrt(n)`. If
  k=floor(sqrt(n)), the rounded integer root is k+(n>k*(k+1)).
  This differs from a full-resolution fixed root sqrt(n*Q).
  Use the established long_sqrt domain (nonnegative signed32).
- t=s-fix_sqrt(n). If t<0 **or** t>M, write A and return raw 1.
  Otherwise write P=A+fixmul(u,t) and return t. This includes t=0:
  the original caller's `if(d)` ignores the computed point. Raw 1
  is also a possible ordinary distance; do not interpret it as a
  uniquely distinguishable geometric hit type.

Example A=(0,0,0), B=(10Q,0,0), S=(5Q,3Q,0), R=3Q:
strict equality yields zero/no point. Increasing R by one raw value
gives n=6 and historical shorten=512 raw (not about 627); returned
point is (5Q-512,0,0). With S=(3Q,0,0), R=3Q, entry t=0 writes A
and returns zero. S=(Q,0,0), R=3Q produces the start sentinel 1.
S=(11Q,Q-1,0), R=Q produces a past-end sentinel 1 as well, even
though the mathematical crossing can lie beyond the finite sweep.
The source comment about being inside is not a proof of containment.

## Snapshot integration

The shared C89 diagnostic retains original return value and whether
a point was assigned, even for zero. Failure to qualify arithmetic is
separate. Reuse checked arithmetic and limb magnitude/nearest root;
no float or native 64-bit C type. Individual older PIG summaries and
entry points keep their layouts. The combined ResourceSet grows a
30-byte optional attack selector; C/Python callers use matching
headers/layout, with no second PIG open. Only declared robot rows
populate the array (failure clears it).

After ordinary structural/object/resource/position/wall contact
diagnostics and target-related validation, revisit the bounded saved
object block if the local center is accepted and there is motion at
the exact 13107 frame. Compare saved segment IDs, not stale next/prev.
Skip self, pending death, other segments and disabled pairs. Model
robot (2), hostage (3), player (4), powerup (7), control center (9),
clutter (11). The source also enables the weapon pair, but its
parent/signature/proximity-age predicate and other consumers are
explicitly deferred. The reader does not interpret fake wall objects,
multiplayer/cooperative runtime mode or later recursive candidates.
The original scans objects **before** walls; the editor preserves
existing earlier diagnostic precedence, not source hit ordering.
No hit choice, object position update or collision response is simulated.

Two UNSUPPORTED holds:
- `player FVI object radius profile`: invalid radius or unsafe raw
  reduction/sum.
- `player FVI object sphere profile`: unsupported reached sphere
  arithmetic (including square, displacement, sample or length).

Report the end of the relevant target record, regardless of whether
that record precedes or follows the player; earlier read-only preview
is unchanged. Existing six exact maximum destination-mask radius
boundary controls retain their mask arithmetic but now hold later on
the target radius sum. No new claim for shorter frames.

## Evidence and limits

[Reproduction](../../modern/tools/README.md#d1-player-object-sphere-contacts).
Local GCC 14.2 strict C89/UBSan: 103 arithmetic, 81 point, 445 structure,
1486 PIG checks. Python 3.12.16: 24,013 primitive cases, including
4,997 coarse-root differences, 34 zero returns with computed points
(on moving branch), 4,593 before-start and 32 past-end sentinels,
4,815 arithmetic holds; 12,000 radius comparisons (9,486 holds).
24 new streaming cases (including exact square boundary, raw attack
selectors 1 and 255, pending/excluded target and both record orders),
8 additional installation observations (3 holds, 5 Incomplete
controls; total 224), input bytes preserved and unchanged preview.
Combined PIG differential: 32 PIG observations, 768 prior summary
comparisons, 28 integrated snapshots, 3 geometry/candidate comparisons.
The new independent Python oracle was run locally; the CI workflow is
unchanged. Native Windows preflight and coherent V3 recovery additions
run in existing CI steps; see PR for the actual status.
No private save or original-game execution in this increment.
No production write authorization. Weapon candidates/ancestry,
shorter frames, recursive portal traversal, final hit selection and
response remain open.
