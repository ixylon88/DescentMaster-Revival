# D1 Registered v7: shared reactor countdown station arithmetic

[PR #239](https://github.com/ixylon88/DescentMaster-Revival/pull/239), continuing [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

This is a deliberately bounded **snapshot predicate**, not a countdown
simulation, proof of future timing, identification of the original
installation, or authorization to write. It extends the
[physics/timing profile](D1_PHYSICS_TIMING_PROFILE.md) independently of
turbo and the earlier active dead-object/global-seconds checks.

## Source and saved fields

Analysis of the pinned D1 source revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1` (32-bit DOS target).
Exact Git blob IDs:

| Source / lines | Blob | Evidence |
|---|---|---|
| [CNTRLCEN.C 196–229, 348–405](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L196-L229) | `80259ab3d1787269773990d02fe7a8bcfcc8f119` | Optional fireball target; common destruction; boss-level object ghosting |
| [AI.C 2433–2437](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/AI.C#L2433-L2437) | `85a092e4844ff0f3ff17405438052a91883ce876` | Boss death invokes destruction without an object pointer |
| [FUELCEN.H 202–216](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.H#L202-L216) | `16a7bb4c771d740c2b8c4f6ee27f3d93444d7c2e` | 40-byte station, signed 16.16 Timer at record +20 |
| [FUELCEN.C 342–382, 786–872](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L786-L872) | `8af10e2644805f1dd41a73df71b24198d386c0bd` | Timer initialization/reset, elapsed-time addition, both arithmetic branches, iteration |
| [GAME.C 1283–1298](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L1283-L1298) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | RealFrameTime copied before ordinary clamp |
| [FIX.H 79–86](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L79-L86) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb` | Fixed-point integer shift and conversion |
| [STATE.C 736–748, 1017–1032](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L736-L748) | `49acde87f394f336ab9167b3970d701ad7494204` | Saved destroyed/seconds words, station table and separate reactor object state |

### Invisible reactor in boss levels

In single-player, if the level has both a boss and a control-center
object, [level initialization](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/CNTRLCEN.C#L348-L405)
changes the latter to type OBJ_GHOST, render RT_NONE, and sets the
presence flag to zero. This does not remove a type-3 control-center
station from the separate segment/station table.
The boss's death calls the shared destruction routine with no object.
It toggles the linked walls and sets the global destroyed word before
checking presence; the dead-object index can remain -1.
The optional object-attached fireballs use the presence/index/seconds
predicate, whereas each type-3 station uses the destroyed word only.
Accordingly, neither a visible reactor nor a dead-object reference
is required for the countdown arithmetic to run. This explains the
reported invisible reactor on boss levels such as level 27; the actual
level-27 data and a boss-death save were not tested in this increment.

![Separate boss/physical-object activation and station timer bounds](../research/figures/d1-reactor-countdown-arithmetic.svg)

## Signed arithmetic

Let Q = 65536, d = stored difficulty (0 through 4), c = 50 − 5d
(seconds), C = cQ, T = saved raw station Timer and R = the next raw
RealFrameTime. Model the signed 32-bit DOS expressions (not an
assertion about optimized original machine code).

The original initial/reset Timer is raw -1, not -Q. A lower bound of
zero is therefore incorrect. The countdown computes T' = T + R and
the shared seconds word becomes c − floor(T'/Q) (arithmetic right
shift on the target). The latter subtraction fits for any representable
T'. It is incorrect to require the stored seconds word to be exactly
derived from every station timer: the word is separate and stations
run consecutively, updating it each time.

Below the threshold T' < C, the source first evaluates a product
327680 × floor(T'/Q) × (FrameTime & 15), then divides by 16.
The subsequent assignment overwrites that value. We still bound
the source-level intermediate conservatively for every possible
low nibble 0–15: floor(T'/Q) ≥ -436, since

- 436 × 327680 × 15 = 2143027200 ≤ 2147483648;
- 437 × 327680 × 15 = 2147942400 > 2147483648.

The positive side is bounded by c−1 ≤ 49. The later actual size
calculation divides by trunc(0.65Q) = 42598; with T' > 5Q and
T' < C, multiplying that truncated quotient by ten also fits.
The overwritten expression might be optimized away; this is a
conservative policy, not evidence that the game crashes at the bound.

At/after threshold, the flash expression multiplies (T' − C) by
16 before converting to an integer. It fits precisely when
T' − C ≤ floor(INT32_MAX/16) = 134217727 (0x07ffffff).
The subsequent reset/death condition does not protect the earlier
multiplication.

The conservative snapshot envelope for each active type-3 station is

    L = -436Q = -28573696 (raw 0xfe4c0000)
    U(d) = (50 - 5d)Q + 0x07ffffff
    L <= T <= U(d)

For the declared conditional model **0 ≤ R ≤ U(d) − T**, the addition
and the listed elapsed/flash expressions fit. At U(d) this headroom
is zero. T > U(d) leaves no nonnegative increment within those
bounds; T < L is held conservatively (a particular increment or
FrameTime nibble may still make it safe). In neither direction is
a bound on future R derived from the save. RealFrameTime can exceed
the clamped FrameTime even without turbo. No guessed clamp, timer
normalization, or positive future-frame guarantee is supplied.

## Shared predicate and regression evidence

During the reference pass, accumulate a single flag for any active
type-3 station outside the envelope, using unsigned raw comparisons
in C89. Read only the already streamed 40 bytes. After the existing
dead-object and global-seconds checks, report REFERENCE (7),
`reactor station timer arithmetic`. Shape-only preview, dormant
stations and other station types retain previous treatment; turbo
holds remain independent. No extra reads, allocation, receipt field,
resource-identification claim, or editor write permission.

Run the strict C89/UBSan build and seven local commands in
[the resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
With GCC 14.2.0: 445/445 structure checks, 130 installation
observations (15 new holds and 20 new incomplete controls), including
direct candidate comparison and timer-before-turbo precedence;
69 new streaming position/reference observations (60 five-difficulty
boundaries, two dormant controls, four ghost-object cases and three
multi-station cases). Existing direct/guarded review, 37 recovery-pair
observations with 66 single comparisons, and guarded-stage regressions
passed. Synthetic input bytes preserved. The ghost fixture is an
independent minimal test, not original level data.

Native matrices extend V2/V3 preparation and activation with three
held preflights each (Save, Restore current, Restore source) and V3
coherent receipt recovery by six observations (three rotation states
× Save/Restore). CI on implementation commit `166f30a10cfbbe42b71adc130595dd9c49935986`:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50691347320)
(GCC/Linux and MSVC/x86) and
[legacy Open Watcom/x86 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50691347253)
passed. The [MSVC native log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50691347320/job/156419112987)
reports 445/445 structure checks and:

| Native matrix | New station timer holds | Total observations |
|---|---:|---:|
| V2 continuous preparation | 3 | 95 |
| V3 continuous preparation | 3 | 151 |
| V2 forward activation | 3 | 99 |
| V3 forward activation | 3 | 176 |
| V3 coherent receipt recovery | 6 | 227 |

All 12 new native preflight holds preceded Stage/receipt creation or
rotation; all six coherent-receipt cases held. The fixtures compare
input bytes and identities. No new private or original-game tests.

Follow-up: [countdown rotation-velocity arithmetic](D1_REACTOR_ROTATION_ARITHMETIC.md)
bounds X/Z additions for the conditional uninterrupted station pass.
Ordinary player rotation integration, other timer consumers,
resource/geometry effects and future timing remain open. The
ordinary write-path roadmap is unchanged.
