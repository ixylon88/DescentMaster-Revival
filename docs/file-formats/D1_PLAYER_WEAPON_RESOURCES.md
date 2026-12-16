# D1 Registered DGSS v7: player weapon resource routes

Issue #54; PR #181. Diagnostic-only; no production write authorization.

## Snapshot and resource selectors

The packed player starts at save offset 0x13BD and occupies 116
bytes. Relative fields: flags 28 (u32), energy 32 (signed raw
16.16), laser_level 42 (u8), primary/secondary ownership 46/47
(u8), ammo arrays 48/58 (each five u16 LE values). Selected primary
and secondary bytes follow at 0x1431/0x1432; difficulty is u32 at
0x1433. The existing structure validator already bounds the saved
selected indices and difficulty. Restore calls select_weapon
directly, not the manual-selection availability check.

The fixed 30 physical Weapon_info records have width 115 in the
Registered PIG; declared count is at 57828, rows start at 57832.
fire_count and ammo_usage are signed bytes at +13/+14;
energy_usage and fire_wait are signed 16.16 at +23/+27.
No signed-byte costs are silently decoded as unsigned. The
optional DmsD1PlayerWeaponMetadata is 300 bytes, extracted in
the same bounded metadata pass, including physically present
but undeclared rows. Existing metadata interfaces retain their
layouts and success/failure behavior.

| Player action | Inventory slot | Billing/pacing row | Requested projectile |
| --- | ---: | ---: | ---: |
| Laser | P0 | 0 | raw laser_level |
| Vulcan | P1 | 11 | 11 |
| Spreadfire | P2 | 12 | 20 |
| Plasma | P3 | 13 | 13 |
| Fusion | P4 | 14 | 14 |
| Concussion | S0 | 8 | 8 |
| Homing | S1 | 15 | 15 |
| Proximity | S2 | 16 | 16 |
| Smart | S3 | 17 | 17 |
| Mega | S4 | 18 | 18 |
| Flare key | none | 9 (energy only) | 9 |
| Dedicated bomb key | S2 | 16 (wait only) | 16 |

The raw laser level is not merely a label: the ordinary range
is 0..3, but do_laser_firing passes the raw value to the constructor
caller on each selected laser gun. Quad uses extra guns 2 and 3;
the weapon ID is unchanged. Spreadfire fires from gun 6 in three
directions using ID 20, while availability, energy and fire pacing
read row 12. Multi-shot Vulcan and delayed Plasma bursts use fixed IDs,
not the saved laser level. The constructor clamps an out-of-declared-
range request to row 0, even if no valid declared zero row is
available; this is not proof of safety. After successful creation,
Laser_player_fire_spread_delay still uses the original laser_type
as an index to read homing_flag, without applying the constructor
fallback to that index. Thus for raw laser_level >=30, selecting
and reaching the laser creation path risks an outside-physical-table
read even if constructor creation used row 0. For 4..29 the original
index is physically in range; it can select an unexpected row
or the constructor can fall back if undeclared. Do not equate an
unusual editor-induced value with an out-of-bounds index. Other
consumers and actual runtime reachability are separate. For a
non-laser action the saved raw level is not its requested ID.

Each declared projectile still needs appropriate model/bitmap/clip,
sound, other construction data, and the global preload checks.
This increment selects billing and requested/effective row indices,
and evaluates only immediate availability/pacing evidence.
It does not certify all those render or creation resources, the
space around the gun, target search, allocation, physics, or
future progress. Prior generic and Smart-child resource evidence
must be kept separate; no full engine or write gate added here.

## Selection versus first firing branch

For ownership bit O, unsigned ammo A, signed energy E and resource
costs a and e, player_has_weapon clamps negative energy to zero
in the original player state, then forms independent bits:

    H = 1*O + 2*(max(E,0) >= e) + 4*(A >= a).

