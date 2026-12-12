#!/usr/bin/env python3
"""Source-derived D1 side selection, not an executable-equivalence test."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import entries
from inspect_d1_normals import FACE, UNIT, delta, dos_normal, dos_dot, plane_sign, hog_levels
from inspect_d1_side_textures import mine_sides, take, u16, u32

QUAD, TRI02, TRI13 = 1, 2, 3


def plane(n, a, b):
    return dos_dot(n, delta(b, a))


def canonical(ids, points):
    order = sorted(range(len(ids)), key=ids.__getitem__)
    n = dos_normal(*(points[i] for i in order[:3]))
    # The original three-point sort uses a fourth, largest sentinel.
    reverse = any((order[i] + 3) % 4 == order[i+1] for i in (0, 1))
    return tuple(-x for x in n) if reverse else n


def side_type(ids, p, internal, compact):
    a, b, c, d = sorted(range(4), key=ids.__getitem__)
    n = dos_normal(p[a], p[b], p[c])
    quad = canonical(ids, p)
    if abs(plane(n, p[a], p[d])) <= 250:
        return QUAD, QUAD, (quad, quad)
    if internal:
        candidate = TRI02 if a in (0, 2) else TRI13
    else:
        candidate = TRI02 if plane(dos_normal(*p[:3]), p[1], p[3]) >= 0 else TRI13
    triangles = ((0, 1, 2), (0, 2, 3)) if candidate == TRI02 else ((0, 1, 3), (1, 2, 3))
    normals = tuple(canonical([ids[i] for i in t], [p[i] for i in t])
                    if internal and not compact else dos_normal(*(p[i] for i in t)) for t in triangles)
    diagonal, opposite = ((0, 2), (1, 3)) if candidate == TRI02 else ((1, 3), (0, 2))
    anchor = min(diagonal, key=ids.__getitem__)
    s0 = plane_sign(plane(normals[1], p[anchor], p[opposite[0]]))
    s1 = plane_sign(plane(normals[0], p[anchor], p[opposite[1]]))
    if not s0 or s0 != s1:
        return QUAD, candidate, (quad, quad)
    return candidate, candidate, normals


def self_test():
    ids = (0, 1, 2, 3)
    p = [(0, 0, 0), (UNIT, 0, 0), (UNIT, UNIT, 0), (0, UNIT, 0)]
    assert side_type(ids, p, True, False) == (QUAD, QUAD, ((0, 0, UNIT),)*2)
    assert side_type(ids[::-1], p[::-1], True, False) == (QUAD, QUAD, ((0, 0, -UNIT),)*2)
    p[3] = (0, UNIT, 250)
    assert side_type(ids, p, True, False)[0] == QUAD
    p[3] = (0, UNIT, 10000)
    assert side_type(ids, p, True, False)[:2] == (TRI02, TRI02)
    assert side_type((1, 0, 2, 3), p, True, False)[1] == TRI13
    assert side_type(ids, p, False, False)[1] == TRI02
    p[3] = (0, UNIT, -10000)
    assert side_type(ids, p, False, False)[1] == TRI13
    # Generated near-threshold quad: candidate split returns to a quad.
    ids = (0, 9, 8, 3)
    p = [(-196, -145, 20), (65404, -65, 172), (65523, 65727, 6), (-13, 65359, 104)]
    assert side_type(ids, p, True, False)[:2] == (QUAD, TRI02)
    # Different arithmetic order in COMPACT_SEGS can change the final type.
    ids = (2, 3, 0, 9)
    p = [(28, 175, -42), (65587, 133, -185), (65367, 65430, 23), (-10, 65715, 418)]
    assert side_type(ids, p, True, False)[:2] == (QUAD, TRI02)
    assert side_type(ids, p, True, True)[:2] == (TRI02, TRI02)
    print('10 synthetic side-selection checks passed')


def inspect(data):
    segments = []
    sides = mine_sides(data, segment_vertices=segments)
    mine = u32(data, 8)
    count = u16(data, mine+1)
    coords = list(struct.iter_unpack('<iii', take(data, mine+5, count*12)))
    stats = Counter()
    for seg, vertices in enumerate(segments):
        if len(set(vertices)) != 8 or any(i >= count for i in vertices):
            raise ValueError('invalid segment vertex indices')
        for side, face in enumerate(FACE):
            ids = [vertices[j] for j in face]
            p = [coords[i] for i in ids]
            internal = sides[seg*6+side][0] < 65534
            a = side_type(ids, p, internal, False)
            b = side_type(ids, p, internal, True)
            stats['sides'] += 1
            for label, result in [('stored', a), ('compact', b)]:
                kind, candidate, normals = result
                stats[f'{label} type {kind}'] += 1
                stats[f'{label} reverted'] += candidate != kind
                stats[f'{label} zero normal'] += any(not any(n) for n in normals)
            stats['profile type differences'] += a[0] != b[0]
            stats['profile normal differences'] += a[2] != b[2]
    return stats


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--archive', type=Path)
    parser.add_argument('--member')
    parser.add_argument('inputs', nargs='*', type=Path)
    args = parser.parse_args()
    if args.self_test:
        self_test()
    sources, hashes = [], {}
    for path in args.inputs:
        data = path.read_bytes()
        hashes[path] = hashlib.sha256(data).digest()
        sources.append((path.name, data))
    if args.archive:
        if not args.member:
            parser.error('--archive requires --member')
        hashes[args.archive] = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = [(name, data) for name, data in entries(args.archive) if name == args.member]
        if len(matches) != 1:
            raise ValueError('expected exactly one archive member')
        sources.extend(matches)
    if not sources and not args.self_test:
        parser.error('provide input or --self-test')
    total = Counter()
    levels = 0
    for name, data in sources:
        print(f'{name}: SHA-256 {hashlib.sha256(data).hexdigest()}')
        for level, rdl in (hog_levels(data) if name.lower().endswith('.hog') else [(name, data)]):
            stats = inspect(rdl)
            print(f'{level}: {dict(stats)}')
            total.update(stats)
            levels += 1
    for path, digest in hashes.items():
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError('input changed')
    if levels:
        print(f'{levels} RDLs: {dict(total)}; input hashes unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
