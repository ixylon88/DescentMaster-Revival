#!/usr/bin/env python3
"""Inventory active D1 AI indices and exercise isolated single-byte mutations."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
import struct
import tempfile

from verify_d1_archive_positions import key, resolve, run, scan, sha, hog_entry
from verify_d1_reactor_state import locate

FIELDS = (('gun', 159, 9), ('current state', 160, 6), ('goal state', 161, 6))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive', required=True, type=Path)
    p.add_argument('--root', action='append', required=True)
    p.add_argument('--fallback')
    p.add_argument('--special', type=Path)
    p.add_argument('--special-root')
    p.add_argument('--executable', type=Path)
    args = p.parse_args()
    if args.special and not args.special_root:
        p.error('--special requires --special-root')
    paths = [args.archive] + ([args.special] if args.special else [])
    hashes = {path: sha(path.read_bytes()) for path in paths}
    roots = args.root + [r for r in (args.fallback, args.special_root) if r]
    assets, saves, _ = scan(args.archive, roots)
    chosen = {key(r): r for r in args.root}
    cases = [(chosen[key(str(PurePosixPath(n).parent))], d) for n, d in saves
             if key(str(PurePosixPath(n).parent)) in chosen]
    if args.special:
        _, saves, _ = scan(args.special, [])
        cases.extend((args.special_root, d) for _, d in saves)
    if not cases:
        raise ValueError('no selected v7 saves')
    hist = {label: Counter() for label, _, _ in FIELDS}
    hist['awareness'] = Counter()
    totals = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        s, p, l = (Path(tmp)/n for n in ('save.sg0', 'assets.pig', 'level.bin'))
        for root, data in cases:
            pig, level, entry, _, _ = resolve(assets, root, args.fallback, data)
            rdl = hog_entry(level, entry) if entry else level
            mine, = struct.unpack_from('<I', rdl, 8)
            segments, = struct.unpack_from('<H', rdl, mine+3)
            count, objects, _, _, _, reactor, _ = locate(data, segments)
            local = reactor+20+8
            active = []
            for i in range(count):
                obj = objects+264*i
                if data[obj+4] == 255 or data[obj+10] != 1:
                    continue
                active.append(i)
                for label, offset, limit in FIELDS:
                    value = data[obj+offset]
                    hist[label][value] += 1
                    if value > limit:
                        totals[label+' outside'] += 1
                value = data[local+184*i]
                hist['awareness'][value] += 1
                if value > 4:
                    totals['awareness outside'] += 1
            totals['originals'] += 1
            totals['active AI'] += len(active)
            totals['saves with AI'] += bool(active)
            if not args.executable:
                continue
            p.write_bytes(pig); l.write_bytes(level); s.write_bytes(data)
            baseline = run(args.executable.resolve(), s, p, l, entry, True)
            if baseline[:3] != (0, 'end of file', len(data)):
                raise ValueError('original rejected')
            if active:
                i = active[0]
                obj = objects+264*i
                trials = [(label, obj+offset, limit, 'objects', obj+264)
                          for label, offset, limit in FIELDS]
                trials.append(('awareness', local+184*i, 4, 'AI local state', local+184*(i+1)))
                for label, at, limit, section, end in trials:
                    for value in (limit, limit+1, 255):
                        changed = bytearray(data)
                        changed[at] = value
                        s.write_bytes(changed)
                        actual = run(args.executable.resolve(), s, p, l, entry, True)
                        expected = baseline if value == limit else (7, section, end, (0,)*16)
                        if actual != expected or s.read_bytes() != changed:
                            raise ValueError(f'{label} mutation differs: {actual}')
                        totals['boundary accepted' if value == limit else 'invalid rejected'] += 1
            if p.read_bytes() != pig or l.read_bytes() != level:
                raise ValueError('resource copy changed')
    if any(sha(path.read_bytes()) != h for path,h in hashes.items()):
        raise ValueError('original archive changed')
    for label, counts in hist.items():
        print(label, dict(sorted(counts.items())))
    print('AI index totals:', dict(totals))
    print('Original archive hashes unchanged:', *hashes.values())
    if any(totals[label+' outside'] for label in hist):
        raise ValueError('original value outside proposed domain')


if __name__ == '__main__':
    main()
