#!/usr/bin/env python3
"""Read-only differential check of saved polygon part masks and override lists.

Compare the previous resource reader with current C89 metadata/record
checks and independent Python list/count predicates. Original bytes are
only read or copied to a temporary file; output is aggregate metadata.
"""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path, PurePosixPath
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR, read_layout, lod_chain
from inspect_d1_polygon_commands import EOF
from inspect_d1_saved_models import PigMetadata, load_resource_library, model_override_modes
from inspect_d1_wall_bitmaps import bitmap_headers, candidate_stats, wall_candidates
from verify_d1_eclip_basics import REFERENCE
from verify_d1_polygon_commands import build

SAVE = re.compile(r'\.sg[0-9]$', re.I)


def metadata(old,new,pig):
    """Old library writes only the original prefix into a larger zeroed object."""
    a,b=PigMetadata(),PigMetadata()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        path.write_bytes(pig)
        for lib,m in ((old,a),(new,b)):
            assert lib.dms_d1_pig_metadata(os.fsencode(path),C.byref(m))
        assert path.read_bytes()==pig
    prefix=PigMetadata.model_override_modes.offset
    assert bytes(a)[:prefix]==bytes(b)[:prefix]
    expected=model_override_modes(pig)
    assert list(b.model_override_modes[:len(expected)])==expected
    assert not any(b.model_override_modes[len(expected):])
    return a,b,expected


def gate(record,sizes,models,chains):
    if record[4]==255 or record[12]!=1:
        return True
    model, = struct.unpack_from('<I',record,188)
    if model>=len(models):
        return False
    mask,override=struct.unpack_from('<Ii',record,252)
    if mask>=1<<sizes[model]:
        return False
    if override==-1:
        return True
    count=models[model][0]
    chosen=(model,) if mask else chains[model]
    return count<=10 and max(models[j][0] for j in chosen)<=count


def model_info(pig):
    models,_,_,_,_,_=read_layout(pig)
    sizes=[struct.unpack_from('<I',pig,MODELS+4+DESCRIPTOR*i)[0]
           for i in range(len(models))]
    return sizes,models,[tuple(lod_chain(models,i)) for i in range(len(models))]


def trial(old,new,a,b,record,info,stats):
    p=(C.c_ubyte*264).from_buffer_copy(record)
    previous=bool(old.dms_d1_resource_object(C.byref(a),p))
    assert bytes(p)==record
    actual=bool(new.dms_d1_resource_object(C.byref(b),p))
    assert bytes(p)==record
    expected=previous and gate(record,*info)
    if actual!=expected:
        raise AssertionError(('record predicate',previous,actual,expected))
    stats[actual]+=1
    return previous,actual


def record(model,mask,texture):
    p=bytearray(264)
    p[4],p[12]=4,1
    struct.pack_into('<I',p,188,model)
    struct.pack_into('<Ii',p,252,mask,texture)
    return p


def synthetic(old,new):
    rng=random.Random(155)
    stats=Counter()
    flags=Counter()
    for case in range(80):
        n=rng.randrange(1,9)
        order=list(range(n))
        rng.shuffle(order)
        counts=[rng.choice([0,1,2,9,10,11,50]) for _ in range(n)]
        sizes=[rng.choice([1,2,4,10]) for _ in range(n)]
        links=[0]*n
        for k,i in enumerate(order):
            links[i]=rng.choice([0]+[j+1 for j in order[k+1:]])
        pig=build([(EOF*s,tuple(2*j for j in range(s)),t)
                   for s,t in zip(sizes,counts)])
        struct.pack_into('<I',pig,4,3)  # distinct valid zero/upper and invalid index
        for i,link in enumerate(links):
            pig[MODELS+4+DESCRIPTOR*i+733]=link
        a,b,modes=metadata(old,new,pig)
        info=model_info(pig)
        flags.update(modes)
        for i,s in enumerate(sizes):
            for mask in (0,1,1<<(s-1),(1<<s)-1,1<<s,0x80000000,0xffffffff):
                for tex in (-1,0,a.textures-1,a.textures,-2):
                    trial(old,new,a,b,record(i,mask,tex),info,stats)
        for model in (n,85,0xffffffff):
            trial(old,new,a,b,record(model,0,-1),info,stats)
        p=record(0,0xffffffff,584)
        p[4]=255
        trial(old,new,a,b,p,info,stats)
        p[4],p[12]=4,0
        trial(old,new,a,b,p,info,stats)
    print(f'Synthetic: {sum(stats.values())} record trials, {stats[True]} accepted, '
          f'{stats[False]} rejected; model summary values {dict(sorted(flags.items()))}')


def root(name):
    return str(PurePosixPath(name.replace('\\','/')).parent).casefold()


