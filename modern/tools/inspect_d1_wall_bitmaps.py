#!/usr/bin/env python3
"""Read-only D1 Registered wall-texture/UV prerequisite inventory.

Aggregate metadata and compiled mine results only; no pixels or levels exported.
Not a renderer, complete RLE validator, or write authorization.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path, PurePosixPath
import struct

from audit_d1_assets import archive_entries, hog_status
from inspect_d1_side_textures import mine_sides
from verify_d1_eclip_basics import REFERENCE, fixture

E, ES = 28656, 130
SLOTS = 1800


def u16(data, pos):
    return struct.unpack_from('<H', data, pos)[0]


def i32(data, pos):
    return struct.unpack_from('<i', data, pos)[0]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def dimensions(header):
    return header[9] + (256 if header[8] & 128 else 0), header[10]


def bitmap_headers(data):
    d, t = struct.unpack_from('<II', data)
    if not E+60*ES+2*SLOTS <= d <= len(data)-8 or t > 800:
        raise ValueError('PIG metadata bounds')
    b, n = struct.unpack_from('<II', data, d)
    p = d+8+17*b+20*n
    if b >= SLOTS or n > 250 or p > len(data):
        raise ValueError('PIG directory bounds')
    # Slot zero is the original loader's built-in 64x64 placeholder.
    records = [(64, 64, False)]
    stats = Counter()
    for i in range(b):
        h = data[d+8+17*i:d+8+17*(i+1)]
        w, hgt = dimensions(h)
        rle = bool(h[11] & 8)
        records.append((w, hgt, rle))
        stats['directory records'] += 1
        stats['directory 64x64'] += (w, hgt) == (64, 64)
        stats['directory other dimensions'] += (w, hgt) != (64, 64)
        stats['directory RLE'] += rle
        stats['directory RLE non64'] += rle and (w, hgt) != (64, 64)
        stats['directory large width'] += bool(h[8] & 128)
        stats['directory zero dimension'] += not w or not hgt
        o = i32(h, 13)
        if o < 0 or o > len(data)-p:
            stats['directory invalid offset'] += 1
            continue
        if rle:
            if len(data)-p-o < 4:
                stats['directory invalid span'] += 1
                continue
            size = i32(data, p+o)
            # Page-in reads the length word then size-4 bytes.
            if size < 4 or size > len(data)-p-o:
                stats['directory invalid span'] += 1
        elif w*hgt > len(data)-p-o:
            stats['directory invalid span'] += 1
    xlat = struct.unpack_from('<1800H', data, d-2*SLOTS)
    return records, xlat, stats


def wall_candidates(data):
    t, = struct.unpack_from('<I', data, 4)
    n, = struct.unpack_from('<I', data, E-4)
    if t > 800 or n > 60:
        raise ValueError('invalid clip counts')
    initial = set(struct.unpack_from(f'<{t}H', data, 8))
    frames, alternates = set(), set()
    for i in range(n):
        o = E+ES*i
        wall, obj = struct.unpack_from('<hh', data, o+90)
        if wall == -1:
            continue
        count = i32(data, o+4)
        if not 1 <= count <= 30:
            raise ValueError('invalid direct clip count')
        frames.update(struct.unpack_from(f'<{count}H', data, o+18))
        flags, critical = struct.unpack_from('<Ii', data, o+94)
        if flags & 1 or critical == -1:
            continue
        if not 0 <= critical < n:
            raise ValueError('invalid critical clip reference')
        q = E+ES*critical
        target_wall, target_obj = struct.unpack_from('<hh', data, q+90)
        if target_wall != -1 or target_obj != -1:
            count = i32(data, q+4)
            if not 1 <= count <= 30:
                raise ValueError('invalid advancing critical clip count')
            alternates.update(struct.unpack_from(f'<{count}H', data, q+18))
        else:
            frame = i32(data, q+86)
            if not 0 <= frame < 30:
                raise ValueError('invalid static critical frame')
            alternates.add(u16(data, q+18+2*frame))
    return initial, frames, alternates


def resolve(index, xlat, low):
    # No xlat access for the built-in bitmap zero; exactly one hop.
    return xlat[index] if index and low else index


def candidate_stats(indices, records, xlat, mode):
    stats = Counter()
    destinations = set()
    for i in indices:
        if not 0 <= i < len(records):
            stats['bad input'] += 1
            continue
        j = resolve(i, xlat, mode)
        stats['remapped'] += i != j
        if not 0 <= j < len(records):
            stats['bad target'] += 1
            continue
        destinations.add(j)
    stats['distinct targets'] = len(destinations)
    for j in destinations:
        w, h, rle = records[j]
        stats['64x64'] += (w, h) == (64, 64)
        stats['other dimensions'] += (w, h) != (64, 64)
        stats['RLE'] += rle
        stats['placeholder'] += j == 0
    return stats


def texel(raw):
    # Compiled RDL short -> 16.16 via *32 -> scaled by 64.
    # Integer part of that affine coordinate, modulo 64.
    return (raw // 32) % 64


def rotation(x, y, orient):
    # Coordinate-only model of the source's four 64x64 index formulas.
    return ((x, y), (63-y, x), (63-x, 63-y), (y, 63-x))[orient]


def hog_levels(data):
    if not hog_status(data).startswith('OK'):
        raise ValueError('invalid HOG')
    pos = 3
    while pos < len(data):
        name = data[pos:pos+13].split(b'\0', 1)[0].lower()
        size, = struct.unpack_from('<I', data, pos+13)
        pos += 17
        if name.endswith(b'.rdl'):
            yield data[pos:pos+size]
        pos += size


def level_stats(data, textures):
    uvls = []
    sides = mine_sides(data, uvls=uvls)
    stats = Counter()
    bounds = [32767, -32768]
    for (_, _, t1, t2), uv in zip(sides, uvls):
        stats['side records'] += 1
        if uv is None:
            continue
        stats['stored UVL faces'] += 1
        if t1 >= textures or (t2 & 0x3fff) >= textures:
            stats['texture outliers'] += 1
        if t2:
            stats['overlay'] += 1
            stats[f'orientation {t2 >> 14}'] += 1
            stats['overlay texture zero'] += not (t2 & 0x3fff)
        outside = False
        for u, v, light in uv:
            stats['UVL vertices'] += 1
            for raw in (u, v):
                stats['UV components'] += 1
                stats['negative UV components'] += raw < 0
                stats['UV components above 1'] += raw > 2048
                outside |= not 0 <= raw <= 2048
                bounds = [min(bounds[0], raw), max(bounds[1], raw)]
                assert 0 <= texel(raw) < 64
        stats['faces outside unit UV interval'] += outside
    return stats, bounds


def report(data, hogs):
    records, xlat, stats = bitmap_headers(data)
    for key in sorted(stats):
        print(f'{key}: {stats[key]}')
    groups = wall_candidates(data)
    for title, indices in zip(('declared textures', 'wall Eclip frames',
                               'critical alternates', 'union'), (*groups, set.union(*groups))):
        print(f'{title}: {len(indices)} distinct source bitmaps')
        for low in (False, True):
            s = candidate_stats(indices, records, xlat, low)
            print('  '+('low' if low else 'normal')+': '+', '.join(
                f'{k}={s[k]}' for k in ('distinct targets', '64x64', 'other dimensions',
                                        'RLE', 'placeholder', 'remapped', 'bad input', 'bad target')))
    t, = struct.unpack_from('<I', data, 4)
    levels = {}
    for hog in hogs:
        for level in hog_levels(hog):
            levels.setdefault(digest(level), level)
    stats = Counter()
    minimum, maximum = 32767, -32768
    for level in levels.values():
        s, (lo, hi) = level_stats(level, t)
        stats.update(s)
        minimum, maximum = min(minimum, lo), max(maximum, hi)
    print(f'Distinct matched HOGs: {len(hogs)}, RDLs: {len(levels)}')
    for k in sorted(stats):
        print(f'{k}: {stats[k]}')
    if levels:
        print(f'Raw UV extent: {minimum}..{maximum}; normalized {minimum/2048}..{maximum/2048}')


def self_test():
    header = bytearray(17)
    header[9:11] = bytes([64, 64])
    assert dimensions(header) == (64, 64)
    header[8] = 128
    assert dimensions(header) == (320, 64)
    header[8] = 64
    assert dimensions(header) == (64, 64)
    xlat = [2, 2, 3, 3]
    assert resolve(0, xlat, True) == 0
    assert resolve(1, xlat, False) == 1
    assert resolve(1, xlat, True) == 2   # not 3 (no recursion)
    for raw in range(-32768, 32768):
        assert -(1 << 31) <= raw*2048 < (1 << 31)
        assert texel(raw) == ((raw*2048) >> 16) & 63
    for r in range(4):
        points = {rotation(x, y, r) for y in range(64) for x in range(64)}
        assert points == {(x, y) for y in range(64) for x in range(64)}
    assert [rotation(0, 0, r) for r in range(4)] == [(0,0),(63,0),(63,63),(0,63)]
    # Directory span checks without decoding the bitmap payloads.
    base = fixture()
    d, = struct.unpack_from('<I', base)
    p = d+8+2*17
    base[d+8+9:d+8+11] = bytes([64,64])
    base[d+25+9:d+25+12] = bytes([4,2,8])
    struct.pack_into('<i', base, d+25+13, 4096)
    base.extend(bytes(4096) + struct.pack('<i',4))
    struct.pack_into('<H', base, d-2*SLOTS+2, 2)
    records, trans, stats = bitmap_headers(base)
    assert stats['directory invalid span'] == stats['directory invalid offset'] == 0
    assert records == [(64,64,False),(64,64,False),(4,2,True)]
    assert candidate_stats({0,1}, records, trans, False)['64x64'] == 2
    assert candidate_stats({0,1}, records, trans, True)['other dimensions'] == 1
    assert candidate_stats({3}, records, trans, False)['bad input'] == 1
    struct.pack_into('<H', base, d-2*SLOTS+2, 1800)
    _, trans, _ = bitmap_headers(base)
    assert candidate_stats({1}, records, trans, True)['bad target'] == 1
    for length in (-1, 3, 5):
        struct.pack_into('<i', base, p+4096, length)
        assert bitmap_headers(base)[2]['directory invalid span'] == 1
    struct.pack_into('<i', base, p+4096, 4)
    for offset in (-1, 4101):
        struct.pack_into('<i', base, d+25+13, offset)
        assert bitmap_headers(base)[2]['directory invalid offset'] == 1
    # One compiled segment with six external faces; signed UVs and unsigned L.
    payload = bytearray(struct.pack('<BHH', 0, 1, 1)+bytes(12))
    payload += bytes(1+16+2+1)
    raw = struct.pack('<hhH', -32, 4096, 65535)*4
    for _ in range(6):
        payload += struct.pack('<HH', 0x8000, 0x4000) + raw
    rdl = b'LVLP'+struct.pack('<III', 1, 20, 20+len(payload))+bytes(4)+payload
    stats, (lo, hi) = level_stats(rdl, 1)
    assert (lo, hi) == (-32, 4096) and stats['overlay texture zero'] == 6
    assert stats['negative UV components'] == stats['UV components above 1'] == 24
    # Preserve previous caller output when optional UVL inventory is omitted.
    assert mine_sides(rdl) == [(65535, 255, 0, 0x4000)]*6
    print('PASS: 65536 signed-coordinate cases, four 4096-coordinate rotations, '
          'six dimension/translation cases, eleven directory/candidate assertions, '
          'compiled-face and corner checks')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archive', type=Path)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if args.archive:
        before = digest(args.archive.read_bytes())
        matches, hogs = set(), {}
        pig = None
        for name, data in archive_entries(args.archive, lambda n:
                n.lower().endswith('.pig') or PurePosixPath(n.replace('\\','/')).name.lower() == 'descent.hog'):
            p = PurePosixPath(name.replace('\\','/').casefold())
            if p.suffix == '.pig' and digest(data) == REFERENCE:
                matches.add(str(p.parent))
                pig = data
            elif p.name == 'descent.hog':
                hogs[str(p.parent)] = data
        if pig is None:
            raise ValueError('matching PIG missing')
        selected = {digest(hogs[root]): hogs[root] for root in matches if root in hogs}
        print(f'Matching PIG roots: {len(matches)}; with paired HOG: {sum(r in hogs for r in matches)}')
        report(pig, list(selected.values()))
        if digest(args.archive.read_bytes()) != before:
            raise ValueError('archive changed')
        print('Archive SHA-256 unchanged')
    elif not args.self_test:
        parser.error('provide --archive or --self-test')


if __name__ == '__main__':
    main()
