# D1 AI reached-phase time arithmetic

Follow-up to the [snapshot audit](D1_AI_SNAPSHOT_AUDIT.md) and
[consumer references](D1_AI_CONSUMER_REFERENCES.md), PR #280.
The evidence is the pinned D1 registered 1.5 source context used by the
earlier research, not a reconstruction of past/future frames from a save.

## Contract and scope

The packed DGSS v7 AI block stores signed i32 agitation at +4, local
records at +8 (184 bytes per object slot), and eight shared timestamp/
position records at +104408 (16 bytes each, timestamp first).
In each local record, `next_fire` is at +20 and
`time_since_processed` at +40. Saved GameTime is at 0x13b9.
The time quantities below are raw signed 16.16 units; Q = 65536.
Agitation is an ordinary signed integer, not a fixed-point value.
Let L = -2147483648, H = 2147483647.

The independent C89 models in `dms_d1_ai.c` evaluate only named
**reached** arithmetic phases. They are not wired into the production
candidate, structural reader or writer: the saved state does not establish
the next frame, the branch reached, or the intervening updates. No new
hold, acceptance or write permission is introduced.

### Ordinary frame profile

`calc_frame_time` (GAME.C:1256–1323) doubles the measured frame in turbo
mode before clamping to Q/150..Q/5 (436..13107 raw). RealFrameTime is
captured before the clamp. Debug fixed-frametime overrides and arcade
halving follow; demo/external time sources and arbitrary overrides are
not claimed here. The conservative mathematical domain is
0 <= F <= 13107, including the zero boundary, not a claim that the
normal clamped frame can be zero. `GameTime += FrameTime` occurs in the
game loop (GAME.C:3995); its own lifetime arithmetic is a separate
prerequisite.

## 1. Local relative clocks

AI.C:2721–2724 returns on SKIP_AI_COUNT before the guarded update;
AI.C:2778–2783 updates N and S only on a reached visit.

| Counter | Guard (before update) | Result if true | Result otherwise |
|---|---|---|---|
| N = next_fire | N > -8Q | N - F | N |
| S = time_since_processed | S < 256Q | S + F | S |

For any signed i32 N, S and any F in the profile, both reached
operations are representable. If N changes, N is at least -524287,
so N-F >= -537394; N-F <= H because F >= 0.
If S changes, S <= 16777215, so S+F <= 16790322; S+F >= L.
Values outside a guard remain untouched. This proves these two
operations only, not the semantic plausibility of every stored value.
The guard is **not saturation**: a crossing may overshoot by F-1 raw
units. A negative fire timer can mean ready to fire.

After intervening returns and distance/time slicing, AI.C:3046 resets S
to the negative of trunc((slot & 3)*F/2). The explicit C89 model
divides the nonnegative magnitude first; this gives historical
x86 truncation toward zero without assuming C89 negative-division
rounding. The four phases at F=13107 are 0, -6553, -13107, -19660.
The reset is conditional, not part of every increment. The model
returns it separately. A skipped AI visit does not execute the
counter updates; visiting and completing the expensive phase are
different. Neither accumulator is a wall-clock reconstruction.

## 2. Shared cloak memory

AI.C:1830–1843: only the first visibility computation in a visit,
with player cloak active, reads and subtracts the selected slot
timestamp. The slot is object index modulo eight; other robots may
refresh it first. AI.C:3550–3559 also refreshes all slots to the
current player position/time. It is not the player's cloak-start timer.

Let d = GameTime - last_time. Compute the mathematical difference
first and require L <= d <= H. This is necessary even when the drift
branch would not run. If it is valid:

| Raw difference | Drift arithmetic for reached visibility |
|---|---|
| d <= 2Q | No drift; includes negative signed differences |
| 2Q < d <= floor(H/8) = 268435455 | 8d representable; slot timestamp updated |
| d > 268435455 | Difference is representable, but drift scale is not |

2Q is two seconds; the final scale boundary is one raw tick
below 4096 seconds. The helper produces separate subtraction and
scale outcomes; it does not calculate the random direction or
qualify the subsequent vector fixed multiplications/additions.
No negative timestamp rule or unsigned-wrap reinterpretation follows.
A future timestamp alone is not evidence that the game reached this
phase or that a historical save is valid.

