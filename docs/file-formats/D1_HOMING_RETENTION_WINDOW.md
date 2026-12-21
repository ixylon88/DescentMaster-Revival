# D1 homing: frame-time-dependent retention and render-phase prerequisites

[PR #254](https://github.com/ixylon88/DescentMaster-Revival/pull/254)
continues #54, [PR #253](D1_WEAPON_SPEED_LINEAR_PROFILE.md#equal-time-cadence-witness-pr-253)
and the existing [conditional tracking-phase diagnostic](D1_EXPLOSION_TARGET_UNION.md).
This is a narrow read-only angular-threshold diagnostic, not target selection,
a homing simulation or a new validator/write gate.

## Pinned original source

DOS revision `f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`.

| Source | Git blob | Evidence |
|---|---|---|
| [GAME.C 1263–1297, 1324–1331](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1324-L1331) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Ordinary frame range and dynamic retention threshold |
| [LASER.H 218–224](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.H#L218-L224) | `a45d375468243db7f18c52c2623d6f363fea4e14` | Base dot, straight interval |
| [LASER.C 491–528, 580–598, 650–668, 681–734](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L491-L528) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Retention, acquisition, search phase |
| [VECMAT.ASM 428–468, 631–678](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/VECMAT/VECMAT.ASM#L631-L678) | `7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4` | Quick normalization by component division and dot product |
| [RENDER.C 1677–1689, 1756–1764](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/RENDER.C#L1756-L1764) | `83d8e3e4c33ca012fd803dc96d1255f62f14b2a7` | Increment of rendering FrameCount |
| [STATE.C 667–710](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L667-L710) | `49acde87f394f336ab9167b3970d701ad7494204` | Saved GameTime, objects; no serialized FrameCount |

## Distinct retention and acquisition conditions

Let Q=65536, ordinary raw FrameTime F in [436,13107],
base B=3Q/4=49152. The original dynamically computed minimum
for **retaining** a target is

    L(F) = B + 3(Q-B)/4                    if F <= Q/16
           B + floor((Q-B)*(Q-4F)/Q)      if Q/16 < F < Q/4
           B                               otherwise

For the ordinary range the third branch is unreachable.
Since Q-B=Q/4, the middle branch simplifies exactly, without
rounding error, to Q-F; the small-F branch is 61440.
Thus L(F)=Q-max(F,4096). Unlike the source comment suggesting
greater visibility with smaller FrameTime, the reached comparison
is dot >= L(F): a higher threshold is a **stricter** angular
prerequisite. It saturates at F<=4096 (nominal >=16 Hz).
This does not say the overall controller performs worse at higher
rates: correction frequency and re-search are distinct mechanisms.

Retention uses the saved/current **orientation forward vector**,
not the velocity direction (LASER.C 514–524). The target direction
is quick-normalized. Missing goal, cooperative mode, cloaking and
wall visibility separately affect trackability. The direction
addition in the subsequent homing controller instead uses current
velocity (LASER.C 967–987). For polygon weapon resources the visual
orientation is separately blended toward that velocity with weight
8*FrameTime (LASER.C 889–906), then a basis is constructed.

The angular tests in the [render-list acquisition](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L565-L598)
and [complete acquisition](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L622-L668)
use the constant B, with strict dot > B. Other eligibility and visibility
conditions differ; the complete search also checks quick distance
against 250Q. The initial nonplayer single-player branch can choose
the uncloaked local player directly (LASER.C 560–563). Do not
generalize the angular acquisition test to that shortcut.

Also the comment in LASER.C 944 says half a second, but the
actual LASER.H constant is Q/8=8192 (0.125 s). The strict comparison
creation+8192 < GameTime controls entry into tracking; equality
is still straight. The existing diagnostic already uses 8192.

## Exact synthetic axis witness

No original weapon, distance history or level geometry is used.
Take forward (Q,0,0) and target-offset (4Q,Q,0).
Quick magnitude is 4Q+Q/4+Q/8=286720. The positive x component
after normalization is floor(4Q*Q/286720)=59918. With the chosen
forward vector the raw dot equals 59918 (~0.914276).
This is not the Euclidean cosine of the geometric angle:
quick normalization is an approximation.

| Nominal Hz | F=floor(Q/Hz) | L(F) raw | Angular retention for dot=59918 |
|---:|---:|---:|---|
| 5 | 13107 | 52429 | Pass |
| 10 | 6553 | 58983 | Pass |
| 15 | 4369 | 61167 | Fail |
| 16 | 4096 | 61440 | Fail |
| 30 | 2184 | 61440 | Fail |
| 60 | 1092 | 61440 | Fail |
| 120 | 546 | 61440 | Fail |
| 150 | 436 | 61440 | Fail |

The static acquisition dot test passes for this synthetic offset in
every row; that is not proof of an actual acquisition. At 60 and
120 simulation visits per second the threshold itself is identical.
Do not attribute changes between these rates to the threshold alone.

![Retention threshold, synthetic raw dot, and frame-phase example](../research/figures/d1-homing-retention-window.svg)

## FrameCount is a separate clock

[GAME.C 3969–3984](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L3969-L3984)
conditionally renders before calculating the frame duration. The
original render routine increments FrameCount after the rendered
view or end-level render. It is not necessarily a display-present
counter in a modern renderer. LASER.C 681–734 attempts a new search
after failed retention only on ((slot XOR FrameCount) % 4)==0.
When the saved goal is still trackable, it is retained without this
phase gate; search results in the controller's local variable need
not replace the stored goal. Phase or visibility cannot be inferred
from the saved object and GameTime alone.

A deliberately hypothetical porting regression: sample eight fixed
simulation visits at frame phases 0,1,2,3,0,1,2,3, giving every slot
residue two search opportunities. A naive render counter advancing
by two between simulation visits instead gives phases
0,2,0,2,0,2,0,2; only even slots have opportunities. Advancing by four
gives only residue zero. With a different initial phase the permitted
residues shift. This is a counter-sampling witness, not a measured
failure in the original game or a current port. For deterministic
fixed-tick gameplay, both phase scheduling and frame duration need
to be independent of presentation; a particular historical
phase-equivalence profile remains a separate choice.

## C89 diagnostic and executed tests

`dms_d1_homing_retention_dot_limit` returns the exact raw threshold
only for the ordinary range. A null output or out-of-range time fails,
preserving any existing output. No change to
`dms_d1_tracking_phase`, original save interpretation or snapshot
holds from #252. Do not equate an angular pass with trackability.

Reproduction from the repository root, GCC 14.2 strict C89/UBSan and
Python 3.12.16; optional source path is a checkout at the pinned DOS
revision above. No game assets needed:

    B=out/homing-retention
    mkdir -p "$B"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_object.c modern/tests/test_d1_object.c -o "$B/object-tests"
    "$B/object-tests"
    cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_object.c -o "$B/object.so"
    python3 modern/tools/verify_d1_homing_cadence.py --library "$B/object.so" --source <original-source-checkout>
    python3 modern/tools/verify_d1_player_weapon_relation.py "$B/object.so" --source <original-source-checkout>
    inkscape docs/research/figures/d1-homing-retention-window.svg --export-width=1040 --export-filename="$B/homing-window.png"

Executed locally: 12,883 C89 object checks, 0 failures;
12,672 exact direct C threshold comparisons against the unsimplified
wide-integer formula, 6 invalid-call controls, 8 rate rows and
3 phase-sampling cases; 14 exact source blobs and working files.
Existing relation oracle also passed (24,168 player comparisons,
24,480 ordered-pair comparisons and 256 pair-table comparisons).
Existing CI compiles/runs the object tests; the independent new
Python oracle is a local research tool. CI status separately in PR.
No original-game or real save test, no production authorization,
no change to simulation or port.