Manual primary selection needs (H & 5) == 5, not the energy bit.
Manual secondary selection needs H == 7. Automatic primary
selection uses H==7; it searches downward cyclically, omitting
Fusion before comparing with the original slot. Secondary auto
selection omits Proximity; if applicable, it considers Smart
then Homing then Concussion, not a complete cycle. The skipped
Fusion branch precedes the termination test: if current primary
is Fusion, H!=7, and no other primary candidate satisfies H==7,
the source loop does not have a terminating case for that
hypothetical unchanged state. This is a conditional control-flow
observation only, not proof of reachable nontermination using
ordinary stock saves; no timing, bug rate or gameplay claim.

For the primary firing branch, at difficulty d in 0..4,

    e_d = floor(e * (d+2)/4)  for d=0,1 (raw fixed-point, signed)
          e                   otherwise
    B_primary = (E >= e_d) OR (slot==1 AND A >= a).

The availability calculation and B_primary do not use the same
energy value or predicate. In particular the energy half of the
OR is sufficient even for Vulcan; this observation alone does
not prove a usable shot with depleted ammunition. The preceding
game loop, allowed-to-fire checks, firing count, death, Fusion
charge (including the two-unit initial-energy check), timing,
collision/geometry and subsequent automatic selection remain
separate; the helper intentionally does not execute them. The
primary cost subtraction divides by the signed fire_count, and
normal scheduling uses fire_wait; positive count and positive
wait are independent evidence, not complete arithmetic checks.
The rapid-fire branch uses a separate constant; no timer simulated.
The primary resource is captured before the while loop, whereas
automatic selection occurs after a shot. No multi-shot or
state-changing emulation is attempted.

For secondary firing after the death check, B_secondary = A>0,
and ammo is decremented by one (not a) before the wait lookup.
A dedicated bomb input temporarily makes the secondary slot S2
and invokes the same handler before restoring the previous slot.
For flare the branch tests E>0, not E>=e_d; it subtracts the
difficulty-adjusted cost and clamps when necessary. The flare
key uses no inventory bit or ordinary slot count/wait. Do not
conflate these branches with manual selection criteria.

## Portable diagnostic and test boundary

dms_d1_player_weapon_evidence takes a verified physical metadata
table, a raw player record and an explicit candidate action
0..11 and difficulty. The caller can examine the selected slots,
possible selections and dedicated keys separately. The returned
five bytes describe bill/requested/constructor row, raw availability
(ordinary slots only), and independent flags: bill declared,
requested declared, requested physically in range, positive
ordinary firing count, positive ordinary/bomb wait, first
resource-test condition, manual selectable. Even a set first-test
bit is not sufficient to prove resource integrity or an actual
shot. A malformed declaration count, action or difficulty returns
no successful evidence; on failure available output is reset.
No input mutation or save/write gate. For the constructor's
unconditional zero fallback a declaration count of zero still
reports index 0, with declaration bits false. This is not a
validated resource.

Source commit f6fb1c30a06725b403dfa7db4b251ecea1c3efc1:

    a5c8dd4d9a9d9036637b49c754f66189bec873dd MAIN/PLAYER.H (206–229)
    f3de881f8c26d8167aafa8f0f29ce0a69bb2b5c5 MAIN/WEAPON.C (215–224, 265–456)
    17cb66bd1eab01b16361c766a3af4a3a4a505db7 MAIN/WEAPON.H (144–183, 202–259)
    4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647 MAIN/LASER.C (194–243, 739–840, 857–874, 1037–1200, 1369–1440)
    a45d375468243db7f18c52c2623d6f363fea4e14 MAIN/LASER.H (187–212)
    49acde87f394f336ab9167b3970d701ad7494204 MAIN/STATE.C (909–917)
    a8b96b8c0dab275761f8e181b8dd225f85a4e19d MAIN/GAME.C (2934–2956, 4048–4065)
    ba125fb5902caacca95887dc24c567beffddd0b4 MAIN/PAGING.C (198–229, 419–420)

