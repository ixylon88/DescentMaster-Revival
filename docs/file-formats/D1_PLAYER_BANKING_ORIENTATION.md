# D1 Registered v7: cyclic banking and orientation multiplication

[PR #242](https://github.com/ixylon88/DescentMaster-Revival/pull/242), follow-up to [ordinary local-player rotation integration](D1_PLAYER_ROTATION_INTEGRATION.md).
This qualifies the angle arithmetic and supplies a sufficient, conditional
range envelope for the orientation multiplication path. It does not
simulate the next frame, certify that a matrix is orthogonal, or qualify
the subsequent normalization.

## Pinned source and saved layout

Original DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
the read-only [source probe](../../modern/tools/inspect_d1_banking.py)
checks the exact eight blobs without copying or publishing table data.

| Source / lines | Exact Git blob |
|---|---|
| [PHYSICS.C 269–272, 302–309](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L269-L309), [404–425](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L404-L425), [455–549](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L455-L549) | `604b1fbc8448004ef84a8854af2d1d0951a66397` |
| [OBJECT.H 280–316, 402–429](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L402-L429) | `8eba158be8a009a3813251c8ef04caabeb542788` |
| [GAME.C 1283–1298](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1283-L1298) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` |
| [FIX.H 72–90](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L72-L90) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb` |
| [FIX.ASM 87–407](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L87-L407), [967–994](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L967-L994) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` |
| [VECMAT.H 170–179](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.H#L170-L179) | `af173a6e46e2526ed8bf15abb08509b9bb9a6299` |
| [VECMAT.INC 126–143](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.INC#L126-L143) | `c2b7dcc6d0f5fd2bb6da8e2265b10ca890b45d37` |
| [VECMAT.ASM 888–968](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L888-L968), [1269–1289](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1269-L1289), [1375–1410](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1375-L1410) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` |

Packed 264-byte object: orientation +30..65 (three columns rvec,
uvec, fvec of three signed 16.16 words); turnroll +154 (signed 16-bit
phase), physics flags +156 (PF_TURNROLL = 1). The same referenced
local OBJ_PLAYER, MT_PHYSICS, not pending removal and at least one
nonzero rotation velocity/thrust component are necessary to enter
the source path. Unlike the inner integration, orientation is also
active with drag zero or PF_USES_THRUST clear. Nonzero bank alone
does not bypass the source's six-component early return.

## Cyclic angle arithmetic

Use Q=65536, M(a,b)=floor(ab/Q). A fixang is a phase in Z/QZ.
The target DOS narrowing retains the low 16 bits; the signed
representative is

    A(n) = ((n+32768) mod 65536)-32768.

The interpolation uses the **unsigned high and low bytes**, not a
signed lookup index. Thus +32767 and −32768 are adjacent phases, separated by
360°/65536 ≈ 0.00549°.
A value outside signed 16 bits before angle narrowing is not a
reason to hold a candidate. This is target-machine semantics;
the validator does not rely on implementation-defined host casts.

With the integrated rotational velocity v in signed 32-bit range,
each increment M(v,F) is representable for ordinary F=436..13107.
Even the largest magnitude is at most 429490176. Only the phase
A(M(v,F)) is passed to the rotation constructor.

Bank target t = A(-M(v_y,0x2762)); the signed intermediate before
phase narrowing is in [-330366975,330366976], so the negate is
safe even at the signed velocity endpoints. For old bank b:

    d = A(t-b)
    c = M(0x2000,F) = floor(F/8), in [54,1638]
    s = max(-c,min(c,d))
    b_new = A(b+s).

The source's signed subtraction is promoted to the original 32-bit
int; the magnitude of the signed 16-bit delta is at most 32768,
and labs operates on a long. The final addition is also representable
as a signed 32-bit value. The tie at the antipode (d=-32768)
takes the negative direction. For example old b=32767, target
t=-32768, produce d=+1 and reach the target in one raw angle step.
Conversely old=-32768, target=32767 yields d=-1. Neither is an
arithmetic overflow. PF_TURNROLL controls target update, not
removal/reapplication of a stored nonzero bank.

![Cyclic bank and orientation row envelope](../research/figures/d1-player-banking-orientation.svg)

## A sufficient envelope for all three matrix products

The source obtains its trigonometric pairs from 1.14 table words
in [-16384,16384]; interpolate between adjacent values by a
nonnegative 8-bit fraction and multiply by four. Thus every sin/cos
result is in [-Q,Q], including all phase endpoints, with exact
sine zero and cosine Q at phase zero. The source probe exhausts
all 65536 phases and verifies the bounds and pure-bank structure.

Examine each mathematical row (r,u,f) of the orientation (the
stored basis vectors are columns). In the general angle constructor
four coefficients in the first two columns may be sums/differences
of two bounded products, so their magnitude is at most 2Q.
The other five coefficients are each at most Q. More precisely,
the coefficient-magnitude bounds in units of Q are

    R <= [ 2  2  1 ]    pure bank <= [ 1  1  0 ]
         [ 1  1  1 ]                 [ 1  1  0 ]
         [ 2  2  1 ]                 [ 0  0  1 ]

where inequalities are entrywise absolute-value bounds. Each dot
uses three signed wide products accumulated **before one shift**,
not the sum of three individually rounded products. Therefore:

- A pure bank bounds its first two output magnitudes by |r|+|u|
  and leaves f unchanged.
- The general rotation bounds its first two outputs by
  2|r|+|u|+2|f| and its third by |r|+|u|+|f|.
- The final pure bank, if used, bounds the new first/second output
  by twice the previous first/second bound.

Let S=2147483647. Reserve a symmetric integer magnitude budget
for every intermediate prefix of the path:

| Saved state | Sufficient weighted row envelope |
|---|---|
| old bank zero, PF_TURNROLL clear | 2|r|+|u|+2|f| <= S |
| old bank zero, PF_TURNROLL set | 4|r|+2|u|+4|f| <= S |
| old bank nonzero, regardless of PF_TURNROLL | 6|r|+6|u|+4|f| <= S |

The final expression in each row dominates earlier bounds. Each wide
partial sum is also bounded by Q times the relevant integer budget,
well within signed 64-bit range. Flooring a ratio with an integer
symmetric bound cannot cross that bound. The C89 implementation
subtracts weighted magnitudes from S using a division guard before
multiplication; no 64-bit host integer, trigonometric table, new
resource reads or floating point. At most nine checked terms.

These are sufficient bounds, not the exact set of possible output
overflows: coefficients are correlated, and a particular saved
state might have much smaller actual products. A failure is
**UNSUPPORTED (3)**, `player orientation multiplication profile`,
not REFERENCE or corruption. This wide numeric envelope deliberately
does not demand perfect orthonormality; a degenerate or zero matrix
can fit the magnitude budget. No axis is dropped, transposed or
modified. A separate study must qualify the original
check_and_fix_matrix path, zero/parallel vectors, normalization and
potential fallback, and other orientation consumers.

## Regression evidence

Reproduce the strict C89/UBSan build and seven local regression
commands in the [resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence),
plus the read-only source probe:

    python3 modern/tools/inspect_d1_banking.py <pinned-original-source-checkout>

Local Python 3.12.16: eight exact source blobs, 321 table words within
signed 1.14 unit range, 65536 interpolated phase pairs, 65536 pure-bank
matrices, 12000 sampled combined row products. The source probe's
angle triples and old/new bank phases are independently sampled; this
is not an exhaustive product-space or an original-executable test.
The public streaming oracle additionally checks 131072 cyclic bank
transitions (all relative phases at both ordinary step endpoints)
and 141 orientation row-budget fixtures: all mathematical rows and
columns, both signs, last passing/adjacent held weighted terms,
combined terms, old bank and flags, inactive/nonlocal controls,
zero drag, and extreme representable phases. The signed +2147483648
word cannot be represented, so it is not a case.

Local GCC 14.2.0 strict C89/UBSan: 445/445 structure checks;
174 installation observations (five new holds and six incomplete
controls). Previous streaming cases, direct/guarded review,
37 recovery-pair observations with 66 single comparisons, and
guarded-stage checks also passed. All fixture bytes preserved.
Native V2/V3 preparation and activation matrices add three holds
each; coherent V3 receipt recovery adds six. CI on implementation commit `59e326202d9a10353c5d220bbfc2c1698c917a3e`:
[modern CI (GCC/Linux, MSVC/x86)](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50777129193)
and [legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50777129178)
passed. The [native MSVC log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50777129193/job/156693964717)
reports 445 structure checks, zero failures, and these matrices:

| Native matrix | New orientation holds | Total observations |
|---|---:|---:|
| V2 continuous preparation | 3 | 104 |
| V3 continuous preparation | 3 | 160 |
| V2 forward activation | 3 | 108 |
| V3 forward activation | 3 | 185 |
| V3 coherent receipt recovery | 6 | 245 |

All twelve new native preflight holds preceded creation or rotation;
all six coherent-receipt cases held. No new private game-data or
executable tests.

Continued in [orientation normalization prerequisites](D1_PLAYER_ORIENTATION_NORMALIZATION.md):
the square-root and cross-product domain, the forward nonzero proof
and the up-vector fallback. Exact output orthonormality, other
consumers and the actual combined frame remain open.
