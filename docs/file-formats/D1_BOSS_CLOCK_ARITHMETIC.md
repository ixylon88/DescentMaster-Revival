# D1 Registered: boss clock arithmetic and shared visual cloak pulse

[PR #282](https://github.com/ixylon88/DescentMaster-Revival/pull/282), follow-up to
[#281](D1_AI_AWARENESS_TIMESTAMPS.md), [special AI](D1_SPECIAL_AI.md),
[robot creation](D1_ROBOT_CREATION.md) and [snapshot audit](D1_AI_SNAPSHOT_AUDIT.md).
Historical Registered 1.5 revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.
Independent reached-phase arithmetic only; no new production validation rule.
Let Q=65536, L=-2147483648, H=2147483647. Timestamps/intervals are raw signed i32;
`trunc` is division toward zero and checked intermediate arithmetic is mandatory.

## 1. Persisted clocks versus runtime state

The 52-byte boss tail at AI block offset 104536 contains 13 i32 words in
save/restore order (AI.C:3778–3790, 3801–3813):

| Relative tail offset | Field | Reached use |
|---:|---|---|
| 0 | Boss_cloak_start_time | start, middle-window age, render fade |
| 4 | Boss_cloak_end_time | end, remaining time, restart age, render fade |
| 8 | Last_teleport_time | age, future clamp, hit/fire adjustment |
| 12 | Boss_teleport_interval | age threshold and fractional adjustments |
| 16 | Boss_cloak_interval | uncloaked age threshold |
| 20 | Boss_cloak_duration | new end timestamp (not middle-window constant) |
| 24 | Last_gate_time | half/full age threshold, future clamp, producer update |
| 28 | Gate_interval | gate threshold and failure cooldown |
| 32 | Boss_dying_start_time | elapsed, rotation and deadlines |
| 36 | Boss_dying | nonzero selects death |
| 40 | Boss_dying_sound_playing | sound-start latch |
| 44 | Boss_hit_this_frame | nonzero latch, not necessarily consumed every frame |
| 48 | Boss_been_hit | persisted historical latch, not an active clock guard |

The object cloak byte lives separately in its ai_static record. The common
clock routine tests exactly 1; the death and hit guards test nonzero. The
separate visual pulse's three statics and the super-boss effect state are
not in this tail. Do not deduce rendering history, RNG, destination validity,
ownership, or the actual next dispatch from these values.

## 2. Common boss: ordered clamps, strict guards, feedback

Write G=GameTime, S/E=cloak start/end, T=last teleport, A=last gate,
I=teleport interval, C=cloak interval, D=duration. At the start of **every
reached** common boss call T=min(T,G), A=min(A,G), also when dying. The clamp
is not a general repair: G−T can still exceed H (G=0,T=L), and S/E are not
clamped. The source comment describes an older >32767 s issue; this is not
a proof of signed wrap safety or GameTime lifetime.

Non-dying, cloak byte exactly 1: the predicate is the short-circuit chain

`G−S > M && E−G > M && G−T > I`, where M=floor(7Q/3)=152917.

Each **reached** subtraction must fit i32. A false earlier guard suppresses
the following subtraction; satisfying the comparisons does not qualify
an unrepresentable subtraction. If all three are true, authority 98 gates
the teleport call. Only reaching its timestamp assignment writes T=G
(and later next_fire=0); this is not a relocation/placement certificate.
If the time predicate is false and the hit latch is nonzero, clear the
latch and write T−trunc(I/4), checked. If the time predicate is true but
authority denies the call, this fallback is **not** reached; neither an
actual teleport nor a denied one clears the latch in this branch.
Afterward G>E clears the cloak byte (not at equality).

For non-dying and cloak byte other than 1, test `G−E > C || hit` before
authority 95. The left subtraction is reached even with a nonzero hit.
If admitted, clear hit, set S=G, E=G+D, cloak byte=1; check G+D. A denied
call does not compute the deadline. The model accepts a normalized dying
and supplied authority result, not a reconstruction of network dispatch.

With E=S+D and qualified arithmetic, the middle window is
M < G−S < D−M. With D=7Q the integer ages are 152918..305834;
with D≤2M+1 there is no integer age. The thresholds are based on the
**constant** 7Q, not on the saved D; the time and authority guards still
need to pass. The range is not a promise of teleport at those times.

Additional producers: collision latches hit before several early returns;
a reached boss weapon-fire tail writes T−trunc(I/2), regardless of whether
all later effects succeeded. Thus the next eligible teleport can move
forward by I/4 or I/2 for ordinary positive I (checked at that producer,
not after a later clamp). For any subtraction a−b require L≤a−b≤H;
for G+D require L≤G+D≤H. Nonpositive/odd synthetic intervals test arithmetic,
not newly supported save values. The network receive paths can also set T=G
or S=G,E=G+D and invoke gating; original network behavior is not executed.

![Strict boss window and shared render-pulse model](../research/figures/d1-boss-clock-arithmetic.svg)

## 3. Super-boss gating and retry clock

After the common call, the super-boss routine checks master and the
visibility/distance predicate. In that reached phase use the possibly
clamped A. Let J=Gate_interval and a=G−A (checked). Restart the effect
request if a>trunc(J/2), otherwise stop; request creation if a>J and
supplied authority 99 grants it. There is no separate dying guard here.
This model neither generates a robot nor guarantees a visual effect.

A successful reached creation assigns A=G. Each of the three reached
failure paths (count, intersection, allocation) assigns
A=G−trunc(3J/4). **First** qualify 3J itself: −715827882≤J≤715827882,
then the final subtraction. For J>0, after failure at G0 and no other
writers/clamps, the next request requires G−G0 > J−floor(3J/4)=ceil(J/4).
For J=5 raw, A=G0−3; at G0+2 equality blocks, G0+3 first qualifies.
For default difficulty-dependent 3..5 second intervals, the edge lies
at 0.75..1.25 seconds; discrete visits can be later. No elapsed-time
claim if authority, scheduler or a producer intervenes.

## 4. Death arithmetic: overwritten rotations still execute

The source (AI.C:2409–2438) calls three fixed-point trig operations before
writing final rotation components. Let e=G−start and K=start+6Q.
The existing reader's reached resource-boss death guard checks exactly
the signed representability of e and K; the additional sound deadline
K−0x2ae14 is then representable since start≥L and 6Q−0x2ae14=217580>0.
`fixdiv(e,6Q)` is x86 IDIV of the scaled numerator, so r=trunc(e/6),
which always fits i32 for representable e. r−Q/8 also fits. The three
final components are trunc(e/9), trunc(e/5), trunc(e/7).

The first trig argument is the fixed square floor(r²/Q). As a mathematical
signed i32 this fits exactly when |r|≤11863283 (|e|≤71179703). However the
pinned FIX.H IMUL/SHRD selects the low 32 bits; this is **not** an x86
overflow exception at the mathematical boundary. FIX.ASM consumes only
the low 16-bit phase (AH/AL). The three angle residues are
`floor(r²/Q) mod Q`, `r mod Q`, `(r−Q/8) mod Q`. The first can be computed
portably without a 64-bit C type: split |r|=hQ+l; then residue =
`(floor(l²/Q)+2hl) mod Q`. The 64-word sine prefix and 257-word cosine
storage supply the wrapped phase's adjacent reads; the source checker
also checks their declared counts and value ranges. No trig table values
are copied into the independent tree and no original assembly runs.
The C89 helper reports strict mathematical square representability
separately from these defined low-bit phases and the final overwritten
rotation; it does not add a reader reject. A giant negative elapsed can
pass the current two arithmetic guards, not constituting a plausible
normal death sequence or a proof of which frame is reached.

Sound phase starts strictly after G>K−175636 (raw relative 217580 ≈3.32 s),
terminal request strictly after G>K (6 s at default). The existing latch,
random draws, sound/effect callbacks, and controller lifecycle are distinct
(see #276); these flags report deadline comparisons only. The sound comment
is about the 2.68 s sound duration, not elapsed time until it starts.

## 5. Rendering: one shared pulse, not a gameplay clock

OBJECT.C:521–593 computes the fade phases before reaching the middle
branch. This increment qualifies **only that reached branch**, not the
preceding signed differences/products/lighting and projection. Ordinary
robots have synthetic visual start/end G−10Q/G+10Q; the resource boss
uses saved S/E, and the player uses its own cloak timestamp. Demo capture
uses the strict start/end comparison in NEWDEMO.C:1345, not a reconstruction
of the rendering pulse. The pulse statics are shared for player and robots,
initialized to (timer=0,delta=0,dir=+1). The source explicitly notes the
multi-visible-object speed effect. Every reached middle-phase draw subtracts
F and, while timer<0, adds p, advances delta by dir and reverses at 0/4.
Here p=floor(Q/12)=5461 for robots, floor(2Q/12)=10922 for players.
From the initial state, timer always remains in [0,10921], and the eight
legal (delta,dir) phases follow 0↑,1↑,2↑,3↑,4↓,3↓,2↓,1↓ cyclically.
For one reached draw with incoming timer t,
`n=max(0,ceil((F−t)/p))`, `t'=t−F+np`, advance phase by n modulo 8.
Mixed player/robot draws share the residual but not the period. Draws
outside the middle branch do not advance these statics. In the model
0≤F≤13107, the robot can take up to 3 steps in a draw; zero F may take none.

Using exactly 60 simulation ticks with raw increments 1092/1093 summing
to Q, all draw calls reached in the robot middle branch, initial statics
zero, no other draw types, the total advances over one simulation second:

| Draws per simulation tick | 0 | 1 | 2 | 4 |
|---|---:|---:|---:|---:|
| Pulse steps | 0 | 13 | 25 | 49 |

The exact result is ceil(draws×Q/5461). Initial residual zero and raw
quantization account for the extra step. This changes presentation with
render count even keeping simulation increments identical. It is an
isolated model, not measured FPS or a claim that Win64 is defective.
Changing simulation tick rate, visible object count and draw order can
have different effects; do not make a visual phase a snapshot invariant.

## 6. Reproduction and limits

`python3 modern/tools/verify_d1_ai_snapshot_audit.py --synthetic-only`
rebuilds the same independent C89 code and exercises the matrices without
requiring the original source checkout. `--source SOURCE --replay` adds
23 source/working-file pins, anchors, committed-tree search and 18 earlier
replays; it was **not rerun in the resumed workspace** (checkout unavailable).
All 23 remote pinned blob IDs matched the runner's expected IDs; the new
source anchors were inspected in the exact source revision via GitHub.
This is not equivalent to executing the complete local source contract.

Local Python 3.12.16/GCC 14.2.0, strict C89 with UBSan: 15768 checks,
including 147 AI checks (27 added), zero failures. New oracle:
22848 common, 458773 middle-window, 104 fire, 1664 gate, 104 failure,
30 retry witnesses, 786690 death and 419456 pulse cases; four one-second
render traces. Previous #280/#281 oracles and 21+3+37+51 integrated cases
passed again. The existing CI-mode recipe and complete streaming-positions
suite also passed locally. See [tool instructions](../../modern/tools/README.md#boss-clock-arithmetic-and-render-pulse-pr-282).
No actual historical engine, DOS, Windows, port, original-resource or private-save
run; no claim about live gameplay. Research helpers are not called by
production validation or edit paths. Next: GameTime lifetime and remaining
shared-cloak vector arithmetic, then explicit dispatch qualification.

## Pinned sources

- [AI.C:331–364](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L331-L364), [1380–1399](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1380-L1399), [2115–2208](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2115-L2208), [2358–2438](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2358-L2438), [2480–2592](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2480-L2592), [3771–3815](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3771-L3815)
- [COLLIDE.C:1277–1303](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1277-L1303), [MULTIBOT.C:950–1010](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/MULTIBOT.C#L950-L1010)
- [FIX.H:107–118](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L107-L118), [FIX.ASM:967–1000](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.ASM#L967-L1000)
- [OBJECT.C:521–593](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L521-L593), [661–667](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.C#L661-L667), [NEWDEMO.C:1345](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/NEWDEMO.C#L1345)
