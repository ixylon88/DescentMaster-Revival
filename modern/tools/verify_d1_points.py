#!/usr/bin/env python3
"""Compare C89 center masks with a source-derived radius-zero model."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from pathlib import Path
import random
import struct

from audit_d1_assets import entries
from inspect_d1_normals import FACE, UNIT, hog_levels
from inspect_d1_side_textures import mine_sides, take, u16, u32
from inspect_d1_side_types import QUAD, TRI02, plane, side_type


def side_planes(ids, points, internal):
    kind, _, normals = side_type(ids, points, internal, False)
    if kind == QUAD:
        anchor = min(range(4), key=ids.__getitem__)
        return points[anchor], normals[:1], True
    order = (0, 1, 2, 2, 3, 0) if kind == TRI02 else (3, 0, 1, 1, 2, 3)
    anchor = min((order[0], order[2]), key=ids.__getitem__)
    if ids[order[4]] < ids[order[1]]:
        fold = plane(normals[0], points[anchor], points[order[4]])
    else:
        fold = plane(normals[1], points[anchor], points[order[1]])
    return points[anchor], normals, fold > 250


def outside(planes, point):
    origin, normals, either = planes
    failures = [plane(normal, origin, point) < -250 for normal in normals]
    return any(failures) if either else all(failures)


def load(path):
    lib = C.CDLL(str(path.resolve()))
    for name in ('dms_d1_side_point', 'dms_d1_point_mask'):
        fn = getattr(lib, name)
        fn.argtypes = [C.POINTER(C.c_uint), C.POINTER(C.c_long),
                       C.c_int if name.endswith('side_point') else C.c_uint,
                       C.POINTER(C.c_long), C.POINTER(C.c_uint)]
        fn.restype = C.c_int
    return lib


def compare(fn, ids, points, internal, point, expected):
    result = C.c_uint()
    raw = (C.c_long * (3*len(ids)))(*(x for p in points for x in p))
    if not fn((C.c_uint * len(ids))(*ids), raw, internal,
              (C.c_long * 3)(*point), C.byref(result)):
        raise ValueError('C rejected modeled point query')
    if result.value != expected:
        raise ValueError(f'classification mismatch: {result.value} != {expected}')


def generated(lib):
    rng = random.Random(19897)
    for i in range(20000):
        ids = rng.sample(range(3600), 4)
        scale = (1 << (i % 28)) if i % 2 else UNIT
        if i % 2:
            points = [tuple(rng.randrange(-scale, scale) for _ in range(3)) for _ in ids]
        else:
            points = [(0, 0, 0), (UNIT, 0, 0), (UNIT, UNIT, 0),
                      (0, UNIT, rng.randrange(-UNIT, UNIT))]
        point = tuple(rng.randrange(-scale, 2*scale) for _ in range(3))
        for internal in (False, True):
            compare(lib.dms_d1_side_point, ids, points, internal, point,
                    outside(side_planes(ids, points, internal), point))
    print('40000 generated face-point comparisons passed', flush=True)


def inspect(lib, data):
    segments = []
    sides = mine_sides(data, segment_vertices=segments)
    mine = u32(data, 8)
    count = u16(data, mine+1)
    coords = list(struct.iter_unpack('<iii', take(data, mine+5, count*12)))
    stats = Counter()
    for seg, ids in enumerate(segments):
        if len(set(ids)) != 8 or any(i >= count for i in ids):
            raise ValueError('invalid segment vertex indices')
        points = [coords[i] for i in ids]
        mask = 0
        planes = []
        for side, face in enumerate(FACE):
            child = sides[seg*6+side][0]
            if child not in (65534, 65535) and child >= len(segments):
                raise ValueError('invalid child')
            internal = child < 65534
            mask |= int(internal) << side
            planes.append(side_planes([ids[i] for i in face],
                                      [points[i] for i in face], internal))
        center = tuple(sum(p[i] for p in points)//8 for i in range(3))
        distant = (max(p[0] for p in points)+UNIT, center[1], center[2])
        for name, point in [('average', center), ('corner', points[0]), ('x-probe', distant)]:
            expected = sum(1 << i for i, face in enumerate(planes) if outside(face, point))
            compare(lib.dms_d1_point_mask, ids, points, mask, point, expected)
            stats['queries'] += 1
            stats[f'{name} outside'] += expected != 0
        stats['segments'] += 1
        stats['triangles either'] += sum(len(n) == 2 and either for _, n, either in planes)
        stats['triangles both'] += sum(len(n) == 2 and not either for _, n, either in planes)
    return stats


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--archive', type=Path)
    p.add_argument('--member')
    p.add_argument('inputs', nargs='*', type=Path)
    args = p.parse_args()
    lib = load(args.library)
    if args.self_test:
        generated(lib)
    sources, hashes = [], {}
    for path in args.inputs:
        data = path.read_bytes()
        hashes[path] = hashlib.sha256(data).digest()
        sources.append((path.name, data))
    if args.archive:
        if not args.member:
            p.error('--archive requires --member')
        hashes[args.archive] = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = [(name, data) for name, data in entries(args.archive) if name == args.member]
        if len(matches) != 1:
            raise ValueError('expected exactly one archive member')
        sources.extend(matches)
    if not sources and not args.self_test:
        p.error('provide input or --self-test')
    total = Counter()
    levels = 0
    for name, data in sources:
        print(f'{name}: SHA-256 {hashlib.sha256(data).hexdigest()}', flush=True)
        for level, rdl in (hog_levels(data) if name.lower().endswith('.hog') else [(name, data)]):
            stats = inspect(lib, rdl)
            total.update(stats)
            levels += 1
            print(f'{level}: {dict(stats)}', flush=True)
    for path, digest in hashes.items():
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError('input changed')
    if levels:
        print(f'{levels} RDLs: {dict(total)}; input hashes unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
