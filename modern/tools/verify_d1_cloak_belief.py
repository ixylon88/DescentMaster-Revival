#!/usr/bin/env python3
"""Bounded read-only D1 cloak memory, drift, split-target and restore witnesses.

Supplied AI visits, random draws, geometry predicates and object scheduling;
not a game simulation and not a complete DGSS parser.
"""
import argparse
from itertools import product, permutations
from pathlib import Path
import math
import random
import struct
import subprocess

from verify_d1_homing_direction import ResearchArithmetic, Q
from verify_d1_player_weapon_relation import REV
from verify_d1_linear_integration import checked

BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AI.H": "30a83719971fb9d778b126e0336b6e14640c4825",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/CNTRLCEN.C": "80259ab3d1787269773990d02fe7a8bcfcc8f119",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/POWERUP.C": "d28b300527063ab5170b2d694f3ea2f33791c67a",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "FIX/FIX.INC": "3a3517d114e8f76c163c2bf08857df04e57abf3d",
}
ZERO = (0, 0, 0)
X = (Q, 0, 0)
Y = (0, Q, 0)


def probe(path):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(path), *args]).decode().strip()
    assert git("rev-parse", "HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse", f"HEAD:{name}") == blob
        assert git("hash-object", name) == blob
    print(f"{len(BLOBS)} pinned source blobs and working files match")


def slot(i):
    assert 0 <= i < 350
    return i & 7


def difference(a, b):
    return tuple(checked(x-y) for x, y in zip(a, b))


def random_dir(a, draws):
    assert all(0 <= r <= 32767 for r in draws)
    raw = ((draws[0]-16384) | 1, draws[1]-16384, draws[2]-16384)
    assert raw[0] & 1
    return a.direction(raw)[0]


def update(a, record, now, draws):
    t, pos = record
    d = checked(now-t)
    if d <= 2*Q:
        return record
    scale = checked(8*d)
    v = random_dir(a, draws)
    return now, tuple(a.add(p, a.mul(x, scale)) for p, x in zip(pos, v))


def reset(now, actual):
    return [(now, actual)]*8


def robot(a, records, i, now, cloaked, actual, origin, draws, query=True):
    """Reached entry and optional first visibility computation.
    No physics, other decisions, sound RNG or intervening producers.
    Return global B, local direction (or None); records may be updated.
    """
    s = slot(i)
    belief = records[s][1] if cloaked else actual
    if not query:
        return belief, None
    if cloaked:
        records[s] = update(a, records[s], now, draws)
        local = records[s][1]
    else:
        local = belief
    return belief, a.direction(difference(local, origin))[0]


