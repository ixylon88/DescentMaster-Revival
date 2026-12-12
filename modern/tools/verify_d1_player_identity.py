#!/usr/bin/env python3
"""Private in-level D1 v7 player consistency checks; never activate a save."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
import struct
import tempfile

from verify_d1_archive_positions import key, resolve, run, scan, sha

BASE = 0x13bd
COUNT = 0x143f
OBJECTS = COUNT + 4
WIDTH = 264


def player(data):
    if (len(data) < OBJECTS or data[:8] != b'DGSS\x07\0\0\0' or
            struct.unpack_from('<I', data, 0x13a4)[0] != 0):
        raise ValueError('not an in-level v7 prefix')
    current, = struct.unpack_from('<i', data, 0x13b1)
    level, = struct.unpack_from('<b', data, BASE+41)
    idx, = struct.unpack_from('<I', data, BASE+16)
    count, = struct.unpack_from('<I', data, COUNT)
    if not 1 <= count <= 350 or idx >= count or OBJECTS+WIDTH*count > len(data):
        raise ValueError('invalid object table or player index')
    off = OBJECTS+WIDTH*idx
    if level != current or data[off+4] not in (4, 12) or data[off+5] != 0:
        raise ValueError('player consistency rule not satisfied')
    return idx, count, off, current, data[BASE+15], tuple(data[off+i] for i in (4, 5, 10, 11, 12)), 0 in data[BASE:BASE+9]


def inventory(cases):
    counts = Counter()
    for _, data in cases:
        idx, _, _, current, connected, kinds, terminated = player(data)
        counts[idx, connected, kinds, terminated] += 1
    print('Player index, connection byte, object type/id/control/movement/render, callsign terminated:')
    for group, n in sorted(counts.items()):
        print(group, n)
    print('Consistent in-level v7 occurrences:', len(cases))


def verify(exe, assets, cases, fallback):
    totals = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        s, p, l = (Path(tmp)/n for n in ('save.sg0', 'assets.pig', 'level.bin'))
        for root, data in cases:
            _, count, off, _, _, _, _ = player(data)
            pig, level, entry, _, _ = resolve(assets, root, fallback, data)
            p.write_bytes(pig); l.write_bytes(level); s.write_bytes(data)
            baseline = run(exe, s, p, l, entry, True)
            if baseline[:3] != (0, 'end of file', len(data)) or s.read_bytes() != data:
                raise ValueError('original rejected or modified')
            totals['originals'] += 1
            trials = (
                (BASE+41, '<B', data[BASE+41]^1, 'player level', COUNT),
                (0x13b1, '<I', struct.unpack_from('<I', data, 0x13b1)[0]^0x10000, 'player level', COUNT),
                (off+5, '<B', 1, 'player object id', off+WIDTH),
                (off+5, '<B', 255, 'player object id', off+WIDTH),
                (BASE+16, '<I', count, 'objects', OBJECTS),
            )
            for at, fmt, value, section, end in trials:
                changed = bytearray(data)
                struct.pack_into(fmt, changed, at, value)
                width = struct.calcsize(fmt)
                if changed == data or changed[:at] != data[:at] or changed[at+width:] != data[at+width:]:
                    raise ValueError('bad single-field mutation')
                s.write_bytes(changed)
                actual = run(exe, s, p, l, entry, True)
                if actual != (7, section, end, (0,)*16) or s.read_bytes() != changed:
                    raise ValueError(f'wrong player reference result: {actual}')
                totals[section+' rejected'] += 1
            changed = bytearray(data)
            changed[BASE+15] = 3
            s.write_bytes(changed)
            if run(exe, s, p, l, entry, True) != baseline or s.read_bytes() != changed:
                raise ValueError('connection byte unexpectedly restricted')
            totals['connection byte copies accepted'] += 1
            if p.read_bytes() != pig or l.read_bytes() != level:
                raise ValueError('resource working copy changed')
    print('Player trials:', dict(totals))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archive', required=True, type=Path)
    parser.add_argument('--special', type=Path)
    parser.add_argument('--root', action='append', default=[])
    parser.add_argument('--fallback')
    parser.add_argument('--special-root')
    parser.add_argument('--executable', type=Path)
    args = parser.parse_args()
    if args.executable and (not args.root or (args.special and not args.special_root)):
        parser.error('executable requires explicitly matched roots')
    paths = [args.archive] + ([args.special] if args.special else [])
    hashes = {p: sha(p.read_bytes()) for p in paths}
    roots = args.root + [r for r in (args.fallback, args.special_root) if r]
    assets, saves, _ = scan(args.archive, roots)
    chosen = {key(r): r for r in args.root}
    cases = [(chosen.get(key(str(PurePosixPath(n).parent)), ''), d) for n,d in saves
             if not args.root or key(str(PurePosixPath(n).parent)) in chosen]
    if args.special:
        _, special, _ = scan(args.special, [])
        cases.extend((args.special_root, d) for _,d in special)
    if not cases:
        raise ValueError('no v7 saves')
    inventory(cases)
    if args.executable:
        verify(args.executable.resolve(), assets, cases, args.fallback)
    if any(sha(p.read_bytes()) != h for p,h in hashes.items()):
        raise ValueError('original archive changed')
    print('Original SHA-256 unchanged:', *hashes.values())


if __name__ == '__main__':
    main()
