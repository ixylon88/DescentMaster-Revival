#!/usr/bin/env python3
"""Differential D1 LOD gate checks, independent of the bounded C89 walk.

A topological pass computes longest incoming paths and checks exact
arbitrary-precision products. The baseline supplies all previous
PIG predicates. Private reference mutations stay in temporary copies.
"""
import argparse
from collections import Counter, deque
import hashlib
from pathlib import Path
import random
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR, read_layout
from inspect_d1_polygon_commands import EOF
from verify_d1_eclip_basics import REFERENCE
from verify_d1_polygon_commands import build, matrix
from verify_d1_polygon_glow import synthetic as normal_fixture
from verify_d1_sound_directory import check, run

MAX = (1 << 31) - 1


def descriptor(i):
    return MODELS+4+DESCRIPTOR*i


def fields(data):
    models, _, _, _, _, _ = read_layout(data)
    return [(link, struct.unpack_from('<i',data,descriptor(i)+726)[0])
            for i,(_,_,link) in enumerate(models)]


def stages(records):
    """Longest incoming path + 1, independent of any particular start."""
    indegree = [0]*len(records)
    for link,_ in records:
        if not 0 <= link <= len(records):
            raise ValueError('declared link range')
        if link:
            indegree[link-1] += 1
    work = deque(i for i,n in enumerate(indegree) if n == 0)
    depth = [1]*len(records)
    visited = 0
    while work:
        i = work.popleft()
        visited += 1
        link,_ = records[i]
        if link:
            j = link-1
            depth[j] = max(depth[j],depth[i]+1)
            indegree[j] -= 1
            if indegree[j] == 0:
                work.append(j)
    if visited != len(records):
        raise ValueError('cycle')
    return depth


def oracle(data):
    try:
        records = fields(data)
        depth = stages(records)
        return all(not link or 0 <= 50*k*radius <= MAX
                   for (link,radius),k in zip(records,depth))
    except (ValueError,struct.error):
        return False


def fixture(records):
    data = build([(EOF,(0,),0)]*len(records))
    for i,(link,radius) in enumerate(records):
        struct.pack_into('<i',data,descriptor(i)+726,radius)
        data[descriptor(i)+733] = link
    return data


def summary(label,stats):
    print(f'{label}: {sum(stats.values())} trials, {stats[True]} accepted, '
          f'{stats[False]} rejected',flush=True)


def synthetic(old,new):
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        def trial(label,records,expected=None):
            data = fixture(records)
            path.write_bytes(data)
            actual = oracle(data)
            assert expected is None or actual == expected,label
            assert run(old,path)[0],label
            check(old,new,path,actual,label,stats)
            assert path.read_bytes()==data

        trial('no models',[],True)
        trial('sentinel with signed minimum',[(0,-1<<31)],True)
        trial('self',[(1,0)],False)
        trial('one past count',[(2,0)],False)
        trial('byte max',[(255,0)],False)
        trial('forward chain',[(2,1),(3,2),(0,-1)],True)
        trial('backward chain',[(0,-1),(1,2),(2,1)],True)
        trial('fan-in',[(3,0),(3,1),(4,1),(0,0)],True)
        trial('two cycle',[(2,0),(1,0)],False)
        trial('incoming cycle',[(2,0),(3,0),(2,0)],False)
        trial('isolated cycle',[(0,0),(3,0),(2,0)],False)
        # For each physical stage 1..84, exercise exact quotient, one
        # raw unit above, negative, zero and reset at the terminal.
        for k in (1,2,3,4,8,16,42,83,84):
            r=MAX//(50*k)
            chain=[(i+2,1) for i in range(k)]+[(0,-1)]
            for value,accept in ((r-1,True),(r,True),(r+1,False),
                                 (0,True),(-1,False),(-1<<31,False),(MAX,False)):
                chain[k-1]=(k+1,value)
                trial(('stage',k,value),chain,accept)
            chain[k-1]=(0,MAX)
            trial(('terminal',k),chain,True)

        # A fixed seed and permuted DAGs exercise nonforward links,
        # shared successors and unequal longest predecessor paths.
        rng=random.Random(154)
        for case in range(400):
            n=rng.randrange(1,24)
            order=list(range(n))
            rng.shuffle(order)
            records=[(0,0)]*n
            for k,i in enumerate(order):
                link=rng.choice([0]+[j+1 for j in order[k+1:]])
                records[i]=(link,1)
            depth=stages(records)
            for i,(link,_) in enumerate(records):
                bound=MAX//(50*depth[i])
                radius=rng.choice([0,1,65536,bound,bound-1,bound+1,-1,MAX])
                # Predominantly valid DAGs, with selected numeric errors.
                if case%3==0:
                    radius=rng.choice([0,1,65536,bound,bound-1])
                records[i]=(link,radius)
            if case%5==0:
                i=rng.randrange(n)
                records[i]=(rng.choice([i+1,n+1,255,rng.randrange(1,n+1)]),records[i][1])
            trial(('generated',case),records)
    summary('Synthetic LOD',stats)


def reference(old,new,original):
    data=bytearray(original)
    records=fields(data)
    depth=stages(records)
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert oracle(data) and run(old,path)[0]
        check(old,new,path,True,'unaltered reference',stats)

        def trial(label,offset,fmt,value):
            raw=struct.pack(fmt,value)
            previous=data[offset:offset+len(raw)]
            data[offset:offset+len(raw)]=raw
            try:
                with path.open('r+b') as f:
                    f.seek(offset)
                    f.write(raw)
                assert run(old,path)[0],label
                check(old,new,path,oracle(data),label,stats)
            finally:
                data[offset:offset+len(raw)]=previous
                with path.open('r+b') as f:
                    f.seek(offset)
                    f.write(previous)

        for i,(link,radius) in enumerate(records):
            o=descriptor(i)
            for target in sorted({0,1,i+1,len(records),len(records)+1,85,255,link}):
                trial(('link',i,target),o+733,'<B',target)
            bound=MAX//(50*depth[i])
            for r in sorted({-1<<31,-1,0,1,bound,bound+1,MAX,radius}):
                trial(('radius',i,r),o+726,'<i',r)
        assert path.read_bytes()==original and data==original
    summary('Targeted reference LOD',stats)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--general-reference',action='store_true',
                   help='also run historical polygon mutations on the reference')
    args=p.parse_args()
    if args.general_reference and not args.archive:
        p.error('--general-reference requires --archive')
    old,new=args.baseline.resolve(),args.reader.resolve()
    synthetic(old,new)
    print('Normal-only synthetic regression matrix:',flush=True)
    matrix(old,new,normal_fixture(),oracle)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        matches=0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                reference(old,new,data)
                if args.general_reference:
                    print('General reference polygon matrix:',flush=True)
                    matrix(old,new,data,oracle)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
