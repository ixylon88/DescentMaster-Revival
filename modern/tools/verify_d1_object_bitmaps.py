#!/usr/bin/env python3
"""Compare normal model texture checks against the #143 research model.

The merged #143 C89 reader supplies all earlier predicates. This oracle
adds only model slice / indirection / texture candidate constraints.
Temporary copies are restored; original reference bytes are not exported.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_object_bitmaps import (
    MODELS, DESCRIPTOR, SLOTS, OBJ_OFFSET, PTR_OFFSET, MULTI_OFFSET,
    read_layout, model_slots, slot_map, effect_candidates, union,
)
from inspect_d1_wall_bitmaps import E, ES, resolve, dimensions
from verify_d1_eclip_basics import REFERENCE, fixture
from verify_d1_sound_directory import check, run
from verify_d1_bitmap_bounds import layout


def candidates(data):
    models, obj, ptr, _, _, tail = read_layout(data)
    slots = set().union(*(model_slots(n, f) for n, f, _ in models))
    entries = slot_map(slots, ptr)
    direct, critical, _, _ = effect_candidates(data, entries)
    initial = {obj[i] for i in entries}
    return initial | union(direct) | union(critical), slots, entries, tail


def oracle(data):
    try:
        ids, _, _, _ = candidates(data)
        d, b, _ = layout(data)
        if b >= 1800 or any(i > b for i in ids):
            return False
        xlat = struct.unpack_from('<1800H', data, d-3600)
        targets = ids | {resolve(i, xlat, True) for i in ids}
        if any(i > b for i in targets):
            return False
        return all(dimensions(data[d+8+17*(i-1):d+8+17*i]) == (64, 64)
                   for i in targets if i)
    except (ValueError, struct.error, IndexError):
        return False


def synthetic():
    data = fixture(wall_bitmaps=True)
    old_d, = struct.unpack_from('<I', data)
    start = MODELS+4
    desc = bytearray(2*DESCRIPTOR)
    for i, (n, f) in enumerate(((2, 0), (1, 2))):
        o = i*DESCRIPTOR
        struct.pack_into('<ii', desc, o, 1, 4)
        struct.pack_into('<BH', desc, o+730, n, f)
    data[start:start] = desc+bytes(8)
    tail = start+len(desc)+8
    d = old_d+len(desc)+8
    struct.pack_into('<I', data, 0, d)
    struct.pack_into('<I', data, MODELS, 2)
    # P[0] and P[2] share O[5]; P[1] points to O[9].
    struct.pack_into('<3H', data, tail+PTR_OFFSET, 5, 9, 5)
    struct.pack_into('<H', data, tail+OBJ_OFFSET+10, 2)
    struct.pack_into('<H', data, tail+OBJ_OFFSET+18, 3)
    struct.pack_into('<i', data, tail+MULTI_OFFSET, -1)
    struct.pack_into('<7H', data, d-3600, 65535, 1, 3, 3, 4, 5, 6)
    struct.pack_into('<I', data, E-4, 4)
    for i, (wall, obj, link, frames) in enumerate((
        (-1, 5, 1, (2, 3)), (-1, -1, -1, (2, 4)),
        (-1, 7, -1, (4, 5)), (-1, -1, -1, (1, 4)),
    )):
        o = E+ES*i
        struct.pack_into('<ii', data, o+4, 2, 1)
        struct.pack_into('<2H', data, o+18, *frames)
        struct.pack_into('<ihhiii', data, o+86, 0, wall, obj, 0, link, -1)
        struct.pack_into('<ii', data, o+106, -1, -1)
    # Bitmap 1/2/3/6 are 64x64; 4/5 use unrelated dimensions.
    # Every raw span is valid even after representative shape changes.
    del data[d:]
    data += struct.pack('<II', 6, 0)
    for w,h in ((64,64),(64,64),(64,64),(8,8),(16,64),(64,64)):
        data += struct.pack('<8s5Bi', b'', 0, w, h, 0, 0, 0)
    data += bytes(130305)
    assert oracle(data)
    return data


def matrix(old, new, original, synthetic_mode=False):
    data = bytearray(original)
    d,b,_ = layout(data)
    ids, slots, entries, tail = candidates(data)
    models, obj, ptr, _, _, _ = read_layout(data)
    n, = struct.unpack_from('<I',data,E-4)
    xlat = struct.unpack_from('<1800H', data, d-3600)
    low = {resolve(i,xlat,True) for i in ids}
    normal64 = [i for i in range(1,b+1)
                if dimensions(data[d+8+17*(i-1):d+8+17*i])==(64,64)]
    other = [i for i in range(1,b+1) if i not in normal64]
    # Prefer raw non-64 and raw 64 so a shape test can pass the baseline.
    raw = lambda i: not data[d+8+17*(i-1)+11]&8
    good = next(i for i in normal64 if raw(i) and
                (xlat[i] == 0 or xlat[i] in normal64))
    bad = next(i for i in other if raw(i))
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert oracle(data) and run(old,path)[0]
        check(old,new,path,True,'original',stats)

        def trial(label, *patches):
            saved = []
            with path.open('r+b') as f:
                for o,fmt,value in patches:
                    block = struct.pack(fmt,value)
                    assert 0 <= o <= len(data)-len(block)
                    saved.append((o,data[o:o+len(block)]))
                    data[o:o+len(block)] = block
                    f.seek(o)
                    f.write(block)
            try:
                check(old,new,path,oracle(data),label,stats)
            finally:
                with path.open('r+b') as f:
                    for o,block in reversed(saved):
                        data[o:o+len(block)] = block
                        f.seek(o)
                        f.write(block)

        # All descriptors, with separate count/first boundaries and paired
        # changes to ensure empty-list sentinel and maximum-slice handling.
        for i,(count,first,_) in enumerate(models):
            o = MODELS+4+DESCRIPTOR*i+730
            for v in (0,1,50,51,255):
                trial(('count',i,v),(o,'<B',v))
            for v in (0,160,209,210,65535):
                trial(('first',i,v),(o+1,'<H',v))
            if i in (0,len(models)-1):
                for count,first in ((50,160),(50,161),(0,65535),(1,209),(1,210)):
                    trial(('slice',i,count,first),(o,'<B',count),(o+1,'<H',first))

        # Selected consumed and unused positions, plus both table ends.
        def choose(used):
            a = sorted(used)
            z = sorted(set(range(SLOTS))-used)
            return sorted({0,1,209,*a[:5],*a[-5:],*z[:5],*z[-5:]})

        for i in choose(slots):
            for v in (0,5,209,210,65535):
                trial(('pointer',i,v),(tail+PTR_OFFSET+2*i,'<H',v))
        for i in choose(entries):
            for v in (0,good,bad,b,b+1,1799,1800,65535):
                trial(('object',i,v),(tail+OBJ_OFFSET+2*i,'<H',v))

        # Source IDs and targets: check shape, one-hop only, and unused
        # translation slots. Mutate actual header bytes only in raw cases
        # to avoid the independent earlier RLE predicate masking shape.
        selected = sorted({0,1799,*sorted(ids)[:6],*sorted(ids)[-6:],
                           *sorted(low-ids)[:5],*sorted(set(range(1800))-ids-low)[:5]})
        for i in selected:
            for v in (0,good,bad,b,b+1,1800,65535):
                trial(('xlat',i,v),(d-3600+2*i,'<H',v))
        for group in (ids,low-ids,set(range(1,b+1))-ids-low):
            chosen = sorted(i for i in group if i and raw(i))
            for i in sorted(set(chosen[:3]+chosen[-3:])):
                o = d+8+17*(i-1)
                for field,values in ((8,(0,128)),(9,(0,63,64,65)),(10,(0,63,64,65))):
                    for v in values:
                        trial(('shape',i,field,v),(o+field,'<B',v))

        # Effects: used/unused destinations, all selected source frames,
        # static versus advancing critical target and critical-source flag.
        selected_effects = [i for i in range(n)
                            if struct.unpack_from('<h',data,E+ES*i+92)[0] != -1]
        if synthetic_mode:
            selected_effects = list(range(n))
        used_slot = min(entries)
        unused_slot = min(set(range(SLOTS))-entries)
        for i in selected_effects:
            o = E+ES*i
            for v in (-1,used_slot,unused_slot,209,210):
                trial(('destination',i,v),(o+92,'<h',v))
            count, = struct.unpack_from('<i',data,o+4)
            for j in sorted({0, max(0,min(29,count-1))}):
                for v in (0,good,bad,b,b+1,65535):
                    trial(('frame',i,j,v),(o+18+2*j,'<H',v))
            for v in (-1,0,n-1,n):
                trial(('critical link',i,v),(o+98,'<i',v))
            for v in (0,1,4):
                trial(('flags',i,v),(o+94,'<I',v))
        if synthetic_mode:
            a,q,c = E,E+ES,E+2*ES
            for dest in (-1,5,7,209):
                for current in (0,1,29,30):
                    for flags in (0,1,4):
                        trial(('critical pair',dest,current,flags),
                              (q+92,'<h',dest),(q+86,'<i',current),
                              (a+94,'<I',flags))
            trial('forward advancing alternate to unused object',
                  (a+98,'<i',2),(c+92,'<h',7))
            trial('backward advancing alternate',
                  (a+92,'<h',7),(c+92,'<h',5),(c+98,'<i',0),
                  (a+20,'<H',4),(c+18,'<H',2),(c+20,'<H',3))
            trial('one-hop chain',(d-3600+2*3,'<H',6),(d-3600+2*6,'<H',4))
            trial('network-only sentinel ignored',(tail+MULTI_OFFSET,'<i',-2147483648))
        assert path.read_bytes() == original and data == original
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, '
          f'{stats[False]} rejected; {len(models)} model descriptors',flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args = p.parse_args()
    old,new = args.baseline.resolve(),args.reader.resolve()
    print('Synthetic PIG:',flush=True)
    matrix(old,new,synthetic(),True)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                print('Fingerprint-matched PIG:',flush=True)
                matrix(old,new,data)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
