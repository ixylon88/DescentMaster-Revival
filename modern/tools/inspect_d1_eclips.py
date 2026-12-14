#!/usr/bin/env python3
"""Read-only inventory of the DOS Registered reference PIG effect table."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import archive_entries

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
EFFECT_COUNT = 28652
EFFECT_START = EFFECT_COUNT + 4
EFFECT_SIZE = 130


def inspect(data):
    if len(data) < EFFECT_START + 60 * EFFECT_SIZE:
        raise ValueError('truncated effects table')
    limit, textures = struct.unpack_from('<II', data)
    count, = struct.unpack_from('<I', data, EFFECT_COUNT)
    if not (EFFECT_START + 60 * EFFECT_SIZE <= limit <= len(data) - 8
            and textures <= 800 and count <= 60):
        raise ValueError('invalid table bounds')
    bitmap_count, = struct.unpack_from('<I', data, limit)
    if bitmap_count >= 1800:
        raise ValueError('invalid bitmap count')
    result, findings = Counter(), []
    for i in range(count):
        offset = EFFECT_START + i * EFFECT_SIZE
        n, duration = struct.unpack_from('<ii', data, offset + 4)
        _timer, frame, wall, obj, flags, critical, destroyed, vclip, effect, _size, sound, _seg, _side = struct.unpack_from('<iihh9i', data, offset + 82)
        result['declared effects'] += 1
        def check(condition, label):
            if not condition:
                findings.append((i, label))
        if wall == obj == -1:
            result['no destination'] += 1
        else:
            result['destination effects'] += 1
            result['wall destinations'] += wall != -1
            result['object destinations'] += obj != -1
            check(wall == -1 or 0 <= wall < 800, 'wall capacity')
            check(obj == -1 or 0 <= obj < 210, 'object capacity')
            check(1 <= n <= 30, 'frame count')
            check(0 <= frame < min(n, 30), 'initial frame')
            check(duration > 0, 'frame duration')
            if 1 <= n <= 30:
                frames = struct.unpack_from(f'<{n}H', data, offset + 18)
                result['destination frame references'] += n
                check(all(b <= bitmap_count for b in frames), 'bitmap count')
        result['critical flags'] += bool(flags & 1)
        result['one-shot flags'] += bool(flags & 2)
        result['stopped flags'] += bool(flags & 4)
        result['critical links'] += critical != -1
        result['raw destruction bitmap links'] += destroyed != -1
        result['raw destruction vclip links'] += vclip != -1
        result['raw destruction eclip links'] += effect != -1
        result['sound links'] += sound != -1
        if critical != -1:
            check(0 <= critical < count, 'critical declared target')
        if effect != -1:
            check(0 <= effect < count, 'destruction declared target')
        # Timer, seg and side are raw PIG values, not saved level state.
    for i in range(textures):
        target, = struct.unpack_from('<i', data, 1608 + 26*i + 22)
        if target != -1:
            result['texture effect links'] += 1
            if not 0 <= target < count:
                findings.append((i, 'texture declared target'))
    return result, findings


def self_test():
    end = EFFECT_START + 60 * EFFECT_SIZE
    data = bytearray(end + 8)
    struct.pack_into('<II', data, 0, end, 2)
    struct.pack_into('<I', data, end, 2)
    struct.pack_into('<I', data, EFFECT_COUNT, 1)
    struct.pack_into('<i', data, 1608 + 22, -1)
    struct.pack_into('<i', data, 1608 + 26 + 22, 0)
    struct.pack_into('<ii', data, EFFECT_START + 4, 2, 100)
    struct.pack_into('<2H', data, EFFECT_START + 18, 1, 2)
    struct.pack_into('<iihh9i', data, EFFECT_START + 82,
                     0, 0, 0, -1, 0, -1, -1, -1, -1, 0, -1, -1, -1)
    stats, findings = inspect(data)
    assert not findings and stats['destination frame references'] == 2
    assert stats['texture effect links'] == 1
    cases = [(4, 31, 'frame count'), (8, 0, 'frame duration'),
             (86, 30, 'initial frame'), (98, 1, 'critical declared target'),
             (110, 1, 'destruction declared target')]
    for offset, value, label in cases:
        changed = bytearray(data)
        struct.pack_into('<i', changed, EFFECT_START + offset, value)
        assert (0, label) in inspect(changed)[1]
    changed = bytearray(data)
    struct.pack_into('<H', changed, EFFECT_START + 18, 3)
    assert (0, 'bitmap count') in inspect(changed)[1]
    changed = bytearray(data)
    struct.pack_into('<i', changed, 1608 + 26 + 22, 1)
    assert (1, 'texture declared target') in inspect(changed)[1]
    changed = bytearray(data)
    struct.pack_into('<h', changed, EFFECT_START + 90, 800)
    assert (0, 'wall capacity') in inspect(changed)[1]
    changed = bytearray(data)
    struct.pack_into('<h', changed, EFFECT_START + 92, 210)
    assert (0, 'object capacity') in inspect(changed)[1]
    changed = bytearray(data)
    struct.pack_into('<hh', changed, EFFECT_START + 90, -1, -1)
    struct.pack_into('<ii', changed, EFFECT_START + 4, -1, 0)
    assert not inspect(changed)[1]
    try:
        inspect(data[:100])
    except ValueError:
        pass
    else:
        raise AssertionError('truncation accepted')
    print('PASS: 12 synthetic cases')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('input', nargs='?', type=Path)
    p.add_argument('--archive', action='store_true')
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if not args.input:
        if not args.self_test:
            p.error('provide reference PIG or --self-test')
        return 0
    before = hashlib.sha256(args.input.read_bytes()).hexdigest()
    source = (archive_entries(args.input, lambda n: n.lower().endswith('.pig'))
              if args.archive else [(None, args.input.read_bytes())])
    seen = matches = 0
    for _, data in source:
        seen += 1
        if hashlib.sha256(data).hexdigest() != REFERENCE:
            continue
        matches += 1
        if matches == 1:
            stats, findings = inspect(data)
            for key, value in sorted(stats.items()):
                print(f'{key}: {value}')
            print(f'findings: {len(findings)}')
            for i, label in findings:
                print(f'  {i}: {label}')
    print(f'PIG occurrences: {seen}; matching reference: {matches}')
    if hashlib.sha256(args.input.read_bytes()).hexdigest() != before:
        raise ValueError('input changed')
    print('Input SHA-256 unchanged')
    if not matches:
        raise ValueError('no matching reference PIG')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
