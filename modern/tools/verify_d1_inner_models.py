#!/usr/bin/env python3
"""Differential saved polygon weapon inner-draw checks against PR #155.

Private reference inputs are read only; results contain aggregate counts.
The baseline supplies every previously implemented object/resource rule.
"""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import random
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR, read_layout
from inspect_d1_polygon_commands import EOF
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_eclip_basics import REFERENCE
from verify_d1_override import SAVE, root, record
from verify_d1_polygon_commands import build

WEAPONS = 57828
STRIDE = 115


def definition(pig):
    count, = struct.unpack_from('<I', pig, WEAPONS)
    assert count <= 30
    ids = [struct.unpack_from('<b', pig, WEAPONS+4+STRIDE*i+2)[0]
           for i in range(count)]
    models, *_ = read_layout(pig)
    sizes = [struct.unpack_from('<I', pig, MODELS+4+DESCRIPTOR*i)[0]
             for i in range(len(models))]
    return ids, sizes


def load_pair(old, new, pig):
    a,b = PigMetadata(),PigMetadata()
    ids,sizes = definition(pig)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(pig)
        for lib,m in ((old,a),(new,b)):
            assert lib.dms_d1_pig_metadata(os.fsencode(path),C.byref(m))
        assert path.read_bytes() == pig
    prefix = PigMetadata.weapon_inner_model.offset
    assert bytes(a)[:prefix] == bytes(b)[:prefix]
    assert list(b.weapon_inner_model[:len(ids)]) == [i & 255 for i in ids]
    assert not any(b.weapon_inner_model[len(ids):])
    return a,b,ids,sizes


def inner_gate(p, ids, sizes):
    # Use signed decoding and a set of selected part indices rather
    # than the C89 unsigned sign test / power-of-two mask bound.
    if p[4] != 5 or p[12] != 1:
        return True
    mask,override = struct.unpack_from('<Ii',p,252)
    if override != -1:
        return True
    if p[5] >= len(ids):
        return False
    inner = ids[p[5]]
    if inner < 0:
        return True
    if inner >= len(sizes):
        return False
    chosen = {i for i in range(32) if mask & (1 << i)}
    return chosen <= set(range(sizes[inner]))


def trial(old,new,data,p,stats):
    a,b,ids,sizes = data
    buf = (C.c_ubyte*264).from_buffer_copy(p)
    previous = bool(old.dms_d1_resource_object(C.byref(a),buf))
    assert bytes(buf) == p
    actual = bool(new.dms_d1_resource_object(C.byref(b),buf))
    assert bytes(buf) == p
    expected = previous and inner_gate(p,ids,sizes)
    if actual != expected:
        raise AssertionError(('inner draw predicate',previous,actual,expected))
    stats['accepted' if actual else 'rejected'] += 1
    stats['newly rejected'] += previous and not actual
    return previous,actual


def synthetic(old,new):
    rng = random.Random(156)
    stats = Counter()
    for _ in range(72):
        sizes = [rng.choice([1,2,4,10]) for _ in range(rng.randrange(1,9))]
        counts = [rng.choice([0,1,10,11,50]) for _ in sizes]
        n = len(sizes)
        order = list(range(n))
        rng.shuffle(order)
        pig = build([(EOF*s,tuple(2*j for j in range(s)),t)
                     for s,t in zip(sizes,counts)])
        struct.pack_into('<I',pig,4,3)
        for k,i in enumerate(order):
            pig[MODELS+4+DESCRIPTOR*i+733] = rng.choice([0]+[j+1 for j in order[k+1:]])
        ids = [0,n-1,n,127,128,254,255]
        struct.pack_into('<I',pig,WEAPONS,len(ids))
        for i,inner in enumerate(ids):
            off = WEAPONS+4+STRIDE*i
            pig[off:off+3] = bytes((rng.choice([0,1,2,3,255]),127,inner))
        pig[WEAPONS+4+STRIDE*29+2] = 127  # undeclared slot
        data = load_pair(old,new,pig)
        for model,s in enumerate(sizes):
            for wid in (*range(len(ids)),len(ids),255):
                for mask in (0,1,1<<(s-1),(1<<s)-1,1<<s,0x80000000):
                    for override in (-1,0,3):
                        p = record(model,mask,override)
                        p[4],p[5] = 5,wid
                        trial(old,new,data,p,stats)
            p = record(model,0xffffffff,3)
            p[4],p[5],p[12] = 5,0,0
            trial(old,new,data,p,stats)
            p[4],p[12] = 255,1
            trial(old,new,data,p,stats)
            p = record(model,0,-1)
            p[4],p[5],p[10] = 4,3,9
            trial(old,new,data,p,stats)
    print('Synthetic comparisons:',dict(stats))


