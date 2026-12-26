#!/usr/bin/env python3
"""Bounded source-contract witnesses; no game loop, assets, or retail execution."""
import argparse
from itertools import product
from pathlib import Path
from verify_d1_wall_response import check, verify_blobs, Q

DOS = {
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "MAIN/WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "MAIN/WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/BM.H": "756d7c161d9de04fc60178d3744c33892a87234e",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
}
WIN = {
    "src/core/d1_laser.h": "abe3fa88b36f6629f737062cb9700333d2e7e458",
    "src/core/d1_laser.cpp": "15371450ec538e26c8096886cf7e7e1c2df576d8",
    "src/core/d1_doors.cpp": "7aa8b3e37300209df4c70a2ef8b9068445181785",
    "src/core/d1_robot_contact.cpp": "590b336b11b4dc8b2c13afa11c5b9b6abe431f19",
    "src/core/d1_robot_hits.cpp": "1f2e625efd437b7d2e8cccea8a979de6b65166a8",
    "src/core/ship_movement.cpp": "c2c96a9900330d8a26b36548875833a8256acaa7",
    "src/scene/projectile_walls.cpp": "d07f7f4a18760aa5ea557c902ce508a30f32a7f1",
}
THRESHOLD = 128 * (Q // 3)


def impact(speed, rate, local, invulnerable, shields):
    # Positive normal hit only, before external damage filters.
    if not local or rate > 0:
        return None
    d = speed // 128
    return (20, d >= Q // 3,
            max(0, min(Q, (speed-THRESHOLD)//20)) if d >= Q//3 else 0,
            d if d >= Q//3 and not invulnerable and shields > 10*Q else 0)


def cleanup(wall, same_signature):
    return wall != -1 and (wall == 0 or not same_signature)


def release_life(kind, current_life):
    # A matching WALL record is supplied, not an actual object array.
    return Q//4 if kind == "weapon" else current_life


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path)
    parser.add_argument("--win64", type=Path)
    args = parser.parse_args()
    if args.historical:
        verify_blobs(args.historical, DOS)
    if args.win64:
        verify_blobs(args.win64, WIN)

    # Synthetic material table: texture 0 deliberately volatile; overlay 0 absent.
    volatile = {0, 7}
    for rate, base, overlay in product((-Q, 0, Q), (0, 1),
                                       (0, 7, 0x4007, 0x8007, 0xC007, 2)):
        player_damage = rate > 0
        weapon_volatile = base in volatile or bool(overlay and (overlay & 0x3fff) in volatile)
        check(player_damage == (rate == Q), "primary damage predicate")
        check(weapon_volatile == (base == 0 or overlay in (7, 0x4007, 0x8007, 0xC007)),
              "nonzero rotated overlay predicate")
    print("36 material cases: primary damage and either-layer volatility")

    # Boundary expectation table independent of the model's division.
    check(THRESHOLD == 2796160, "fixed-point threshold")
    for speed, aware, volume, damage in (
        (THRESHOLD-1, False, 0, 0),
        (THRESHOLD, True, 0, 21845),
        (THRESHOLD+19, True, 0, 21845),
        (THRESHOLD+20, True, 1, 21845),
        (THRESHOLD+128, True, 6, 21846),
        (THRESHOLD+20*Q, True, Q, 32085),
        (THRESHOLD+20*Q+20, True, Q, 32085),
    ):
        for rate, local, inv, shield in product((-Q, 0, Q), (False, True),
                                               (False, True), (10*Q, 10*Q+1)):
            expected = (20, aware, volume, 0 if inv or shield == 10*Q else damage)
            if rate == Q or not local:
                expected = None
            check(impact(speed, rate, local, inv, shield) == expected, "pilot impact")
    check(10*Q+1-21845 < 10*Q, "low-shield gate is not a clamp")
    print("168 impact cases: local gate, raw wall damage, threshold, sound, shields")

    check(8*Q*(Q//16)//Q == Q//2, "one scrape")
    check(2*(8*Q*(Q//16)//Q) == Q, "two supplied scrape calls; not a reachability proof")
    last = Q
    for now, expected in ((last-1, True), (last, False), (last+Q//4-1, False),
                          (last+Q//4, False), (last+Q//4+1, True)):
        check((now > last+Q//4 or now < last) == expected, "hiss gate")
    strength, radius, size = 40*Q, 6*Q, 2*Q
    check((strength//4+10*Q, radius+30*Q, strength//2+5*Q, size+3*Q)
          == (20*Q, 36*Q, 25*Q, 5*Q), "volatile explosion parameters")

    for brain, run, door, key, closed, locked in product((False, True), repeat=6):
        actual = (brain or run) and door and key and closed and not locked
        expected = (brain, run) != (False, False) and (door, key, closed, locked) == (True, True, True, False)
        check(actual == expected, "robot door gate")
    for exists, blastable, local in product((False, True), repeat=3):
        actual = "ordinary" if not exists else "blast" if blastable else "key-path" if local else "ordinary"
        check((actual == "blast") == (exists and blastable), "blast before owner gate")
    print("Scrape, hiss, volatile parameters; 64 robot-door and 8 wall dispatch cases")

    # Explicit discrepancy tables rather than a game-engine implementation.
    for wall, same, historical, desired in (
        (-1, False, False, False), (-1, True, False, False),
        (0, False, True, True), (0, True, True, False),
        (1, False, True, True), (1, True, False, False),
    ):
        check(cleanup(wall, same) == historical, "cleanup source contract")
        check((wall != -1 and not same) == desired, "corrected identity contract")
    # Conditional startup: no initialization/recount or other operation intervenes.
    table, count = [0]*32, 0
    for n in range(64):
        slot = n % 32
        if cleanup(table[slot], True):
            table[slot], count = -1, count-1
        check(count == -min(n+1, 32), "conditional zero-initialized counter")
    check(table == [-1]*32, "all slots selected")
    # Count invariant for the intended contract, including all 32 live records
    # and a second pass after the expired records have already been cleared.
    for filled in (False, True):
        table = list(range(32)) if filled else [-1]*32
        count = 32 if filled else 0
        for expired in (False, True, True):
            for i, wall in enumerate(table):
                if wall != -1 and expired and i % 2:
                    table[i], count = -1, count-1
                check(count == sum(w != -1 for w in table), "desired occupied count")
            expected = (16 if expired else 32) if filled else 0
            check(count == expected, "full and empty table controls")

    for kind, same, life in product(("weapon", "other", "free"), (False, True), (Q//8, Q//4, Q)):
        historical = release_life(kind, life)
        desired_identity = Q//4 if kind == "weapon" and same else life
        check(historical == (Q//4 if kind == "weapon" else life), "release assignment")
        check((historical != desired_identity) == (kind == "weapon" and not same and life != Q//4),
              "unrelated weapon lifetime changes in source model")
        if kind == "weapon" and same:
            check(min(life, Q//4) <= life, "port cap cannot extend")
    # For any record index, other cleanup selections exist before its next visit.
    for index in range(32):
        check(sum((index+d)%32 != index for d in range(1, 33)) == 31, "ring spacing")
    print("COL-01/02: 6 cleanup, 64 startup selections, 18 release and 32 ring cases")
    print("PASS: bounded material and identity witnesses; no runtime claim")


if __name__ == "__main__":
    main()
