#!/usr/bin/env python3
"""Check saved explosion target draw transitions independently of the C89 reader.

The optional matching private archive is only read; only aggregate counts
are emitted. Hypothetical stages on original polygons are separate from
actual scheduled targets in the saved snapshots.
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
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR, read_layout, lod_chain
from inspect_d1_polygon_commands import EOF
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_eclip_basics import REFERENCE
from verify_d1_override import SAVE, root, record
from verify_d1_polygon_commands import build

WEAPONS = 57828


def definition(pig):
    models, _, _, _, _, tail = read_layout(pig)
    sizes = [struct.unpack_from('<I', pig, MODELS+4+DESCRIPTOR*i)[0]
             for i in range(len(models))]
    links = tuple(struct.unpack_from('<85i', pig, tail+160+340*k)[:len(models)]
                  for k in (0, 1))
    nw, = struct.unpack_from('<I', pig, WEAPONS)
    inner = [struct.unpack_from('<b', pig, WEAPONS+4+115*i+2)[0] for i in range(nw)]
    textures, = struct.unpack_from('<I', pig, 4)
    return sizes, models, links, inner, textures


def metadata(old, new, pig):
    a, b = PigMetadata(), PigMetadata()
    info = definition(pig)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(pig)
        for lib, data in ((old,a),(new,b)):
            assert lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(data))
        assert path.read_bytes() == pig
    prefix = PigMetadata.model_dying.offset
    assert bytes(a)[:prefix] == bytes(b)[:prefix]
    for table, decoded in zip((b.model_dying,b.model_dead),info[2]):
        assert list(table[:len(decoded)]) == [x+1 for x in decoded]
    # Later consumer validation may classify unused physical Dead slots.
    assert not any(b.model_dying[len(info[2][0]):])
    return a,b,info


def expected(p, spawn, deletion, info):
    sizes, models, (dying,dead), inner, textures = info
    if not (spawn or deletion) or p[4] == 255 or p[13] & 2:
        return True
    m, = struct.unpack_from('<I',p,188)
    # This historical matrix covers polygon draws. Its nonpolygon
    # activation controls use a physical source and no union clip
    # consumer, so are accepted by both #158 and subsequent readers.
    if p[12] != 1:
        return True
    bits,override = struct.unpack_from('<Ii',p,252)
    chosen = {i for i in range(32) if bits & (1 << i)}

    def draw(model, parts):
        if model not in range(len(sizes)) or not parts <= set(range(sizes[model])):
            return False
        if override != -1:
            if not 0 <= override < textures:
                return False
            n = models[model][0]
            visited = (model,) if parts else lod_chain(models,model)
            return n <= 10 and all(models[i][0] <= n for i in visited)
        if p[4] == 5:
            if p[5] >= len(inner):
                return False
            i = inner[p[5]]
            return i < 0 or i < len(sizes) and parts <= set(range(sizes[i]))
        return True

    def after_delete(model, parts):
        return dead[model] == -1 or draw(dead[model], parts)

    if not draw(m, chosen):
        return False
    if deletion and not after_delete(m,chosen):
        return False
    if spawn:
        d = m if dying[m] == -1 else dying[m]
        # Explicitly enumerate new debris draws; their texture override
        # is shared, but they do not have an inner weapon model.
        if sizes[d] > 1:
            chosen = {0}
            if override != -1 and any(not draw(d,{i}) for i in range(1,sizes[d])):
                return False
        return draw(d,chosen) and after_delete(d,chosen)
    return True


def trial(old,new,data,p,spawn,deletion,stats):
    a,b,info = data
    buf = (C.c_ubyte*264).from_buffer_copy(p)
    previous = bool(old.dms_d1_resource_object(C.byref(a),buf))
    assert previous == bool(new.dms_d1_resource_object(C.byref(b),buf))
    result = bool(new.dms_d1_resource_explosion_target(C.byref(b),buf,spawn,deletion))
    assert bytes(buf) == p
    assert result == expected(p,spawn,deletion,info), (spawn,deletion,result)
    stats['accepted' if result else 'rejected'] += 1
    stats['current accepted, transition rejected'] += previous and not result
    return result


def synthetic(old,new):
    rng = random.Random(158)
    stats = Counter()
    for _ in range(64):
        sizes = [rng.choice([1,2,4,10]) for _ in range(rng.randrange(1,9))]
        counts = [rng.choice([0,1,10,11,50]) for _ in sizes]
        n = len(sizes)
        pig = build([(EOF*s,tuple(2*j for j in range(s)),t)
                     for s,t in zip(sizes,counts)])
        struct.pack_into('<I',pig,4,3)
        order = list(range(n))
        rng.shuffle(order)
        for k,i in enumerate(order):
            pig[MODELS+4+DESCRIPTOR*i+733] = rng.choice([0]+[j+1 for j in order[k+1:]])
        _, _, _, _, _, tail = read_layout(pig)
        for table in range(2):
            struct.pack_into('<85i',pig,tail+160+340*table,
                *([rng.randrange(-1,n) for _ in sizes]+[-2]*(85-n)))
        struct.pack_into('<I',pig,WEAPONS,2)
        pig[WEAPONS+6],pig[WEAPONS+121] = rng.randrange(n),255
        data = metadata(old,new,pig)
        for model,s in enumerate(sizes):
            for typ,wid in ((4,0),(5,0),(5,1),(8,0)):
                for mask in (0,1,1<<(s-1),(1<<s)-1,1<<s,0x80000000):
                    for override in (-1,0,3):
                        p = record(model,mask,override)
                        p[4],p[5] = typ,wid
                        for spawn,deletion in ((0,0),(1,0),(0,1),(1,1)):
                            trial(old,new,data,p,spawn,deletion,stats)
            for typ,render,flags in ((255,1,0),(4,0,0),(4,1,2)):
                p = record(model,0xffffffff,3)
                p[4],p[12],p[13] = typ,render,flags
                trial(old,new,data,p,1,1,stats)
    print('Synthetic draw-transition comparisons:',dict(stats),flush=True)


def archives(old,new,path):
    before = hashlib.sha256(path.read_bytes()).digest()
    pigs,saves = {},[]
    for name,raw in archive_entries(path,lambda n:n.lower().endswith('.pig') or SAVE.search(n)):
        if name.lower().endswith('.pig'):
            if hashlib.sha256(raw).hexdigest() == REFERENCE:
                k = root(name)
                assert k not in pigs or pigs[k] == raw
                pigs[k] = raw
        elif raw[:8] == b'DGSS\x07\0\0\0':
            saves.append((root(name),raw))
    if not pigs:
        raise ValueError('no matching reference PIG')
    pig = next(iter(pigs.values()))
    assert all(p == pig for p in pigs.values())
    data = metadata(old,new,pig)
    sizes = data[2][0]
    actual,hypothetical,unique = Counter(),Counter(),set()
    inventory = Counter({'scheduled sources': 0, 'scheduled targets': 0,
                         'live polygon targets': 0, 'live polygon targets accepted': 0})
    for folder,save in saves:
        if folder not in pigs:
            continue
        matches = probe(save)
        if len(matches) != 1 or matches == [None]:
            continue
        unique.add(hashlib.sha256(save).digest())
        cur = Cursor(save,FIXED_END)
        count,start = cur.counted(350,264)
        records = [save[start+264*i:start+264*(i+1)] for i in range(count)]
        targets = {}
        for i,p in enumerate(records):
            if p[4] == 255 or p[10] != 2 or p[13] & 2:
                continue
            a,b,t = struct.unpack_from('<iiH',p,158)
            if a < 0 and b < 0:
                continue
            inventory['scheduled sources'] += 1
            assert 0 <= t < count and t != i
            flags = targets.setdefault(t,[False,False])
            flags[0] |= a >= 0
            flags[1] |= b >= 0
        for t,(spawn,deletion) in targets.items():
            p = records[t]
            inventory['scheduled targets'] += 1
            active = p[4] != 255 and not p[13] & 2 and p[12] == 1
            inventory['live polygon targets'] += active
            if active:
                ok = trial(old,new,data,p,spawn,deletion,actual)
                inventory['live polygon targets accepted'] += ok
        # A separate coverage matrix changes the part mask and requests
        # hypothetical stages on original normal polygon records.
        for p in records:
            if p[4] == 255 or p[12] != 1 or p[13] & 2:
                continue
            m, = struct.unpack_from('<I',p,188)
            s = sizes[m]
            inventory['normal polygon records'] += 1
            for mask in (0,1,1<<(s-1),(1<<s)-1,1<<s):
                for override in (-1,0,data[2][-1]):
                    edited = bytearray(p)
                    struct.pack_into('<Ii',edited,252,mask,override)
                    for spawn,deletion in ((1,0),(0,1),(1,1)):
                        trial(old,new,data,edited,spawn,deletion,hypothetical)
    if not unique:
        raise ValueError('no paired reference saves')
    inventory['distinct paired saves'] = len(unique)
    inventory['matching installations'] = len(pigs)
    print('Reference inventory:',dict(sorted(inventory.items())),flush=True)
    print('Actual scheduled target comparisons:',dict(actual),flush=True)
    print('Hypothetical reference polygon comparisons:',dict(hypothetical),flush=True)
    assert hashlib.sha256(path.read_bytes()).digest() == before
    print('Reference archive unchanged',flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline',type=Path)
    parser.add_argument('reader',type=Path)
    parser.add_argument('--archive',type=Path)
    args = parser.parse_args()
    old,new = (load_resource_library(q) for q in (args.baseline,args.reader))
    fn = new.dms_d1_resource_explosion_target
    fn.argtypes = [C.POINTER(PigMetadata),C.POINTER(C.c_ubyte),C.c_int,C.c_int]
    fn.restype = C.c_int
    synthetic(old,new)
    if args.archive:
        archives(old,new,args.archive)


if __name__ == '__main__':
    main()
