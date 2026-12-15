#!/usr/bin/env python3
"""Read-only inventory of D1 effect sound references and PIG sound headers.

Models the translation retained in commented DIGI.C, not a retail driver.
Only the known Registered reference fingerprint is interpreted by the CLI.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
SOUNDS, ALT, SLOTS = 22408, 22658, 250
VCLIPS, VSTRIDE = 22912, 82
EFFECTS, ESTRIDE = 28656, 130


def translate(logical, sounds, alt, count, low_memory):
    """Classify one call; not a policy for rejecting original files."""
    if logical == -1:
        return 'caller sentinel', None
    if logical < 0:
        return 'other negative (translation skips)', None
    if logical >= SLOTS:
        return 'logical index outside table', None
    if low_memory:
        logical = alt[logical]
        if logical == 255:
            return 'low-memory omitted', None
        if logical >= SLOTS:
            return 'alternate index outside table', None
    physical = sounds[logical]
    if physical >= count:
        return 'mapped index outside directory', None
    return 'mapped', physical


def inspect(data):
    if len(data) < EFFECTS + 60*ESTRIDE:
        raise ValueError('truncated metadata')
    directory, textures = struct.unpack_from('<II', data)
    effects, = struct.unpack_from('<I', data, EFFECTS-4)
    if not (EFFECTS + 60*ESTRIDE <= directory <= len(data)-8
            and textures <= 800 and effects <= 60):
        raise ValueError('invalid metadata bounds')
    bitmaps, count = struct.unpack_from('<II', data, directory)
    base = directory + 8 + 17*bitmaps + 20*count
    if bitmaps >= 1800 or count > SLOTS or base > len(data):
        raise ValueError('invalid directory bounds')
    sounds, alt = data[SOUNDS:SOUNDS+SLOTS], data[ALT:ALT+SLOTS]
    stats, findings = Counter(), []
    stats['registered sound records'] = count
    stats['normal table unregistered values'] = sum(s >= count for s in sounds)
    stats['normal table 255 values'] = sounds.count(255)
    stats['low-memory omitted logical slots'] = alt.count(255)
    stats['low-memory invalid alternate indices'] = sum(SLOTS <= a < 255 for a in alt)
    for i, a in enumerate(alt):
        if SLOTS <= a < 255:
            findings.append(('low-memory loading scan', i, 'alternate index outside table'))
    needed = {sounds[a] for a in alt if a < SLOTS and sounds[a] < count}
    stats['low-memory needed physical sounds'] = len(needed)
    stats['directory payload bytes'] = 0
    stats['low-memory selected payload bytes'] = 0
    for i in range(count):
        length, data_length, offset = struct.unpack_from('<iii', data, directory+8+17*bitmaps+20*i+8)
        # Original DOS PIG loader uses signed length and relative offset;
        # data_length is stored, but not used by that read loop.
        if length < 0 or offset < 0 or offset > len(data)-base or length > len(data)-base-offset:
            findings.append(('sound directory', i, 'payload outside file'))
            continue
        stats['directory payload bytes'] += length
        stats['low-memory selected payload bytes'] += length if i in needed else 0
        stats['zero length sound records'] += length == 0
        stats['different data_length records'] += length != data_length
    linked = set()
    for t in range(textures):  # Include texture 0 with nonzero orientation bits, as in #132.
        e, = struct.unpack_from('<i', data, 1608+26*t+22)
        if e == -1:
            continue
        if not 0 <= e < effects:
            findings.append(('texture', t, 'Eclip index outside declared table'))
            continue
        linked.add(e)
        stats['texture-to-Eclip links'] += 1
    ambient = set()
    explosions = set()
    stops = set()
    hit_sources = set()
    for e in range(effects):
        o = EFFECTS+e*ESTRIDE
        sound, = struct.unpack_from('<i', data, o+118)
        if sound != -1:
            stats['raw Eclip sound links'] += 1
            if e not in linked:
                stats['unlinked Eclip sound fields'] += 1
        if e not in linked:
            continue
        ambient.add((e, sound))
        final, v = struct.unpack_from('<ii', data, o+102)
        if final == -1:
            continue
        hit_sources.add(e)
        stops.add((e, sound))
        if not 0 <= v < 70:
            findings.append(('hit source', e, 'Vclip index outside physical table'))
            continue
        explosions.add((v, struct.unpack_from('<h', data, VCLIPS+v*VSTRIDE+16)[0]))
    stats['potential ambient source clips'] = len(ambient)
    stats['potential destruction source clips'] = len(hit_sources)
    stats['distinct explosion Vclips'] = len(explosions)
    for consumer, rows in (('ambient', ambient), ('stop', stops), ('explosion', explosions)):
        stats[f'{consumer} sound links'] = sum(s != -1 for _, s in rows)
        for mode in ('normal', 'low-memory'):
            physical_ids = set()
            for index, logical in sorted(rows):
                status, physical = translate(logical, sounds, alt, count, mode == 'low-memory')
                stats[f'{consumer} {mode}: {status}'] += 1
                if physical is not None:
                    physical_ids.add(physical)
                elif status not in ('caller sentinel', 'low-memory omitted'):
                    findings.append((f'{consumer} {mode}', index, status))
            stats[f'{consumer} {mode}: distinct sound records'] = len(physical_ids)
    return stats, findings


def self_test():
    sounds = bytearray([255]*SLOTS)
    alt = bytearray([255]*SLOTS)
    sounds[0], sounds[1], sounds[249] = 0, 1, 2
    alt[0], alt[1], alt[2], alt[249] = 249, 255, 250, 1
    cases = [(-1, False, 'caller sentinel', None),
             (-2, False, 'other negative (translation skips)', None),
             (0, False, 'mapped', 0), (249, False, 'mapped', 2),
             (250, False, 'logical index outside table', None),
             (0, True, 'mapped', 2), (1, True, 'low-memory omitted', None),
             (2, True, 'alternate index outside table', None),
             (249, True, 'mapped', 1),
             (2, False, 'mapped index outside directory', None),
             (3, True, 'low-memory omitted', None)]
    for logical, low, status, physical in cases:
        assert translate(logical, sounds, alt, 3, low) == (status, physical)
    end = EFFECTS+60*ESTRIDE
    base = end+8+17+3*20
    data = bytearray(base+3)
    struct.pack_into('<II', data, 0, end, 3)
    struct.pack_into('<II', data, end, 1, 3)
    struct.pack_into('<I', data, EFFECTS-4, 2)
    data[SOUNDS:SOUNDS+SLOTS] = sounds
    alt[2] = 255
    data[ALT:ALT+SLOTS] = alt
    for i in range(3):
        struct.pack_into('<iii', data, end+8+17+20*i+8, 1, 1, i)
    for t, e in enumerate((0, 0, -1)):
        struct.pack_into('<i', data, 1608+26*t+22, e)
    struct.pack_into('<ii', data, EFFECTS+102, 1, 0)
    struct.pack_into('<i', data, EFFECTS+118, 0)
    struct.pack_into('<i', data, EFFECTS+ESTRIDE+118, 999)  # Unlinked field.
    struct.pack_into('<h', data, VCLIPS+16, 1)
    stats, findings = inspect(data)
    assert not findings and stats['potential ambient source clips'] == 1
    assert stats['texture-to-Eclip links'] == 2 and stats['unlinked Eclip sound fields'] == 1
    assert stats['explosion low-memory: low-memory omitted'] == 1
    assert stats['low-memory selected payload bytes'] == 2
    assert stats['stop normal: mapped'] == 1
    mutations = [(EFFECTS+118, '<i', 250, 'logical index outside table'),
                 (VCLIPS+16, '<h', -2, 'other negative (translation skips)'),
                 (VCLIPS+16, '<h', 2, 'mapped index outside directory'),
                 (ALT+0, '<B', 254, 'alternate index outside table'),
                 (ALT+7, '<B', 250, 'alternate index outside table'),
                 (end+8+17+8, '<i', -1, 'payload outside file'),
                 (end+8+17+16, '<i', -1, 'payload outside file'),
                 (end+8+17+16, '<i', 3, 'payload outside file'),
                 (end+8+17+8, '<i', 4, 'payload outside file'),
                 (1608+22, '<i', 2, 'Eclip index outside declared table'),
                 (EFFECTS+106, '<i', 70, 'Vclip index outside physical table')]
    for offset, fmt, value, label in mutations:
        copy = bytearray(data)
        struct.pack_into(fmt, copy, offset, value)
        assert any(item[-1] == label for item in inspect(copy)[1]), label
    copy = bytearray(data)
    struct.pack_into('<i', copy, end+8+17+12, 99)
    stats, findings = inspect(copy)
    assert not findings and stats['different data_length records'] == 1
    copy = bytearray(data)
    struct.pack_into('<i', copy, EFFECTS+102, -1)
    assert inspect(copy)[0]['distinct explosion Vclips'] == 0
    copy = bytearray(data)
    struct.pack_into('<i', copy, 1608+26+22, -1)
    assert inspect(copy)[0]['potential ambient source clips'] == 1
    for copy in (data[:100], data[:base-1]):
        try:
            inspect(copy)
        except ValueError:
            pass
        else:
            raise AssertionError('truncation accepted')
    print(f'PASS: {len(cases)} translation cases, {len(mutations)} mutations, 6 inventory/boundary cases')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('pig', nargs='?', type=Path)
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if args.pig:
        data = args.pig.read_bytes()
        if hashlib.sha256(data).hexdigest() != REFERENCE:
            raise ValueError('not the known Registered reference PIG')
        stats, findings = inspect(data)
        for key, value in sorted(stats.items()):
            print(f'{key}: {value}')
        print(f'findings: {len(findings)}')
        for item in findings:
            print(item)
        if hashlib.sha256(args.pig.read_bytes()).hexdigest() != REFERENCE:
            raise ValueError('input changed')
        print('Input SHA-256 unchanged')
    elif not args.self_test:
        parser.error('provide reference PIG or --self-test')


if __name__ == '__main__':
    main()
