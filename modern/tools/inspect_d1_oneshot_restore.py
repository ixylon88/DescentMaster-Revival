#!/usr/bin/env python3
"""Read-only inventory of temporary one-shot textures in matched DGSS v7 saves."""
import argparse
from collections import Counter, defaultdict
from contextlib import redirect_stdout
import io
from pathlib import Path, PurePosixPath
import struct

from inspect_d1_layout import Cursor, FIXED_END, probe, AI_BYTES, MAP_BYTES, FOOTER_BYTES
from inspect_d1_side_textures import mine_sides
from verify_d1_archive_positions import key, resolve, scan, sha, hog_entry

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
E, STRIDE = 28656, 130


def roles(pig):
    """Map each temporary texture to all (source texture, final texture) pairs."""
    count, = struct.unpack_from('<I', pig, E-4)
    textures, = struct.unpack_from('<I', pig, 4)
    if not (count <= 60 and textures <= 800 and len(pig) >= E+60*STRIDE):
        raise ValueError('invalid PIG bounds')
    paths = defaultdict(set)
    for t in range(textures):
        source, = struct.unpack_from('<i', pig, 1608+26*t+22)
        if source == -1:
            continue
        if not 0 <= source < count:
            raise ValueError('invalid source effect')
        final, _, target = struct.unpack_from('<iii', pig, E+source*STRIDE+102)
        if final == -1 or target == -1:
            continue
        if not (0 < final < textures and 0 <= target < count):
            raise ValueError('invalid destruction target')
        temp, = struct.unpack_from('<h', pig, E+target*STRIDE+90)
        if not 0 < temp < textures:
            raise ValueError('invalid temporary texture')
        paths[temp].add((t, final))
    return dict(paths)


def saved_sides(save, segments):
    if probe(save, segments) != [segments]:
        raise ValueError('not an exact matched DGSS v7 layout')
    cur = Cursor(save, FIXED_END)
    for limit, width in ((350,264), (175,24), (50,16), (100,54)):
        cur.counted(limit, width)
    start = cur.take(36*segments)
    return list(struct.iter_unpack('<HHH', save[start:cur.offset]))


def compare(original, saved, paths):
    if len(original) != len(saved):
        raise ValueError('side count mismatch')
    result = Counter()
    for (child, wall, _, before), (saved_wall, _, after) in zip(original, saved):
        # Internal faces without a wall have no rendered side in either snapshot.
        if child != 65535 and wall == 255 and saved_wall == 65535:
            continue
        result['candidate faces'] += 1
        old, new = before & 0x3fff, after & 0x3fff
        if old in paths:
            result['initial temporary role'] += 1
        if new in paths:
            result['saved temporary role'] += 1
            if old == new:
                result['same temporary role'] += 1
                result['same encoded temporary texture'] += before == after
            elif old in {t for t, _ in paths[new]}:
                result['source to temporary candidate'] += 1
            else:
                result['other to temporary role'] += 1
        if any((old, new) in pairs for pairs in paths.values()):
            result['source to final candidate'] += 1
    return result


def self_test():
    paths = {5: {(3, 7)}, 6: {(4, 7)}}
    def side(t, child=65535, wall=255):
        return child, wall, 1, t
    def stored(t, wall=65535):
        return wall, 1, t
    assert compare([side(3)], [stored(0x4005)], paths)['source to temporary candidate'] == 1
    assert compare([side(5)], [stored(0x8005)], paths)['same temporary role'] == 1
    assert compare([side(5)], [stored(5)], paths)['same encoded temporary texture'] == 1
    assert compare([side(9)], [stored(6)], paths)['other to temporary role'] == 1
    assert compare([side(3)], [stored(7)], paths)['source to final candidate'] == 1
    assert not compare([side(3, child=0)], [stored(5)], paths)
    assert compare([side(3, child=0)], [stored(5, wall=0)], paths)['candidate faces'] == 1
    header = bytearray(FIXED_END)
    header[:8] = b'DGSS\x07\0\0\0'
    side_data = struct.pack('<HHH',65535,1,0x4005)*6
    save = bytes(header) + struct.pack('<I',1)+bytes(264+12)+side_data+bytes(8+4+42+4+20+AI_BYTES+MAP_BYTES+FOOTER_BYTES)
    assert saved_sides(save,1) == [(65535,1,0x4005)]*6
    try:
        saved_sides(save[:-1],1)
    except ValueError:
        pass
    else:
        raise AssertionError('truncated save accepted')
    print('9 synthetic checks passed')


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
        self_test()
    if not args.archive:
        if not args.self_test:
            p.error('provide archive or --self-test')
        return
    if not args.root or (args.special and not args.special_root):
        p.error('explicit installation roots are required')
    archives = [args.archive] + ([args.special] if args.special else [])
    hashes = {path:sha(path.read_bytes()) for path in archives}
    roots = args.root + [r for r in (args.fallback,args.special_root) if r]
    # Existing scanner prints private member paths; do not reproduce those.
    with redirect_stdout(io.StringIO()):
        assets, saves, _ = scan(args.archive, roots)
        chosen = {key(r):r for r in args.root}
        cases = [(chosen[key(str(PurePosixPath(n).parent))],d) for n,d in saves
                 if key(str(PurePosixPath(n).parent)) in chosen]
        if args.special:
            _, special, _ = scan(args.special, [])
            cases.extend((args.special_root,d) for _,d in special)
    if not cases:
        raise ValueError('no selected saves')
    total = Counter()
    cache = {}
    for root, save in cases:
        pig, level, entry, _, _ = resolve(assets,root,args.fallback,save)
        if sha(pig) != REFERENCE:
            raise ValueError('unverified PIG fingerprint')
        paths = roles(pig)
        rdl = hog_entry(level,entry) if entry else level
        digest = sha(rdl)
        if digest not in cache:
            cache[digest] = mine_sides(rdl)
        original = cache[digest]
        total.update(compare(original,saved_sides(save,len(original)//6),paths))
        total['saves'] += 1
        total['all side records'] += len(original)
    if any(sha(path.read_bytes()) != digest for path,digest in hashes.items()):
        raise ValueError('archive changed')
    print('Temporary texture roles:',len(paths),'source/final pairs:',sum(map(len,paths.values())))
    print('Distinct matched RDLs:',len(cache))
    for label in ('saves','all side records','candidate faces','initial temporary role','saved temporary role',
                  'same temporary role','same encoded temporary texture','source to temporary candidate','other to temporary role','source to final candidate'):
        print(f'{label}: {total[label]}')
    print('Archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
