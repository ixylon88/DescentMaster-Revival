# D1 Registered v7: ordinary player linear integration and first destination

[PR #244](https://github.com/ixylon88/DescentMaster-Revival/pull/244), follow-up to [rotation integration](D1_PLAYER_ROTATION_INTEGRATION.md)
and [orientation normalization](D1_PLAYER_ORIENTATION_NORMALIZATION.md)
for [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
This is a conditional, read-only snapshot prerequisite, **not** a
trajectory, intersection or collision simulation.

## Pinned source and packed fields

Original D1 DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
the exact Git blobs were checked against this checkout:

| Source / lines | Blob | Evidence |
|---|---|---|
| [PHYSICS.C 450, 578–600, 628–680, 687–749](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L578-L749) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Rotation first, independent linear early return; raw drag, thrust, partial step, displacement and first FVI |
| [OBJECT.H 280–316, 345–355, 402–429](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L280-L316) | `8eba158be8a009a3813251c8ef04caabeb542788` | Movement union and flags |
| [OBJECT.C 1918–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1918-L2005) | `abecf7abceb472073d56a69375a301185520a731` | Control before movement; pending removal |
| [GAME.C 1283–1298](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1283-L1298) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Ordinary FrameTime clamp; debug overrides separate |
| [FIX.H 72–118](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L72-L118), [FIX.INC 74–85](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC#L74-L85) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb`, `3a3517d114e8f76c163c2bf08857df04e57abf3d` | Signed fixed division, multiplication and rounding |
| [VECMAT.ASM 275–285, 331–379](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L331-L379) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Independent vector component addition/scaling |

Offsets relative to a 264-byte object record (all vector components
and mass/drag/brakes are signed 16.16 raw 32-bit words):

| Field | Offsets |
|---|---|
| Position | +18, +22, +26 |
| Linear velocity | +94, +98, +102 |
| Linear thrust | +106, +110, +114 |
| Mass, drag, brakes | +118, +122, +126 |
| Physics flags (unsigned 16-bit) | +156 |

Only the referenced local OBJ_PLAYER with MT_PHYSICS and without
OF_SHOULD_BE_DEAD is checked. Rotation diagnostics keep precedence.
The separate linear branch runs only if any of its six saved velocity
or thrust components is nonzero. Even ignored thrust can select that
outer branch. Only nonzero drag actually consumes the inner thrust/drag
branch. Zero drag skips reciprocal, thrust and damping in the release
path. Source debug assertions about zero brakes and nonzero drag with
PF_USES_THRUST are **not** arithmetic consumers; no new unconditional
assertion-derived restrictions on persisted data. Actual controls may
replace saved inputs before this code runs.

## The shared mathematical integrator

Set Q = 65536, M(a,b) = floor(ab/Q). Preserve the distinction between
mathematical overflow and intentional fixed-point rounding: the
validator holds rather than reproduce a wrapped 32-bit intermediate.
Unlike the rotation integrator, linear D = drag, not trunc(5*drag/2).
If D < -2147418111, Q-D exceeds INT32_MAX at a full FT step in
the ordinary domain (REFERENCE). Other negative D or D > Q are held as
UNSUPPORTED outside the ordinary contraction domain. Positive D = Q
is admissible for the linear integrator; an independently active
rotation could still be held by its own profile.

With D > 0 and PF_USES_THRUST = 0x40, evaluate

    B = floor(Q²/mass) = UINT32_MAX/mass + [UINT32_MAX%mass == mass-1]
    a = M(thrust,B)

for positive mass >= 3. Divisors -1, 0, 1, 2 have an invalid signed
division/quotient; other negative mass is outside the profile.
The reciprocal is read even for zero thrust in this branch.
The signed acceleration result must fit. Let F be ordinary FrameTime
in [436,13107], N = floor(F/1024), k = 64(F mod 1024). Per axis:

    v_0 = saved velocity
    v_(i+1) = M(v_i + a, Q-D), i = 0..N-1
    v_out = M(v_N + M(a,k), Q-M(k,D))

No additional F factor is used on each full acceleration step;
the source's FT quantum is already the unit of the recurrence.
The common C89 reciprocal/checked-prefix helper is shared with the
rotation predicate. All full and partial additions for every normal F
are proved by checking the maximal prefix of twelve full steps plus
k_max = 52416. Every earlier residual lies between its checked full
sum and the corresponding prefix value. Under 0 <= D <= Q all
following products contract toward zero, even with negative floor
rounding. The final output of the maximum frame is computed exactly.

With the thrust flag clear, the original instead computes

    d_0 = Q
    d_(i+1) = M(d_i,Q-D)
    d_out = M(d_N,Q-M(k,D))
    v_out = M(v_0,d_out)

This is not repeated rounding of the velocity itself. The cumulative
factor contracts and remains in [0,Q]. The source does not consume
mass or acceleration in that branch. D = 0 leaves velocity unchanged.

The independent integer oracle finds exact signed last-remainder
overflow witnesses at mass Q, raw drag 1:

| Raw thrust | Safe v for all F | Adjacent v fails only at F = 13107 |
|---:|---:|---:|
| +100000 | 2146596816 | 2146596817 |
| -100000 | -2146596804 | -2146596805 |

These are models using synthetic values, not actual game observations.

## First desired destination: a second proof

Before the first find-vector-intersection call, the source computes
delta = M(v_out,F), then p_goal = p + delta (if all three delta
components are zero, it skips the query and addition). F < Q implies
the delta product itself always fits. Its sum with p need not.

The maximal F is **not** in general the maximal displacement.
An independent global interval is sufficient: for each axis start
with L=min(0,v_0), H=max(0,v_0). In the thrust branch include every
checked undamped full-step sum v_i+a and the last maximal residual
sum v_12+M(a,52416). Every prefix value is in [L,H] because it was
obtained by contraction from an included sum. Every shorter residual
sum is between a prefix value and an included endpoint; damping
contracts back toward zero. For the zero-drag and no-thrust branches
the initial interval already suffices. Thus

    L <= v_out(F) <= H
    M(L,13107) <= delta(F) <= M(H,13107)

for every ordinary F (L<=0<=H). Both signed p additions must fit.
For exact F=13107, the actual computed output is separately checked:
a failed sum is REFERENCE (a witnessed arithmetic overflow for
the declared snapshot and F). Failure only of the sufficient
interval is UNSUPPORTED, **not** a demonstrated overflow and
not a repair. In particular a shorter frame may overflow or
all frames may fit. With zero drag the endpoint bound is exact for
the outward displacement; with drag it is conservative.

![Linear integration, then destination; maximum displacement at an interior time](../research/figures/d1-player-linear-integration.svg)

Example with v_0=Q, D=Q, thrust flag clear: F<1024 gives
v_out=Q-64F and delta=floor(F(1-F/1024)). At F=512 the positive
delta is 256 raw units; at F>=1024 it is zero (including F=13107).
For v_0=-Q the negative delta has minimum -256. A starting
position only 100 raw units from the corresponding signed boundary
has an unsafe interior F despite a safe F_max. A position 5000
raw units from the boundary is safe at every F, but still held
by the conservative global interval. The tests distinguish both
from the witnessed maximum-frame overflow. No position changes,
normalization, physics cheat or playable state is manufactured.

## Reproduction and limits

Use the [tool instructions](../../modern/tools/README.md#d1-ordinary-player-linear-integration)
and the existing pinned source probe. Local GCC 14.2.0 strict
C89/UBSan: 445/445 structure and 62/62 shared arithmetic tests;
20000 normal and 40000 distance comparisons; 85 new streaming
cases (signed boundaries, all axes, branch controls, exact
destination witness vs uncertain interval, unchanged bytes), all
earlier streaming cases passed. 197 installation observations
(8 new holds, 7 new incomplete controls), earlier direct/guarded
review, recovery pair and stage tests passed. Python 3.12.16:
1,317,888 ordinary scalar frame comparisons, two overflowing
prefix controls; the public oracle runs in Linux CI.
Native V2/V3 preparation/activation and coherent V3 receipt
recovery extend the shared hold matrices for invalid linear
reciprocal and noncontractive damping.

CI of implementation commit `8a99dbdf8d8e285cc3ee68869d4fb7b984ce9f15`:
[modern GCC/Linux and MSVC/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177983)
and [legacy Open Watcom/x86](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177811)
passed. The [Linux job log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177983/job/156717917513)
confirms 445/445 structure, 62/62 arithmetic, 85 linear streaming
cases, 197 installation observations and 1,317,888 scalar frame
comparisons. The [MSVC job log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50784177983/job/156717917254)
confirms 445/445 structure checks, 113/169 preparation and 117/194
activation observations (V2/V3, six additional holds in each),
and 263 coherent V3 recovery observations (twelve additional holds).
The three new reciprocal and three new damping holds per
preparation/activation include Save, Restore current and Restore
source; coherent recovery tests both operations at each of three
rotation layouts.

First intersection, radius/segment traversal, collision retries,
velocity corrections, controls before movement, later force/rumble
consumers and subsequent frames remain open. No original executable
run or new private reference inspection. No productive write
authorization.
