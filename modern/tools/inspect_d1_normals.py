#!/usr/bin/env python3
"""Model published DOS normal arithmetic; research only, no write authorization."""
import argparse
from collections import Counter
import hashlib
from math import isqrt
from pathlib import Path
import random
import struct

from audit_d1_assets import entries, hog_status
from inspect_d1_side_textures import mine_sides, take, u16, u32

FACE = ((7, 6, 2, 3), (0, 4, 7, 3), (0, 1, 5, 4),
        (2, 6, 5, 1), (4, 5, 6, 7), (3, 2, 1, 0))
UNIT = 65536
TOLERANCE = 250
MIN_I32, MAX_I32 = -2**31, 2**31 - 1


def checked_i32(n):
    if not MIN_I32 <= n <= MAX_I32:
        raise ValueError('outside modeled signed 32-bit arithmetic domain')
    return n


def delta(a, b):
    return tuple(checked_i32(x-y) for x, y in zip(a, b))


def dot(a, b):
    return sum(x*y for x, y in zip(a, b))


def cross(a, b):
    return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2],
            a[0]*b[1]-a[1]*b[0])


def scale_edge(v):
    # check_vec: bitwise OR of component magnitudes, not maximum magnitude.
    if MIN_I32 in v:
        raise ValueError('INT32_MIN edge outside modeled domain')
    bits = abs(v[0]) | abs(v[1]) | abs(v[2])
    shift = 0
    if bits >= 0x40000:
        while bits & 0xf00000:
            bits >>= 4
            shift += 4
        while bits >= 0x40000:
            bits >>= 2
            shift += 2
        return tuple(x >> shift for x in v)
    if bits:
        while bits < 0x1000:
            bits <<= 4
            shift += 4
        while bits < 0x8000:
            bits <<= 2
            shift += 2
    return tuple(checked_i32(x << shift) for x in v)


