# D1 Registered v7: countdown rotation-velocity arithmetic

[PR #240](https://github.com/ixylon88/DescentMaster-Revival/pull/240), continuing [issue #54](https://github.com/ixylon88/DescentMaster-Revival/issues/54).

The shared [reactor station timer predicate](D1_REACTOR_COUNTDOWN_ARITHMETIC.md)
bounds elapsed/flash arithmetic. This increment bounds another
consumer, the rotation-velocity additions that make the ship shake.
It is a conservative conditional snapshot predicate, not a simulation
of player motion or future frames, nor production write authorization.

## Sources and layout

Pinned original D1 DOS source revision
`f6fb1c30a06725b403dfa7db4b251ecea1c3efc1`; exact Git blob IDs:

| Source / lines | Blob | Evidence |
|---|---|---|
| [FUELCEN.C 798–810, 821–872](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/FUELCEN.C#L798-L872) | `8af10e2644805f1dd41a73df71b24198d386c0bd` | X/Z rumble before updating the seconds word; station order and death branch |
| [OBJECT.H 345–355, 402–429](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/OBJECT.H#L345-L355) | `8eba158be8a009a3813251c8ef04caabeb542788` | Packed object and physics union |
| [FIX.H 72–110](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/FIX/FIX.H#L72-L110) | `3cca4c8960b76939d38432c3f37b9b36dadb03eb` | Q = 65536; signed IMUL followed by SHRD 16 |
| [GAME.C 2158–2168](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L2158-L2168), [4034–4046](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.C#L4034-L4046) | `a8b96b8c0dab275761f8e181b8dd225f85a4e19d` | Source specifies the 15-bit rand range; movement precedes stations |
| [GAME.H 317–318](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAME.H#L317-L318) | `1007a8648b8c7b3a0b1c7a73af07629632cf2602` | Flash palette assignment, no intervening clamp |
| [GAMESEQ.C 1216–1222](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1216-L1222), [1305–1394](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L1305-L1394) | `5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f` | In a normal game death in destroyed mine advances level and clears destruction |
| [GAMESEQ.C 358–365](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L358-L365), [398–433](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/GAMESEQ.C#L398-L433) | same | Console object assignment and initial level player slots |
| [STATE.C 874–902, 933–970, 1017–1030](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/STATE.C#L874-L902) | `49acde87f394f336ab9167b3970d701ad7494204` | Start level, restore player, objects and countdown/station records |
| [PHYSICS.C 466–528](https://github.com/videogamepreservation/descent/blob/f6fb1c30a06725b403dfa7db4b251ecea1c3efc1/MAIN/PHYSICS.C#L466-L528) | `604b1fbc8448004ef84a8854af2d1d0951a66397` | Earlier ordinary rotational integration; X pitch, Y heading, Z bank |

The 264-byte disk object has the movement union at +94. The
physics representation precedes rotvel by 36 bytes (two 12-byte
vectors, mass, drag and brakes). Thus its X/Y/Z raw signed 16.16
components are at +130/+134/+138. The rumble routine accesses X
and Z directly, without testing the movement tag. It does not use Y
or other objects' rotation velocities. The candidate uses the saved
Player.objnum (already bounded and checked for local type/ID),
without assuming slot zero. Correspondence with the actual console
pointer after level initialization and restored player data is still
an independent player-identity prerequisite; this step does not
establish it.

![X and Z rotation impulses and the uninterrupted station sequence](../research/figures/d1-reactor-rotation-arithmetic.svg)

## Exact endpoints for a single call, conservative for multiple

Let s be the shared seconds word on entry to a station, Q = 65536.
For the first active station use the saved s; the existing
arithmetic predicate holds s < -32751. The game clamps only above 16.
Define

    A(s) = 3Q/16 + Q(16 - min(s,16))/32
         = 12288 + 2048(16 - min(s,16))
    k(s,r) = floor((r - 16384) A(s) / Q),  0 <= r <= 32767

The target rand range is stated by the original source. No particular
RNG state or independent real RNG draws are asserted: use every
possible value as a conservative domain. Signed IMUL produces the full
product; SHRD selects the low 32 bits of the product shifted by 16,
so for representable quotients negative fractions round toward minus
infinity (not toward zero). A is positive and divisible by 2048;
its maximum for admissible s is 67,119,104. Thus the original wide
multiply/shift result fits signed 32 bits. The risk here is the
subsequent addition to X and Z, not the multiply's wide intermediate.

Since A is divisible by 4, monotonicity gives

    k_min = -A/4
    k_max = A/4 - ceil(A/Q)

| s (seconds) | A (raw) | Smallest k | Largest k |
|---:|---:|---:|---:|
| ≥16 | 12288 | -3072 | 3071 |
| 0 | 45056 | -11264 | 11263 |
| -4 | 53248 | -13312 | 13311 |
| -32751 | 67119104 | -16779776 | 16778751 |

Both endpoints must fit when added to each saved component.
The positive endpoint is smaller in magnitude; forcing symmetry
would impose an unnecessarily restrictive extra margin.

### Consecutive stations

All type-3 stations are visited in table order if the global
destroyed word is nonzero. The shared seconds word is overwritten
**after** each station's rumble. For subsequent calls in the same
uninterrupted active countdown, the preceding call must not have
entered its death branch: after the threshold C = (50−5d)Q the
palette assigns floor(16(T'−C)/Q) directly, and a value >64 invokes
death. Normal death in a destroyed mine advances the level (clears
the flag) or exits; it is not a continuation of the old countdown.
With the preceding timer multiplication representable as established
conditionally in the timer contract, surviving the flash test implies

    T' < C + 65Q/16
    s_next = (50−5d) − floor(T'/Q) >= -4

A below-threshold preceding timer also satisfies this inequality.
The worst continuing kick is therefore bounded by the -4 row.
No claim is made about a death/level-transition simulation, unusual
debug/arcade paths, whether later stations actually run, or whether
the extrema are simultaneously reachable with a shared elapsed time
and actual RNG sequence.

For n active stations (1..50), reserve:

    D = A(s)/4 + (n-1)*13312
    P = A(s)/4 - ceil(A(s)/Q) + (n-1)*13311

and require each saved raw X and Z component v to satisfy

    INT32_MIN + D <= v <= INT32_MAX - P

The interval protects all partial sums in the stated model, because
each step can take either sign with magnitude bounded by the
respective extrema. It counts every active station even if some
will not run; this is conservative. It also avoids repeatedly
applying the potentially much larger initial saved seconds deficit.
At the most extreme admissible first s and n=50, D=17432064 and
P=17430990; both sum and comparison fit unsigned 32-bit arithmetic.

The conditional model assumes the saved velocities are the incoming
values to the rumble pass and that the same local player receives
the increments, with no other intervening changes. In fact the
engine performs object movement **before** the fuel-center pass.
Other rotation thrust, drag, collisions, control, phase order,
newly triggered destruction, pointer identity and later frames are
not qualified here. A hold is a conservative policy on the saved
values, not a demonstrated original-game crash; passing can never
prove future runtime safety. The previous explicit elapsed-time
headroom limitation still applies.

## Shared predicate and regression evidence

Keep two biased unsigned 32-bit velocity words from the already
streamed referenced player record. Reuse station types to count
active stations in the reactor-state pass. After the existing
dead-object, global-seconds and station-timer checks, hold
REFERENCE (7), `reactor rotation arithmetic`, if an X/Z boundary
fails; Y, other objects, inactive countdowns and absent type-3
stations are not constrained by this predicate. No extra reads,
heap allocation, new receipt data or write authorization.
The actual arithmetic uses only unsigned C89 operations and a
bounded ceiling division; no host 64-bit type or signed conversion.

Reproduce with the strict GCC C89 + UBSan build and seven local
commands in the [resource-context contract](D1_RESOURCE_CONTEXT_PROFILE.md#reproduction-and-evidence).
Local GCC 14.2.0: 445/445 structure checks, 149 installation
observations (9 new holds and 10 incomplete controls; same result
from selected-installation and direct candidate paths); 91 new
streaming observations (64 exact single-station boundaries,
seven inactive/nonlocal/ghost/precedence cases, 20 multiple-station
cases at n=2 and n=50). The integer model exhausts all 32768
rand values for eight seconds inputs and checks the flash edge.
Existing streaming cases, direct/guarded review, 37 recovery-pair
observations with 66 single comparisons, and guarded-stage tests
passed. Synthetic byte preservation and Python syntax checked.

Each native V2/V3 preparation and activation matrix adds three
held preflights (Save, Restore current, Restore source); V3 coherent
receipt recovery adds six cases (three rotation states × Save/Restore).
CI on implementation commit `0dca3e0f2f74acc39eeefe10df522f7a1a3f7704`:
[modern CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50693528512)
(GCC/Linux and MSVC/x86) and
[legacy Open Watcom/x86 CI](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50693528549)
passed. The [MSVC native log](https://github.com/ixylon88/DescentMaster-Revival/actions/runs/50693528512/job/156426005369)
reports 445/445 structure checks and:

| Native matrix | New rotation holds | Total observations |
|---|---:|---:|
| V2 continuous preparation | 3 | 98 |
| V3 continuous preparation | 3 | 154 |
| V2 forward activation | 3 | 102 |
| V3 forward activation | 3 | 179 |
| V3 coherent receipt recovery | 6 | 233 |

All 12 new native preflight holds preceded Stage/receipt creation
or rotation; six coherent-receipt cases held. The synthetic byte
and identity checks passed. No original-game or new private
reference tests.

Continued in [ordinary player rotation integration](D1_PLAYER_ROTATION_INTEGRATION.md):
reciprocal mass, thrust, drag and the full/partial-step integrator.
Banking, orientation and the actual combined frame remain open.
No implication of full supported single-player identity,
physics/timing qualification or editor writing.
