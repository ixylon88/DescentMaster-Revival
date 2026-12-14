#!/usr/bin/env python3
"""Inventory D1 destruction consumers in the fingerprint-matched reference PIG."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import archive_entries

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
START, STRIDE = 28656, 130


def inspect(data):
    end, textures = struct.unpack_from('<II', data)
    count, = struct.unpack_from('<I', data, START-4)
    if not (0 <= textures <= 800 and count <= 60 and
            START + 60*STRIDE <= end <= len(data)-8):
        raise ValueError('invalid metadata bounds')
    bitmap_count, = struct.unpack_from('<I', data, end)
    if bitmap_count >= 1800:
        raise ValueError('invalid bitmap count')
    stats, findings = Counter(), []
    rows = [data[START+i*STRIDE:START+(i+1)*STRIDE] for i in range(count)]
    collision = set()
    for t in range(1, textures):
        e, = struct.unpack_from('<i', data, 1608+26*t+22)
        if e == -1:
            continue
        if not 0 <= e < count:
            findings.append(('texture', t, 'Eclip index'))
            continue
        db, = struct.unpack_from('<i', rows[e], 102)
        if db != -1:
            collision.add(e)
            stats['collision texture links'] += 1
    stats['collision source clips'] = len(collision)

    def check(ok, label):
        if not ok:
            findings.append((consumer, i, label))

    def texture(t, nonzero):
        valid = int(nonzero) <= t < textures
        check(valid, 'texture index')
        if valid:
            bitmap, = struct.unpack_from('<H', data, 8+2*t)
            check(bitmap <= bitmap_count, 'texture bitmap')

    def frames(b, required):
        n, = struct.unpack_from('<i', b, 4)
        check(n <= 30 and (not required or n > 0), 'frame count')
        if 0 < n <= 30:
            check(all(x <= bitmap_count for x in struct.unpack_from(f'<{n}H', b, 18)), 'frame bitmap')

    def vclip(v, runtime):
        check(0 <= v < 70, 'Vclip index')
        if 0 <= v < 70:
            b = data[22912+82*v:22912+82*(v+1)]
            frames(b, runtime)
            if runtime:
                check(struct.unpack_from('<i', b)[0] > 0, 'Vclip play time')

    for i, b in enumerate(rows):
        wall, = struct.unpack_from('<h', b, 90)
        db, v, e = struct.unpack_from('<iii', b, 102)
        if wall != -1:
            consumer = 'paging'
            stats['wall paging sources'] += 1
            if db >= 0:
                stats['paging texture links'] += 1
                texture(db, False)
            if v >= 0:
                stats['paging Vclip links'] += 1
                vclip(v, False)
            if e >= 0:
                stats['paging Eclip links'] += 1
                check(e < count, 'Eclip index')
                if e < count:
                    frames(rows[e], False)
        if i not in collision:
            continue
        consumer = 'collision'
        texture(db, True)
        vclip(v, True)
        if e == -1:
            stats['direct destruction sources'] += 1
        else:
            stats['one-shot destruction sources'] += 1
            check(0 <= e < count, 'Eclip index')
            if 0 <= e < count:
                target = rows[e]
                target_wall, = struct.unpack_from('<h', target, 90)
                texture(target_wall, True)
                frames(target, True)
                check(struct.unpack_from('<i', target, 8)[0] > 0, 'Eclip frame duration')
    return stats, findings


def self_test():
    end = START+60*STRIDE
    data = bytearray(end+8)
    struct.pack_into('<II', data, 0, end, 3)
    struct.pack_into('<I', data, end, 2)
    struct.pack_into('<I', data, START-4, 2)
    for t in range(3):
        struct.pack_into('<i', data, 1608+26*t+22, -1)
    struct.pack_into('<i', data, 1608+26+22, 0)
    for i in range(2):
        o = START+i*STRIDE
        struct.pack_into('<ii', data, o+4, 1, 1)
        struct.pack_into('<h', data, o+90, i+1)
        struct.pack_into('<iii', data, o+102, -1, -1, -1)
    struct.pack_into('<iii', data, START+102, 2, 0, 1)
    struct.pack_into('<ii', data, 22912, 1, 1)
    assert not inspect(data)[1]
    cases = [(START+102, 3, 'texture index'),
             (START+102, 0, 'texture index'),
             (START+106, -1, 'Vclip index'),
             (START+106, 70, 'Vclip index'),
             (START+110, -2, 'Eclip index'),
             (START+110, 2, 'Eclip index'),
             (START+STRIDE+4, 31, 'frame count'),
             (START+STRIDE+8, 0, 'Eclip frame duration'),
             (22912, 0, 'Vclip play time'),
             (22916, 0, 'frame count')]
    for offset, value, label in cases:
        copy = bytearray(data)
        struct.pack_into('<i', copy, offset, value)
        assert any(x[-1] == label for x in inspect(copy)[1]), label
    copy = bytearray(data)
    struct.pack_into('<H', copy, 12, 3)
    assert any(x[-1] == 'texture bitmap' for x in inspect(copy)[1])
    copy = bytearray(data)
    struct.pack_into('<i', copy, START+110, -1)
    assert not inspect(copy)[1] and inspect(copy)[0]['direct destruction sources'] == 1
    copy = bytearray(data)
    struct.pack_into('<i', copy, 1608+26+22, -1)
    struct.pack_into('<i', copy, START+106, -2)
    assert not inspect(copy)[1]  # Negative Vclip ignored by paging alone.
    print('PASS: 14 synthetic cases')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive', nargs='?', type=Path)
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                stats, findings = inspect(data)
                for k, v in sorted(stats.items()):
                    print(f'{k}: {v}')
                print(f'findings: {len(findings)}')
                for item in findings:
                    print(item)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest() != before:
            raise ValueError('missing reference or changed archive')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')
    elif not args.self_test:
        p.error('provide archive or --self-test')


if __name__ == '__main__':
    main()