def archives(old,new,path):
    before = hashlib.sha256(path.read_bytes()).digest()
    pigs,saves = {},[]
    for name,raw in archive_entries(path,lambda n:n.lower().endswith('.pig') or SAVE.search(n)):
        if name.lower().endswith('.pig'):
            if hashlib.sha256(raw).hexdigest() == REFERENCE:
                k = root(name)
                if k in pigs and raw != pigs[k]:
                    raise ValueError('ambiguous reference')
                pigs[k] = raw
        elif raw[:8] == b'DGSS\x07\0\0\0':
            saves.append((root(name),raw))
    if not pigs:
        raise ValueError('no matching PIG')
    pig = next(iter(pigs.values()))
    data = load_pair(old,new,pig)
    _,_,ids,sizes = data
    stats, inventory, unique = Counter(),Counter({'potential inner draws': 0}),set()
    for folder,save in saves:
        if folder not in pigs:
            continue
        matches = probe(save)
        if len(matches) != 1 or matches == [None]:
            continue
        unique.add(hashlib.sha256(save).digest())
        cur = Cursor(save,FIXED_END)
        count,start = cur.counted(350,264)
        for i in range(count):
            p = save[start+264*i:start+264*(i+1)]
            if p[4] == 255 or p[12] != 1:
                continue
            inventory['normal polygon records'] += 1
            previous,actual = trial(old,new,data,p,stats)
            inventory['original accepted'] += actual
            assert previous and actual
            if p[4] != 5:
                continue
            inventory['polygon weapon records'] += 1
            override, = struct.unpack_from('<i',p,256)
            if override == -1 and ids[p[5]] >= 0:
                inventory['potential inner draws'] += 1
            s = sizes[struct.unpack_from('<I',p,188)[0]]
            for wid in (*range(len(ids)),len(ids)):
                for mask in (0,1,1<<(s-1),(1<<s)-1,1<<s,0x80000000):
                    for tex in (-1,0,data[0].textures):
                        edited = bytearray(p)
                        edited[5] = wid
                        struct.pack_into('<Ii',edited,252,mask,tex)
                        trial(old,new,data,edited,stats)
    if not unique:
        raise ValueError('no paired reference saves')
    # Change only one declared raw inner byte in disposable PIG copies.
    # Exercise both a nominal polygon and a nominal nonpolygon definition.
    raw = bytearray(pig)
    altered = Counter()
    for nominal in (True,False):
        wid = next(i for i in range(len(ids))
                   if (pig[WEAPONS+4+STRIDE*i] == 2) == nominal)
        off = WEAPONS+4+STRIDE*wid+2
        for inner in (0,len(sizes)-1,len(sizes),127,128,254,255):
            raw[off] = inner
            changed = load_pair(old,new,bytes(raw))
            for model,s in enumerate(sizes):
                for mask in (0,1,1<<(s-1),(1<<s)-1,1<<s,0xffffffff):
                    for override in (-1,0):
                        p = record(model,mask,override)
                        p[4],p[5] = 5,wid
                        trial(old,new,changed,p,altered)
        raw[off] = pig[off]
    assert raw == pig
    assert hashlib.sha256(path.read_bytes()).digest() == before
    inventory['distinct paired saves'] = len(unique)
    inventory['matching installations'] = len(pigs)
    print('Reference inventory:',dict(sorted(inventory.items())))
    print('Reference record comparisons:',dict(stats))
    print('Reference PIG mutation comparisons:',dict(altered))
    print('Reference archive unchanged')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline',type=Path)
    parser.add_argument('reader',type=Path)
    parser.add_argument('--archive',type=Path)
    args = parser.parse_args()
    old,new = (load_resource_library(q) for q in (args.baseline,args.reader))
    synthetic(old,new)
    if args.archive:
        archives(old,new,args.archive)


if __name__ == '__main__':
    main()
