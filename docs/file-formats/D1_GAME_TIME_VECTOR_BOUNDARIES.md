# D1 GameTime lifetime and cloak-vector bounds

Research contract for the registered D1 v1.5 DGSS context; no change to
the parser, write admission, activation or engine. Raw signed 16.16 units:
Q = 65536, L = -2147483648, H = 2147483647.

## Separate clocks

Source: [pinned historical tree](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
Paths and line numbers below refer to that revision, not executable traces.

| Source | Observation |
|---|---|
| MAIN/MGLOBAL.C:188; FIX/FIX.H:72 | GameTime is a signed fix, initialized to zero. |
| MAIN/GAME.C:3954–3995 | Player statistics and initial cloak/invulnerability checks, optional render, new FrameTime calculation, dead/control processing, input, then unguarded GameTime increment. Input may restore a saved time. |
| MAIN/GAME.C:3995–4038 | End-level return is after the increment; demo/ordinary object-update dispatch later. |
| MAIN/GAME.C:1248–1252; MAIN/GAMESEQ.C:1630–1674 | reset_time resets only the hardware-reference stamp; called on level start. |
| MAIN/GAMESEQ.C:479–489, 533–574, 686–702 | New-game statistics are reset separately; ordinary level init resets time_level (network rejoin exception). Statistics add the previous FrameTime before the new calculation; strict >3600Q rollover to hour counters. |
| MAIN/STATE.C:668, 872–884 | Serialized GameTime at DGSS offset 0x13b9, read before new-game initialization; subsequent saved player restore separate. |
| MAIN/NEWDEMO.C:1464, 1974 | Demo header writing and playback read of GameTime. |
| MAIN/MAKEFILE:23–35, 274–275 | game.obj is in DESCENT_OBJS, tempgame.obj (alternate copy with increment) is not. |
| BIOS/TIMER.ASM:262–282, 291–309; MAIN/GAME.C:1256–1323 | Independent PIT stamp conversion and signed frame-time subtraction before ordinary clamp. |

Lexical scan of 320 committed MAIN C/H files, comparing each returned blob
ID with the pinned tree: six direct assignment/address candidates after
excluding logical AND. Definition MGLOBAL.C:188; increments GAME.C:3995
and TEMPGAME.C:3323; STATE.C:668 (write to file, not to clock) and 872
(read); NEWDEMO.C:1974 (read). 29 files contain the token. This is not a
whole-program alias/indirect-write proof. The build selection matters.
There is no direct GameTime reset in the inspected new-game or level-init
functions. A save is a raw timestamp, not its preceding lifetime.

## Exact signed bounds

For the ordinary reached increment with 0 <= F <= 13107 (normal clamp
436..13107, excluding special profiles), G + F is representable iff
G <= H - F. Negative G by itself is not a proof of invalid arithmetic.

From zero, H/Q = 32767.9999847412 s; the first mathematical sign crossing
is at exactly 32768 accumulated simulation seconds (9 h 6 min 8 s).
At exact one-second partitions of 30/60/120 visits, the first crossing is
at 983040/1966080/3932160 visits respectively. This is neither wall time
nor level duration. Saves and demos can replace G. At a positive absolute
deadline offset J, G+J may become unrepresentable earlier: G > H-J
(e.g. 7Q for the default boss cloak duration). A raw word modulo 2^32
would repeat after 65536 s (18 h 12 min 16 s); H+1 has the MIN bit pattern.
These are mathematical bit-pattern illustrations, not a guarantee of
signed C overflow behavior, historical executable behavior or a port bug.

For the bounded nonnegative PIT stamp conversion, the assembly reduces
the high word by the divisor 1193180 before unsigned DIV, retaining the
low 32 quotient bits. The signed interpretation crosses at 32768 s of
that scaled stamp. It is not the independent accumulated simulation
clock. For example, previous stamp H-100 and next L+99: mathematical
signed subtraction is -4294967096 (outside i32); low-word illustration
is +200, then the ordinary clamp would yield 436. The subtraction occurs
before the clamp; neither wrap nor successful execution is assumed.
Likewise, recent timestamp H-1 and current L have mathematical difference
-4294967294, low word +2, but the signed ordering reverses: the boss
future-time clamp can classify that timestamp as future. Separate absolute
ordering, elapsed arithmetic and frame production in tests.

## Cloak vector range after a reached query

Historical anchors: MAIN/AI.C:1693–1700, 1829–1853;
VECMAT/VECMAT.ASM:262–280, 370–379, 428–468, 568–581, 631–656;
FIX/FIX.INC:74–85. Work extends
[D1 cloak belief history](D1_CLOAK_BELIEF_HISTORY.md) and
[boss arithmetic](D1_BOSS_CLOCK_ARITHMETIC.md), not dispatch, raycasts,
dot/FOV, collision or sound.

1. Reached signed age d = G-T (checked); drift only if d > 2Q.
   s = 8d must fit; maximum qualified d = 268435455, s = 2147483640.
   The source updates T before random-vector/position processing, so
   checked helper failure does not imply the original state is atomic.
2. With three supplied 15-bit draws r, the odd first component makes the
   raw random vector nonzero. Its x magnitude <=16383; y,z <=16384.
   Sort magnitudes a >= b >= c, let h=floor(b/4)+floor(c/8).
   Quick magnitude m=a+h+floor(h/2) is in [1,25598]. Each normalized
   coordinate u=trunc(Q*v/m) is in [-Q,Q].
3. SHRD-style fixed multiplication e=floor(u*s/Q) is in [-s,s];
   no component multiply narrowing can overflow at this qualified scale.
   Actual position addition P'=P+e must still fit independently in
   each component. The exact all-draw sufficient **and componentwise
   necessary** margin is L+s <= P_i <= H-s. Both +/-Q are attainable
   normalized coordinates on every axis (x axial; y/z with tiny odd x
   and other coordinate zero). At max s the interval is [-8,7] raw.
   This universal margin is not a necessary bound for a particular draw
   and is not a file-rejection rule.
4. Whether drift ran or not, reached local direction requires D=P'-O,
   where O is the supplied query origin; each signed subtraction must
   fit, each abs(D_i) must fit (exclude L), and the quick magnitude must
   be <=H. If magnitude >0, normalized coordinates fit [-Q,Q].
   A zero vector skips division. No guarantee of subsequent geometry.

Witnesses without drift: P=(H,0,0), O=(-1,0,0) fails subtraction;
P=(L,0,0), O=0 passes subtraction but fails absolute value;
P=(H,H,0), O=0 fails quick sum; P=O succeeds with zero direction.
A valid age and a valid position do not prove a valid reached direction.
The same saved timestamp may have different results with different draws
or query origins. No retroactive normalization or modification of records.

## Reproduction and limits

Run the checked C89 helpers and independent Python integer matrix via
[tool instructions](../../modern/tools/README.md#game-time-lifetime-and-cloak-vector-boundaries).
The clock/relative-vector predicates are research-only and leave output
unchanged when unqualified; no runtime recovery or modulo emulation.
12 detached original file hashes checked locally; entire 320-file scan
performed through the pinned GitHub tree, not a local original checkout.
The optional checkout mode reproduces the lexical scan; not run locally
in this session. No private inputs, actual game, DOS, Windows or port
execution. No newly established global snapshot gate, no recommended
automatic reset/rebase or negative timestamp rejection.
