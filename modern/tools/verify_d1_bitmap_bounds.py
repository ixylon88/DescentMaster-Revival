#!/usr/bin/env python3
"""Differential bitmap bounds tests; operate only on generated temporary copies."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from verify_d1_eclip_basics import fixture, REFERENCE, START, STRIDE
from verify_d1_sound_directory import check, run

SLOTS = 1800


def layout(data):
    d, = struct.unpack_from('<I', data)
    b, s = struct.unpack_from('<II', data, d)
    return d, b, d+8+17*b+20*s


def wall_ids(data, d):
    t, = struct.unpack_from('<I', data, 4)
    n, = struct.unpack_from('<I', data, START-4)
    if t > 800 or n > 60:
        raise ValueError('declared count')
    result = set(struct.unpack_from(f'<{t}H', data, 8))
    clips = []
    for i in range(n):
        o = START+i*STRIDE
        wall, obj, flags, critical = struct.unpack_from('<hhii', data, o+90)
        count, = struct.unpack_from('<i', data, o+4)
        current, = struct.unpack_from('<i', data, o+86)
        all_frames = struct.unpack_from('<30H', data, o+18)
        clips.append((wall, obj, flags, critical, count, current, all_frames))

    def advancing(clip):
        if not 1 <= clip[4] <= 30:
            raise ValueError('frame count')
        return clip[6][:clip[4]]

    for clip in clips:
        wall, _, flags, critical, _, _, _ = clip
        if wall == -1:
            continue
        result.update(advancing(clip))
        if flags & 1 or critical == -1:
            continue
        if not 0 <= critical < n:
            raise ValueError('critical link')
        alt = clips[critical]
        if alt[:2] == (-1, -1):
            if not 0 <= alt[5] < 30:
                raise ValueError('static current frame')
            result.add(alt[6][alt[5]])
        else:
            result.update(advancing(alt))
    if any(i >= SLOTS for i in result):
        raise ValueError('physical bitmap source')
    low = {struct.unpack_from('<H', data, d-3600+2*i)[0]
           for i in result if i != 0}
    return result | low


def oracle(data):
    try:
        d, b, p = layout(data)
        if d < 3600 or p > len(data) or b >= SLOTS:
            return False
        walls = wall_ids(data, d)
        if any(i > b for i in walls):
            return False
        for i in range(1, b+1):
            o = d+8+17*(i-1)
            disk_flags, w, h, flags = struct.unpack_from('<4B', data, o+8)
            w += 256 if disk_flags & 128 else 0
            if i in walls and (w, h) != (64, 64):
                return False
            offset, = struct.unpack_from('<i', data, o+13)
            if not 0 <= offset <= len(data)-p:
                return False
            start = p+offset
            if flags & 8:
                if start+4 > len(data):
                    return False
                z, = struct.unpack_from('<i', data, start)
                if z < 4 or start+z > len(data):
                    return False
            elif start+w*h > len(data):
                return False
        return True
    except (ValueError, struct.error):
        return False


def synthetic():
    data = fixture()
    d, = struct.unpack_from('<I', data)
    del data[d:]
    struct.pack_into('<I3H', data, 4, 3, 1, 0, 0)
    struct.pack_into('<I', data, START-4, 3)
    for i, (wall, obj, critical, frames) in enumerate([
        (0, -1, 1, (1, 2)), (-1, -1, -1, (1, 3)),
        (-1, 1, -1, (3, 2))
    ]):
        o = START+STRIDE*i
        struct.pack_into('<ii', data, o+4, 2, 1)
        struct.pack_into('<2H', data, o+18, *frames)
        struct.pack_into('<ihhiii', data, o+86, 0, wall, obj, 0, critical, -1)
        struct.pack_into('<ii', data, o+106, -1, -1)
    struct.pack_into('<4H', data, d-3600, 65535, 2, 1, 1800)
    data += struct.pack('<II', 4, 1)
    for df, w, h, flags, offset in [(0,64,64,0,0),(0,64,64,8,130305),
                                    (0,8,8,0,0),(128,255,255,0,0)]:
        data += struct.pack('<8s5Bi', b'', df, w, h, flags, 0, offset)
    data += struct.pack('<8siii', b'', 1, 1, 0)
    # A real synthetic 64x64 RLE block, not a size-word-only stub.
    row = bytes((255, 7, 255, 224, 226, 0, 224))
    block = struct.pack('<I', 4+64+64*len(row))+bytes([len(row)])*64+row*64
    data += bytes(130305) + block
    assert oracle(data)
    return data


def matrix(old, new, original, predicate=oracle):
    data = bytearray(original)
    d, b, p = layout(data)
    available = len(data)-p
    walls = wall_ids(data, d)
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert predicate(data) and run(old, path)[0]
        check(old, new, path, True, 'original', stats)

        def trial(label, o, fmt, v):
            raw = struct.pack(fmt, v)
            saved = data[o:o+len(raw)]
            data[o:o+len(raw)] = raw
            with path.open('r+b') as f:
                f.seek(o)
                f.write(raw)
            try:
                check(old, new, path, predicate(data), label, stats)
            finally:
                data[o:o+len(raw)] = saved
                with path.open('r+b') as f:
                    f.seek(o)
                    f.write(saved)

        # Every category: normal/low wall versus unrelated, raw versus RLE.
        groups = {}
        for i in range(1, b+1):
            o = d+8+17*(i-1)
            groups.setdefault((i in walls, bool(data[o+11]&8)), []).append(i)
        for group in groups.values():
            for i in sorted(set(group[:2]+group[-2:])):
                o = d+8+17*(i-1)
                _, w, h, fl = struct.unpack_from('<4B', data, o+8)
                stride = w + (256 if data[o+8]&128 else 0)
                offset, = struct.unpack_from('<i', data, o+13)
                for field, values in [(8,(0,128,255)),(9,(0,63,64,65,255)),
                                      (10,(0,63,64,65,255)),(11,(0,8))]:
                    for v in values:
                        trial(('header', i, field, v), o+field, '<B', v)
                for v in sorted({-1,0,available,available+1,available-4,
                                 available-3,available-stride*h,
                                 available-stride*h+1,2147483647}):
                    trial(('offset', i, v), o+13, '<i', v)
                if fl&8:
                    for v in (-1,0,3,4,available-offset,available-offset+1,2147483647):
                        trial(('RLE length',i,v), p+offset, '<i', v)
        # Include placeholder, physical last slot, every synthetic slot,
        # and representative real source/unused entries across the table.
        used = sorted(walls)
        unused = sorted(set(range(SLOTS))-walls)
        selected = sorted({0,1,2,3,59,60,1799,*used[:8],*used[-8:],
                           *unused[:8],*unused[-8:]})
        for i in selected:
            for v in (0,1,b,b+1,1799,1800,65535):
                trial(('xlat', i, v), d-3600+2*i, '<H', v)
        t, = struct.unpack_from('<I', data, 4)
        for i in sorted({0,t//2,t-1}):
            for v in (0,1,b,b+1,1799,1800,65535):
                trial(('texture',i,v), 8+2*i, '<H', v)
        n, = struct.unpack_from('<I', data, START-4)
        for i in sorted({0,n//2,n-1}):
            o = START+STRIDE*i
            for v in (0,1,b,b+1,1800,65535):
                trial(('frame',i,v), o+18, '<H', v)
            for v in (-1,0,n-1,n):
                trial(('critical',i,v), o+98, '<i', v)
        assert path.read_bytes() == original and data == original
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, {stats[False]} rejected')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('reader', type=Path)
    parser.add_argument('--archive', type=Path)
    parser.add_argument('--rle', action='store_true',
                        help='include RLE row consistency for readers after PR #141')
    args = parser.parse_args()
    old, new = args.baseline.resolve(), args.reader.resolve()
    predicate = oracle
    if args.rle:
        from verify_d1_rle_rows import oracle as row_oracle
        predicate = lambda data: oracle(data) and row_oracle(data)
    print('Synthetic PIG:', flush=True)
    matrix(old, new, synthetic(), predicate)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Fingerprint-matched PIG:', flush=True)
                matrix(old, new, data, predicate)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest() != before:
            raise AssertionError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
