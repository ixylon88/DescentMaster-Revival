# D1 Registered v7: orientation normalization prerequisites

[PR #243](https://github.com/ixylon88/DescentMaster-Revival/pull/243), follow-up to [cyclic banking and multiplication](D1_PLAYER_BANKING_ORIENTATION.md).
The new snapshot gate qualifies the arithmetic domain of the reconstruction
and proves its forward input nonzero for the supported profiles. It is
not an exact simulation of the next frame, an orthonormality verdict,
or a replacement for the engine's normalization.

## Source and layout

Original DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
The accompanying source probe verifies the nine exact blobs, including
the previous eight from the banking contract and FIX.INC. In particular:

| Source / relevant lines | Git blob |
|---|---|
| [PHYSICS.C 302–309](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L302-L309), [455–549](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L455-L549) | `604b1fbc8448004ef84a8854af2d1d0951a66397` |
| [VECMAT.ASM 585–626](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L585-L626), [699–774](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L699-L774), [1036–1133](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L1036-L1133) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` |
| [FIX.ASM 928–945](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L928-L945), [1163–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L1163-L1323) | `b7d5498fdd115669902d87ad84b7833f72abf0ac` |
| [FIX.INC 74–85](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC#L74-L85) | `3a3517d114e8f76c163c2bf08857df04e57abf3d` |

Packed object +30..65 is the column-major orientation A=(r,u,f),
nine raw 16.16 words. `check_and_fix_matrix` passes the updated
forward and up columns, not the right column, to the vector-to-matrix
constructor. Conditions for this new check are the same as the
previous multiplication gate (referenced local physics player,
not pending removal, any nonzero rotational velocity/thrust field).
A dormant orientation is not a new unconditional rejection.

## Normalization and fallback

Let Q=65536, S=2147483647, floor-shift M(a,b)=floor(ab/Q).
The length calculation accumulates three signed squares in two
32-bit limbs and calls the DOS long/quad Newton square root:

    N = x²+y²+z²
    m = nearest_integer_sqrt(N)
    normalized_i = trunc(Q*v_i/m), if m != 0.

For nonzero vectors m >= max(|v_i|); the truncating signed IDIV
then yields each component within [-Q,Q]. A nonzero integer vector
also has m <= sum |v_i| <= 3 max |v_i|, so at least one normalized
component survives. If N=0, the original in-place normalization
returns zero magnitude, without division.

The up-vector branch is a Gram-Schmidt-like reconstruction:
normalize f to z, normalize u to y, form x=y×z with one wide
difference and floor shift per component, normalize x, then form
y=z×x. Cross products of normalized components have magnitude
at most 2Q and squared magnitude less than (4Q)². Hence the
later normalization and cross stages stay far inside the signed
root/quotient envelope. No claim of exact orthogonality is made.

If u is zero or the **quantized** first cross product is zero,
the source falls back to forward alone and normalizes z again.
For z.x=z.z=0 (straight up/down) it constructs right=(Q,0,0)
and up=(0,0,-sign(z.y)*Q). Otherwise it normalizes
right=(z.z,0,-z.x) and computes up=z×right. The horizontal
projection is nonzero by that branch's condition. Zero forward
instead reaches the zero-length failure path, leaving no established
output basis for the caller's assignment. It must not be treated
as a valid fallback. The source also has a right-vector branch not
called by this particular consumer.

![Orientation normalization and separate zero-forward and fallback branches](../research/figures/d1-player-orientation-normalization.svg)

Tiny raw input can be numerically safe and still not yield an
exact unit vector: (1,1,1) has rounded raw length 2, hence
normalized components (32768,32768,32768), length sqrt(3)/2
in real units. This is one reason the check must not promise
perfect orthonormality, even when it has established safe arithmetic.

### Root domain (sufficient, not maximal)

If N <= S², the unsigned wide sum is nonnegative signed-64,
the rounded root is at most S, and signed division by a positive
root is representable. Three squares of S fit unsigned 64-bit,
so the common C89 limb implementation can test this bound without
host wide integer support or overflow. A zero sum is arithmetically
safe but not a forward direction.

The pinned source guess table is max(1,floor(sqrt(i))) for i=0..255.
For the longword branch (N<2^31), the probe checks the largest
initial quotient for every possible leading-byte bucket against
the 16-bit DIV range. For 2^31..2^32-1 the quad initial guess is
65536 and the quotient fits 32 bits. Above that range the high-byte
guess g is at least half the real root and no greater than the
root, so the first quotient is less than 2S+1. After an integer
Newton step the guess is at least floor(sqrt(N)); with r that
floor the quotient is at most r+2, within the respective unsigned
DIV range. At convergence the source tests equal quotient/guess
or the adjacent/stable integer guess and remainder. At r the
boundary between rounded results r and r+1 is N=r(r+1):
the rounded root is r for N<=r(r+1), otherwise r+1. The source
model tests this including root limits and byte transitions.
The envelope is deliberately sufficient: some N just above S²
can still round to S.

## Qualifying the inputs after the three angle products

The existing multiplication check provides each output component
of row i with integer bound B_i. All columns, including f and u,
therefore satisfy sum of squares <= sum B_i². The new range
predicate requires sum B_i² <= S² once, using the existing wide
arithmetic. This protects both input normalizations for every
ordinary angle choice, not only separate single components.

Availability of a nonzero forward direction requires a different
proof. A matrix of all zeros remains zero under all products.
If the saved angular velocities are each in [0,5] and no thrust
is applied (zero drag, clear thrust flag or zero torque vector),
the preceding contraction preserves that range and floor(v*F/Q)
is zero for all ordinary F<=13107. Both pure-bank products leave
the forward column exactly unchanged. Thus a nonzero saved forward
qualifies this branch regardless of an absent or parallel up
vector. If it is zero, the consumer has a definite zero-forward
failure under the specified snapshot assumptions. This is not
a claim that other consumers can use the degenerate orientation.

For the other ordinary angular paths the proof uses a sufficient
conditioning certificate, not an actual orthogonality requirement.
For the raw A, require:

    each |A_ij| <= 2Q
    (A^T A)_ii >= Q²/2
    |(A^T A)_ij| <= Q²/8  (i != j).

The raw Gram products are exact, accumulated without shifting or
floating point. From 2|v_i*v_j| <= v_i²+v_j²,

    ||A v / Q||² >= (1/4) ||v||².

Thus the minimum singular value of A/Q is at least 1/2.
The component restriction only bounds the certificate's domain.
It is not a declaration that all other matrices are corrupt.

The source probe exhausts all 65536 angle phases and verifies
max(|sin|,|cos|)>=Q/2. For the general rotation's raw forward
column (M(sin h,cos p), -sin p, M(cos h,cos p)), its norm is
at least Q/4: either |sin p|>=Q/2 or |cos p|>=Q/2 and at least
one heading component has magnitude >=Q/2. An optional preceding
pure-bank matrix B/Q scales the right/up plane by norm(sin b,cos b)/Q
>=1/2 and leaves the third coordinate unchanged. Therefore the
ideal real product of the saved A/Q, optional B/Q and the raw
forward column has norm >=Q/16. The first fixed-point matrix
multiply, if present, introduces less than one raw unit of error
per coefficient; the raw forward column entries are <=Q. Including
the last shift, each forward result differs from the ideal by
less than four raw units. The total Euclidean error is less than
4sqrt(3), far below Q/16=4096. The final bank leaves this forward
column unchanged. The nonzero proof therefore holds for all the
declared phase choices, independently of the actual bank update.

## Shared predicate, diagnostic distinctions and evidence

- `player orientation normalization range` (UNSUPPORTED/3):
  the composed row-square budget exceeds the sufficient signed
  root envelope. It is not proof of actual overflow.
- `player orientation zero forward` (REFERENCE/7): all-zero
  matrix or invariant zero forward from the stationary-phase path.
- `player orientation forward profile` (UNSUPPORTED/3): neither
  the stationary-phase proof nor the conditioning certificate
  establishes a nonzero forward for every ordinary phase.

The earlier multiplication/integration checks run first and keep
their diagnostics. The implementation uses the existing 32-bit
limb arithmetic, no trig tables, new reads, dynamic allocation or
file modifications. The public fixture now specifies an identity
orientation for its synthetic player instead of an implicit zero
matrix. Previous matrix-budget regression cases retain the exact
earlier hold where applicable; previously accepted degenerate
matrix cases now correctly receive the more specific normalization
diagnostic. No new write authorization.

Reproduce the strict C89/UBSan commands in the
[resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence),
and the [normal arithmetic instructions](../../modern/tools/README.md#portable-normal-and-plane-arithmetic),
plus:

    python3 modern/tools/inspect_d1_banking.py <pinned-original-source-checkout>
    python3 modern/tools/verify_d1_orientation_normalization.py

Local GCC 14.2.0: 445/445 structure; 62/62 shared arithmetic/normal
checks; 20000 geometric normal and 40000 plane-distance comparisons;
68 new streaming snapshot cases, prior 141 row-budget cases and
earlier streaming regressions; 182 installation observations
(4 new holds and 4 incomplete controls); direct/guarded review,
37 recovery-pair observations with 66 single comparisons, and
guarded-stage checks all passed. Python 3.12.16: 165906 source-Newton
root comparisons and 12022 basis reconstruction models; nine exact
source blobs, 256 root guesses plus leading-byte quotient bounds,
65536 phase pairs and pure-bank matrices, 12000 prior row samples
and 12000 new conditioned forward-column samples. These are models
and synthetic fixtures, not original-executable tests. The public
root/basis model is also in the Linux CI. Native V2/V3 preparation
and activation each add three definite zero-forward holds;
coherent V3 receipt recovery adds six. CI on implementation commit
`147df473556a2a867ed73258884f6af585201ee4`:
[modern GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837098)
and [legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837577)
passed. The [Linux job log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837098/job/156706531705)
reports 445 structure and 62 normal/shared arithmetic checks without
failures, 68 normalization snapshot cases, and 165906 root plus 12022
basis reconstruction model comparisons. The
[MSVC native log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50780837098/job/156706531191)
reports 445/445 structure checks and:

| Native matrix | New normalization holds | Total observations |
|---|---:|---:|
| V2 continuous preparation | 3 | 107 |
| V3 continuous preparation | 3 | 163 |
| V2 forward activation | 3 | 111 |
| V3 forward activation | 3 | 188 |
| V3 coherent receipt recovery | 6 | 251 |

All twelve new native preflight holds preceded creation or rotation;
all six coherent-receipt cases held.

Next: qualify remaining actual-frame/control and linear physics/timing
consumers. Exact output orthonormality, other object roles, consumers
outside this rotational path, true combined future frames and
additional original-game testing remain open. No production write support.