A separate firing path (AI.C:1293–1319) uses the same slot difference
only after firing, morph, exploded-player and cloak gates. It compares
d to CLOAK_TIME_MAX/4 (7.5 s, CLOAK_TIME_MAX = 30Q, PLAYER.H:199),
then compares a draw with half of fixdiv(d,30Q). A positive representable
d makes the mathematical quotient representable, but **does not**
require the drift scale to be representable. Do not apply a visibility
drift threshold to the firing-only consumer. The actual division,
other firing arithmetic and subsequent vector operations remain outside
the model.

## 3. Agitation depends on the reached consumer

The source restores the signed integer as-is (AI.C:3797).
Initialization at zero and the event-driven cap of 100 do not imply
a freshly restored value was capped before every later consumer.

- **Visibility:** after unobstructed geometry or a hit on the player,
  AI.C:1018–1033 compares a dot product to
  `field_of_view - (Overall_agitation << 9)`.
  For a portable signed-32 arithmetic proof, require
  0 <= A <= floor(H/512) = 4194303. A negative signed shift is
  outside this portable proof; no historical machine behavior claimed.
  Then independently check L <= field_of_view - 512A <= H,
  using the resource/difficulty field. E.g. A=4194303 permits the
  shift magnitude but FOV=-513 exceeds the negative subtraction limit.
  This is not a geometry or dot-product proof.
- **Random path request:** in non-multiplayer, non-still/non-run-from
  behavior with A>70, distance < 200Q and first draw < F/4,
  the *second* 15-bit draw r is multiplied by A-40
  (AI.C:2819–2823). For that draw, require r=0 or
  A-40 <= floor(H/r). For all possible r in 0..32767 the upper
  bound is 65578. Beyond that, some draws may still be safe;
  an increment-safe or FOV-safe A is not necessarily product-safe.
  Path depth and actual path feasibility are independent.
- **Awareness event:** only a successfully accepted event reaches
  the conditional increment and upper cap (AI.C:3592–3597).
  If increment is selected, first require A < H;
  otherwise no addition. Then min(100,A+increment) is
  representable. The cap is upper-only and occurs *after* the
  increment. This is a portable intermediate-range observation,
  not a claim of an ordinary-game failure.

### FPS and visiting

The first random gate uses floor(F/4) accepted raw draws out of
32768, conditional on all prior gates. At representative F values
2184, 1092, 546 (about 30/60/120 FPS), it admits 546, 273, 136
draws respectively. This is not a probability per second: visit
skips, distance slicing, additional random draws, resets and shared
timestamp refreshes alter which operations are reached. Quantization
and the four-phase reset also change with F. These are source-level
FPS dependencies, distinct from an observed runtime effect or a
Win64 regression. No port change is proposed.

## 4. Reproducible tests and remaining work

Use `modern/tools/verify_d1_ai_snapshot_audit.py --source SOURCE --replay`.
The historical checkout is pinned at
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`;
the runner verifies 14 exact Git blobs, including GAME.C and PLAYER.H,
and checks the branch/producer ordering. It builds strict C89 with
UBSan. The Python oracle uses arbitrary-precision integers rather
than running original expressions on unqualified input.

- 19 added C89 assertions (96 AI checks; 15717 total across the runner).
- 576752 clock/phase cases, every raw F=0..13107, four reset phases
  and selected signed/guard boundaries.
- 144 shared timestamp pairs.
- 360580 agitation/FOV/draw/cap evaluations including every 15-bit
  draw for eleven selected agitation values.
- The previous 21+3+37 integrated cases, 51 consumer cases, and
  18 earlier replays passed; CI-mode and the full streaming-positions
  suite passed locally on the strict C89/UBSan build. No new candidate
  status is issued.

See [tool instructions](../../modern/tools/README.md#ai-phase-arithmetic-pr-280).
There are no private saves, original-game runtime, Win32/DOS builds
or port experiments in this increment. [PR #281](D1_AI_AWARENESS_TIMESTAMPS.md) follows up on absolute
sound/visibility times, awareness expiry and firing-time producers.
Boss clocks, shared vector arithmetic and actual reached-frame
qualification remain open.
The experimental editor remains incomplete.

## Sources

Pinned historical paths, line ranges:
[GAME.C:1256–1323](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1256-L1323),
[AI.C:1018–1033](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1018-L1033),
[AI.C:1293–1319](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1293-L1319),
[AI.C:1830–1843](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L1830-L1843),
[AI.C:2721–2827](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2721-L2827),
[AI.C:3030–3046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3030-L3046),
[AI.C:3550–3597](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L3550-L3597),
[AISTRUCT.H:228–249](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AISTRUCT.H#L228-L249),
[PLAYER.H:199](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L199).
