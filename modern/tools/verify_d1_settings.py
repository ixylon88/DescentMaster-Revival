#!/usr/bin/env python3
"""Inventory and test D1 v7 settings in isolated private working copies."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
import struct
import tempfile

from verify_d1_archive_positions import key, resolve, run, scan, sha

SETTINGS = 0x1431
FIELDS = (('primary', 0, '<B', (5, 255), 'selected primary weapon'),
          ('secondary', 1, '<B', (5, 255), 'selected secondary weapon'),
          ('difficulty', 2, '<I', (5, 65536, 0xffffffff), 'difficulty'))


def values(data):
    if (len(data) < SETTINGS+14 or data[:8] != b'DGSS\x07\0\0\0' or
            struct.unpack_from('<I', data, 0x13a4)[0] != 0):
        raise ValueError('not a supported in-level v7 prefix')
    return struct.unpack_from('<BBIII', data, SETTINGS)


def inventory(cases):
    counts = [Counter() for _ in range(5)]
    for _, data in cases:
        for count, value in zip(counts, values(data)):
            count[value] += 1
    for label, count in zip(('primary', 'secondary', 'difficulty', 'cheats', 'turbo'), counts):
        print(label, dict(sorted(count.items())))
    print('In-level v7 occurrences:', len(cases))
    if any(any(v >= 5 for v in count) for count in counts[:3]):
        raise ValueError('original settings index outside modeled range')


def verify(exe, assets, cases, fallback):
    totals = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        s, p, l = (Path(tmp)/n for n in ('save.sg0', 'assets.pig', 'level.bin'))
        for root, data in cases:
            pig, level, entry, _, _ = resolve(assets, root, fallback, data)
            p.write_bytes(pig); l.write_bytes(level); s.write_bytes(data)
            baseline = run(exe, s, p, l, entry, True)
            if baseline[:3] != (0, 'end of file', len(data)):
                raise ValueError('original rejected')
            totals['originals'] += 1
            for boundary in (0, 4):
                changed = bytearray(data)
                struct.pack_into('<BBI', changed, SETTINGS, boundary, boundary, boundary)
                s.write_bytes(changed)
                if run(exe, s, p, l, entry, True) != baseline or s.read_bytes() != changed:
                    raise ValueError('valid boundary settings rejected or modified')
                totals['valid boundary copies'] += 1
            for label, offset, fmt, invalid, section in FIELDS:
                for value in invalid:
                    changed = bytearray(data)
                    at = SETTINGS + offset
                    struct.pack_into(fmt, changed, at, value)
                    assert changed[:at] == data[:at] and changed[at+struct.calcsize(fmt):] == data[at+struct.calcsize(fmt):]
                    s.write_bytes(changed)
                    if run(exe, s, p, l, entry, True) != (12, section, 0x143f, (0,)*16):
                        raise ValueError('bad settings not rejected in expected section: '+label)
                    if s.read_bytes() != changed:
                        raise ValueError('negative working copy modified')
                    totals[label+' rejected'] += 1
            if p.read_bytes() != pig or l.read_bytes() != level:
                raise ValueError('resource working copy changed')
    print('Settings trials:', dict(totals))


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
