#!/usr/bin/env python3
"""Compare portable C89 normals and distances with the DOS reference model."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path
import random
import struct

from inspect_d1_normals import (FACE, UNIT, MIN_I32, MAX_I32, delta, dos_dot,
                                dos_normal, hog_levels)
from audit_d1_assets import entries
from inspect_d1_side_textures import mine_sides, take, u16, u32

VECTOR = C.c_long * 3


def load(path):
    lib = C.CDLL(str(path.resolve()))
    lib.dms_d1_normal.argtypes = [C.POINTER(C.c_long)] * 4
    lib.dms_d1_normal.restype = C.c_int
    lib.dms_d1_plane_distance.argtypes = [C.POINTER(C.c_long)] * 4
    lib.dms_d1_plane_distance.restype = C.c_int
    return lib


def normal(lib, a, b, c):
    expected = dos_normal(a, b, c)
    result = VECTOR()
    if not lib.dms_d1_normal(VECTOR(*a), VECTOR(*b), VECTOR(*c), result):
        raise ValueError(f'C rejected modeled triangle {a, b, c}')
    if tuple(result) != expected:
        raise ValueError(f'normal mismatch {a, b, c}: {tuple(result)} != {expected}')
    return expected


def distance(lib, n, a, d):
    expected = dos_dot(n, delta(d, a))
    result = C.c_long()
    if not lib.dms_d1_plane_distance(VECTOR(*n), VECTOR(*a), VECTOR(*d), C.byref(result)):
        raise ValueError(f'C rejected modeled distance {n, a, d}')
    if result.value != expected:
        raise ValueError(f'distance mismatch {n, a, d}: {result.value} != {expected}')
    return expected


def generated(lib):
    rng = random.Random(19895)
    for i in range(20000):
        # Exercise many scales; bounded coordinates ensure both edge deltas fit.
        scale = 1 << (i % 30)
        a, b, c = [tuple(rng.randrange(-scale, scale) for _ in range(3)) for _ in range(3)]
        n = normal(lib, a, b, c)
        d = tuple(rng.randrange(-scale, scale) for _ in range(3))
        distance(lib, n, a, d)
        # Also exercise cancellation and saturation with arbitrary bounded
        # normal components; this does not assert that they are unit vectors.
        n = tuple(rng.randrange(-UNIT, UNIT+1) for _ in range(3))
        d = tuple(rng.randrange(MIN_I32, MAX_I32+1) for _ in range(3))
        distance(lib, n, (0, 0, 0), d)
    print('20000 generated normal and 40000 distance comparisons passed')


def inspect(lib, data):
    ids = []
    mine_sides(data, segment_vertices=ids)
    mine = u32(data, 8)
    count = u16(data, mine+1)
    points = list(struct.iter_unpack('<iii', take(data, mine+5, 12*count)))
    total = 0
    for seg in ids:
        if len(set(seg)) != 8 or any(i >= count for i in seg):
            raise ValueError('invalid segment vertex indices')
        for face in FACE:
            a, b, c, d = (points[i] for i in sorted(seg[j] for j in face))
            n = normal(lib, a, b, c)
            distance(lib, n, a, d)
            total += 1
    return total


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
    sources = []
    hashes = {}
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
    total = levels = 0
    for name, data in sources:
        print(f'{name}: SHA-256 {hashlib.sha256(data).hexdigest()}')
        for level, rdl in (hog_levels(data) if name.lower().endswith('.hog') else [(name, data)]):
            faces = inspect(lib, rdl)
            print(f'{level}: {faces} matching normals and distances')
            total += faces
            levels += 1
    for path, digest in hashes.items():
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError('input changed')
    if levels:
        print(f'{levels} RDLs: {total} matching normals and {total} matching distances; input hashes unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
