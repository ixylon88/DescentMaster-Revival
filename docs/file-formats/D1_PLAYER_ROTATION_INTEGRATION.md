# D1 Registered v7: ordinary player rotation integration

[PR #241](https://github.com/ixylon88/DescentMaster-Revival/pull/241), follow-up to [countdown rumble arithmetic](D1_REACTOR_ROTATION_ARITHMETIC.md).
Qualify a bounded, ordinary single-player snapshot consumer, not a
full physics or orientation simulation. In particular do not assume
that the saved value equals the input after the next control update.

## Source and layout

Pinned original D1 DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
exact Git blob IDs:

| Source / lines | Blob | Evidence |
|---|---|---|
| [PHYSICS.C 450–549](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L450-L549) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | FT quantum, early exits, drag, reciprocal mass, full/partial steps, angular conversion |
| [PHYSICS.C 269–272, 404–425](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L404-L425), [578–594, 639–680](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L578-L680) | same | Bank-angle update; rotation before separate linear integration |
| [OBJECT.C 1918–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1918-L2005) | `abecf7abceb472073d56a69375a301185520a731` | Control/lifetime before movement-type dispatch; pending removal excluded |
| [OBJECT.H 280–316](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L280-L316), [345–355, 402–429](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L345-L355) | `8eba158be8a009a3813251c8ef04caabeb542788` | MT_PHYSICS, flags and physics union |
| [GAME.C 1283–1298](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1283-L1298) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Ordinary FrameTime clamp (after turbo, before debug overrides) |
| [FIX.H 72–118](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L72-L118), [FIX.INC 74–85](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC#L74-L85) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb`, `3a3517d114e8f76c163c2bf08857df04e57abf3d` | Signed 16.16 / 16-bit fixang, wide IMUL + SHRD, signed IDIV |
| [VECMAT.ASM 275–285, 331–379](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L331-L379) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Each vector component multiplied/added independently, no saturation |

Disk offsets in the 264-byte object record (movement union +94):
mass +118, drag +122, rotational velocity +130/+134/+138,
rotational thrust +142/+146/+150, turnroll +154 (signed 16-bit
angle), flags +156 (16-bit, PF_USES_THRUST = 0x40,
PF_TURNROLL = 0x01).
The new check is limited to the referenced local OBJ_PLAYER, movement
type MT_PHYSICS, without OF_SHOULD_BE_DEAD. It evaluates the saved
rotation inputs only when at least one of the six velocity/thrust
components is nonzero and the saved drag is nonzero. The source
tests all six components before testing PF_USES_THRUST. Even a
zero thrust vector needs a valid reciprocal if that branch runs.
Zero drag bypasses the rotation integrator's drag/thrust branch;
this is not a qualification of the separate linear or control code.

## Coefficients and supported domain

Set Q = 65536. All values below are raw signed 32-bit words. Write
M(a,b) = floor(ab/Q) for the representable mathematical result
of signed IMUL + SHRD 16. Unlike saturation this discards high
bits in the original machine code; the validator holds rather than
accept a wrapped result. The ordinary damping factor uses

    D = trunc(5*drag/2)

The pre-division signed product requires
-429496729 <= drag <= 429496729. The supported **ordinary contraction
profile** additionally requires positive drag with D <= Q, i.e.
1 <= drag <= 26214 (D from 2 to 65535). Representable nonzero
but noncontractive values are held as unsupported, not asserted
to corrupt the original game. Zero is an inactive-branch control.

If PF_USES_THRUST is set, the original signed division
fixdiv(Q,mass) evaluates Q^2/mass = 4294967296/mass with
a signed 32-bit quotient. Divisors -1, 0, 1, 2 cannot produce
a valid quotient (zero divides by zero); -2 would give
INT32_MIN and is numerically representable. Negative mass is
outside the ordinary positive-mass profile, not all a division
overflow. For mass >=3, the reciprocal is

    B = floor(2^32/mass)
      = UINT32_MAX/mass + [UINT32_MAX % mass == mass-1]
    a = M(rotthrust, B)

The bracketed predicate is 0 or 1. This computes the exact quotient
using only bounded unsigned 32-bit operations; no host 64-bit type.
Each component of a must fit signed 32 bits. With the thrust flag
clear the source uses only products of damping factors; it does
not read the reciprocal and does not add thrust.

## Verify the whole normal FrameTime domain with one longest prefix

The source uses FT = Q/64 = 1024. Ordinary clamped FrameTime F is
in [436,13107]. Let N = floor(F/1024), r = F mod 1024,
k = Qr/1024 = 64r. The active thrust branch performs per axis:

    v_0 = saved rotational velocity
    v_(i+1) = M(v_i + a, Q-D),    i=0..N-1
    v_out   = M(v_N + M(a,k), Q-M(k,D))

All addition intermediates must fit. Under 0 <= D <= Q and
0 <= k < Q each scale factor is in [0,Q], so each scaling of a
representable signed 32-bit value also fits (including negative
floor rounding). The no-thrust branch multiplies several such
factors into a total factor in [0,Q], then scales the velocity.

At F_max = 13107, N_max = 12 and r_max = 819, k_max = 52416.
Checking the 12 full additions/scales and the final partial
addition at this maximum suffices for **every** shorter normal
frame, with the same saved coefficients:

- Every shorter frame has an exact prefix of the same full steps.
- For a shorter remainder, M(a,k) is between 0 and a (in either
  order), since k is nonnegative and below Q. The intermediate
  sum lies between v_i and v_i+a, or between v_12 and the
  checked maximum partial sum for N=12.
- All subsequent damping multiplications contract.

This is exact for the declared input/profile and arithmetic in
this scalar integration stage, not a bound on changing thrust,
control, collisions, identity or later frames. It does at most
12 checked full steps and one partial addition per component
without stepping through thousands of FrameTime values.

### Last-fraction witness

For mass Q, raw drag 1 (D=2), raw rotational thrust +100000,
the independent integer model finds input v=2146990032 safe
for every F in [436,13107]. Increasing the input by one raw unit
preserves the first 12 steps and passes every F below 13107, but
overflows at the final partial addition at F=13107.
The analogous negative input is -2146990020; decreasing by one
fails at the same endpoint. Tests exhaust every F for these
two signed witnesses. This is a fixed-point arithmetic model,
not observed behavior of the original executable.

![Normal rotation integration: checked prefix and last fractional step](../research/figures/d1-player-rotation-integration.svg)

## Banking and limits of this increment

The source next removes existing turnroll, builds a rotation matrix
from angles M(rotvel.x/y/z,F) converted to 16-bit fixang, multiplies
orientation matrices, adjusts turnroll if PF_TURNROLL and reapplies
it. The post-integrator angle products fit signed 32 bits in the
ordinary domain F<=Q, but 16-bit angle narrowing and circular
angle semantics need separate qualification. The desired bank is
derived from -M(rotvel.y,0x2762); max roll step is
M(0x2000,F), at most 1638 raw angle units for ordinary F.
Do not declare out-of-int16 angle products corrupt solely because
of a narrowing cast. Actual orientation, bank delta/narrowing,
matrix normalization, control changes, linear thrust/drag,
collision effects and the resulting input to the later rumble
pass are still open. The previous rumble envelope checks the
saved values separately, not the combined future frame.

## Shared predicate and regression evidence

Call the common reference parser's local snapshot check after
existing object reference/type/index prerequisites. Active numeric
failures are REFERENCE (7): `player rotation drag arithmetic`,
`player rotation mass reciprocal`, `player rotation acceleration arithmetic`,
or `player rotation integration arithmetic`. Representable unusual
coefficient profiles are UNSUPPORTED (3): `player rotation damping profile`
or `player rotation mass profile`. Shape-only preview, dormant
unions/branches and other objects are unchanged. Reuse the already
implemented checked signed addition and wide shifted multiplication
from the geometry model, now shared through the header. No extra
resource reads, allocation, receipt fields or write authorization.

Reproduce with strict C89/UBSan and the seven local commands in
[the resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
Local GCC 14.2.0: 445/445 structure checks, 47/47 normal/shared-arithmetic
unit checks; 163 installation observations (eight new holds and
six incomplete controls), 61 new streaming cases (coefficient
ends/profiles, inactive and nonlocal controls, all three axes,
acceleration and signed-add failures, reciprocal/floor witnesses
and the exact last fraction). Python exhausts each legal F for the
two safe and adjacent overflowing input witnesses. Geometry
regressions: 20,000 normal and 40,000 distance comparisons, 15/15
side tests and 59/59 point tests. Prior streaming, direct/guarded
review, 37 recovery-pair observations with 66 single comparisons
and guarded-stage cases passed. Bytes preserved; Python syntax checked.

Each native V2/V3 preparation and activation matrix adds three
held preflights (Save, Restore current, Restore source); coherent
V3 receipt recovery adds six (three rotation states × Save/Restore).
CI on implementation commit `76f9d89f14dacf16d635047005797b50c2245f95`:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50766608074)
(GCC/Linux and MSVC/x86) and
[legacy Open Watcom/x86 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50766608276)
passed. The [native MSVC log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50766608074/job/156658777925)
reports:

| Native matrix | New rotation holds | Total observations |
|---|---:|---:|
| V2 continuous preparation | 3 | 101 |
| V3 continuous preparation | 3 | 157 |
| V2 forward activation | 3 | 105 |
| V3 forward activation | 3 | 182 |
| V3 coherent receipt recovery | 6 | 239 |

All twelve new native preflight holds preceded creation or rotation;
all six coherent-receipt cases held. No original-game or new private
reference tests.

Continued in [cyclic banking and orientation multiplication](D1_PLAYER_BANKING_ORIENTATION.md).
The next open orientation consumer is normalization and fallback;
actual combined control/rotation/rumble, linear integration and other
object roles remain separate. No full physics qualification.
