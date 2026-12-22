#!/usr/bin/env python3
"""Read-only local witnesses for rebuilt segment lists and strict hit ties.

Not a full save parser, level, FVI traversal or game implementation.
"""
import argparse
from collections import Counter
import ctypes as C
from itertools import permutations, product
from math import isqrt
from pathlib import Path
import struct
import subprocess

from verify_d1_player_weapon_relation import source_probe
from verify_d1_sphere_contacts import Q, MAX, Sphere, call, model

LIMIT = 350
EXTRA = {
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "FIX/FIX.ASM": "b7d5498fdd115669902d87ad84b7833f72abf0ac",
}


def excerpt(signature, typ, seg, pos=(0, 0, 0), flags=0):
    # Only relevant fields of a packed record; not a valid complete object.
    r = bytearray(264)
    struct.pack_into("<i", r, 0, signature)
    r[4], r[13] = typ, flags
    struct.pack_into("<hh", r, 6, -1, -1)
    struct.pack_into("<hh", r, 14, seg, -1)
    struct.pack_into("<iii", r, 18, *pos)
    struct.pack_into("<i", r, 66, Q)
    return r


def i16(r, offset):
    return struct.unpack_from("<h", r, offset)[0]


def set_link_fields(records, orders):
    # Encode supplied historical list order with no changes to objects' positions.
    for seg, order in orders.items():
        for j, slot in enumerate(order):
            assert records[slot][4] != 255 and i16(records[slot], 14) == seg
            struct.pack_into("<hh", records[slot], 6,
                             order[j+1] if j+1 < len(order) else -1,
                             order[j-1] if j else -1)


def traverse(records, head, seg):
    seen = []
    prev = -1
    while head != -1:
        assert 0 <= head < len(records) and head not in seen
        r = records[head]
        assert r[4] != 255 and i16(r, 14) == seg and i16(r, 8) == prev
        seen.append(head)
        prev, head = head, i16(r, 6)
    return seen


def rebuild(records):
    # Declarative result of ascending slot visits + insertion at list head.
    # This is not a port of the game's link/unlink routines.
    groups = {}
    loaded = [bytearray(r) for r in records]
    for slot, r in enumerate(loaded):
        seg = i16(r, 14)
        struct.pack_into("<hh", r, 6, -1, -1)
        if r[4] == 255:
            struct.pack_into("<h", r, 14, -1)
        else:
            assert 0 <= seg < 2
            groups.setdefault(seg, []).append(slot)
    orders = {seg: list(reversed(slots)) for seg, slots in groups.items()}
    set_link_fields(loaded, orders)
    return loaded, orders


def pick(order, distances, eligible):
    # Source local reduction only. 0 means no report; MAX is the initial
    # cap and not strictly smaller than itself. No wall/portal query.
    best, winner = MAX, None
    for slot in order:
        if slot in eligible and 0 < distances[slot] < best:
            best, winner = distances[slot], slot
    return winner, best


