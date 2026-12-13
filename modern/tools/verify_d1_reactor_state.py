#!/usr/bin/env python3
"""Read-only D1 reactor/boss inventory and isolated reference mutations."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
import struct
import subprocess
import tempfile

from inspect_d1_layout import Cursor, FIXED_END, probe
from verify_d1_archive_positions import key, resolve, run, scan, sha, hog_entry


def locate(data, segments):
    if probe(data, segments) != [segments]:
        raise ValueError('not an exact in-level v7 layout')
    c = Cursor(data, FIXED_END)
    count, objects = c.counted(350, 264)
    c.counted(175, 24)
    c.counted(50, 16)
    c.counted(100, 54)
    c.take(36 * segments)
    timer = c.take(8)
    c.counted(20, 16)
    c.take(42)
    stations, station = c.counted(50, 40)
    reactor = c.take(20)
    boss = c.take(8 + 350*184 + 2500*16 + 8*16) + 8 + 350*184 + 2500*16 + 8*16
    c.take(52)
    return count, objects, timer, stations, station, reactor, boss


def inspect(data, segments):
    count, objects, timer, stations, station, reactor, boss = locate(data, segments)
    destroyed, seconds = struct.unpack_from('<ii', data, timer)
    hit, seen, next_fire, present, dead = struct.unpack_from('<5i', data, reactor)
    times = struct.unpack_from('<9i', data, boss)
    flags = struct.unpack_from('<4i', data, boss+36)
    types = [struct.unpack_from('<i', data, station+40*i)[0] for i in range(stations)]
    target = None if dead == -1 else data[objects+264*dead+4] if 0 <= dead < count else 'out of range'
    return (destroyed, seconds, present, target, types.count(3), flags, times), (count, objects, timer, reactor)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive', type=Path, required=True)
    p.add_argument('--special', type=Path)
    p.add_argument('--root', action='append', required=True)
    p.add_argument('--special-root')
    p.add_argument('--fallback')
    p.add_argument('--executable', type=Path)
    p.add_argument('--baseline-only', action='store_true', help='check originals with an earlier matching CLI, no mutations')
    args = p.parse_args()
    if args.baseline_only and not args.executable:
        p.error('--baseline-only requires --executable')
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
    totals, states, boss_flags, boss_intervals = Counter(), Counter(), Counter(), Counter()
    with tempfile.TemporaryDirectory() as tmp:
        s, p, l = (Path(tmp)/n for n in ('save.sg0', 'assets.pig', 'level.bin'))
        for root, data in cases:
            pig, level, entry, _, _ = resolve(assets, root, args.fallback, data)
            rdl = hog_entry(level, entry) if entry else level
            mine, = struct.unpack_from('<I', rdl, 8)
            segments, = struct.unpack_from('<H', rdl, mine+3)
            (destroyed, seconds, present, target, stations, flags, times), offsets = inspect(data, segments)
            states[destroyed, seconds, present, target, stations] += 1
            boss_flags[flags] += 1
            boss_intervals[tuple(times[i] for i in (3,4,5,7))] += 1
            totals['originals'] += 1
            if any(data[offsets[1]+264*i+4] == 255 for i in range(offsets[0])):
                totals['originals with unused slots'] += 1
            if not args.executable:
                continue
            p.write_bytes(pig); l.write_bytes(level); s.write_bytes(data)
            baseline = run(args.executable.resolve(), s, p, l, entry, True)
            if baseline[:3] != (0, 'end of file', len(data)):
                raise ValueError('original rejected')
            cmd = [str(args.executable.resolve()), '--validate-candidate', str(s), str(p), str(l)]
            if entry is not None:
                cmd.append(entry)
            q = subprocess.run(cmd, capture_output=True, text=True, check=False)
            if (q.returncode, q.stdout.strip()) != (3, 'candidate=1 pending=3 structure=0 spatial=1'):
                raise ValueError('original common candidate review failed: '+q.stdout)
            if (s.read_bytes(), p.read_bytes(), l.read_bytes()) != (data, pig, level):
                raise ValueError('original working copy changed')
            totals['common candidate incomplete'] += 1
            if args.baseline_only:
                continue
            count, objects, timer, reactor = offsets
            # The rumble expression runs only when destroyed and a type-3
            # station exists; test both sides of its signed 32-bit limit.
            if stations:
                for enabled, value, rejected in ((0, -32752, False), (1, -32751, False),
                                                  (1, -32752, True), (1, -2147483648, True),
                                                  (1, 2147483647, False)):
                    changed = bytearray(data)
                    struct.pack_into('<ii', changed, timer, enabled, value)
                    # Avoid coupling this isolated arithmetic test to the
                    # dead-object consumer: sentinel is valid on boss levels.
                    struct.pack_into('<i', changed, reactor+16, -1)
                    s.write_bytes(changed)
                    result = run(args.executable.resolve(), s, p, l, entry, True)
                    expected = (7, 'reactor countdown arithmetic', reactor+20, (0,)*16) if rejected else baseline
                    if result != expected or s.read_bytes() != changed:
                        raise ValueError(f'countdown result differs: {result}')
                    totals['countdown rejected' if rejected else 'countdown accepted'] += 1
            # The dead-object consumer uses presence and positive seconds,
            # not the destroyed flag. Only test an existing unused slot.
            unused = next((i for i in range(count) if data[objects+264*i+4] == 255), None)
            if unused is not None:
                for present_flag, seconds_value, rejected in ((0, 1, False), (1, 0, False), (1, 1, True)):
                    changed = bytearray(data)
                    struct.pack_into('<ii', changed, timer, 0, seconds_value)
                    struct.pack_into('<ii', changed, reactor+12, present_flag, unused)
                    s.write_bytes(changed)
                    result = run(args.executable.resolve(), s, p, l, entry, True)
                    expected = (7, 'active dead reactor object', reactor+20, (0,)*16) if rejected else baseline
                    if result != expected or s.read_bytes() != changed:
                        raise ValueError(f'dead reactor result differs: {result}')
                    totals['dead target rejected' if rejected else 'inactive target accepted'] += 1
            if (p.read_bytes(), l.read_bytes()) != (pig, level):
                raise ValueError('resource copy changed')
    if any(sha(path.read_bytes()) != digest for path,digest in hashes.items()):
        raise ValueError('original archive changed')
    print('Reactor (destroyed, seconds, present, target type, station count):', dict(states))
    print('Boss flags:', dict(boss_flags))
    print('Boss intervals raw:', dict(boss_intervals))
    print('Totals:', dict(totals))
    print('Archive hashes unchanged:', *hashes.values())


if __name__ == '__main__':
    main()
