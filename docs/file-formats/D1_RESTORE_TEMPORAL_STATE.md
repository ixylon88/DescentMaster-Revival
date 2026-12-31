# D1 DGSS v7: saved, reset and ambient temporal weapon state

Research for [#54](https://github.com/ixylon88/DescentMaster-Revival/issues/54),
[PR #260](https://github.com/ixylon88/DescentMaster-Revival/pull/260),
after [the save observation boundary](D1_SAVE_OBSERVATION_BOUNDARY.md).
Scope: ordinary registered DOS single-player successful in-level restore
in the pinned source; not an executable trace, multiplayer/demo,
between-level flow, later ports or arbitrary historical releases.
Do not treat the file as a full process checkpoint.

## Source evidence

Revision [`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`](https://github.com/videogamepreservation/descent/tree/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1).
The witness verifies the earlier 13 source blobs and five additional
ones (Git objects and working copies).

| Source | Blob | Evidence |
|---|---|---|
| [STATE.C 667–675, 710, 744–762](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L667-L675) | `49acde87f394f336ab9167b3970d701ad7494204` | Saves time/player, raw objects, relative reactor timer, rapid-fire word |
| [STATE.C 871–914, 933–970, 1025–1043](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L871-L914) | same | Load time, level initialization, overwrite player and selected weapons, restore objects and reactor, reset weapon timers |
| [GAMESEQ.C 479–511, 533–577, 598–616](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L533-L577) | `5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f` | Temporary initial player energy/ammo, warning and timers |
| [GAMESEQ.C 1397–1418, 1444–1513, 1630–1674](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1630-L1674) | same | Load level and normal StartLevel; clear Fusion charge/autofire; reset wall-clock baseline |
| [WEAPON.C 306–352](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/WEAPON.C#L306-L352) | `f3de881f8c26d8167aafa8f0f29ce0a69bb2b5c5` | Changed-selection-only queue resets; restore first overwrites selection |
| [GAME.C 1248–1252, 1913–1927, 2269–2308](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2269-L2308) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Absolute player-fire deadlines including flare |
| [GAME.C 4036–4049, 4050–4112](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4036-L4112) | same | Warning reset; Fusion energy/charge/autofire updates |
| [LASER.C 253–274, 955–965, 1062–1085, 1177–1187, 1366–1407](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/LASER.C#L253-L274) | `4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647` | Stored bolt multiplier, warning accumulation, firing cadence and pattern |
| [OBJECT.H 359–367](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L359-L367) | `8eba158be8a009a3813251c8ef04caabeb542788` | Weapon control union |
| [PLAYER.H 206–254](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PLAYER.H#L206-L254) | `a5c8dd4d9a9d9036637b49c754f66189bec873dd` | Packed player energy and warning field |
| [COLLIDE.C 1195–1205, 1330–1340, 1595–1604](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/COLLIDE.C#L1330-L1340) | `a1f69c859ffda308c8f0b5a688f857d7c70c600c` | Reached damage paths multiply by projectile's stored coefficient |
| [GAUGES.C 806–828, 830–879, 1265–1287](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAUGES.C#L806-L828) | `5774cc26686d6fd18f9719e20b3ff9336fcbb138` | Warning sound, visual blink, partial gauge initialization |
| [CNTRLCEN.C 275–290, 332–340, 402](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L275-L290) | `80259ab3d1787269773990d02fe7a8bcfcc8f119` | Relative reactor fire countdown, strict negative gate |

## Restore classification and ordering

The loader reads persisted GameTime T **before** level initialization.
StartNewLevelSub calls StartLevel(0) on the ordinary path. The latter
resets the timer baseline (not GameTime), temporarily builds a new
ship state and clears the active Fusion charge and auto-fire time.
After the level setup, the saved player record overwrites the
temporary level stats; selected weapons are read into their globals
before select_weapon is called. The object table and reactor state
overwrite level-initialized values. Object relinking, active texture
reset and signature reconstruction remain as in #259.

| Field / state | In the DGSS writer? | Ordinary in-level restore |
|---|---|---|
| GameTime | yes | read T before level initialization |
| Player energy and ammo | yes | loaded after level setup |
| Player homing_object_dist | yes | loaded after level setup; reset at next reached object pass |
| Weapon creation_time, lifeleft, multiplier | yes, in typed record | retained when this field is active, not recreated from current selection or charge |
| Control_center_next_fire_time | yes, signed relative countdown | loaded over level initialization |
| Laser_rapid_fire | yes, footer | restored; future cadence still resource/guard dependent |
| Fusion_charge | no | zeroed in StartLevel |
| Auto_fire_fusion_cannon_time | no | zeroed in StartLevel and STATE restore |
| Fusion_next_sound_time, Next_laser_fire_time, Next_missile_fire_time, Last_laser_fired_time | no | assigned GameTime by STATE |
| Next_flare_fire_time, Missile_gun, Spreadfire_toggle, Last_warning_beep_time[2] | no | no corresponding restoration/reset in the traced assignments; ambient process state |
| Global_laser_firing_count, Global_missile_firing_count | no | restore's select_weapon calls do not clear them just by being called: selectors already equal supplied values |

The last two rows are deliberately not claims about every possible
entry path, initialization, interleaved render/control action or
build. The ordinary startup declarations initialize these globals;
no deterministic value for them can be recovered from DGSS. In
particular select_weapon resets queues only when the corresponding
selection changes; the loader fread writes the global selector
first. We do not prove that a stale nonzero queue is reached in
a specific load, nor that it forces a shot. An ordinary primary
firing call clears its queue at exit; input and death processing
also alter queues.

### Two time semantics, not two versions of the same timer

Let Q=65536 and use signed raw 16.16 arithmetic in a bounded,
non-overflowing domain. For an alive player and ordinary laser
or missile guard, with absolute deadline A and current time t,
the controller blocks on the open interval

    0 < A-t < kQ,  k=2 (primary), k=5 (secondary).

The far-future value is treated as suspect by the source: the test
does not block at the exact upper endpoint. After successful in-level
restore A=T. At t=T or t=T+F (bounded F>=0, no intervening updates),
that guard cannot block. This does **not** make a shot unconditional:
ammo/energy, input, selection, queue, death, spawn success and
the actual resume point are separate; an in-input restore is
itself later than the secondary input processing. The primary
firing loop also resets its deadline after a long gap and accumulates
resource fire_wait (or rapid-fire interval); do not infer shot
counts from time alone.

The reactor instead stores a signed remaining-time countdown R.
For an already engaged reactor, alive player and reached normal
branch, it is eligible to attempt target/gun selection for R<0,
whereas R>=0 follows R <- R-F. After a successful firing branch
it assigns a difficulty-dependent **duration**, not T plus that
duration. Its saved negative/zero values are legitimate timing
states. R=0 with F>0 requires one decrementing visit before the
negative branch is eligible, R=F requires two. The load restores
R rather than replacing it with T. This contrasts the player
weapon deadline policy without asserting that any reactor shot
will succeed.

## Fusion: stored energy loss, missing charge, retained bolt

For a supplied uninterrupted charging slice, with enough energy,
alive player, selected Fusion and successful entry into the charge
branch, the first update with C=0 deducts 2Q. Each reached
charging update adds F to C and subtracts F from energy.
The scheduled auto-fire time depends on the current GameTime,
FrameTime and energy; ongoing firing/noise/recoil and collisions
are not modeled here.

Example: supplied 100Q energy, zero charge, 64 charging updates
of F=1024, no other energy changes, no discharge. C=Q, E=97Q.
The DGSS player record retains E; the active charge is not a
field of the D1 player record. StartLevel clears C; the saved
energy overwrites the initial energy value. There is no refund
from the loaded charge. If the next charge update is reached,
E remains sufficient, and no other changes intervene:

| Next charging update | Raw energy |
|---|---:|
| Uninterrupted (C=Q) | 97Q-1024 |
| After restore (C=0) | 95Q-1024 |

The energy difference is 2Q. This is a local conditional witness,
not a measured playthrough or a guarantee of how long the real
charge lasts before auto-fire.

A distinct field in the active weapon control union is the stored
projectile multiplier, relative offset +174 in the 264-byte record
(creation_time +166, track_goal +172). The packed player energy
is at +32, homing distance at +110 in the 116-byte player record.
No in-progress charge can be derived from a surviving bolt:
for the source-conditioned successful **player-parent** Fusion
creation in single-player, the raw coefficient m(C) is

    C <= 0:       Q
    0 < C <= 4Q: Q + floor(C/2)
    C > 4Q:       4Q

Not a continuous cap at 4Q! For C=4Q-1,4Q,4Q+1 the multiplier
is 196607,196608,262144 respectively (just under 3, 3, 4).
This is a one-raw-unit threshold witness, not evidence that a
particular game charge sequence lands on all three values.
Inspecting the source rather than interpolating a smooth curve
matters. In a reached non-overflowing damage path the pre-multiply
damage d gives floor(d*m/Q). For d=5Q the last two values give
15Q and 20Q. Other damage adjustments, geometry, resources,
parent ancestry, explosions and actual reachability are separate.
After firing, the Fusion branch clears the live C only after
the two launch calls. Existing bolts retain their own coefficient
through ordinary object serialization and restore. Do not equate
it with the new ship charge, derive it from energy, or extrapolate
this narrow creation map to all weapon types/parents or cheats.
No production multiplier constraint is introduced.

## Warning distance: a serialized derived value, not a savestate clock

The object pass resets homing_object_dist to -1, then reached
Homing controllers tracking the local player compare their quick
distance to the current minimum before their later movement.
The ordinary render uses the previously accumulated field, not
a fresh global nearest-projectile search; the loader copies the
player record after gauge initialization. A positive stored value
does not prove a specific still-live Homing target or an exact
distance to any current serialized position. The subsequent
object pass overwrites the aggregate, but it does not follow
that all other warning state is reset.

For nonnegative raw distance D, the warning beep's half-delay is

    H(D) = floor(clamp(floor(D/128), Q/8, Q)/2).

If D<0 the warning branch is bypassed. For the alive/not-endlevel
case, the strict sound predicate is GameTime-last_beep[page]>H(D);
at equality no beep. The half-delay ranges from Q/16 (0.0625 s)
for D<=16Q to Q/2 (0.5 s) for D>=128Q. The two page-local beep
timestamps are not serialized and init_gauges does not reset them.
With D=64Q, H=Q/4, two supplied histories with last_beep=T and
last_beep=T-Q/2 give no/yes for the same saved distance and time.
This is a predicate counterexample, not an actual rendered
audio timing measurement. Visual warning blink uses the
GameTime bit 0x4000 and separate presentation-state conditions;
it need not match beep history. Likewise the flare guard can
differ for a prior deadline 0 versus T+Q/4 with the same T,
and the alternating missile barrel can differ for even/odd
Missile_gun. Do not infer prior firing events from these
unsaved state variables or demand a reconstructed warning
distance as a validation invariant.

## Reproduction and limits

From repository root, with git, Python 3 (tested 3.12.16),
GCC-compatible compiler (tested GCC 14.2.0) and separately
obtained original source checkout at the pinned revision (set
ORIGINAL_SOURCE to its path):

```sh
B=$(mktemp -d)
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -shared -fPIC modern/core/dms_d1_normal.c -o "$B/math.so"
python3 modern/tools/verify_d1_restore_temporal_state.py --source "$ORIGINAL_SOURCE" --library "$B/math.so"
python3 modern/tools/verify_d1_restore_temporal_state.py
cc -std=c89 -pedantic -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=undefined modern/core/dms_d1_normal.c modern/tests/test_d1_normal.c -o "$B/normal-test"
"$B/normal-test"
```

Expected: 18 pinned original blobs and working files; 388-byte
synthetic field excerpt (not a contiguous DGSS structure or
complete valid save); 262144 positive linear charge values,
10 selected boundary fixtures; 60 damage products compared
with the C89 arithmetic helper when supplied; 72 player deadline
comparisons, six relative-reactor boundaries, 42 sound predicate
cases and paired ambient-history witnesses. Existing normal suite:
112 checks, 0 failures. No source game code compiled or executed,
no actual saved file, no private data, no stock resource values.
Only the arithmetic helper is compared with C89; the lifecycle
and timing classifications are source-derived conditional models.
No production rules or write authorization changed. Next:
identify remaining runtime-dependent object fields (e.g. active
contact/creator state and alternative reload reconstruction) before
further validation changes; retain explicit unknowns.

## Actual controlled I2 follow-up (#361)

[Controlled clocks and restore](D1_CONTROLLED_CLOCKS_AND_RESTORE.md)
independently verifies the historical reset contract with two sampled
and one blind reference capture each: cancel/save-through preserve
a pending quarter-second primary deadline; cold/warm reload reset
next/last clocks, allow two new laser bolts and debit half an energy
unit on a press inside the old deadline. All four then have the
same next deadline. Compare the actual consumer and ordered weapon
identities, not just the later scalar deadline. Warm restore
samples can show a clock before the settled player projection; this
is not itself proof of a consumer running on partial state.

## I3 moving-save restore boundary

[I3 Motion](D1_I3_EXTERNAL_OBSERVATIONS.md#4-new-independent-restore-defect-rst-10)
establishes a further independent field-validity distinction. Both
ordinary restore routes read the saved object motion record, but main
game entry zeros ship velocity through fly_init before the first
positive native step, while in-flight restore retains it. Robot
velocity remains saved in both. Source also clears thrust, rotational
velocity and rotational thrust (not separately observed). RST-10
[DOS #128](https://github.com/ixylon88/Descent/issues/128) / [Win64 #288](https://github.com/ixylon88/Descent-Win64/issues/288):
preserve legitimate stored physics on both load paths, separate fresh
ship initialization; no claim that their subsequent steps are equal.