def archives(old,new,path):
    before=hashlib.sha256(path.read_bytes()).digest()
    pigs,saves={},[]
    for name,data in archive_entries(path,lambda n:n.lower().endswith('.pig') or SAVE.search(n)):
        if name.lower().endswith('.pig'):
            if hashlib.sha256(data).hexdigest()==REFERENCE:
                k=root(name)
                if k in pigs and pigs[k]!=data:
                    raise ValueError('ambiguous fingerprint-matched installation')
                pigs[k]=data
        elif data[:8]==b'DGSS\x07\0\0\0':
            saves.append((root(name),data))
    if not pigs:
        raise ValueError('no fingerprint-matched PIG')
    pig=next(iter(pigs.values()))
    a,b,modes=metadata(old,new,pig)
    sizes,models,chains=model_info(pig)
    print('Reference mode counts:',dict(sorted(Counter(modes).items())))
    records,xlat,_=bitmap_headers(pig)
    groups=wall_candidates(pig)
    for name,ids in zip(('initial','wall Eclip','critical','union'),(*groups,set.union(*groups))):
        for low in (False,True):
            q=candidate_stats(ids,records,xlat,low)
            print(f'Override bitmap superset {name}, low={low}: {q["distinct targets"]} targets, '
                  f'{q["other dimensions"]} non-64x64, {q["bad input"]+q["bad target"]} bad indices')
    _,_,_,_,_,tail=read_layout(pig)
    dying,dead=(struct.unpack_from('<85i',pig,tail+160+k*340) for k in range(2))
    for label,table in (('Dying',dying),('Dead',dead)):
        active=[(i,v) for i,v in enumerate(table[:len(models)]) if v!=-1]
        print(label,'non-sentinel references:',len(active),
              'out of declared range:',sum(not 0<=v<len(models) for _,v in active),
              'target part/whole capacity shortages:',
              sum(0<=v<len(models) and not modes[v]&1 for _,v in active),
              sum(0<=v<len(models) and not modes[v]&2 for _,v in active))
    totals=Counter()
    stats=Counter()
    mask_hist=Counter()
    overrides=Counter()
    unique=set()
    for folder,save in saves:
        if folder not in pigs:
            totals['unmatched v7 save occurrences']+=1
            continue
        matches=probe(save)
        if matches==[None]:
            totals['between-level occurrences']+=1
            continue
        if len(matches)!=1:
            totals['ambiguous or malformed format occurrences']+=1
            continue
        totals['paired in-level occurrences']+=1
        unique.add(hashlib.sha256(save).digest())
        cur=Cursor(save,FIXED_END)
        n,start=cur.counted(350,264)
        totals['object slots']+=n
        for i in range(n):
            p=save[start+264*i:start+264*(i+1)]
            if p[4]==255:
                totals['unused slots']+=1
                continue
            totals['live slots']+=1
            if p[12]!=1:
                continue
            totals['polygon records']+=1
            model,=struct.unpack_from('<I',p,188)
            mask,tex=struct.unpack_from('<Ii',p,252)
            mask_hist[mask]+=1
            overrides[tex]+=1
            previous,actual=trial(old,new,a,b,p,(sizes,models,chains),stats)
            totals['original baseline accepted']+=previous
            totals['original current accepted']+=actual
            if model>=len(models):
                continue
            if tex!=-1:
                totals['override records']+=1
                totals['override with empty list']+=models[model][0]==0
            # Exercise exact physical mask edge and signed/out-of-range
            # override values on each actual polygon record, not saved data
            # for inactive render unions.
            s=sizes[model]
            for v in (0,1,1<<(s-1),(1<<s)-1,1<<s,0x80000000,0xffffffff):
                for t in (-1,0,a.textures-1,a.textures,-2):
                    changed=bytearray(p)
                    struct.pack_into('<Ii',changed,252,v,t)
                    trial(old,new,a,b,changed,(sizes,models,chains),stats)
    totals['distinct paired saves']=len(unique)
    if not unique:
        raise ValueError('no exact in-level same-directory reference saves')
    if hashlib.sha256(path.read_bytes()).digest()!=before:
        raise ValueError('archive changed')
    print('Fingerprint-matched installations:',len(pigs))
    print('Reference save inventory:',dict(sorted(totals.items())))
    print('Reference mask histogram:',dict(sorted(mask_hist.items())))
    print('Reference override histogram:',dict(sorted(overrides.items())))
    print(f'Reference: {sum(stats.values())} record trials, {stats[True]} accepted, {stats[False]} rejected; archive SHA-256 unchanged')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    a=p.parse_args()
    old,new=(load_resource_library(q) for q in (a.baseline,a.reader))
    synthetic(old,new)
    if a.archive:
        archives(old,new,a.archive)


if __name__=='__main__':
    main()
