#!/usr/bin/env python3
"""Read-only, bounded witnesses for D1 temporal save/restore classification.

Synthetic field excerpts only; no complete save, engine, resources or game run.
"""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import struct
import subprocess

from verify_d1_player_weapon_relation import source_probe

Q = 65536
EXTRA_BLOBS = {
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/WEAPON.C": "f3de881f8c26d8167aafa8f0f29ce0a69bb2b5c5",
    "MAIN/GAUGES.C": "5774cc26686d6fd18f9719e20b3ff9336fcbb138",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/CNTRLCEN.C": "80259ab3d1787269773990d02fe7a8bcfcc8f119",
}


def i32(buf, off):
    return struct.unpack_from("<i", buf, off)[0]


def multiplier(charge):
    # Source-conditioned mathematical map, registered single-player.
    assert -Q <= charge <= 8*Q
    if charge <= 0:
        return Q
    if charge <= 4*Q:
        return Q + charge//2
    return 4*Q


def packed_witness(lib):
    # 116-byte player, 264-byte weapon, separate time/reactor fields.
    # Supplied no-intervening-change charging slice: 64 * 1024 = Q.
    f = 1024
    t = 10*Q
    energy = 100*Q - 2*Q - 64*f
    assert energy == 97*Q
    p = bytearray(116)
    struct.pack_into("<i", p, 32, energy)
    struct.pack_into("<i", p, 110, 64*Q)
    w = bytearray(264)
    w[4], w[5], w[10] = 5, 14, 9
    struct.pack_into("<i", w, 174, multiplier(2*Q))
    pre = struct.pack("<i", t) + p + w + struct.pack("<i", f)
    # Model final loaded field excerpts: energy and warning restored,
    # prior in-flight bolt multiplier restored; reactor countdown restored.
    assert len(pre) == 388
    before = (i32(pre, 0), i32(pre, 4+32), i32(pre, 4+110),
              i32(pre, 120+174), i32(pre, 384))
    # Supply distinct level-initialized values, then hydrate only the
    # documented excerpts in disk order (not a general restore emulator).
    loaded_player = bytearray(116)
    struct.pack_into("<i", loaded_player, 32, 100*Q)
    struct.pack_into("<i", loaded_player, 110, -Q)
    loaded_weapon = bytearray(264)
    struct.pack_into("<i", loaded_weapon, 174, Q)
    game_time = i32(pre, 0)
    loaded_player[:] = pre[4:120]
    loaded_weapon[:] = pre[120:384]
    reactor = i32(pre, 384)
    after = (game_time, i32(loaded_player, 32), i32(loaded_player, 110),
             i32(loaded_weapon, 174), reactor)
    assert before == after == (10*Q, 97*Q, 64*Q, 2*Q, f)
    # StartLevel resets the in-progress charge; STATE resets the explicit
    # weapon deadlines. These are ambient fields, not part of pre.
    old_charge = Q
    loaded_charge = 0
    assert old_charge == 64*f
    assert (loaded_charge, after[1]) == (0, 97*Q)
    next_uninterrupted = after[1] - f
    next_restarted = after[1] - (2*Q + f)
    assert next_uninterrupted - next_restarted == 2*Q
    print("388-byte field excerpt: GameTime=10Q, energy=97Q, warning=64Q,")
    print("bolt multiplier=2Q, reactor countdown=1024; charge Q -> 0")
    print("conditional next charged-frame energy: continued=97Q-1024, restarted=95Q-1024")

    cases = (-Q, -1, 0, 1, Q, 2*Q, 4*Q-1, 4*Q, 4*Q+1, 8*Q)
    expected = (Q, Q, Q, Q, Q+Q//2, 2*Q, 3*Q-1, 3*Q, 4*Q, 4*Q)
    assert tuple(map(multiplier, cases)) == expected
    # Check every raw input across the positive linear domain and the
    # one-unit discontinuity, independently by quotient parity.
    for charge in range(1, 4*Q+1):
        m = multiplier(charge)
        assert 2*(m-Q) == charge - (charge & 1)
    assert multiplier(4*Q+1)-multiplier(4*Q) == Q
    print("262144 positive linear charge values + 10 boundary fixtures")
    print("raw threshold: 262143 -> 196607; 262144 -> 196608; 262145 -> 262144")
    # Qualified positive damage slice: cross-check shared C89 fixed mul,
    # not a validation of stock weapon resources or actual collision.
    count = 0
    if lib:
        mul = lib.dms_d1_mul_fixed32
        mul.argtypes = [C.c_long, C.c_long, C.POINTER(C.c_long)]
        mul.restype = C.c_int
    for charge, damage in product(cases, (0, 1, Q//3, Q, 5*Q, 17*Q+1)):
        m = multiplier(charge)
        result = (damage*m)//Q
        assert result >= 0
        if lib:
            out = C.c_long(-1)
            assert mul(damage, m, C.byref(out)) == 1 and out.value == result
            count += 1
    print(f"60 bounded damage products; {count} C89 arithmetic comparisons")


def cooldown_matrix():
    # Explicit temporal guards, provided alive/player-active paths.
    # Compare clock deltas; no claim that eligibility fires a projectile.
    count = 0
    for guard, delta, advance in product(
            (2*Q, 5*Q), (-1, 0, 1, 1024, Q, 2*Q-1, 2*Q, 5*Q-1, 5*Q),
            (0, 436, 1024, 1092)):
        t = 10*Q
        now = t+advance
        next_old = t+delta
        old_blocked = now < next_old < now+guard
        assert old_blocked == (0 < delta-advance < guard)
        next_loaded = t
        assert not now < next_loaded < now+guard
        count += 1
    assert count == 72
    # A relative reactor timer goes through zero before its strict <0
    # firing branch. Supply active seen/hit branch and alive player.
    f = 1024
    for start, expected in ((-1, 0), (0, 1), (1, 1),
                            (f, 2), (f+1, 2), (2*f, 3)):
        remaining = start
        skipped = 0
        while remaining >= 0:
            remaining -= f
            skipped += 1
        assert skipped == expected
    print("72 player absolute-deadline comparisons; six reactor countdown boundaries")


def warning_matrix():
    t = 10*Q
    n = 0
    for dist, delay in ((-1, None), (0, Q//16), (16*Q-1, Q//16),
                        (16*Q, Q//16), (64*Q, Q//4),
                        (128*Q, Q//2), (128*Q+1, Q//2)):
        half = None if dist < 0 else min(Q, max(Q//8, dist//128))//2
        assert half == delay
        for elapsed in (-1, 0, Q//16, Q//4, Q//2, Q//2+1):
            # Two histories can provide different prior beep timestamps.
            last = t-elapsed
            play = half is not None and t-last > half
            assert play == (delay is not None and elapsed > delay)
            n += 1
    assert n == 42
    # Same serialized warning distance, two ambient previous beep times.
    assert not (t-t > Q//4) and (t-(t-Q//2) > Q//4)
    # Same excerpt, two ambient flare deadlines and barrel parities.
    assert not (t < 0 < t+Q) and (t < t+Q//4 < t+Q)
    assert (0 & 1, 1 & 1) == (0, 1)
    print("42 warning timer cases + paired ambient-history counterexamples")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="pinned DOS source checkout")
    parser.add_argument("--library", type=Path, help="fresh C89 arithmetic shared library")
    args = parser.parse_args()
    if args.source:
        source_probe(args.source)
        for name, blob in EXTRA_BLOBS.items():
            for cmd in (["rev-parse", f"HEAD:{name}"], ["hash-object", name]):
                assert subprocess.check_output(
                    ["git", "-C", str(args.source), *cmd], text=True).strip() == blob
        print("18 pinned source blobs and working files match in total")
    lib = C.CDLL(str(args.library.resolve())) if args.library else None
    packed_witness(lib)
    cooldown_matrix()
    warning_matrix()
    print("PASS: synthetic temporal restore classification; no original game run")


if __name__ == "__main__":
    main()
