#!/usr/bin/env python3
"""Independent direct/critical Eclip oracle and copy-only boundary matrix."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

from audit_d1_assets import archive_entries
from verify_d1_eclip_basics import REFERENCE, START, STRIDE, fixture


def records(data):
    count, = struct.unpack_from('<I', data, START-4)
    return [data[START+i*STRIDE:START+(i+1)*STRIDE] for i in range(count)]


def fields(b):
    n, duration = struct.unpack_from('<ii', b, 4)
    frame, wall, obj, flags, critical = struct.unpack_from('<ihhii', b, 86)
    frames = struct.unpack_from('<30H', b, 18)
    return n, duration, frame, wall, obj, flags, critical, frames


def oracle(data):
    rows = [fields(b) for b in records(data)]
    end, = struct.unpack_from('<I', data)
    limit, = struct.unpack_from('<I', data, end)
    for n, duration, frame, wall, obj, flags, target, frames in rows:
        if wall == obj == -1:
            continue
        if not (-1 <= wall < 800 and -1 <= obj < 210 and
                1 <= n <= 30 and duration > 0 and 0 <= frame < n and
                all(x <= limit for x in frames[:n])):
            return False
        runtime = not flags & 1 and target != -1
        paging = wall != -1 and target >= 0
        if runtime or paging:
            if not 0 <= target < len(rows):
                return False
            tn, _, tf, _, _, _, _, images = rows[target]
            if runtime and not (0 <= tf < 30 and images[tf] <= limit):
                return False
            if paging and (tn > 30 or any(x > limit for x in images[:max(0, tn)])):
                return False
    return True


def inventory(data):
    rows = [fields(b) for b in records(data)]
    stats = Counter()
    targets = set()
    for _, _, _, wall, obj, flags, target, _ in rows:
        if wall == obj == -1:
            continue
        runtime = not flags & 1 and target != -1
        paging = wall != -1 and target >= 0
        if runtime or paging:
            targets.add(target)
            stats['runtime edges'] += bool(runtime)
            stats['paging edges'] += bool(paging)
    stats['distinct targets'] = len(targets)
    stats['targets without destinations'] = sum(rows[i][3:5] == (-1, -1) for i in targets)
    print(', '.join(f'{key}: {value}' for key, value in sorted(stats.items())))


def run(exe, data):
    rows = records(data)
    end, = struct.unpack_from('<I', data)
    limit, = struct.unpack_from('<I', data, end)
    totals = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'copy.pig'
        def trial(label, *patches):
            copy = bytearray(data)
            for offset, fmt, value in patches:
                struct.pack_into(fmt, copy, offset, value)
            expected = oracle(copy)
            path.write_bytes(copy)
            proc = subprocess.run([str(exe), str(path)], capture_output=True)
            if proc.returncode != (0 if expected else 1) or proc.stderr:
                raise AssertionError((label, expected, proc.returncode, proc.stderr))
            totals[expected] += 1
        assert oracle(data)
        trial('original')
        inventory(data)
        for i, row in enumerate(rows):
            n, _, frame, wall, obj, _, target, _ = fields(row)
            o = START+i*STRIDE
            for v in [-2147483648, -2, -1, 0, i, len(rows)-1, len(rows), 60]:
                trial((i, 'link', v), (o+98, '<i', v))
            if wall == obj == -1:
                continue
            for flag in [0, 1, 4]:
                trial((i, 'flags and bad link', flag), (o+94, '<i', flag), (o+98, '<i', 60))
            for t in {0, len(rows)-1, target}:
                if not 0 <= t < len(rows) or t == i:
                    continue
                p = START+t*STRIDE
                base = [(o+98, '<i', t), (o+94, '<i', 0),
                        (p+90, '<h', -1), (p+92, '<h', -1)]
                for f in [-1, 0, 29, 30]:
                    trial((i,t,'current',f), *base, (p+86,'<i',f))
                for k in [-1, 0, 1, 30, 31]:
                    trial((i,t,'paging',k), *base, (p+4,'<i',k), (p+86,'<i',0))
                trial((i,t,'current bitmap'), *base, (p+86,'<i',29), (p+76,'<H',limit+1))
                trial((i,t,'paged bitmap'), *base, (p+4,'<i',2), (p+86,'<i',0), (p+20,'<H',limit+1))
    print(f'{sum(totals.values())} trials: {totals[True]} accepted, {totals[False]} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    p.add_argument('--archive', type=Path)
    args = p.parse_args()
    exe = args.exe.resolve()
    print('Synthetic PIG:')
    run(exe, fixture())
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Reference PIG:')
                run(exe, data)
        assert matches and hashlib.sha256(args.archive.read_bytes()).digest() == before
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
