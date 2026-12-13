#!/usr/bin/env python3
"""Compare saved robot model references with matching D1 PIG definitions."""
import argparse
from collections import Counter
from pathlib import Path, PurePosixPath
import struct
import unittest

from inspect_d1_robot_joints import ROBOTS, MODELS, REFERENCE_SHA256
from verify_d1_archive_positions import key, resolve, scan, sha, hog_entry
from verify_d1_reactor_state import locate


def inventory(data, count, objects, pig):
    if sha(pig) != REFERENCE_SHA256:
        raise ValueError('unsupported reference PIG fingerprint')
    nr, = struct.unpack_from('<i', pig, ROBOTS)
    nm, = struct.unpack_from('<i', pig, MODELS)
    return compare_records(data, count, objects, pig, nr, nm)


def compare_records(data, count, objects, pig, nr, nm):
    totals = Counter()
    for i in range(count):
        at = objects + 264*i
        kind, rid, control, render = (data[at+j] for j in (4, 5, 10, 12))
        if kind == 255:
            continue
        if kind != 2 and control != 1:
            continue
        if kind != 2:
            totals['AI nonrobot'] += 1
            continue
        totals['robots'] += 1
        scope = 'AI' if control == 1 else 'non-AI'
        totals[scope] += 1
        totals[scope+' render '+str(render)] += 1
        if not 0 <= rid < nr:
            totals[scope+' invalid robot ID'] += 1
            continue
        if render not in (1, 6):
            continue  # never interpret an inactive render union
        saved, = struct.unpack_from('<i', data, at+188)
        model, guns = struct.unpack_from('<ii', pig, ROBOTS+4+486*rid)
        if not 0 <= saved < nm or not 0 <= model < nm:
            totals[scope+' invalid model ID'] += 1
            continue
        totals[scope+' equal' if saved == model else scope+' different'] += 1
        totals[scope+' zero guns' if guns == 0 else scope+' nonzero guns'] += 1
    return totals


class Tests(unittest.TestCase):
    def test_scope(self):
        pig = bytearray(ROBOTS+4+486)
        struct.pack_into('<ii', pig, ROBOTS+4, 1, 2)
        data = bytearray(264*6)
        for i, (kind, rid, control, render, model) in enumerate((
                (2, 0, 1, 1, 1), (2, 0, 1, 1, 0),
                (2, 0, 0, 1, 0), (2, 0, 1, 0, -1),
                (255, 255, 1, 1, -1), (3, 0, 1, 1, 1))):
            at = 264*i
            for j, value in zip((4, 5, 10, 12), (kind, rid, control, render)):
                data[at+j] = value
            struct.pack_into('<i', data, at+188, model)
        self.assertEqual(compare_records(data, 6, 0, pig, 1, 2),
                         Counter({'robots': 4, 'AI': 3, 'AI render 1': 2,
                                  'AI equal': 1, 'AI different': 1,
                                  'AI nonzero guns': 2, 'non-AI': 1,
                                  'non-AI render 1': 1, 'non-AI different': 1,
                                  'non-AI nonzero guns': 1, 'AI render 0': 1,
                                  'AI nonrobot': 1}))

    def test_invalid_ids(self):
        pig = bytearray(ROBOTS+4+486)
        data = bytearray(264)
        data[4], data[5], data[10], data[12] = 2, 1, 1, 1
        self.assertEqual(compare_records(data, 1, 0, pig, 1, 1)['AI invalid robot ID'], 1)
        data[5] = 0
        struct.pack_into('<i', data, 188, -1)
        self.assertEqual(compare_records(data, 1, 0, pig, 1, 1)['AI invalid model ID'], 1)

    def test_fingerprint(self):
        with self.assertRaises(ValueError):
            inventory(b'', 0, 0, b'')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--archive', type=Path)
    p.add_argument('--root', action='append', default=[])
    p.add_argument('--fallback')
    p.add_argument('--special', type=Path)
    p.add_argument('--special-root')
    args = p.parse_args()
    if args.self_test:
        return 0 if unittest.TextTestRunner().run(unittest.defaultTestLoader.loadTestsFromTestCase(Tests)).wasSuccessful() else 1
    if not args.archive or not args.root or (args.special and not args.special_root):
        p.error('supply an archive, explicit roots and a special root if needed')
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
    totals = Counter()
    for root, data in cases:
        pig, level, entry, _, _ = resolve(assets, root, args.fallback, data)
        rdl = hog_entry(level, entry) if entry else level
        mine, = struct.unpack_from('<I', rdl, 8)
        segments, = struct.unpack_from('<H', rdl, mine+3)
        count, objects, _, _, _, _, _ = locate(data, segments)
        totals.update(inventory(data, count, objects, pig))
        totals['originals'] += 1
    if any(sha(path.read_bytes()) != digest for path, digest in hashes.items()):
        raise ValueError('archive changed')
    print('Saved robot model inventory:', dict(sorted(totals.items())))
    print('Original archive hashes unchanged:', *hashes.values())
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
