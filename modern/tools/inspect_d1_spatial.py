#!/usr/bin/env python3
"""Read-only mathematical geometry probe; NOT an engine-equivalent validator."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from pathlib import Path
import struct
import random

from inspect_d1_side_textures import mine_sides, take, u16, u32

# Inward winding in the original DOS side numbering.
FACE = ((7, 6, 2, 3), (0, 4, 7, 3), (0, 1, 5, 4),
        (2, 6, 5, 1), (4, 5, 6, 7), (3, 2, 1, 0))
TOLERANCE = 250  # raw 16.16 coordinate units, not world units


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2],
            a[0]*b[1] - a[1]*b[0])


def normal(a, b, c):
    return cross(sub(b, a), sub(c, a))


def outside(distance_numerator, normal_squared, tolerance=TOLERANCE):
    # Signed distance < -tolerance; exact integer comparison, no sqrt.
    return distance_numerator < 0 and distance_numerator**2 > tolerance**2 * normal_squared


def checked_normal(a, b, c, stats, collinear=None):
    n = normal(a, b, c)
    if collinear is not None:
        actual = collinear(*(struct.pack("<iii", *p) for p in (a, b, c)))
        if bool(actual) != (n == (0, 0, 0)):
            raise ValueError("C89 collinearity differs from exact integer cross product")
        stats["C89 comparisons"] += 1
    return n


def face_stats(points, ids, child, corners, stats, collinear=None):
    stats['faces'] += 1
    p = [points[i] for i in ids]
    if len(set(p)) < 4:
        stats['coincident face coordinates'] += 1
    # GAMESEG.C canonical plane is determined by the three lowest IDs.
    order = sorted(range(4), key=lambda i: ids[i])
    a, b, c, d = (p[i] for i in order)
    n = checked_normal(a, b, c, stats, collinear)
    norm2 = dot(n, n)
    if not norm2:
        stats['zero canonical normal'] += 1
        return
    distance = dot(n, sub(d, a))
    warped = distance*distance > TOLERANCE*TOLERANCE*norm2
    stats['beyond plane tolerance' if warped else 'within plane tolerance'] += 1
    # Candidate split as described by add_side_as_2_triangles; exact
    # arithmetic instead of the engine's rounded fixed-point vector math.
    diag02 = (order[0] % 2 == 0) if child < 65534 else dot(normal(*p[:3]), sub(p[3], p[1])) >= 0
    tris = ((0, 1, 2), (0, 2, 3)) if diag02 else ((0, 1, 3), (1, 2, 3))
    if warped:
        stats['candidate split 02' if diag02 else 'candidate split 13'] += 1
    zero = wrong_center = nonconvex = False
    for i, j, k in tris:
        a, b, c = p[i], p[j], p[k]
        n = checked_normal(a, b, c, stats, collinear)
        norm2 = dot(n, n)
        if not norm2:
            zero = True
            continue
        # Check segment's mean corner position without rounding the mean.
        center8 = tuple(sum(v[t] for v in corners) - 8*a[t] for t in range(3))
        wrong_center |= dot(n, center8) <= 0
        nonconvex |= any(outside(dot(n, sub(v, a)), norm2) for v in corners)
    stats['zero candidate triangle'] += zero
    stats['nonpositive center orientation'] += wrong_center
    stats['outside candidate halfspaces'] += nonconvex


def inspect(data, collinear=None):
    ids_by_segment = []
    sides = mine_sides(data, segment_vertices=ids_by_segment)
    mine = u32(data, 8)
    count = u16(data, mine + 1)
    raw = take(data, mine + 5, count * 12)
    points = list(struct.iter_unpack('<iii', raw))
    stats = Counter(segments=len(ids_by_segment), vertices=count)
    for seg, ids in enumerate(ids_by_segment):
        if any(i >= count for i in ids) or len(set(ids)) != 8:
            raise ValueError(f'bad vertex indices in segment {seg}')
        corners = [points[i] for i in ids]
        stats['coincident segment coordinates'] += len(set(corners)) != 8
        prior = stats['outside candidate halfspaces']
        for side, local in enumerate(FACE):
            face_stats(points, [ids[i] for i in local], sides[6*seg + side][0], corners, stats, collinear)
        stats['segments with outside corners'] += stats['outside candidate halfspaces'] != prior
    return stats


def self_test():
    cube = [(1, 1, -1), (1, -1, -1), (-1, -1, -1), (-1, 1, -1),
            (1, 1, 1), (1, -1, 1), (-1, -1, 1), (-1, 1, 1)]
    cube = [tuple(v * 65536 for v in p) for p in cube]
    stats = Counter()
    for ids in FACE:
        face_stats(cube, ids, 65535, cube, stats)
    assert stats['within plane tolerance'] == 6, stats
    assert not stats['zero canonical normal'] and not stats['zero candidate triangle'], stats
    assert not stats['nonpositive center orientation'] and not stats['outside candidate halfspaces'], stats
    collapsed = cube[:]
    collapsed[7] = collapsed[6]
    stats = Counter()
    face_stats(collapsed, FACE[0], 65535, collapsed, stats)
    assert stats['coincident face coordinates'], stats
    assert stats['zero candidate triangle'] or stats['zero canonical normal'], stats
    assert not outside(-250, 1) and outside(-251, 1) and not outside(1000, 1)
    stats = Counter()
    line = [(0, 0, 0), (1, 2, 3), (2, 4, 6), (0, 1, 0)]
    face_stats(line, (0, 1, 2, 3), 65535, line + line, stats)
    assert stats['zero canonical normal'] == 1
    warped = cube[:]
    warped[7] = (warped[7][0] + 65536, *warped[7][1:])
    stats = Counter()
    face_stats(warped, FACE[0], 65535, warped, stats)
    assert stats['beyond plane tolerance'] == 1
    print('spatial probe self-test passed')


def compare_generated(collinear):
    rng = random.Random(12345)
    stats = Counter()
    for _ in range(10000):
        points = [tuple(rng.randrange(-2**31, 2**31) for _ in range(3)) for _ in range(3)]
        checked_normal(*points, stats, collinear)
        # Deliberately collinear triples with mixed signs and unequal scales.
        origin = tuple(rng.randrange(-10**9, 10**9) for _ in range(3))
        direction = tuple(rng.randrange(-1000, 1001) for _ in range(3))
        a, b = rng.randrange(-100000, 100001), rng.randrange(-100000, 100001)
        p = tuple(x + a*d for x, d in zip(origin, direction))
        q = tuple(x + b*d for x, d in zip(origin, direction))
        checked_normal(origin, p, q, stats, collinear)
    print(f'{stats["C89 comparisons"]} generated C89/integer cross-checks passed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('levels', nargs='*', type=Path, help='loose RDL files or directories')
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--library', type=Path, help='optional compiled C89 collinearity helper')
    args = parser.parse_args()
    collinear = None
    if args.library:
        library = C.CDLL(str(args.library.resolve()))
        collinear = library.dms_d1_spatial_collinear
        collinear.argtypes = [C.c_char_p] * 3
        collinear.restype = C.c_int
    if args.self_test:
        self_test()
        if collinear is not None:
            compare_generated(collinear)
    if not args.levels and not args.self_test:
        parser.error('provide RDLs or --self-test')
    total = Counter()
    seen = set()
    unique = Counter()
    files = []
    for path in args.levels:
        files.extend(sorted(path.glob('*.rdl')) if path.is_dir() else [path])
    for path in files:
        data = path.read_bytes()
        digest = hashlib.sha256(data).digest()
        stats = inspect(data, collinear)
        print(f'{path.name}: {dict(stats)}')
        total.update(stats)
        if digest not in seen:
            unique.update(stats)
            seen.add(digest)
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError(f'{path.name}: input changed')
    if files:
        print(f'{len(files)} samples, {len(seen)} distinct RDL contents: {dict(total)}')
        print(f'Deduplicated totals: {dict(unique)}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
