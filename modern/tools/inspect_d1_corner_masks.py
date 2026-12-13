#!/usr/bin/env python3
"""Research-only corner-mask diagnostics; never a level validity verdict."""
import argparse
from collections import Counter, defaultdict
import hashlib
from pathlib import Path
import struct

from inspect_d1_normals import FACE, cross, dot, delta, hog_levels
from inspect_d1_side_textures import mine_sides, take, u16, u32
from inspect_d1_side_types import QUAD, plane, side_type
from verify_d1_points import load, compare, side_planes, outside


def exact_quad_outside(ids, points, normal, point):
    a, b, c = sorted(range(4), key=ids.__getitem__)[:3]
    n = cross(delta(points[b], points[a]), delta(points[c], points[a]))
    if not any(n) or not dot(n, normal):
        return None
    if dot(n, normal) < 0:
        n = tuple(-x for x in n)
    d = dot(n, delta(point, points[a]))
    return d < 0 and d*d > 250*250*dot(n, n)


def inspect(lib, data):
    segments = []
    sides = mine_sides(data, segment_vertices=segments)
    mine = u32(data, 8)
    count = u16(data, mine+1)
    coords = list(struct.iter_unpack('<iii', take(data, mine+5, 12*count)))
    models, incident = [], defaultdict(list)
    for seg, ids in enumerate(segments):
        if len(set(ids)) != 8 or any(i >= count for i in ids):
            raise ValueError('invalid segment vertex indices')
        points = [coords[i] for i in ids]
        children = [s[0] for s in sides[6*seg:6*seg+6]]
        if any(c < 65534 and (c >= len(segments) or c == seg) for c in children):
            raise ValueError('invalid child index')
        mask = sum(1 << i for i, c in enumerate(children) if c < 65534)
        planes = [side_planes([ids[j] for j in face], [points[j] for j in face],
                              bool(mask & (1 << i))) for i, face in enumerate(FACE)]
        models.append((points, children, mask, planes))
        for i in ids:
            incident[i].append(seg)
    stats = Counter()
    max_violation = 0
    for seg, ids in enumerate(segments):
        points, children, mask, planes = models[seg]
        for corner, point in enumerate(points):
            failed = [i for i, p in enumerate(planes) if outside(p, point)]
            expected = sum(1 << i for i in failed)
            compare(lib.dms_d1_point_mask, ids, points, mask, point, expected)
            stats['corner queries'] += 1
            if not failed:
                continue
            stats['outside corners'] += 1
            stats['outside local zero'] += corner == 0
            accepted = [i for i in incident[ids[corner]] if i != seg and
                        not any(outside(p, point) for p in models[i][3])]
            category = ('neighbor' if any(i in children for i in accepted)
                        else 'other incident' if accepted else 'no incident')
            stats[category] += 1
            # Incident segments share the global vertex ID. Others may still
            # accept the coordinate; only search those when none of the
            # incident alternatives accept it. This is not trace_segs order.
            if not accepted:
                others = [i for i, model in enumerate(models) if i not in incident[ids[corner]]
                          and not any(outside(p, point) for p in model[3])]
                stats['nonincident candidate' if others else 'no candidate anywhere'] += 1
                accepted = others
            for i in accepted:
                other_points, _, other_mask, _ = models[i]
                compare(lib.dms_d1_point_mask, segments[i], other_points, other_mask, point, 0)
            for i in failed:
                face = FACE[i]
                face_ids, face_points = [ids[j] for j in face], [points[j] for j in face]
                origin, normals, either = planes[i]
                distances = [plane(n, origin, point) for n in normals]
                max_violation = max(max_violation, -min(distances))
                stats['violated sides'] += 1
                stats['incident side' if corner in face else 'opposite side'] += 1
                kind, candidate, _ = side_type(face_ids, face_points, bool(mask & (1 << i)), False)
                if kind == QUAD:
                    stats['quad violations'] += 1
                    stats['reverted quad' if candidate != QUAD else 'initial quad'] += 1
                    exact = exact_quad_outside(face_ids, face_points, normals[0], point)
                    stats['exact quad outside' if exact else 'exact quad inside' if exact is not None else 'exact quad indeterminate'] += 1
                else:
                    stats['triangle violations'] += 1
                    stats['triangle outside OR' if either else 'triangle outside AND'] += 1
    return stats, max_violation


def self_test():
    ids = (0, 1, 2, 3)
    points = [(0, 0, 0), (65536, 0, 0), (65536, 65536, 0), (0, 65536, 0)]
    n = (0, 0, 65536)
    assert not exact_quad_outside(ids, points, n, (1, 1, -250))
    assert exact_quad_outside(ids, points, n, (1, 1, -251))
    assert not exact_quad_outside(ids, points, n, (1, 1, 251))
    assert exact_quad_outside(ids, points, (0, 0, -65536), (1, 1, 251))
    assert exact_quad_outside(ids, [(0, 0, 0)]*4, n, (1, 1, -251)) is None
    print('5 synthetic exact-plane checks passed')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('hog', type=Path, nargs='?')
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if not args.hog:
        if not args.self_test:
            p.error('provide HOG or --self-test')
        return
    data = args.hog.read_bytes()
    digest = hashlib.sha256(data).digest()
    lib, total, maximum, levels = load(args.library), Counter(), 0, 0
    for name, rdl in hog_levels(data):
        stats, worst = inspect(lib, rdl)
        print(f'{name}: {dict(stats)}; max negative plane magnitude {worst}', flush=True)
        total.update(stats)
        maximum = max(maximum, worst)
        levels += 1
    if not levels or hashlib.sha256(args.hog.read_bytes()).digest() != digest:
        raise ValueError('empty corpus or input changed')
    print(f'{levels} RDLs: {dict(total)}; max negative plane magnitude {maximum}; SHA-256 unchanged {digest.hex()}')


if __name__ == '__main__':
    main()
