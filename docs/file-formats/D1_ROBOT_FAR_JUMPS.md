# D1 Registered: far-path probability and AI visit clock

Research [PR #274](https://github.com/ixylon88/DescentMaster-Revival/pull/274),
continuing [relative movement](D1_ROBOT_RELATIVE_MOVEMENT.md),
[path lifecycle](D1_PATH_CURSOR_LIFECYCLE.md) and
[issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).
Historical source revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Read-only research; no new write permission, port change or gameplay replay.

## Reached far branch and move helper

[AIPATH.C:847–912](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L847-L912).
Let Q=65536, F=FrameTime, M=robot resource max_speed[difficulty],
D=quick goal distance, P=quick player/viewer distance (all raw
16.16). Assume nonnegative bounded F,M,D with representable products.
The earlier missing/short-path, hiding-submode and pool-end checks
must allow the follower to reach the branch. As #271 established,
the raw cursor read is **before** the later near clamp; this study
supplies a valid goal rather than executing an invalid access.
P uses robot-to-ConsoleObject position (Viewer when Player_is_dead),
not the AI's potentially cloaked belief position.

- P>200Q and !(Game_mode & GM_MULTI) (mask 38) selects the far branch.
  Equality at 200Q stays near. Other game-mode bits alone need not
  set GM_MULTI.
- D<2Q: call move_object_to_goal unconditionally, even if M or F=0.
- Otherwise T=fixmul(F,M/2), integer halving then fixed multiplication.
  T>=D also invokes the helper without consuming a random draw.
- If D>=2Q and T<D, q=fixdiv(T,D), consume exactly one rand() draw,
  and call helper if (rand_num >> 1)<q. Even q=0 or q>=16384
  consumes the draw in this stochastic branch.
- If mode is still AIM_HIDE after any helper, set AIM_STILL
  **even if no helper was invoked**. Return before near clamp/flee
  processing. This clarifies #270–271; it is not an extra defect ID.

A call to the move helper is not synonymous with a successful hop:
[AIPATH.C:765–814](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AIPATH.C#L765-L814)
first advances/clamps/reverses the cursor (see #271), and on a
station boundary requests a station path and returns before moving.
Otherwise directly assign goal position, query find_object_seg,
and relink to the returned segment (which may differ from the
goal segment). If search returns -1, the invalid-position fallback
sets position to the old segment center and invokes the Int3 macro;
no relink. Exact geometry/search/replan is not simulated. The
release helper does not perform a swept path collision query or
modify object velocity. A debug-only connectedness diagnostic is
not the release movement gate. Thus this is a position jump, not
incremental integration. Full physics before/after other visits
remains independent. The tests execute the actual helper with
synthetic valid objects and explicit geometry/replan return stubs.

## KI-09: fixed-point probability-domain mismatch

For the stochastic branch 0<=T<D and D>=2Q, the raw positive
integer q=floor(Q*T/D) is in [0,Q-1]; this encodes a ratio q/Q.
[FIX.INC:74–87](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.INC#L74-L87)
implements the multiply by shift and the divide by signed idiv.
[GAME.C:2161–2166](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2161-L2166)
explicitly documents the historical assumption rand() in 0..32767.
In that other time-normalized use the probability threshold is
halved rather than the random number. We do not have the historical
CRT implementation or a measured distribution in this test.

For any supplied draw r in 0..32767, floor(r/2)<q iff
r<2q. Each shifted value 0..16383 is represented by exactly two
draws. Thus exactly 2*min(q,16384) distinct draws qualify.
With a uniform 15-bit draw, the conditional helper probability is

    p = min(q,16384)/16384 = min(1,4q/Q).

The input ratio q/Q and the draw comparison are in different
numeric domains; the stochastic helper probability is four times
the *encoded* travel ratio until saturation. Relative to the
unquantized T/D the error from flooring is strictly less than
1/16384 on the unsaturated branch (and the prior multiply also
quantizes T). Saturation occurs at q>=Q/4, i.e. T/D>=1/4,
**before** the separate T>=D no-draw gate. q=16383 gives
32766/32768 successes; q=16384 gives all 32768, still with a
draw. q=0 never moves yet also draws. This establishes a historical
probability-scale defect relative to the encoded distance ratio,
not evidence of an observed DOS bug or an assertion about author
intent or which corrected policy is desired.

![Mismatch of the travel ratio and helper probability](../research/figures/d1-far-jump-probability.svg)

In an idealized hop where actual displacement is exactly D,
the expected displacement per reached attempt would be p*D.
Before saturation, this is approximately 4T instead of T.
Do not infer actual robot speed from this: quick distance is
not exact Euclidean distance; station replans, geometry fallback,
velocity, skipped visits and later physics alter the result.

## The other clock: reached AI visits are not frames

[AI.C:2721–2725,2780–2784,3021–3046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3021-L3046):
prior [state-transition research](D1_ROBOT_STATE_TRANSITIONS.md)
described time slicing. Here we couple the isolated clock and
gate to the per-attempt probability rather than assume a hop
trial every frame. A non-skipped reached clock adds F to
time_since_processed S only when its old value is <256Q.
An early SKIP_AI_COUNT return precedes even this addition.
Earlier decisions, materializer follower, awareness evolution,
boss logic, multiplayer and mode changes can bypass/alter the gate.

For ordinary release-mode visits with reached gate, awareness<3,
and supplied outer distance B (usually the belief distance, not
necessarily P), the gate skips for B>250Q with S<=2Q.
If station behavior in FOLLOW_PATH returning to a distinct hide
segment, the lesser-distance checks are bypassed, but >250Q still
applies. Otherwise skip for B>150Q and S<=Q or B>100Q
and S<=Q/2. For awareness>=3 no such time slicing. At entry
to the remainder of do_ai_frame reset S to
-trunc((object_slot & 3)*F/2). This is an intentional negative
phase offset, not a corrupt timer. The saved ai_local includes it
([AISTRUCT.H:243](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L243); packed raw offset +40 in the 184-byte record).
The far helper uses **current F**, not the accumulated S; it does
not compensate for the intervening skipped visits.

For constant F>0, fixed B, mode and awareness, no prior returns,
and a slot residue k in 0..3, let W be the applicable positive
time-slice threshold (Q/2, Q, 2Q). The next reached gate after
reset is the smallest positive integer m such that
mF-trunc(kF/2)>W:

    m=floor((W+floor(kF/2))/F)+1.

When the gate is bypassed entirely, m=1, not the formula for
W=0. For a fixed schedule, freeze all inputs until the first
helper invocation and assume independent uniform supplied draws
(p>0). Number of reached attempts is geometric, E[N]=1/p;
expected first-helper wait after reset = mF/(Q*p) seconds.
This is a **conditional analytical model**, not a measurement
of DOS RNG independence, actual controller visit cadence or
gameplay trajectory. Both clocks are reached branch fragments.

Example: M=20Q, so the nominal half speed is 10; D=10Q; slot
residue k=0, F=floor(Q/nominal_Hz). Then T=10F and q=F exactly,
so p=F/16384 for the selected 30/60/120 rates. No thinning
would give exactly 0.25 s wait for each. For ordinary low-awareness
nonstation path-following with B=P fixed and >200 to <=250 units,
the one-second gate instead allows only the displayed m ticks;
beyond 250 units the two-second gate is used.

| nominal Hz | F raw | p per reached trial | no slice | 200<B<=250 ticks; E[wait] | B>250 ticks; E[wait] |
|---:|---:|---:|---:|---:|---:|
| 30 | 2184 | 13.330078% | 0.250 s | 31; 7.750 s | 61; 15.250 s |
| 60 | 1092 | 6.665039% | 0.250 s | 61; 15.250 s | 121; 30.250 s |
| 120 | 546 | 3.332520% | 0.250 s | 121; 30.250 s | 241; 60.250 s |

![Illustrative conditional wait across two clocks](../research/figures/d1-far-jump-cadence.svg)

These are nominal rates with constant raw F (not the exact
1092/1093 partition); calculation uses actual raw F/Q.
The FPS dependence in the model is caused by feeding a
per-frame probability to the thinned visit sequence; the guard
does not send accumulated elapsed time into the helper.
Calling at every visit with equal total time is not generally
probability-invariant either: with independent uniform draws,
a frozen goal until the first hit gives survival product
prod(1-p_i). Example total raw time 4096 (1/16 s) and the
same M,D, no thinning: 1/2/4/8 equal visits give at-least-one
probabilities 0.25 / 0.234375 / 0.227523804 / 0.224300120.
The small-step limit is 1-exp(-0.25) (about 22.12%) in the
ideal unquantized independent model. This does not claim
historical random draws are independent or all frames reach
the same controller. Timing behavior is documented original
semantics, not proven malicious or unintended; do not silently
replace it in an original-mode port.

## Snapshot and port boundaries

Conservative cursor ownership/bounds (#271) remain prerequisites.
Do not reject the legitimate signed negative S phase offset,
or infer a historical RNG state/next visit or expected trajectory
from a save. Original snapshot includes timing fields but other
transient state matters, as do resource context and actual
geometry. No new editor validation gate or repair is performed.
The probability-domain mismatch belongs with historical AI
audit [Descent-Win64 #156](https://github.com/ixylon88/Descent-Win64/issues/156);
the separate render/simulation/AI cadence qualification belongs
with [#141](https://github.com/ixylon88/Descent-Win64/issues/141).
Keep original defined behavior and optional gameplay corrections
separate. No assertion that the Win64 controller has these defects.

## Reproduction and limits

[Tool instructions](../../modern/tools/README.md#d1-far-path-jump-probability).
Eight pinned blobs and working file IDs; Python 3.12.16 and
GCC 14.2.0 strict C89/UBSan. Temporary original fragments with
bounded fixed arithmetic stubs, supplied random values (not CRT),
geometry and replan stubs, release slice/clock extraction and
independent Python oracle (including existing slice predicate).
19,200 gate/draw/mode boundaries, 10,000 seeded raw arithmetic
cases, six travel=goal boundaries, 163,838 threshold-edge inputs
covering all 65,536 q values, 327,680 exhaustive draw calls at ten
thresholds, 48 move-helper cases, 18,000 reached clock/gate/reset
cases, 4,314 successive clock visits in 96 schedules passed.
Some supplied F values cover the full arithmetic domain rather
than reachable game timing. No resources, actual CRT/assembly,
full AI, geometry, original game/port or private save tests.
