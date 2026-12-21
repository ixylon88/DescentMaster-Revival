# D1 moving weapon controller speed and linear prerequisites

[PR #252](https://github.com/ixylon88/DescentMaster-Revival/pull/252)
continues #54 and the [moving weapon sphere prerequisites](D1_WEAPON_MOVER_SPHERE_CONTACT.md).
This is a read-only conditional snapshot diagnostic; no original game
code, game data, production write authorization or engine simulation.

## Pinned original source

DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [OBJECT.C 1918–2005](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L1918-L2005) | `abecf7abceb472073d56a69375a301185520a731` | Life decrement, controller, deletion, movement |
| [LASER.C 911–1026](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L911-L1026) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Slow weapon deletion, Fusion/homing, then speed cap |
| [PHYSICS.C 578–749](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L578-L749) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Rotation, linear outer guard, thrust/drag, displacement |
| [WEAPON.H 140–184](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.H#L140-L184) | `17cb66bd1eab01b16361c766a3af4a3a4a505db7` | Difficulty-indexed speed and resource thrust |
| [OBJECT.H 280–316](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L280-L316) | `8eba158be8a009a3813251c8ef04caabeb542788` | Physical movement union |
| [VECMAT.ASM 331–379, 428–472](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L428-L472) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Vector scaling and quick magnitude |
| [FIX.H 72–118](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L72-L118), [FIX.INC 74–85](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC#L74-L85) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb`, `3a3517d114e8f76c163c2bf08857df04e57abf3d` | Signed division vs multiply/shift rounding |

![Speed cap before acceleration, with a concrete model and branch order](../research/figures/d1-weapon-speed-linear.svg)

## Reachability and separate resource/saved inputs

Retain the PR #251 accepted center, occupied OBJ_WEAPON (5),
MT_PHYSICS (1), not pending-death, lifeleft >= F=13107 (including
the immortal sentinel). CT_NONE (0) bypasses the weapon controller.
CT_WEAPON (9) is limited to declared nonhoming and non-Fusion (14)
rows, with checked saved quick magnitude >= 2Q (Q=65536), which
makes the unsaved phase-dependent slow deletion impossible in
this slice. Lower speed or unrepresentable quick magnitude remains
unqualified, even where an exception may survive. No assumption
about unsaved FrameCount. Rotation, earlier object visits and
controller steering remain outside this snapshot.

There are **two separate thrust inputs**:

| Input | Offset | Selection |
|---|---|---|
| PIG per-weapon resource speed | row +65 through +84, five signed LE words | Difficulty_level 0..4, stored at DGSS +0x1433 |
| PIG per-weapon resource thrust | row +93 (signed LE, nonzero selector) | Select controller cap, CT_WEAPON only |
| Saved linear velocity | object +94, +98, +102 | Initial velocity |
| Saved thrust vector | +106, +110, +114 | Select outer physics guard; applied only with nonzero drag and PF_USES_THRUST |
| Saved mass / drag | +118 / +122 | Reciprocal only on applied-thrust branch |
| Physics flags | +156, bit 0x40 | Select applied thrust |

The PIG row starts at 57832, stride 115; append 600 raw speed
bytes (30 rows x five difficulties x four bytes) to the combined
FVI summary using the same single resource pass. Undeclared rows
are cleared; negative/dormant speed words are not rejected at
resource-read time. Individual metadata interfaces are unchanged.

## Stage A: controller speed cap, before physics

For CT_WEAPON with nonzero resource thrust, use the already checked
quick magnitude s of the saved velocity (see #251). Read the
selected signed speed limit C. A negative C is held outside the
nonnegative cap profile, not declared intrinsically corrupt.
If s <= C, keep the saved vector (equality does not scale).
Otherwise, define

    scale = trunc(C * Q / s)
    v_c[j] = floor(v_saved[j] * scale / Q)

The nonnegative cap ensures 0 <= scale < Q; C=0 is allowed and
zeroes the velocity. Use the checked shared signed fixed division
wrapper around the existing wide rational helper, followed by
checked fixed multiplication. Signed IDIV truncation differs from
IMUL/SHRD floor rounding for negative values. CT_NONE and CT_WEAPON
with zero resource thrust never use the cap; a nonsensical speed
word in those dormant rows does not constrain the snapshot.

## Stage B: independent physical motion

After the cap, if both the resulting velocity and saved thrust
vector are zero, return before consuming drag or mass. Nonzero
ignored thrust can still select this early branch, as in PHYSICS.C.
D=0 leaves the velocity unchanged regardless of thrust and flags.
Nonzero D must be in [0,Q] for the shared contraction model.
Otherwise hold the weapon linear damping profile.

Reuse the mathematical helpers documented in
[PR #244](D1_PLAYER_LINEAR_INTEGRATION.md), now shared between
the player and the weapon. In contrast to the player diagnostic,
this slice does not impose an all-frame position envelope.

At F=13107, N=12 full FT=1024 steps and k=52416 in raw 16.16.
Let M(a,b)=floor(ab/Q). With D>0 and thrust flag set, qualify
the signed reciprocal B=floor(Q²/mass) (positive mass >=3) even
if the saved thrust is zero:

    a = M(saved_thrust, B)
    v_(i+1) = M(v_i + a, Q-D)   (12 steps, v_0 = v_c)
    v_out = M(v_12 + M(a,k), Q-M(k,D))

The passive branch instead computes twelve cumulative fixed
factors and the partial residual before a **single** velocity
scale. With D=0 the cap result is used directly. No resource
mass/drag substitution. All reached sums, reciprocals and
products are checked; an uncertain/signed-out-of-range operation
holds, rather than wrapping.

Illustrative synthetic x-only example (not a game observation):

| Input or stage | Raw 16.16 | Decoded |
|---|---:|---:|
| Saved velocity | 2621440 | 40 |
| After resource cap | 1310720 | 20 |
| Saved thrust (mass = Q, drag = Q/8, flag set) | 262144 | 4 |
| After twelve steps and remainder | 1745210 | 26.6297912598 |
| Desired displacement M(v_out,F) | 349036 | 5.3258666992 |

The controller cap is therefore not a post-physics hard limit.
This example is reproduced by the independent Python oracle and
signed destination limit fixtures. It does not assert that a
particular original weapon uses these values.

## Integration, diagnostics and memory

Reuse the 44-byte mover bitset, same saved-stream reread, and
existing same-segment pair/sphere checks. The new velocity is
only used for checked d=M(v_out,F), b=a+d. No saved data is
modified. A zero quantized displacement does not query any
candidate, even if a shorter frame might move. Resource and
earlier player/object checks keep precedence. The revised
first-query slice now reaches sphere arithmetic in one previous
PR #251 nonzero-drag control; the test explicitly expects that
new hold instead of the previous skipped profile.

New UNSUPPORTED sections at the mover record end:
`weapon controller speed cap profile`, `weapon linear damping profile`,
`weapon linear mass reciprocal`, `weapon linear mass profile`,
`weapon linear acceleration profile`, `weapon linear integration profile`.
The existing destination, ordered relation, radius and sphere
sections are retained. The model rejects negative cap/damping
profiles separately from witnessed arithmetic limits; holds do
not prove an actual gameplay fault. Unreached values are ignored.
No larger stored object table or extra handle. Earlier #251
bound of at most 350*(350+1) reread records still applies.

Remaining: homing including its initial straight interval,
Fusion normalization, low-speed deletion phase, other controllers,
rotation, earlier and simultaneous object visits, wall/transparency,
all-frame weapon destination/geometry coverage, hit selection and
response. No private reference load or game test, no productive
write authorization. See the [tool guide](../../modern/tools/README.md#d1-weapon-controller-speed-and-linear-prerequisites)
for exact reproduction.


## Executed evidence

Local GCC 14.2 strict C89/UBSan: 112 shared arithmetic, 1500 PIG,
445 structure and 113 Linux native read-scope checks passed.
Python 3.12.16: 20,169 actual C fixed-division comparisons against
independent wide integers; prior 1,317,888 scalar-frame oracle
comparisons and cap-order witness. Relation oracle: 13 pinned
blobs, 24,168 prior player plus 24,480 ordered-pair and 256
pair-table comparisons. The full streaming suite passed (85
player linear, 47 prior weapon, 74 new weapon speed/linear
cases, including all three coordinate axes at exact signed
endpoint limits). 255 installation observations (6 new holds,
4 incomplete controls); 768 legacy resource summary, 32 PIG
and 28 integrated snapshot differential comparisons; guarded
review, recovery pair, stage preparation and installation review
passed. Synthetic saves and resources remain byte-identical.
Added three native preflight holds per V2/V3 prepare/activate
variant and six coherent V3 recovery holds; remote CI status
is recorded separately on the PR. No workflow changes.

## Equal-time cadence witness (PR #253)

[PR #253](https://github.com/ixylon88/DescentMaster-Revival/pull/253)
adds a synthetic multi-visit witness, not a new snapshot predicate.
The original [GAME.C 1263–1297](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1263-L1297)
(blob `a8b96b8c0dab275761f8e181b8dd225f85a4e19d`)
computes the elapsed frame duration and ordinarily clamps it
to raw 436..13107 (nominal 150..5 Hz; turbo/debug paths differ).
[GAME.C 3984–4038](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3984-L4038)
advances GameTime and visits objects in the ordinary gameplay loop.
The clamp is on simulation duration, not a presentation FPS limiter.

Use the same x-only example above, a reached nonhoming controller cap,
nonzero resource thrust, saved thrust 4Q, mass Q, drag Q/8,
PF_USES_THRUST, initial v=40Q and x=0. Hold all these inputs constant
except velocity and accumulated position. Split T=13107 raw time units
into n visits: F=floor(T/n) and give the first T mod n visits one
extra raw time unit. Every visit lies in the ordinary frame-time range.
Apply the cap, then linear integration, then accumulate the quantized
desired displacement using that visit's final velocity.

| Visits | Nominal simulation Hz | Base F | Extra units | Final velocity (raw) | Accumulated displacement (raw) |
|---:|---:|---:|---:|---:|---:|
| 1 | 5 | 13107 | 0 | 1745210 | 349036 |
| 3 | 15 | 4369 | 0 | 1544317 | 308858 |
| 12 | 60 | 1092 | 3 | 1382091 | 276414 |
| 24 | 120 | 546 | 3 | 1353816 | 270747 |

![Equal elapsed time, differing simulation-update cadence](../research/figures/d1-weapon-fps-witness.svg)

The model witnesses cadence sensitivity of the combined cap/integration
and displacement rule: a more frequent cap curtails the per-visit
overshoot in this example. The exact results include fixed-point
rounding and different partitions of the internal full/partial
physics steps. This does not isolate a universal effect of the cap.

A separate candidate mechanism is in
[LASER.C 938–987](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L938-L987).
After the initial straight interval and with a tracked target, the
controller normalizes the current velocity and direction toward the
target, adds the latter once (twice for non-polygon render types),
normalizes again and scales by speed. That directional addition is
per visit, not multiplied by FrameTime. Speed adjustment and
[turn-related life loss](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L974-L1000)
do use FrameTime. Target reacquisition, changing target geometry and
other controller conditions are not modeled here. The fixed-time
linear witness does not simulate homing. Reports of different missile
behavior at higher FPS are a plausible hypothesis, not verified
gameplay results or quantitative claims about particular missiles.

Decoupling fixed simulation visits from presentation prevents changes
in presentation frequency alone from changing the number of these
updates per unit of simulated time. Changing the simulation frequency
itself remains a separate compatibility decision. Neither this model
nor such decoupling proves original-game parity at arbitrary rates.
No production changes, real save or original-game test in this PR.
Executed local oracle: 4 new equal-time cases, existing 1,317,888
scalar-frame comparisons, 20,169 direct C division comparisons
(GCC 14.2 strict C89/UBSan, Python 3.12.16); 13 pinned original source
blobs checked. Reproduction from the repository root (no game assets):

    python3 modern/tools/verify_d1_linear_integration.py

For the optional direct C division comparisons, first build normal.so
with the existing [PR #252 tool-guide command](../../modern/tools/README.md#d1-weapon-controller-speed-and-linear-prerequisites),
then run the oracle with `--library` as documented there. The four
expected rows are in the raw table above. For optional figure inspection
create an output directory and render:

    mkdir -p out/weapon-speed
    inkscape docs/research/figures/d1-weapon-fps-witness.svg --export-width=1040 --export-filename=out/weapon-speed/weapon-fps.png

The existing CI Python oracle automatically includes the four cases.
