#!/usr/bin/env python3
"""Research only: compare active DGSS v7 AI paths with source-derived constructors."""
import argparse
import json
from collections import Counter, defaultdict
from pathlib import Path
import struct
import subprocess
import tempfile

from inspect_d1_layout import Cursor, FIXED_END, position_records
from inspect_d1_normals import FACE, checked_i32, trunc_div
from verify_d1_saved_points import Inputs, geometry, point_mask
from verify_d1_points import load
from prepare_d1_load_tests import SLOT_NAMES, digest, eligible, player, require


def center(points):
    # Fixed-point scale by exact 1/4 or 1/8: signed arithmetic shift/floor.
    result = [0, 0, 0]
    for point in points:
        result = [checked_i32(a + b) for a, b in zip(result, point)]
    return tuple(a // len(points) for a in result)


def portal_point(previous, side):
    # The separate C signed integer division by 16 truncates toward zero.
    return tuple(checked_i32(c - trunc_div(checked_i32(a - c), 16))
                 for a, c in zip(previous, side))


def connecting_side(geo, a, b):
    # Require a unique, reciprocal link and identical shared vertex set.
    if a == b:
        return None
    ac, ap, children, _, _ = geo[a]
    bc, _, back, _, _ = geo[b]
    forward = [i for i, child in enumerate(children) if child == b]
    reverse = [i for i, child in enumerate(back) if child == a]
    if len(forward) != 1 or len(reverse) != 1:
        return None
    x, y = FACE[forward[0]], FACE[reverse[0]]
    if {ac[i] for i in x} != {bc[i] for i in y}:
        return None
    return center([ap[i] for i in x])


def spans(save):
    count, start = Cursor(save, FIXED_END).counted(350, 264)
    for i in range(count):
        obj = save[start+i*264:start+(i+1)*264]
        if obj[4] != 255 and obj[10] == 1:
            first, length = struct.unpack_from('<HH', obj, 172)
            if first != 65535 and length:
                yield tuple(range(first, first + length))


def classify_path(geo, path):
    """Return path's exact shape; if inserted, map odd positions to predecessor."""
    centers = all(point == center(geo[seg][1]) for seg, point in path)
    if centers and all(connecting_side(geo, a[0], b[0]) is not None
                       for a, b in zip(path, path[1:])):
        return 'centers', {}
    if len(path) < 3 or len(path) % 2 == 0:
        return 'other', {}
    witnesses = {}
    for j, (seg, point) in enumerate(path):
        if j % 2 == 0:
            if point != center(geo[seg][1]):
                return 'other', {}
        else:
            prev, a = path[j-1]
            dest, _ = path[j+1]
            side = connecting_side(geo, prev, dest)
            if seg != dest or side is None or point != portal_point(a, side):
                return 'other', {}
            witnesses[j] = prev
    return 'inserted', witnesses


def inspect(lib, save, level, eligible_offsets=None):
    geo = geometry(level)
    records = [(i, seg, point, offset) for kind, i, _, seg, point, offset
               in position_records(save, len(geo)) if kind == 'ai']
    points = {i: (seg, point) for i, seg, point, _ in records}
    offsets = {i: offset for i, _, _, offset in records}
    stats = Counter()
    owners = defaultdict(list)
    owner_spans = defaultdict(list)
    for span in spans(save):
        kind, witness = classify_path(geo, [points[i] for i in span])
        stats['paths'] += 1
        stats['path ' + kind] += 1
        for j, i in enumerate(span):
            owners[i].append(witness.get(j) if kind == 'inserted' else None)
            owner_spans[i].append(span)
    if points.keys() != owners.keys():
        raise ValueError('active pool coverage mismatch')
    for i, (seg, point) in points.items():
        stats['active points'] += 1
        if not point_mask(lib, geo, seg, point):
            continue
        accepted = {s for s in range(len(geo)) if s != seg and
                    not point_mask(lib, geo, s, point)}
        stats['outside declared'] += 1
        if not accepted:
            stats['unmatched'] += 1
        else:
            stats['alternative'] += 1
            if any(p is not None for p in owners[i]):
                stats['alternative exact inserted (any owner)'] += 1
            if all(p in accepted for p in owners[i]):
                stats['alternative exact inserted (all owners, predecessor accepts)'] += 1
                # The actual violated side and the averaged portal center are
                # separate from the algebraic constructor witness.
                back = {geo[seg][2].index(p) for p in owners[i]}
                if len(back) == 1 and point_mask(lib, geo, seg, point) == 1 << next(iter(back)):
                    stats['alternative only entry side violated'] += 1
                    if len(geo[seg][4][next(iter(back))][1]) == 2:
                        stats['alternative triangulated entry side'] += 1
                        if all(point_mask(lib, geo, seg, connecting_side(geo, p, seg)) ==
                               1 << next(iter(back)) for p in owners[i]):
                            stats['native-policy witnesses'] += 1
                            if eligible_offsets is not None:
                                eligible_offsets.append(offsets[i])
                if all(point_mask(lib, geo, seg, connecting_side(geo, p, seg))
                       for p in owners[i]):
                    stats['alternative averaged portal center outside destination'] += 1
                changed = (checked_i32(point[0] + 1), *point[1:])
                if point_mask(lib, geo, seg, changed) == point_mask(lib, geo, seg, point):
                    stats['one-LSB mutation same destination mask'] += 1
                if all(classify_path(geo, [((seg, changed) if k == i else points[k])
                                           for k in span])[0] == 'other'
                       for span in owner_spans[i]):
                    stats['one-LSB mutation loses exact path witness'] += 1
    return stats


def self_test():
    # Synthetic segment geometry; two segments share an explicit portal.
    a = list(range(8))
    # Both sides use the same four vertex IDs in different order.
    b = [8, 9, 6, 7, 10, 11, 2, 3]
    coords = [(0,0,0), (0,4,0), (16,4,0), (16,0,0),
              (0,0,4), (0,4,4), (16,4,4), (16,0,4),
              (32,0,0), (32,4,0), (32,0,4), (32,4,4)]
    geo = [(a, [coords[i] for i in a], [1,-1,-1,-1,-1,-1], 0, []),
           (b, [coords[i] for i in b], [0,-1,-1,-1,-1,-1], 0, [])]
    p, q = center(geo[0][1]), center(geo[1][1])
    r = portal_point(p, connecting_side(geo, 0, 1))
    assert center([(-1, 0, 0)] + [(0,0,0)]*3) == (-1, 0, 0)
    assert portal_point((17,-17,31), (0,0,0)) == (-1,1,-1)
    assert classify_path(geo, [(0,p),(1,q)]) == ('centers', {})
    path = [(0,p),(1,r),(1,q)]
    assert classify_path(geo, path) == ('inserted', {1:0})
    assert classify_path(geo, [(0,p),(0,r),(1,q)]) == ('other', {})
    assert classify_path(geo, [(0,p),(1,(r[0]+1,r[1],r[2])),(1,q)]) == ('other', {})
    assert classify_path(geo, [(1,r),(1,q)]) == ('other', {})
    assert classify_path(geo, [(0,p),(1,r),(1,(q[0]+1,q[1],q[2]))]) == ('other', {})
    geo[1][2][0] = -1
    assert classify_path(geo, path) == ('other', {})
    geo[1][2][0] = 0
    geo[1][0][2] = 9
    assert classify_path(geo, path) == ('other', {})
    print('10 synthetic AI path constructor checks passed')


def roundtrip_pairs(inputs, kit, game, returned):
    require(len(returned) == len(set(p.resolve() for p in returned)) == 5,
            'five distinct returned paths required')
    m = json.loads(inputs.read(str(kit) + '::MANIFEST.json'))
    rows = m['cases']
    require(m['protocol'] == 1 and [r['case'] for r in rows] == list(SLOT_NAMES),
            'unexpected kit protocol or case order')
    resources = m['resources_sha256']
    require({'DESCENT.HOG', 'DESCENT.PIG'} <= resources.keys(), 'missing kit resources')
    for name, expected in resources.items():
        require(Path(name).name == name, 'bad resource name')
        path = game/name
        data = path.read_bytes()
        require(digest(data) == expected, 'resource digest mismatch')
        inputs.hashes[path] = bytes.fromhex(expected)
    originals, returns = [], []
    for n, (row, returned_path) in enumerate(zip(rows, returned), 1):
        source = inputs.read(str(kit) + '::' + row['file'])
        after = inputs.read(str(returned_path))
        require(row['slot'] == n and digest(source) == row['sha256'] and
                eligible(source) and player(source) == row['raw'] and eligible(after),
                'kit or returned layout mismatch')
        level = player(source)['level']
        require(player(after)['level'] == level, 'returned level mismatch')
        name = f'LEVEL{level:02d}.RDL'
        if name in resources:
            level_spec = str(game/name)
        else:
            require(m['loose_level_required_absent'] == name and
                    not any(p.name.upper() == name for p in game.iterdir()),
                    'loose-level absence not established')
            level_spec = str(game/'DESCENT.HOG') + '::' + name
        originals.append((source, inputs.read(level_spec)))
        returns.append((after, inputs.read(level_spec)))
    return originals, returns


def native_check(exe, lib, save, level, pig):
    """Compare the full native policy with the independent algebraic model;
    mutate disposable copies only, maintaining all geometric raw counts."""
    offsets = []
    expected = inspect(lib, save, level, offsets)
    with tempfile.TemporaryDirectory() as folder:
        s, p, l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig); l.write_bytes(level)

        def assess(data):
            s.write_bytes(data)
            r = subprocess.run([str(exe), '--assess-positions', str(s), str(p), str(l)],
                               capture_output=True, text=True)
            lines = r.stdout.splitlines()
            require(not r.stderr and len(lines) == 4 and lines[0].startswith('0: end of file'),
                    'native portal assessment unavailable')
            values = dict(part.split('=', 1) for part in lines[2].split())
            decision = int(lines[3].split('=', 1)[1])
            require(r.returncode == (0 if decision == 1 else 3), 'native decision/exit mismatch')
            require((s.read_bytes(),p.read_bytes(),l.read_bytes()) == (data,pig,level),
                    'native check changed private working input')
            return {k:int(v) for k,v in values.items()}, decision

        baseline, policy = assess(save)
        require(baseline['ai_alternative'] == expected['alternative'] and
                baseline['ai_unmatched'] == expected['unmatched'] and
                baseline['ai_portal_witness'] == expected['native-policy witnesses'],
                'native and independent proof counts disagree')
        require(not (baseline['object_alternative'] or baseline['object_unmatched']) and
                policy == 1 and baseline['ai_alternative'] == baseline['ai_portal_witness'],
                'round-one baseline is not spatially accepted')
        for offset in offsets:
            changed = bytearray(save)
            x, = struct.unpack_from('<i', changed, offset)
            struct.pack_into('<i', changed, offset, checked_i32(x+1))
            mutant, decision = assess(changed)
            measured = inspect(lib, changed, level)
            require(mutant['ai_alternative'] == baseline['ai_alternative'] and
                    mutant['ai_unmatched'] == baseline['ai_unmatched'] and
                    mutant['object_alternative'] == baseline['object_alternative'] and
                    mutant['object_unmatched'] == baseline['object_unmatched'] and
                    mutant['ai_portal_witness'] == measured['native-policy witnesses'] and
                    mutant['ai_portal_witness'] < baseline['ai_portal_witness'] and decision == 2,
                    'one-raw-unit native mutation not held')
    return len(offsets)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--library', type=Path)
    p.add_argument('--diagnostic', type=Path, help='compare native policy and mutate disposable copies (round-one kit mode)')
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--pair', nargs=2, action='append', default=[], metavar=('SAVE','RDL'))
    p.add_argument('--kit', type=Path)
    p.add_argument('--game', type=Path)
    p.add_argument('--returns', nargs=5, type=Path)
    args = p.parse_args()
    if args.diagnostic and not args.kit:
        p.error('--diagnostic requires round-one kit mode')
    if args.self_test:
        self_test()
    if any((args.kit, args.game, args.returns)):
        if not all((args.kit, args.game, args.returns, args.library)) or args.pair:
            p.error('--kit, --game, --returns and --library required together, without --pair')
        inputs, lib = Inputs(), load(args.library)
        groups = roundtrip_pairs(inputs, args.kit, args.game, args.returns)
        pig = inputs.read(str(args.game/'DESCENT.PIG')) if args.diagnostic else None
        for label, pairs in zip(('initial', 'returned'), groups):
            total = Counter()
            mutations = 0
            for save, level in pairs:
                total.update(inspect(lib, save, level))
                if args.diagnostic:
                    mutations += native_check(args.diagnostic.resolve(), lib, save, level, pig)
            print(f'{label}: {len(pairs)} pairs: {dict(total)}')
            if args.diagnostic:
                print(f'{label}: {len(pairs)} native/independent matches, {mutations} held mutations')
        require(inputs.unchanged(), 'reference input changed')
        print('Reference inputs unchanged')
    elif args.pair:
        if not args.library:
            p.error('--library required for --pair')
        lib, inputs, total = load(args.library), Inputs(), Counter()
        for save, level in args.pair:
            total.update(inspect(lib, inputs.read(save), inputs.read(level)))
        if not inputs.unchanged():
            raise ValueError('reference input changed')
        print(f'{len(args.pair)} pairs: {dict(total)}; reference inputs unchanged')
    elif not args.self_test:
        p.error('provide --pair or --self-test')


if __name__ == '__main__':
    main()