def oracle(record, now, draws):
    """Integer oracle using explicit sign division and bit-independent odd forcing."""
    t, pos = record
    delta = now-t
    if delta <= 2*Q:
        return record
    raw = tuple(r-16384 for r in draws)
    raw = (raw[0]+(raw[0]%2 == 0), raw[1], raw[2])
    x, y, z = sorted(map(abs, raw), reverse=True)
    m = x + 3*(y//4+z//8)//2
    normal = [(-1 if v < 0 else 1)*(abs(v)*Q//m) for v in raw]
    return now, tuple(p+n*8*delta//Q for p,n in zip(pos, normal))


def drift_witness(a):
    bins = [sum(slot(i) == k for i in range(350)) for k in range(8)]
    assert bins == [44]*6+[43]*2
    assert all(slot(i) == i%8 for i in range(350))
    assert all((slot(i) == slot(j)) == ((i-j)%8 == 0)
               for i,j in product(range(350), repeat=2))
    print("350 slots, 122500 alias pairs; capacities", bins)
    axes = [(32767,16384,16384), (0,16384,16384)]
    tiny = (16384,16385,16385)
    diag = (32767,32767,32767)
    record = (0,ZERO)
    for d in (-1, 0, 2*Q-1, 2*Q):
        assert update(a, record, d, axes[0]) == record
    now = 2*Q+1
    assert update(a,record,now,axes[0]) == (now,(8*now,0,0))
    assert update(a,record,now,axes[1]) == (now,(-8*now,0,0))
    assert random_dir(a,tiny) == (Q,Q,Q)
    assert update(a,record,now,tiny)[1] == (8*now,)*3
    normal = random_dir(a,diag)
    regular = update(a,record,now,diag)[1]
    print("first drift at 2Q+1: axial", 8*now,
          "diagonal", regular, "tiny diagonal", (8*now,)*3)
    print("regular diagonal normalized", normal,
          "Euclidean lengths", *(f"{math.hypot(*v)/Q:.6f}" for v in
                                  ((8*now,0,0),regular,(8*now,)*3)))
    rng = random.Random(265)
    count = 0
    values = (0, 1, 16383, 16384, 16385, 32766, 32767)
    for draws,d in product(product(values,repeat=3),
                           (-1,0,2*Q-1,2*Q,2*Q+1,3*Q,30*Q)):
        record = (5*Q, (7*Q,-3*Q,1))
        assert update(a,record,5*Q+d,draws) == oracle(record,5*Q+d,draws)
        count += 1
    for _ in range(5000):
        draws = tuple(rng.randrange(32768) for _ in range(3))
        record = (10*Q,tuple(rng.randrange(-100*Q,100*Q) for _ in range(3)))
        now = record[0]+rng.randrange(-Q,31*Q)
        assert update(a,record,now,draws) == oracle(record,now,draws)
        count += 1
    print(f"{count} bounded drift comparisons")


def split_witness(a):
    # Axial switch: robot at origin, old estimate +16, draw along -x,
    # delta=4s => new estimate -16. Dot and FVI use different endpoints.
    records = reset(0,(16*Q,0,0))
    b, direction = robot(a,records,5,4*Q,True,(100*Q,0,0),
                         ZERO,(0,16384,16384))
    assert b == (16*Q,0,0) and records[5][1] == (-16*Q,0,0)
    assert direction == (-Q,0,0)
    assert a.dot(direction,X) == -Q and a.dot(a.direction(b)[0],X) == Q
    b2,d2 = robot(a,records,13,4*Q,True,(100*Q,0,0),
                  ZERO,(32767,16384,16384))
    assert b2 == records[5][1] and d2 == direction
    assert records[5][0] == 4*Q and records[6] == (0,(16*Q,0,0))
    # No visibility computation: B is copied anyway, time unchanged.
    b3,d3 = robot(a,records,6,4*Q,True,ZERO,ZERO,(0,0,0),False)
    assert b3 == (16*Q,0,0) and d3 is None and records[6][0] == 0
    # Slot selection and scheduling: supplied two eligible robot visits,
    # differing slot aliases and a single global B read.
    cases = 0
    for i,j in product(range(16), repeat=2):
        if i >= j:
            continue
        for order in permutations((i,j)):
            records = reset(0,(16*Q,0,0))
            b_out = []
            for n in order:
                b_out.append(robot(a,records,n,4*Q,True,ZERO,ZERO,
                                   (0,16384,16384))[0])
            assert b_out == [(16*Q,0,0),
                             ((-16 if slot(i)==slot(j) else 16)*Q,0,0)]
            cases += 1
    # Conditional visibility classification; ray result supplied (not FVI).
    for ray_clear, forward, fov in product((False,True),(X,(-Q,0,0)),(-Q//2,0,Q//2)):
        dot = a.dot(direction,forward)
        got = 0 if not ray_clear else 2 if dot > fov else 1
        assert got == (0 if not ray_clear else (1 if forward==X else 2))
    print(f"{cases} ordered visit pairs; +16Q ray target / -16Q direction; "
          "same-slot later visit sees new target")


def fire_gate(a, age, r):
    # True means only that this age gate does not stop firing.
    if age <= 30*Q//4:
        return True
    return r <= a.div(age,30*Q)//2


def gate_witness(a):
    count = 0
    for age in (-1,0,2*Q,30*Q//4-1,30*Q//4,30*Q//4+1,8*Q,
                15*Q,20*Q,30*Q-1,30*Q,31*Q):
        # Threshold division once per age to avoid repeating C89 call.
        threshold = a.div(age,30*Q)//2 if age > 30*Q//4 else 32767
        n = sum(r <= threshold for r in range(32768))
        expected = 32768 if age <= 30*Q//4 else min(32768,age//60+1)
        assert n == expected
        count += 32768
        for r in (0,32767,min(32767,threshold),min(32767,threshold+1)):
            assert fire_gate(a,age,r) == (r <= threshold)
        if age in (30*Q//4,30*Q//4+1,15*Q,20*Q,30*Q):
            print(f"age {age}/{Q}s: gate pass draws {n}/32768")
    assert not fire_gate(a,20*Q,32767) and fire_gate(a,0,32767)
    print(f"{count} possible draws across 12 supplied slot ages")


def reactor_gun(a, belief):
    # Two synthetic opposite guns, at +/-1 world unit, directed outward.
    guns = [(X,X), ((-Q,0,0),(-Q,0,0))]
    dots = [a.dot(f,a.direction(difference(belief,p))[0]) for p,f in guns]
    best = max(range(2),key=dots.__getitem__)
    if dots[best] < 0:
        return -1
    return best if a.mag(difference(belief,guns[best][0])) <= 300*Q else -1


def snapshot_witness(a):
    # Same table and player clock; no claim that this is a full DGSS.
    records = reset(8*Q,(16*Q,0,0))
    packed = b"".join(struct.pack("<iiii",t,*pos) for t,pos in records)
    assert len(packed) == 128
    decoded = [(t,(x,y,z)) for t,x,y,z in struct.iter_unpack("<iiii",packed)]
    assert decoded == records
    # B is absent from the table; reached reactor branch before any new writer.
    assert reactor_gun(a,ZERO) == -1
    assert reactor_gun(a,(100*Q,0,0)) == 0
    assert reactor_gun(a,(-100*Q,0,0)) == 1
    assert reactor_gun(a,(301*Q,0,0)) == 0  # exactly 300 from gun
    assert reactor_gun(a,(301*Q+1,0,0)) == -1
    # Renewal differs from real pickup: only player timer and flag match.
    actual = (100*Q,0,0)
    now = 20*Q
    renewed, pickup = decoded[:], reset(now,actual)
    b1,d1 = robot(a,renewed,5,now,True,actual,ZERO,(32767,16384,16384))
    b2,d2 = robot(a,pickup,5,now,True,actual,ZERO,(32767,16384,16384))
    assert b1 == (16*Q,0,0) and b2 == actual
    assert renewed[5] == (now,(112*Q,0,0)) and pickup[5] == (now,actual)
    assert d1 == d2 == X
    assert renewed[6] == decoded[6] and pickup[6] == (now,actual)
    print("128-byte table round-trip; identical snapshot, B=0/+100/-100 "
          "=> gun -1/0/1; editor renew vs pickup: 112Q vs 100Q estimate")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--library", type=Path)
    args = parser.parse_args()
    probe(args.source)
    a = ResearchArithmetic(args.library)
    drift_witness(a)
    split_witness(a)
    gate_witness(a)
    snapshot_witness(a)
    print("arithmetic", dict(a.counts), "total", sum(a.counts.values()),
          "(C89 compared)" if a.lib else "(Python-only)")
    print("PASS: bounded D1 cloak belief witnesses")


if __name__ == "__main__":
    main()