def main_witness(lib):
    stats = Counter()
    a, b = (0, 0, 0), (10*Q, 0, 0)
    # Independent integer bounds for rounded-root bin k=443.
    # k^2-k < n <= k^2+k, n=4Q-floor(y^2/Q).
    lo = 1+isqrt((4*Q-443*444)*Q-1)
    hi = isqrt((4*Q-442*443)*Q-1)
    assert (lo, hi, hi-lo+1) == (65494, 65935, 442)
    def distance(pos, radius):
        res = call(lib, a, b, pos, radius, stats) if lib else model(a, b, pos, radius, stats)
        assert res[0] == 1
        return res[1], res[2]
    for y in range(lo-1, hi+2):
        d, point = distance((5*Q, y, 0), 2*Q)
        expected = 214016 if y == lo-1 else 214528 if y == hi+1 else 214272
        assert d == expected and point == (expected, 0, 0)
    print("442 equal-return raw offsets [65494,65935] plus adjacent boundaries")
    print("raw d before/inside/after = 214016 / 214272 / 214528")

    # Sparse table of eight object slots; segment 0 has historical order
    # 2,7,5,0 (e.g. slot 2 enters again after the other insertions).
    # Slot 7 is pending, slot 4 belongs to another segment.
    rec = [excerpt(-1, 255, -1) for _ in range(8)]
    rec[0] = excerpt(1, 4, 0)
    rec[2] = excerpt(21, 2, 0, (5*Q, Q, 0))
    rec[4] = excerpt(23, 2, 1, (5*Q, 0, 0))
    rec[5] = excerpt(24, 2, 0, (5*Q, -hi, 0))
    rec[7] = excerpt(26, 2, 0, (3*Q, 0, 0), flags=2)
    set_link_fields(rec, {0: [2, 7, 5, 0], 1: [4]})
    raw = struct.pack("<i", len(rec))+b"".join(rec)
    assert len(raw) == 2116
    pre = traverse(rec, 2, 0)
    loaded, order = rebuild(rec)
    post = traverse(loaded, order[0][0], 0)
    assert pre == [2, 7, 5, 0] and post == [7, 5, 2, 0]
    assert traverse(loaded, 4, 1) == [4]
    # The target positions and radii are retained (not asserted as a complete
    # game-valid save); the list fields are reconstructed from segment IDs.
    for i in range(len(rec)):
        assert rec[i][:6] == loaded[i][:6]
        assert rec[i][10:] == loaded[i][10:]
    assert raw == struct.pack("<i", len(rec))+b"".join(rec)
    eligible = {i for i in pre if i != 0 and not rec[i][13] & 2}
    assert eligible == {2, 5}
    distances = {}
    for i in (2, 5):
        d, point = distance(struct.unpack_from("<iii", rec[i], 18), 2*Q)
        assert (d, point) == (214272, (214272, 0, 0))
        distances[i] = d
    assert abs(struct.unpack_from("<i", rec[2], 22)[0]) < abs(struct.unpack_from("<i", rec[5], 22)[0])
    assert pick(pre, distances, eligible) == (2, 214272)
    assert pick(post, distances, eligible) == (5, 214272)
    assert [i for i in range(len(rec)) if rec[i][4] != 255 and not rec[i][13] & 2] == [0,2,4,5]
    print("2116-byte partial table: old chain 2,7,5,0; loaded chain 7,5,2,0")
    print("eligible first contact changes 2 -> 5; same raw distance 214272")
    print("ascending controller visits unchanged 0,2,4,5 (absent later mutations)")

    # Both start sentinels collapse onto raw distance 1.
    assert distance((Q,0,0), 2*Q) == (1, a)
    assert distance((Q+100,0,0), 2*Q) == (1, a)
    assert pick([2,5], {2:1,5:1}, {2,5})[0] == 2
    assert pick([5,2], {2:1,5:1}, {2,5})[0] == 5
    print(f"{stats['sphere comparisons']} C89 sphere comparisons (0 in Python-only mode)")


def reduction_matrix():
    # Abstract candidate distances/eligibility; independent stable argmin.
    ids = (2, 5, 7)
    canonical = tuple(reversed(ids))
    n = changed = 0
    for order, values, active in product(permutations(ids),
                                         product((0,1,214016,214272,MAX), repeat=3),
                                         product((False,True), repeat=3)):
        d = dict(zip(ids, values))
        eligible = {i for i, active_flag in zip(ids, active) if active_flag}
        effective = [i for i in ids if i in eligible and 0 < d[i] < MAX]
        before, after = pick(order, d, eligible), pick(canonical, d, eligible)
        for actual, seq in ((before, order), (after, canonical)):
            expected = min(effective, key=lambda i:(d[i],seq.index(i))) if effective else None
            assert actual == (expected, d[expected] if expected is not None else MAX)
        assert before[1] == after[1]
        if before[0] != after[0]:
            assert len([i for i in effective if d[i] == before[1]]) >= 2
            changed += 1
        n += 1
    assert n == 6000
    print(f"{n} paired reductions; {changed} change identity only on minimum ties")
    # Recap #177 allocation distinction: supplied historical free stack vs
    # ascending rebuilt free suffix, not a reconstruction of actual history.
    occupied = {0, 2, 4, 5, 7}
    free = sorted(set(range(LIMIT))-occupied)
    old = [3,1,6]+[i for i in free if i not in (3,1,6)]
    assert set(old) == set(free) and old[0] == 3 and free[0] == 1
    print("free-list example: old next slot 3, restored next slot 1 (before sweep)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="pinned DOS source checkout")
    parser.add_argument("--library", type=Path, help="fresh C89 arithmetic shared library")
    args = parser.parse_args()
    if args.source:
        source_probe(args.source)
        for name, blob in EXTRA.items():
            for cmd in (["rev-parse", f"HEAD:{name}"], ["hash-object", name]):
                assert subprocess.check_output(
                    ["git","-C",str(args.source),*cmd], text=True).strip() == blob
        print("15 pinned source blobs and working files match in total")
    lib = C.CDLL(str(args.library.resolve())) if args.library else None
    if lib:
        ptr = C.POINTER(C.c_long)
        lib.dms_d1_vector_sphere.argtypes = [ptr,ptr,ptr,C.c_long,C.POINTER(Sphere)]
        lib.dms_d1_vector_sphere.restype = C.c_int
    main_witness(lib)
    reduction_matrix()
    print("PASS: synthetic restored-order witnesses; no original game run")


if __name__ == "__main__":
    main()
