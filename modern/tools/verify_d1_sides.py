#!/usr/bin/env python3
"""Compare C89 stored-normal side construction with the existing Python model."""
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
from inspect_d1_side_types import side_type


class Side(C.Structure):
    _fields_ = [('type', C.c_uint), ('candidate', C.c_uint),
                ('normals', (C.c_long * 3) * 2)]


def load(path):
    lib = C.CDLL(str(path.resolve()))
    lib.dms_d1_side.argtypes = [C.POINTER(C.c_uint), C.POINTER(C.c_long),
                                C.c_int, C.POINTER(Side)]
    lib.dms_d1_side.restype = C.c_int
    return lib


def compare(lib, ids, points, internal):
    expected = side_type(ids, points, internal, False)
    actual = Side()
    coords = (C.c_long * 12)(*(x for p in points for x in p))
    if not lib.dms_d1_side((C.c_uint * 4)(*ids), coords, internal, C.byref(actual)):
        raise ValueError('C rejected a modeled side')
    result = actual.type, actual.candidate, tuple(tuple(n) for n in actual.normals)
    if result != expected:
        raise ValueError(f'side mismatch: {result} != {expected}')
    return result


def generated(lib):
    rng = random.Random(19896)
    for i in range(20000):
        ids = rng.sample(range(3600), 4)
        if i % 2:
            # Jitter a square near the original plane tolerance.
            points = [tuple(base + rng.randrange(-450, 451) for base in p)
                      for p in ((0, 0, 0), (UNIT, 0, 0), (UNIT, UNIT, 0), (0, UNIT, 0))]
        else:
            scale = 1 << (i % 30)
            points = [tuple(rng.randrange(-scale, scale) for _ in range(3)) for _ in ids]
        for internal in (False, True):
            compare(lib, ids, points, internal)
    print('40000 generated side comparisons passed')


def inspect(lib, data):
    segments = []
    sides = mine_sides(data, segment_vertices=segments)
    mine = u32(data, 8)
    count = u16(data, mine+1)
    coords = list(struct.iter_unpack('<iii', take(data, mine+5, count*12)))
    totals = Counter()
    for seg, vertices in enumerate(segments):
        if len(set(vertices)) != 8 or any(i >= count for i in vertices):
            raise ValueError('invalid segment vertex indices')
        for side, face in enumerate(FACE):
            ids = [vertices[j] for j in face]
            child = sides[seg*6+side][0]
            if child not in (65534, 65535) and child >= len(segments):
                raise ValueError('invalid child index')
            kind, candidate, normals = compare(lib, ids, [coords[i] for i in ids], child < 65534)
            totals['sides'] += 1
            totals[f'type {kind}'] += 1
            totals['reverted'] += kind != candidate
            totals['zero normal'] += any(not any(n) for n in normals)
    return totals


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library', type=Path)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--archive', type=Path)
    parser.add_argument('--member')
    parser.add_argument('inputs', nargs='*', type=Path)
    args = parser.parse_args()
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
            stats = inspect(lib, rdl)
            total.update(stats)
            levels += 1
            print(f'{level}: {stats["sides"]} matching sides')
    for path, digest in hashes.items():
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError('input changed')
    if levels:
        print(f'{levels} RDLs: {dict(total)}; input hashes unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
