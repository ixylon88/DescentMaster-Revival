# Registered D1: wall contact, reaction and completed-frame state

Research after [#300](https://github.com/ixylon88/DescentMaster-Revival/pull/300),
tracked by [#301](https://github.com/ixylon88/DescentMaster-Revival/issues/301).
See also [#258](D1_HOMING_LAUNCH_AND_WALL_MOTION.md) (axial bounce), the
[independent geometric reference](D1_FVI_SWEPT_TRIANGLE_REFERENCE.md),
and [FVI-09](D1_FVI_FOLDED_FACE_CONTACT.md).
This is a read-only source contract and bounded arithmetic experiment,
not a new collision implementation, game run or save validation gate.

## Source and ordering

Historical Registered source pinned at
[f6fb1c30a06725b403dfa7db4b251ecea1c3efc1](https://github.com/ixylon88/Descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The seven byte-exact detached source blobs are listed in the verifier.

| Source lines | Observed source contract (not runtime evidence) |
| --- | --- |
| PHYSICS.C:588–680 | Rotation, zero-motion gate, initial FrameTime and thrust/drag before query loop. Drag is not integrated again at each retry. |
| PHYSICS.C:687–756 | Form frame vector using remaining time; stop if quantized zero; increment attempt count, nominally at most 8 player / 3 other queries. Proximity object hit refunds one count before later dispatch. Thus this is a charged attempt budget, not an unconditional query bound. |
| PHYSICS.C:765–836 | Player path merge; unresolved hit segment stops loop (weapon marked dead); otherwise save pose, install returned center and relink; invalid center membership enters recovery and returns early. |
| PHYSICS.C:838–898 | Time is estimated from accepted displacement length; backwards wall contact restores previous pose/segment and keeps time. Out-of-range residual time is restored after the arithmetic, with moved_time=0. |
| PHYSICS.C:903–959 | Compute impact speed from accepted displacement and wall normal; dispatch impact or scrape; only surviving object takes stick or slide/bounce branch. Projection uses velocity and flags **after** callback. Stick records wall, clears motion, suppresses final reconstruction. |
| PHYSICS.C:961–1016 | Object callback gets radius-weighted interpolated contact between centers. If alive and persistent or velocity unchanged, append ignored object and retry; otherwise stop. NONE ends loop. |
| PHYSICS.C:1018–1115 | AI receives charged count minus one when count is positive. Unless stopped, reconstruct velocity using full original FrameTime, then possible player nudge, alignment, closed-door correction and final membership recovery. Final returned pose may thus differ from the pose used for the reconstruction. |
| FVI.C:1123–1249, 990–996; FVI.H:86–96 | Face/edge candidate kind gates traversal; the selected blocked local candidate writes the **stored face normal**, irrespective of local face/edge kind. Public result has no feature ID or explicit impact time. Recursion/wrapper provenance is separately qualified (#295). |
| COLLIDE.C:479–492, 654–760, 862–986, 2037–2058 | Impact dispatch is type-specific. Player ordinary wall impact may open doors, cause awareness, sound and damage. Robot impact can open eligible doors. Scrape for local player checks primary texture damage and charges FrameTime per reached damaging callback, may bump/rotate; weapon/debris scrape delegates to impact handler with speed zero. Bouncing weapons exit the wall handler before material effects; nonbounce weapon path may change walls/effects or mark dead. |

Exact source lines: [PHYSICS.C 687–1115](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L687-L1115),
[FVI local candidate](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L1123-L1249),
[FVI wrapper](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FVI.C#L990-L996),
[COLLIDE.C 654–760](https://github.com/ixylon88/Descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L654-L760).
FIX.H:107–123 defines multiply shift and signed divide; VECMAT.ASM:
343–378, 496–563, 660–692 and FIX.ASM:1250ff define the reached vector
operations. The following raw model uses exact axial magnitudes only;
nonaxial square-root/normal quantization, overflow and saturation are
not silently modeled as exact rational arithmetic.

## Time, speed and three velocities

Let Q=65536, original frame F>0, remaining raw time T, supplied movement
vector D, accepted displacement M, A=|D|>0, H=|M|. In the normal
forward branch with bounded representable arithmetic:

    T' = trunc(T*(A-H)/A), elapsed = T-T'

The native range check is applied to T' after signed truncation, not
to an exact continuous time. For backwards wall motion, the accepted
M is zero after pose rollback and T'=T; the callback still receives
the originally reported hit point. For invalid residual time the
old T is restored but the accepted position is not rolled back by
that time guard. A slight overshoot can truncate to T'=0 (the supplied
axial A=102400,T=4096 case: 1..24 extra raw distance units; 25 causes
a negative candidate and the time reset). This is a conditional
arithmetic observation, not an independently reached defect.

A wall impact uses positive -fixdiv(dot(M,n),elapsed) only if the
displacement's normal part is nonzero and elapsed positive; otherwise
it dispatches scrape. Elapsed zero is not "no collision." Callback
point, accepted center, wall owner and current segment are distinct.
For surviving slide/bounce, let w be the post-callback velocity and
n the returned wall normal. In real arithmetic with a unit normal,

    slide:  w' = w - (w dot n)n
    bounce: w' = w - 2(w dot n)n

The source has no sign clamp on the post-callback dot. A supplied
separating w is algebraically projected/reflected too; actual
reachability must be proved before calling it a bug. Native dot,
multiply and subtraction have their own bounded fixed arithmetic.
For an alive, non-stopped object that reaches the final reconstruction,

    v_stored = fixmul_vector(P_before_late_corrections-P_frame_start,
                             fixdiv(Q,F))

This is a whole-frame displacement estimate, not the instantaneous
reaction w' or necessarily the derivative of the final corrected pose.
Do not collapse these three velocities into one trace/save field.

## Genuine finite edge: contact normal is separate from face normal

Use the exact-local primitive from #300:
triangle (0,0,0),(4,0,0),(0,4,0); C(t)=(2,-3/8,2-2t);
r=5/8. The closed two-sided oracle returns t=3/4, surface
(2,0,0), center (2,-3/8,1/2), radial n_e=(0,-3/5,4/5).
The previously qualified historical ordinary candidate returns
t=11/16, center z=5/8. FVI's blocked candidate uses n_f=(0,0,1).
Separate contact timing from the response convention. With incoming
v=(0,0,-1), normalized for illustration and real unit normals:

| Norm | Slide | Bounce |
| --- | --- | --- |
| selected face | (0,0,0) | (0,0,1) |
| radial geometric edge | (0,-12/25,-9/25) | (0,-24/25,7/25) |

The radial slide has zero radial component; the radial bounce reverses
it and preserves squared speed. This is not a recommendation to install
radial normals in the port: one-sided folded mine constraints, competing
contacts, quantization and compatibility are separate. The exact
radial direction is a geometric reference, not a historically supplied
normal. This is a distinct policy observation, **not** a new DOS bug.

## Downstream witness for the already-tracked FVI-09

From #299/#300, the invented two-triangle folded side is clear for
the entire sweep from (1.5,2,2) to (1.5,2,7/16), r=1/2.
The historical bounded local calculation reports a false wall center
(1.5,2,1/2) with the ABC face normal (+z); prior actual host-native
Win64 fixture reproduced the collision. Here use F=4096 (1/16 s),
v_z=-25Q (post-integration) and A=102400, supplied H=98304,
so accepted distance fraction is 24/25. Assume the result is
accepted, normal is exact, callback does not change velocity or kill
the object, and the next retry is clear. Stick is a separate supplied
surviving-flag control, not a claim that the fixture is a flare.

| Supplied result | Residual time raw | Hit speed raw | Immediate z velocity raw | Net z displacement raw | Stored z velocity raw |
| --- | ---: | ---: | ---: | ---: | ---: |
| Clear reference | 0 | absent | -1638400 | -102400 | -1638400 |
| False wall / slide | 163 | 1638050 | 0 | -98304 | -1572864 |
| False wall / bounce | 163 | 1638050 | 1638400 | -94229 | -1507664 |
| False wall / stick | 163 | 1638050 | 0 | -98304 | 0 |

The bounce can still finish with a negative stored velocity because
most displacement preceded reflection. The three rows do not assert
that all policies occur with the original fixture's object type.
Even the decision to call the wall handler is a potential effect
of a false geometric result. Damage, explosions, material mutations,
retry paths and actual game reachability remain unmeasured.

Conditional additional qualification: damaging local-player scrape
charges full original FrameTime per callback, not moved_time. With
supplied damage rate 8 and F=1/16, two reached calls would each charge
1/2 (before invulnerability and other callback effects). Do not claim
two real scrape calls or a new defect from this multiplication.

## Port audit and runtime witness

At Win64 dev
[ecbecb5f7fa62600ed499ff85d038469b17f6f37](https://github.com/ixylon88/Descent-Win64/tree/ecbecb5f7fa62600ed499ff85d038469b17f6f37),
[ship_movement.cpp:29–108](https://github.com/ixylon88/Descent-Win64/blob/ecbecb5f7fa62600ed499ff85d038469b17f6f37/src/core/ship_movement.cpp#L29-L108)
implements remaining-time update, backwards handling, callback gates,
projection/reflection and whole-frame reconstruction. The current
source explicitly comments on preserving that reconstruction.
MoveBouncingBody (129–142), MoveRobot (144–163) and MoveShip (165–222)
use that helper with differing controls. Robot call supplies bounce=true;
the reached original robot flag/handler/lifetime equivalence, projectile
consumer code and actual paired callback/pose results must be audited
separately. This source comparison is not runtime equivalence or a
new established port defect.

For each query record effective mover identity/type/flags, original F,
T, actual delta, selected result/lineage (including physical face vs
reference feature), returned center/normal, side/owner and segment,
pose acceptance or rollback, attempted/actual lengths, raw residual
candidate and consumed elapsed, callback kind and actual status,
velocity/flags/lifetime before and after callback, after response,
retry/ignore list/charged count, final pre-correction displacement
and reconstructed velocity, late corrections and final pose. Preserve
absence if a stage was not reached. Do not query extra geometry or
read inactive fields. Track the existing
[Win64 #178](https://github.com/ixylon88/Descent-Win64/issues/178),
[#141](https://github.com/ixylon88/Descent-Win64/issues/141),
[#183](https://github.com/ixylon88/Descent-Win64/issues/183) and
[DOS #52](https://github.com/ixylon88/Descent/issues/52); the
[local DOS prerequisite #50](https://github.com/ixylon88/Descent/issues/50)
remains pending. No new historical bug ID, source changes or save
write authorization in this step.

## Reproduction

Python 3.12.16; standard library, existing exact reference from #300.

    python3 modern/tools/verify_d1_wall_response.py
    python3 modern/tools/verify_d1_wall_response.py --historical <historical-export> --win64 <port-export>
    python3 modern/tools/verify_d1_swept_triangle_reference.py --self-test

The first command requires no game code or assets; the second verifies
the seven historical and one port source blobs in separately supplied
exports. 102401 discrete supplied axial centers × 3 policies (307203
independent remaining-time/net-displacement checks), exact rational
edge normal, orthogonality/squared-speed, folded clear control,
zero travel, elapsed truncation/guard, separating normal and supplied
scrape charges. Previous #300 self-test rerun: 240 sweeps, 960
independent prefix checks and named controls. No DOS/Windows executable,
actual runtime response, private data, or full engine simulation.
