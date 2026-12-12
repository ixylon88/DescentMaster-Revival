#!/usr/bin/env python3
"""Read-only saved center diagnostics; explicit independently matched levels."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import zipfile

from audit_d1_assets import entries
from inspect_d1_layout import AI_BYTES, MAP_BYTES, FOOTER_BYTES, FIXED_END, Cursor, probe
from inspect_d1_normals import FACE, UNIT, hog_levels
from inspect_d1_side_textures import mine_sides, take, u16, u32
from verify_d1_points import load, compare, side_planes, outside


class Inputs:
    def __init__(self):
        self.hashes = {}
        self.archives = {}

    def read(self, spec):
        parts = spec.split('::')
        path = Path(parts.pop(0))
        if path not in self.hashes:
            self.hashes[path] = hashlib.sha256(path.read_bytes()).digest()
        if path.suffix.lower() in ('.7z', '.zip'):
            if not parts:
                raise ValueError('archive member required')
            if path not in self.archives:
                if path.suffix.lower() == '.zip':
                    with zipfile.ZipFile(path) as z:
                        self.archives[path] = [(n, z.read(n)) for n in z.namelist() if not n.endswith('/')]
                else:
                    self.archives[path] = list(entries(path))
            name = parts.pop(0)
            matches = [data for n, data in self.archives[path] if n == name]
            if len(matches) != 1:
                raise ValueError('expected one exact archive member')
            data = matches[0]
        else:
            name, data = path.name, path.read_bytes()
        if name.lower().endswith('.hog'):
            if not parts:
                raise ValueError('HOG RDL entry required')
            name = parts.pop(0)
            matches = [d for n, d in hog_levels(data) if n.lower() == name.lower()]
            if len(matches) != 1:
                raise ValueError('expected one RDL entry')
            data = matches[0]
        if parts:
            raise ValueError('unexpected extra member specifier')
        return data

    def unchanged(self):
        return all(hashlib.sha256(p.read_bytes()).digest() == h for p, h in self.hashes.items())


def records(save, segments):
    if probe(save, segments) != [segments]:
        raise ValueError('not an exact in-level DGSS v7 layout')
    cur = Cursor(save, FIXED_END)
    count, start = cur.counted(350, 264)
    active = set()
    for i in range(count):
        record = take(save, start + i*264, 264)
        if record[4] == 255:
            continue
        seg, = struct.unpack_from('<h', record, 14)
        if not 0 <= seg < segments:
            raise ValueError('live object segment out of range')
        yield 'object', i, record[4], seg, struct.unpack_from('<iii', record, 18), start + i*264 + 18
        if record[10] == 1:
            first, length = struct.unpack_from('<HH', record, 172)
            if first == 65535 or not length:
                continue
            if first + length > 2500:
                raise ValueError('active AI path out of range')
            active.update(range(first, first + length))
    pool = len(save) - FOOTER_BYTES - MAP_BYTES - AI_BYTES + 8 + 350*184
    for i in sorted(active):
        seg, x, y, z = struct.unpack_from('<iiii', save, pool + 16*i)
        if not 0 <= seg < segments:
            raise ValueError('active AI segment out of range')
        yield 'ai', i, None, seg, (x, y, z), pool + 16*i + 4


def inspect(lib, save, level):
    ids = []
    sides = mine_sides(level, segment_vertices=ids)
    mine = u32(level, 8)
    vertices = list(struct.iter_unpack('<iii', take(level, mine+5, 12*u16(level, mine+1))))
    geometries = []
    for seg, corners in enumerate(ids):
        if len(set(corners)) != 8 or any(i >= len(vertices) for i in corners):
            raise ValueError('invalid segment vertex indices')
        points = [vertices[i] for i in corners]
        children = [s[0] for s in sides[seg*6:seg*6+6]]
        if any(c < 65534 and (c >= len(ids) or c == seg) for c in children):
            raise ValueError('invalid child index')
        internal = sum(1 << i for i, c in enumerate(children) if c < 65534)
        planes = [side_planes([corners[i] for i in face], [points[i] for i in face],
                              bool(internal & (1 << side))) for side, face in enumerate(FACE)]
        geometries.append((corners, points, children, internal, planes))

    def mask(seg, point):
        corners, points, _, internal, planes = geometries[seg]
        expected = sum(1 << i for i, face in enumerate(planes) if outside(face, point))
        compare(lib.dms_d1_point_mask, corners, points, internal, point, expected)
        return expected

    stats = Counter()
    mutations = set()
    for kind, index, objtype, seg, point, offset in records(save, len(ids)):
        stats[kind] += 1
        m = mask(seg, point)
        if m:
            stats[kind + ' outside'] += 1
            accepted = [i for i in range(len(ids)) if i != seg and not mask(i, point)]
            nearby = any(i in geometries[seg][2] for i in accepted)
            category = 'neighbor' if nearby else 'other' if accepted else 'none'
            stats[kind + ' ' + category] += 1
            print(f'  {kind} index={index} type={objtype} segment={seg} mask={m:#04x} alternative={category}')
        if kind not in mutations:
            points = geometries[seg][1]
            p = (max(v[0] for v in points)+UNIT, point[1], point[2])
            damaged = bytearray(save)
            struct.pack_into('<iii', damaged, offset, *p)
            changed = [r for r in records(damaged, len(ids)) if r[:2] == (kind, index)]
            if (changed != [(kind, index, objtype, seg, p, offset)] or
                    damaged[:offset] != save[:offset] or damaged[offset+12:] != save[offset+12:] or
                    not mask(seg, changed[0][4])):
                raise ValueError('outside coordinate mutation failed')
            stats[kind + ' outside mutations'] += 1
            mutations.add(kind)
    return stats


def self_test():
    header = bytearray(FIXED_END)
    header[:8] = b'DGSS\x07\x00\x00\x00'
    live = bytearray(264)
    live[4], live[10] = 2, 1
    struct.pack_into('<iii', live, 18, 1, -2, 3)
    struct.pack_into('<HH', live, 172, 5, 2)
    stale = bytearray(live)
    stale[4] = 255
    struct.pack_into('<HH', stale, 172, 2499, 2)
    save = (header + struct.pack('<I', 2) + live + stale + bytes(12 + 36) +
            bytes(8 + 4 + 42 + 4 + 20 + AI_BYTES + MAP_BYTES + FOOTER_BYTES))
    pool = len(save) - FOOTER_BYTES - MAP_BYTES - AI_BYTES + 8 + 350*184
    struct.pack_into('<iiii', save, pool+5*16, 0, 4, 5, -6)
    struct.pack_into('<iiii', save, pool+6*16, 0, 7, 8, 9)
    struct.pack_into('<i', save, pool+4*16, -1)
    result = list(records(save, 1))
    assert [r[:5] for r in result] == [('object', 0, 2, 0, (1, -2, 3)),
                                       ('ai', 5, None, 0, (4, 5, -6)),
                                       ('ai', 6, None, 0, (7, 8, 9))]
    assert [r[5] for r in result] == [FIXED_END+4+18, pool+5*16+4, pool+6*16+4]
    for damaged in (save[:-1], save+bytes(1)):
        try:
            list(records(damaged, 1))
        except ValueError:
            pass
        else:
            raise AssertionError('bad length accepted')
    for offset, fmt, value in [(FIXED_END+4+14, '<h', -1),
                               (FIXED_END+4+172, '<H', 2499),
                               (pool+5*16, '<i', -1)]:
        damaged = bytearray(save)
        struct.pack_into(fmt, damaged, offset, value)
        try:
            list(records(damaged, 1))
        except ValueError:
            pass
        else:
            raise AssertionError('bad active reference accepted')
    print('7 synthetic record checks passed')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--pair', nargs=2, action='append', default=[], metavar=('SAVE', 'RDL'))
    args = p.parse_args()
    if args.self_test:
        self_test()
    if not args.pair and not args.self_test:
        p.error('provide --pair or --self-test')
    lib, inputs, total = load(args.library), Inputs(), Counter()
    for i, (save, level) in enumerate(args.pair, 1):
        stats = inspect(lib, inputs.read(save), inputs.read(level))
        print(f'pair {i}: {dict(stats)}', flush=True)
        total.update(stats)
    if not inputs.unchanged():
        raise ValueError('reference input changed')
    print(f'{len(args.pair)} pairs: {dict(total)}; input hashes unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