def dos_sqrt(n):
    # FIX.ASM long_sqrt/quad_sqrt: table guess and unchecked Newton steps,
    # then the quotient/guess/remainder termination logic. Nonnegative domain.
    if not 0 <= n < 2**63:
        raise ValueError('outside modeled square root domain')
    if not n:
        return 0
    if n < 2**31:
        width, shift, unchecked = 16, (n.bit_length()-1)//8*8, 2
    else:
        width, shift, unchecked = 32, max(32, (n.bit_length()-1)//8*8), 3
    g = max(1, isqrt(n >> shift)) << (shift//2)
    for _ in range(unchecked):
        q = n // g
        if q >= 1 << width:
            raise ValueError('original unsigned division would overflow')
        g = (g+q)//2
    for _ in range(32):
        q, r = divmod(n, g)
        if q >= 1 << width:
            raise ValueError('original unsigned division would overflow')
        if q == g:
            return g
        next_g = (g+q)//2
        if next_g == q or next_g == g:
            return next_g + bool(r)
        g = next_g
    raise ValueError('square root did not converge')


def trunc_div(n, d):
    return -(abs(n)//d) if n < 0 else n//d


def dos_normal(a, b, c):
    # vm_vec_perp uses consecutive edges, not two edges from a common origin.
    u, v = scale_edge(delta(b, a)), scale_edge(delta(c, b))
    p = tuple(checked_i32(x >> 16) for x in cross(u, v))
    mag = dos_sqrt(dot(p, p))
    return tuple(trunc_div(x*UNIT, mag) for x in p) if mag else p


def dos_dot(a, b):
    total = dot(a, b)
    if not -2**63 <= total < 2**63:
        raise ValueError('64-bit dot accumulator overflow outside modeled domain')
    shifted = total >> 16
    if MIN_I32 <= shifted <= MAX_I32:
        return shifted
    return -MAX_I32 if shifted < MIN_I32 else MAX_I32


def plane_sign(distance):
    return 1 if distance > TOLERANCE else -1 if distance < -TOLERANCE-1 else 0


def inspect(data):
    ids = []
    mine_sides(data, segment_vertices=ids)
    mine = u32(data, 8)
    count = u16(data, mine+1)
    points = list(struct.iter_unpack('<iii', take(data, mine+5, 12*count)))
    stats = Counter(segments=len(ids), vertices=count)
    max_dist = 0
    example = None
    for segment, seg in enumerate(ids):
        if len(set(seg)) != 8 or any(i >= count for i in seg):
            raise ValueError('invalid segment vertex indices')
        for side, face in enumerate(FACE):
            a, b, c, d = (points[i] for i in sorted(seg[j] for j in face))
            ideal = cross(delta(b, a), delta(c, a))
            fixed = dos_normal(a, b, c)
            stats['faces'] += 1
            stats['zero exact normals'] += not any(ideal)
            stats['zero fixed normals'] += not any(fixed)
            if not any(ideal) or not any(fixed):
                continue
            dist = dos_dot(fixed, delta(d, a))
            exact_num = dot(ideal, delta(d, a))
            exact_out = exact_num**2 > TOLERANCE**2 * dot(ideal, ideal)
            fixed_out = abs(dist) > TOLERANCE
            stats['exact beyond tolerance'] += exact_out
            stats['fixed beyond tolerance'] += fixed_out
            stats['classification differences'] += exact_out != fixed_out
            if exact_out != fixed_out and example is None:
                example = (segment, side, exact_out, dist)
            stats['exact within, fixed beyond'] += not exact_out and fixed_out
            stats['exact beyond, fixed within'] += exact_out and not fixed_out
            max_dist = max(max_dist, abs(dist))
    return stats, max_dist, example


def hog_levels(data):
    status = hog_status(data)
    if not status.startswith('OK'):
        raise ValueError(status)
    pos = 3
    seen = set()
    while pos < len(data):
        name = data[pos:pos+13].split(b'\0', 1)[0].decode('ascii')
        size = u32(data, pos+13)
        pos += 17
        if name.lower().endswith('.rdl'):
            if name.lower() in seen:
                raise ValueError('duplicate RDL entry')
            seen.add(name.lower())
            yield name, data[pos:pos+size]
        pos += size


def self_test():
    assert scale_edge((0, 0, 0)) == (0, 0, 0)
    assert scale_edge((1, -1, 0)) == (65536, -65536, 0)
    assert scale_edge((262144, -1, 0)) == (65536, -1, 0)
    assert scale_edge((131072, 262143, 0)) == (131072, 262143, 0)
    assert dos_normal((0, 0, 0), (UNIT, 0, 0), (0, UNIT, 0)) == (0, 0, UNIT)
    assert dos_normal((0, 0, 0), (0, UNIT, 0), (UNIT, 0, 0)) == (0, 0, -UNIT)
    assert dos_normal((0, 0, 0), (1, 1, 1), (2, 2, 2)) == (0, 0, 0)
    assert dos_dot((1, 0, 0), (-1, 0, 0)) == -1  # arithmetic shift
    assert trunc_div(-1, 2) == 0  # IDIV truncates toward zero
    assert dos_dot((MAX_I32,)*3, (UNIT,)*3) == MAX_I32
    assert dos_dot((-MAX_I32,)*3, (UNIT,)*3) == -MAX_I32
    assert [plane_sign(i) for i in (-252, -251, -250, 250, 251)] == [-1, 0, 0, 0, 1]
    # Distinct mathematically noncollinear triples can lose their small
    # perpendicular component during the engine's edge scaling.
    a, b, c = (0, 0, 0), (1 << 24, 0, 0), (1 << 25, 1, 0)
    assert any(cross(delta(b, a), delta(c, a)))
    assert not any(dos_normal(a, b, c))
    assert any(dos_normal(a, b, (1 << 25, -1, 0)))
    # Independent nearest-root formula for comparison, not assumed in model.
    rng = random.Random(420)
    numbers = list(range(100000)) + [rng.randrange(2**62) for _ in range(20000)]
    differences = 0
    for n in numbers:
        floor = isqrt(n)
        nearest = floor + (n > floor*(floor+1))
        differences += dos_sqrt(n) != nearest
    assert differences == 0
    print(f'15 focused assertions; {len(numbers)} square root comparisons; '
          f'{differences} differences from nearest integer root')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('inputs', nargs='*', type=Path, help='loose RDL or HOG files')
    p.add_argument('--archive', type=Path, help='private 7z containing a HOG')
    p.add_argument('--member', help='exact HOG member path in archive')
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    sources = []
    input_hashes = {}
    for path in args.inputs:
        data = path.read_bytes()
        sources.append((path.name, data))
        input_hashes[path] = hashlib.sha256(data).digest()
    if args.archive:
        if not args.member:
            p.error('--archive requires --member')
        input_hashes[args.archive] = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = [(name, data) for name, data in entries(args.archive) if name == args.member]
        if len(matches) != 1:
            raise ValueError('expected exactly one archive member; use archive inventory to find path')
        sources.extend(matches)
    if not sources and not args.self_test:
        p.error('provide input or --self-test')
    total = Counter()
    levels = 0
    for name, data in sources:
        print(f'{name}: SHA-256 {hashlib.sha256(data).hexdigest()}')
        inputs = hog_levels(data) if name.lower().endswith('.hog') else [(name, data)]
        for level, rdl in inputs:
            stats, max_dist, example = inspect(rdl)
            total.update(stats)
            levels += 1
            print(f'{level}: {dict(stats)}; max absolute fixed plane distance {max_dist}')
            if example is not None:
                print(f'  first difference (segment, side, exact beyond tolerance, fixed distance): {example}')
    if levels:
        print(f'{levels} RDLs: {dict(total)}')
    for path, digest in input_hashes.items():
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError('input changed during probe')
    if input_hashes:
        print('Input SHA-256 hashes unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
