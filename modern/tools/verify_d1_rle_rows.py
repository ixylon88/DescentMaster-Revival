#!/usr/bin/env python3
"""Differential test of C89 RLE row bounds, using temporary PIG copies.

The previous reader is the prerequisite predicate; an independent
source-derived row model decides the new acceptance condition.
No raw reference bytes are output or retained outside the temporary copy.
"""
import argparse
from collections import Counter
from functools import lru_cache
import hashlib
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_rle_rows import block_rows, make_block, InvalidRow
from verify_d1_bitmap_bounds import layout, synthetic as bitmap_fixture, wall_ids
from verify_d1_eclip_basics import REFERENCE
from verify_d1_sound_directory import check, run


@lru_cache(maxsize=4096)
def valid_block(block, w, h):
    # Caching unchanged blocks makes hundreds of reference mutations
    # practical; the key is the complete byte content and dimensions.
    try:
        block_rows(block, w, h)
        return True
    except InvalidRow:
        return False


def oracle(data):
    try:
        d, b, p = layout(data)
        if b >= 1800 or d < 0 or p > len(data):
            return False
        for i in range(b):
            df, w, h, flags, _, offset = struct.unpack_from('<5Bi', data, d+8+17*i+8)
            if not flags&8:
                continue
            w += 256 if df&128 else 0
            if not 0 <= offset <= len(data)-p-4:
                return False
            start = p+offset
            z, = struct.unpack_from('<i', data, start)
            if not 4 <= z <= min(len(data)-start, 4+256*h):
                return False
            if not valid_block(bytes(data[start:start+z]), w, h):
                return False
        return True
    except (ValueError, struct.error):
        return False


def synthetic():
    data = bitmap_fixture()
    d, b, p = layout(data)
    start_headers = d+8
    sound = data[start_headers+17*b:p]
    payload = data[p:]
    extra = [
        (8, 2, bytes.fromhex('0F 00 00 00 06 03 07 E6 2A E1 E0 E0 E8 FF E0')),
        (16, 1, bytes.fromhex('0C 00 00 00 07 E8 11 E4 22 E4 33 E0')),
        (511, 1, make_block([bytes((255,0))*16+bytes((239,224,224))])),
        (254, 255, make_block([bytes([0]*254+[224])]*255)),
        (0, 1, make_block([bytes((224,))])),
        (0, 0, make_block([])),
        (3, 1, make_block([bytes((4,4,225,4,224))])),
        (1, 1, make_block([bytes((225,224,224))])),
    ]
    struct.pack_into('<I', data, d, b+len(extra))
    del data[start_headers+17*b:]
    for w,h,block in extra:
        data += struct.pack('<8s5Bi', b'',128 if w>=256 else 0,w%256,h,8,0,len(payload))
        payload += block
    data += sound+payload
    assert oracle(data)
    return data


def rle_records(data):
    d,b,p = layout(data)
    records = []
    for i in range(1,b+1):
        o = d+8+17*(i-1)
        df,w,h,fl,_,off = struct.unpack_from('<5Bi',data,o+8)
        if fl&8:
            w += 256 if df&128 else 0
            start = p+off
            z, = struct.unpack_from('<i',data,start)
            records.append((i,o,w,h,start,z))
    return records


def matrix(old, new, original, all_records=False):
    data = bytearray(original)
    d, _, p = layout(data)
    records = rle_records(data)
    walls = wall_ids(data,d)
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert oracle(data) and run(old,path)[0]
        check(old,new,path,True,'original',stats)

        def trial(label, patches):
            saved = []
            with path.open('r+b') as f:
                for o,raw in patches:
                    assert 0 <= o <= len(data)-len(raw)
                    saved.append((o,data[o:o+len(raw)]))
                    data[o:o+len(raw)] = raw
                    f.seek(o)
                    f.write(raw)
            try:
                check(old,new,path,oracle(data),label,stats)
            finally:
                with path.open('r+b') as f:
                    for o,raw in reversed(saved):
                        data[o:o+len(raw)] = raw
                        f.seek(o)
                        f.write(raw)

        if all_records:
            chosen = records
        else:
            # Cover normal/low wall candidates and unrelated shapes,
            # plus widest, tallest, smallest and largest compressed
            # blocks, and the first/last directory entries.
            chosen_map = {}
            for group in ([r for r in records if r[0] in walls],
                          [r for r in records if r[0] not in walls], records):
                if group:
                    for r in (group[0],group[-1],min(group,key=lambda r:r[5]),
                              max(group,key=lambda r:r[5]),max(group,key=lambda r:r[2]),
                              max(group,key=lambda r:r[3])):
                        chosen_map[r[0]] = r
            chosen = list(chosen_map.values())
        for i,o,w,h,start,z in chosen:
            size_patch = lambda v: [(start, struct.pack('<i',v))]
            for v in sorted({-1,0,3,4,4+h-1,z-1,z,z+1,2147483647}):
                trial(('size',i,v),size_patch(v))
            for field, values in [(8,(0,128)),(9,(0,w%256,(w+1)%256,(w-1)%256,255)),
                                  (10,(0,h,max(0,h-1),min(255,h+1),255))]:
                for v in sorted(set(values)):
                    trial(('header',i,field,v),[(o+field,bytes([v]))])
            if h == 0:
                continue
            lens = list(data[start+4:start+4+h])
            for j in sorted({0,h//2,h-1}):
                n = lens[j]
                table = start+4+j
                off = start+4+h+sum(lens[:j])
                for v in sorted({0,1,n,max(0,n-1),min(255,n+1),255}):
                    trial(('row length',i,j,v),[(table,bytes([v]))])
                for k in sorted({0,n//2,n-1}):
                    # Explicitly place marker, repeat tokens, as well as
                    # literal-range values in representative positions.
                    for v in (0,223,224,225,255):
                        trial(('row byte',i,j,k,v),[(off+k,bytes([v]))])
            if h >= 2:
                # Keep sum and total size unchanged, move boundary one byte.
                for j in sorted({0,h-2}):
                    a,c = lens[j:j+2]
                    if a<255 and c>1:
                        trial(('boundary +1',i,j),[(start+4+j,bytes((a+1,c-1)))])
                    if a>1 and c<255:
                        trial(('boundary -1',i,j),[(start+4+j,bytes((a-1,c+1)))])
        assert path.read_bytes() == original and data == original
    print(f'{sum(stats.values())} trials across {len(chosen)} RLE records: '
          f'{stats[True]} accepted, {stats[False]} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args = p.parse_args()
    old,new = args.baseline.resolve(),args.reader.resolve()
    print('Synthetic PIG:',flush=True)
    matrix(old,new,synthetic(),all_records=True)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Fingerprint-matched PIG:',flush=True)
                matrix(old,new,data)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest() != before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
