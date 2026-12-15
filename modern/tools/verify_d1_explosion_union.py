#!/usr/bin/env python3
"""Independent physical Dead-slot and nonpolygon union consumer tests.

Private reference assets are only read. Actual active targets are
counted separately from hypothetical stages on saved nonpolygon objects.
"""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_object_bitmaps import read_layout
from inspect_d1_polygon_commands import EOF
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_eclip_basics import REFERENCE
from verify_d1_override import SAVE, root
from verify_d1_polygon_commands import build

VCLIP = 22912
VALUES = (-1, 0, 1, 2, 64, 65, 69, 70, 84, 85, -2, -2147483648, 2147483647)
SOURCES = (*range(85), 85, -1, -2147483648, 2147483647)


def inspect(pig):
    models, _, _, _, _, tail = read_layout(pig)
    dead = struct.unpack_from('<85i',pig,tail+500)
    frames, durations = [], []
    for i in range(70):
        count, duration = struct.unpack_from('<ii',pig,VCLIP+82*i+4)
        frames.append(count)
        durations.append(duration)
    return len(models), dead, frames, durations


def metadata(old,new,pig):
    a,b = PigMetadata(),PigMetadata()
    n, dead, frames, durations = inspect(pig)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(pig)
        for lib,m in ((old,a),(new,b)):
            assert lib.dms_d1_pig_metadata(os.fsencode(path),C.byref(m))
        assert path.read_bytes() == pig
    assert bytes(a)[:PigMetadata.model_dead.offset] == bytes(b)[:PigMetadata.model_dead.offset]
    assert list(a.model_dead[:n]) == list(b.model_dead[:n])
    assert not any(a.model_dead[n:])
    # Test the compact summary for every physical slot, including
    # undeclared ones. The oracle below uses raw integers instead.
    assert list(b.model_dead) == [0 if v == -1 else v+1 if 0 <= v < 85 else 255 for v in dead]
    assert list(b.vclip_frames) == [x if x > 0 else 0 for x in frames]
    return a,b,(n,dead,frames,durations)


def expected(p,spawn,deletion,info):
    _,dead,frames,durations = info
    if not (spawn or deletion) or p[4] == 255 or p[13] & 2:
        return True
    source, = struct.unpack_from('<i',p,188)
    if not 0 <= source < len(dead):
        return False
    target = dead[source]
    if target == -1:
        return True
    visible, advances = p[12] in (4,5), p[10] == 13
    if not visible and not advances:
        return True
    if not 0 <= target < len(frames) or frames[target] <= 0:
        return False
    if visible and not p[196] < frames[target]:
        return False
    if advances:
        timer, = struct.unpack_from('<i',p,192)
        if durations[target] <= 0 or timer - 65536//5 < -2147483648:
            return False
    return True


def trial(old,new,data,p,spawn,deletion,stats):
    a,b,info = data
    buf = (C.c_ubyte*264).from_buffer_copy(p)
    previous = bool(old.dms_d1_resource_object(C.byref(a),buf))
    assert previous == bool(new.dms_d1_resource_object(C.byref(b),buf))
    assert old.dms_d1_resource_explosion_target(C.byref(a),buf,spawn,deletion)
    result = bool(new.dms_d1_resource_explosion_target(C.byref(b),buf,spawn,deletion))
    assert bytes(buf) == p
    assert result == expected(p,spawn,deletion,info), (p[12],p[10],spawn,deletion,result)
    stats['accepted' if result else 'rejected'] += 1
    stats['current accepted, transition rejected'] += previous and not result
    return result


def synthetic(old,new):
    stats = Counter()
    for n in (0,1,3,69,85):
        pig = build([(EOF,(0,),0)]*n)
        tail = read_layout(pig)[-1]
        struct.pack_into('<85i',pig,tail+160,*([-1]*85))
        for clip,count,duration in ((0,5,1),(1,1,1),(65,3,1),(69,2,0)):
            struct.pack_into('<ii',pig,VCLIP+82*clip+4,count,duration)
        for v in VALUES:
            # Declared slots still satisfy the previous resource rule.
            links = [v if 0 <= v < n else -1]*n + [v]*(85-n)
            struct.pack_into('<85i',pig,tail+500,*links)
            data = metadata(old,new,pig)
            for source in SOURCES:
                for render,control,frame,timer in (
                        (0,0,0,0),(2,0,0,0),(3,0,0,0),(7,0,0,0),
                        (4,0,0,0),(4,0,2,0),(5,0,5,0),
                        (0,13,0,0),(0,13,0,-2147483648),(5,13,2,0)):
                    p = bytearray(264)
                    p[4],p[12],p[10],p[196] = 3,render,control,frame
                    struct.pack_into('<ii',p,188,source,timer)
                    for spawn,deletion in ((0,0),(1,0),(0,1),(1,1)):
                        trial(old,new,data,p,spawn,deletion,stats)
                for typ,flags in ((255,0),(3,2)):
                    p[4],p[13] = typ,flags
                    trial(old,new,data,p,1,1,stats)
    print('Synthetic nonpolygon comparisons:',dict(stats),flush=True)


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
    n,dead,_,_ = data[2]
    stats, actual, unique = Counter(),Counter(),set()
    inventory = Counter({'scheduled sources':0,'scheduled nonpolygon targets':0,
                         'active nonpolygon records':0,'physical sources':0})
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
            if p[4] == 255 or p[12] in (1,6) or p[13] & 2:
                continue
            inventory['scheduled nonpolygon targets'] += 1
            trial(old,new,data,p,spawn,deletion,actual)
        for p in records:
            if p[4] == 255 or p[12] in (1,6) or p[13] & 2:
                continue
            inventory['active nonpolygon records'] += 1
            source, = struct.unpack_from('<i',p,188)
            inventory['physical sources'] += 0 <= source < 85
            for raw in (source,0,n-1,n,84,85,-1):
                edited = bytearray(p)
                struct.pack_into('<i',edited,188,raw)
                for spawn,deletion in ((1,0),(0,1),(1,1)):
                    trial(old,new,data,edited,spawn,deletion,stats)
    if not unique:
        raise ValueError('no paired reference saves')
    inventory['distinct paired saves'] = len(unique)
    inventory['matching installations'] = len(pigs)
    inventory['undeclared Dead slots with sentinel'] = sum(x == -1 for x in dead[n:])
    print('Reference inventory:',dict(sorted(inventory.items())),flush=True)
    print('Actual scheduled nonpolygon target comparisons:',dict(actual),flush=True)
    print('Hypothetical reference union comparisons:',dict(stats),flush=True)
    assert hashlib.sha256(path.read_bytes()).digest() == before
    print('Reference archive unchanged',flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline',type=Path)
    parser.add_argument('reader',type=Path)
    parser.add_argument('--archive',type=Path)
    args = parser.parse_args()
    old,new = (load_resource_library(q) for q in (args.baseline,args.reader))
    for lib in (old,new):
        fn = lib.dms_d1_resource_explosion_target
        fn.argtypes = [C.POINTER(PigMetadata),C.POINTER(C.c_ubyte),C.c_int,C.c_int]
        fn.restype = C.c_int
    synthetic(old,new)
    if args.archive:
        archives(old,new,args.archive)


if __name__ == '__main__':
    main()
