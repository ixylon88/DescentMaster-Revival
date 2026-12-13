#!/usr/bin/env python3
"""Inventory resource-defined bosses and test active death-time expressions."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
import struct
import tempfile

from verify_d1_archive_positions import key, resolve, run, scan, sha, hog_entry
from verify_d1_reactor_state import locate

U = 65536
MIN = -(1 << 31)
MAX = (1 << 31)-1


def boss_flags(pig):
    count, = struct.unpack_from('<I', pig, 38440)
    if count > 30 or len(pig) < 38444+30*486:
        raise ValueError('unsupported PIG robot table')
    return tuple(pig[38444+486*i+298] for i in range(count))


def inventory(data, pig, segments):
    count, objects, _, _, _, _, boss = locate(data, segments)
    flags = boss_flags(pig)
    active = []
    for i in range(count):
        pos = objects+264*i
        if data[pos+4] == 255 or data[pos+10] != 1:
            continue
        robot_id = data[pos+5]
        if robot_id >= len(flags) or flags[robot_id] > 2:
            raise ValueError('unsupported active AI robot boss flag')
        if flags[robot_id]:
            active.append((i, flags[robot_id]))
    return flags, active, boss


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive', type=Path, required=True)
    p.add_argument('--special', type=Path)
    p.add_argument('--root', action='append', required=True)
    p.add_argument('--special-root')
    p.add_argument('--fallback')
    p.add_argument('--executable', type=Path)
    args = p.parse_args()
    if args.special and not args.special_root:
        p.error('--special requires --special-root')
    paths = [args.archive] + ([args.special] if args.special else [])
    hashes = {path: sha(path.read_bytes()) for path in paths}
    roots = args.root + [r for r in (args.fallback, args.special_root) if r]
    assets, saves, _ = scan(args.archive, roots)
    chosen = {key(r): r for r in args.root}
    cases = [(chosen[key(str(PurePosixPath(n).parent))], d) for n,d in saves
             if key(str(PurePosixPath(n).parent)) in chosen]
    if args.special:
        _, saves, _ = scan(args.special, [])
        cases.extend((args.special_root, d) for _,d in saves)
    if not cases:
        raise ValueError('no selected saves')
    totals, tables, observed = Counter(), Counter(), Counter()
    with tempfile.TemporaryDirectory() as tmp:
        s, p, l = (Path(tmp)/n for n in ('save.sg0','assets.pig','level.bin'))
        for root, data in cases:
            pig, level, entry, _, _ = resolve(assets, root, args.fallback, data)
            rdl = hog_entry(level, entry) if entry else level
            mine, = struct.unpack_from('<I', rdl, 8)
            segments, = struct.unpack_from('<H', rdl, mine+3)
            flags, active, boss = inventory(data, pig, segments)
            tables[tuple((i, v) for i,v in enumerate(flags) if v)] += 1
            observed[tuple(v for _,v in active)] += 1
            dying, = struct.unpack_from('<i', data, boss+36)
            totals['originals'] += 1
            totals['active boss saves'] += bool(active)
            totals['active dying boss saves'] += bool(active and dying)
            if not args.executable:
                continue
            p.write_bytes(pig); l.write_bytes(level); s.write_bytes(data)
            baseline = run(args.executable.resolve(), s, p, l, entry, True)
            if baseline[:3] != (0, 'end of file', len(data)):
                raise ValueError('original rejected')
            for now, start, death, risk in ((0, MAX, 0, False), (0, MAX, 1, True),
                    (MAX, MIN, 1, True), (0, MAX-6*U, 1, False),
                    (10*U, 9*U, 1, False)):
                changed = bytearray(data)
                # The location diagnostic is independent of player effect timing.
                struct.pack_into('<i', changed, 0x13b9, now)
                struct.pack_into('<ii', changed, boss+32, start, death)
                s.write_bytes(changed)
                result = run(args.executable.resolve(), s, p, l, entry, True)
                expected = (7, 'boss death arithmetic', boss+52, (0,)*16) if active and risk else baseline
                if result != expected or s.read_bytes() != changed:
                    raise ValueError(f'boss diagnostic differs: {result}')
                totals['death risk rejected' if active and risk else 'death mutation accepted'] += 1
            if (p.read_bytes(), l.read_bytes()) != (pig, level):
                raise ValueError('resource working copy changed')
    if any(sha(path.read_bytes()) != digest for path,digest in hashes.items()):
        raise ValueError('original archive changed')
    print('Boss tables (robot id, flag):', dict(tables))
    print('Active boss flags by save:', dict(observed))
    print('Totals:', dict(totals))
    print('Original archive hashes unchanged:', *hashes.values())


if __name__ == '__main__':
    main()