69 independently checked static instruction anchors in the
matching DOS executable: constructor 0xe321–0xe335,
original-type homing read 0xf1ad–0xf1b5, flare 0xf24d–0xf2b9,
primary billing and scaling 0xf6a7–0xf6ef, OR test
0xf744–0xf76e, laser level/primary cost division
0xf7ab–0xf831, laser dispatch 0xf919–0xf961, Spreadfire
0xfa71–0xfaad, secondary test/decrement/pacing
0x10023–0x1005f and dispatch 0x100a2–0x1013a,
availability 0x2d7cf–0x2d906, dedicated bomb key
0x52ab–0x52d0, Fusion-skip loop 0x2db72–0x2dbcb.
The source-only observations (other dispatch branches, complete
game loop and paging) are not newly verified instruction-by-
instruction. No original gameplay executed.

## Reproduction

```bash
B=out/player-weapons
mkdir -p "$B"
flags='-std=c89 -pedantic -Wall -Wextra -Werror -O1 -g -fsanitize=undefined -fno-sanitize-recover=all'
cc $flags -shared -fPIC modern/core/{dms_d1_pig,dms_d1_resources}.c -o "$B/player.so"
cc $flags modern/core/dms_d1_resources.c modern/tests/test_d1_resources.c -o "$B/resources"
"$B/resources"
cc $flags modern/core/dms_d1_pig.c modern/tests/test_d1_pig.c -o "$B/pig"
"$B/pig"
python3 modern/tools/verify_d1_player_weapons.py "$B/player.so"
# Optional private archive; only anonymized aggregate results are published.
python3 modern/tools/verify_d1_player_weapons.py "$B/player.so" --archive "$A"
cc $flags modern/core/{dms_d1_structure,dms_d1_ai,dms_d1_object,dms_d1_pig,dms_d1_resources,dms_level,dms_d1_geometry,dms_d1_vertices,dms_d1_normal,dms_d1_side,dms_d1_point,dms_d1_position_policy,dms_d1_edit_integrity,dms_d1_validation,dms_d1_effect_timing}.c modern/tests/test_d1_structure.c -o "$B/structure"
"$B/structure"
python3 modern/tools/verify_d1_streaming_positions.py "$B/structure" --self-test
# Build the former #180 resource library from its separate checkout (PREV).
cc $flags -shared -fPIC "$PREV"/modern/core/{dms_d1_object,dms_d1_pig,dms_d1_resources}.c -o "$B/previous.so"
python3 modern/tools/verify_d1_explosion_force.py "$B/previous.so" "$B/player.so"
inkscape docs/research/figures/d1-player-weapon-routes.svg --export-width=1000 --export-filename="$B/routes.png"
```

GCC 14.2.0, Python 3.12.16, objdump 2.44, Inkscape 1.4.
100,295 synthetic route comparisons, plus the exact signed
difficulty-boundary samples included in that count;
8 synthetic PIG comparisons (2 rejected), 180 physical raw
cost-row comparisons. Reference run: 14 unique PIG candidates,
13 rejected by the existing reader, one compatible cost table;
30 raw row comparisons. 15 exact DGSS v7 layout candidates,
180 route comparisons (all 12 actions per candidate), with 30
selected-slot observations already included. All selected slots
in range and owned, selectable and their first condition true.
Four layouts have raw laser levels outside ordinary 0..3 while
Laser is selected; none of the 180 candidate projectile rows
are outside physical or declared range for the compatible table.
45 ordinary-slot cases differ between manual selection and first
firing condition. This is not evidence of a defect in the
original engine or of complete save/resource compatibility;
tables were cross-applied to candidate layouts, not matched
to actual runtime installations. Archive unchanged.

Total 100,475 route comparisons, zero discrepancies; 567 C89
resource checks (19 new), 1,418 PIG checks (16 new), 332 structure checks,
31 integrated groups passed locally. Prior force regression:
42,397 synthetic arithmetic/envelope comparisons; 187 PIG
comparisons and 5,580 physical plus 1,860 producer comparisons.
The [SVG](../research/figures/d1-player-weapon-routes.svg) was
rendered and visually checked. CI separate.

Next: reuse existing generic resource predicates for the identified
projectile rows where still necessary, then directly reachable
wall resources; leave game-state evolution and dynamic selection
simulation out of the validator.
