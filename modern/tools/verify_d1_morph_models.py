#!/usr/bin/env python3
"""Differential checks for declared-robot-only morph producer/consumer rules.

The merged normal renderer reader supplies all preceding predicates.
The Python oracle walks each root's reachable command set independently
and checks the parent tree by expansion from root zero. No frame replay
or original asset bytes are exported. Reference mutations are restored.
"""
import argparse
from collections import Counter
from functools import lru_cache
import hashlib
from pathlib import Path
import random
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_morph_models import ROBOTS, STRIDE, PARENT_OFFSET, robot_models
from inspect_d1_polygon_commands import (
    MODELS, DESCRIPTOR, EOF, graph, payloads, points, polygon, sort, subcall,
    reachable,
)
from verify_d1_eclip_basics import REFERENCE
from verify_d1_polygon_commands import build, matrix
from verify_d1_polygon_glow import synthetic as glow_fixture
from verify_d1_sound_directory import check, run


@lru_cache(maxsize=512)
def candidate_ok(payload, roots, textures, parents):
    try:
        cs, _ = graph(payload, roots, textures)
        n = len(roots)
        if len(parents) != n or parents[0] < n:
            return False
        depths = {0: 1}
        todo = [0]
        while todo:
            p = todo.pop()
            for j in range(1, n):
                if parents[j] == p:
                    if j in depths:
                        return False
                    depths[j] = depths[p]+1
                    todo.append(j)
        if len(depths) != n:
            return False

        # Per-command stack high-water mark, independent of C entry
        # segmentation and refcounts. A call adds a context only for SUBCALL.
        instances = {}
        for pc, c in sorted(cs.items(), reverse=True):
            instances[pc] = max(
                [instances[pc+c.size] if c.op else 0] +
                [instances[t]+(c.op == 6) for t in c.calls])

        occupied = set()
        for j, p in enumerate(roots):
            c = cs[p]
            if c.op not in (1, 7):
                return False
            slots = set(range(c.first, c.first+c.count))
            if not slots or max(slots) >= 200 or occupied & slots:
                return False
            occupied.update(slots)
            if depths[j]+instances[p] > 5:
                return False
            # Every reached point-definition instruction reads its
            # alternate source from this entry's initial slice.
            if any(cs[q].count > c.count for q in reachable(cs, p)
                   if cs[q].op in (1, 7)):
                return False
        return True
    except (IndexError, ValueError, struct.error):
        return False


def oracle(data):
    try:
        models = list(payloads(bytes(data)))
        ids = set(robot_models(data,len(models)))
        for i in ids:
            p = MODELS+4+i*DESCRIPTOR+PARENT_OFFSET
            payload, roots, textures = models[i]
            if not candidate_ok(payload, roots, textures, bytes(data[p:p+len(roots)])):
                return False
        return True
    except (ValueError, struct.error):
        return False


def fixture(models, parents, robot_ids):
    data = build(models)
    struct.pack_into('<I', data, ROBOTS, len(robot_ids))
    for i, m in enumerate(robot_ids):
        struct.pack_into('<i', data, ROBOTS+4+i*STRIDE, m)
    for i, par in enumerate(parents):
        p = MODELS+4+i*DESCRIPTOR+PARENT_OFFSET
        data[p:p+len(par)] = bytes(par)
    return data


def independent(ranges, tails=()):
    blocks = [points(n, first)+tail+EOF for (first,n),tail in
              zip(ranges,tails or [b'']*len(ranges))]
    roots = []
    pos = 0
    for block in blocks:
        roots.append(pos)
        pos += len(block)
    return b''.join(blocks),tuple(roots),1


def call_chain(base, depth, leaf):
    """A chain of shared normal SUBCALL opcodes, each returning to EOF."""
    return base+(subcall(0,22)+EOF)*depth+leaf+EOF


def focused(old,new):
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        def trial(label, model, parents, robot_ids, accept, baseline=True):
            data = fixture([model],[parents],robot_ids)
            path.write_bytes(data)
            assert oracle(data)==accept,label
            if baseline:
                assert run(old,path)[0],label
            check(old,new,path,accept,label,stats)

        cases = [
            ('normal EOF', (EOF,(0,),0), [0], [], True),
            ('candidate EOF', (EOF,(0,),0), [255], [0], False),
            ('zero-gun signed model', (EOF,(0,),0), [255], [-1], False),
            ('zero-gun undeclared model', (EOF,(0,),0), [255], [1], False),
            ('zero-gun physical model', (EOF,(0,),0), [255], [85], False),
            ('normal 1000', (points(1000)+EOF,(0,),0), [0], [], True),
            ('candidate 201', (points(201)+EOF,(0,),0), [255], [0], False),
            ('candidate exact end', (points(200)+EOF,(0,),0), [255], [0], True),
            ('candidate last point', (points(1,199)+EOF,(0,),0), [255], [0], True),
            ('candidate first beyond', (points(1,200)+EOF,(0,),0), [255], [0], False),
            ('root parent not sentinel canonical', (points(1)+EOF,(0,),0), [1], [0], True),
            ('root self parent', (points(1)+EOF,(0,),0), [0], [0], False),
            ('adjacent roots', independent([(0,3),(3,2)]), [255,0], [0], True),
            ('overlap one slot', independent([(0,3),(2,2)]), [255,0], [0], False),
            ('same root twice', (points(1)+EOF,(0,0),0), [255,0], [0], False),
            ('child orphan', independent([(0,1),(1,1)]), [255,2], [0], False),
            ('child self parent', independent([(0,1),(1,1)]), [255,1], [0], False),
            ('root reactivated', independent([(0,1),(1,1)]), [1,0], [0], False),
            ('forward parent index', independent([(0,1),(1,1),(2,1)]), [255,2,0], [0], True),
            ('cycle unreachable from root', independent([(0,1),(1,1),(2,1)]), [255,2,1], [0], False),
            ('duplicate robot declarations', independent([(0,1)]), [255], [0,0], True),
            ('later high destination', (points(1,199)+points(1,999)+EOF,(0,),0), [255], [0], True),
            ('later source prefix overrun', (points(1,10)+points(2,998)+EOF,(0,),0), [255], [0], False),
            ('later physical source overrun', (points(1,199)+points(2)+EOF,(0,),0), [255], [0], False),
            ('normal large definition outside separate graph', (points(407)+EOF+points(1)+EOF,(len(points(407))+2,),0), [255], [0], True),
            ('triangle fan no padding needed', (points(4)+polygon((0,1,2,3),0)+EOF,(0,),1), [255], [0], True),
            ('shared child safe', (points(2)+sort(34,34)+EOF+points(2,998)+EOF,(0,),0), [255], [0], True),
            ('shared child exceeds source prefix', (points(1)+sort(34,34)+EOF+points(2,998)+EOF,(0,),0), [255], [0], False),
            ('second SORT branch exceeds prefix', (points(1)+sort(34,34+len(points(1))+2)+EOF+points(1)+EOF+points(2)+EOF,(0,),0), [255], [0], False),
            ('SUBCALL alternate source bounds', (points(1)+subcall(0,22)+EOF+points(2)+EOF,(0,),0), [255], [0], False),
            ('tail into declared root safe', (points(3)+points(2,3)+EOF,(0,len(points(3))),0), [255,0], [0], True),
            ('tail into declared root too long', (points(1)+points(2,1)+EOF,(0,len(points(1))),0), [255,0], [0], False),
        ]
        for label, model, parents, ids, accept in cases:
            trial(label,model,parents,ids,accept)

        # Four child edges fit exactly; a fifth edge overflows.
        for n in (5,6,10):
            parents = [255]+list(range(n-1))
            trial(('tree depth',n),independent([(i,1) for i in range(n)]),
                  parents,[0],n==5)

        # Morph instance context count combines tree edges with
        # per-root SUBCALL depth. Root 0 is not separately transformed.
        for tree_edges in (0,1,2,3,4):
            for calls in (0,1,2,3):
                n = tree_edges+1
                blocks = [points(1,i)+EOF for i in range(n-1)]
                blocks.append(call_chain(points(1,n-1),calls,points(1,999)))
                roots = tuple(sum(map(len,blocks[:j])) for j in range(n))
                model = b''.join(blocks),roots,0
                trial(('tree plus SUBCALL',tree_edges,calls),model,
                      [255]+list(range(n-1)),[0],tree_edges+1+calls<=5)

        # A shared child can be reached from two different separate
        # roots with different initialized lengths. The smaller fails.
        for count in (1,2):
            a=points(count,0)
            b=points(2,10)
            stream=a+subcall(0,22+len(b)+22)+EOF+b+subcall(0,22)+EOF+points(2,998)+EOF
            trial(('shared child across roots',count),
                  (stream,(0,len(a)+22),0),[255,0],[0],count==2)

        # Normal and robot model membership are independent.
        models = [(points(407)+EOF,(0,),0), (points(1)+EOF,(0,),0)]
        for ids,expected in (([1],True),([0],False),([1,0],False),([],True)):
            data=fixture(models,[[255],[255]],ids)
            path.write_bytes(data)
            assert oracle(data)==expected and run(old,path)[0]
            check(old,new,path,expected,('model membership',ids),stats)
    print(f'Focused morph: {sum(stats.values())} cases, {stats[True]} accepted, {stats[False]} rejected',flush=True)


def generated(old,new):
    rng=random.Random(152)
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        for case in range(400):
            n=rng.randrange(1,8)
            # Randomly select roots, initialized ranges, later source
            # counts, shared fan/SORT children and parent links.
            ranges=[]
            blocks=[]
            for i in range(n):
                first=rng.choice([i*8, i*8, rng.randrange(200), 196,199,200])
                count=rng.randrange(1,6)
                ranges.append((first,count))
                prefix=points(count,first)
                m=rng.randrange(1,6)
                child=points(m,990)+EOF
                style=rng.randrange(5)
                if style==0:
                    block=prefix+EOF
                elif style==1:
                    block=prefix+points(m,990)+EOF
                elif style==2:
                    block=prefix+sort(34,34)+EOF+child
                elif style==3:
                    block=prefix+subcall(0,22)+EOF+child
                else:
                    block=prefix+polygon((first,first,first))+EOF
                blocks.append(block)
            roots=tuple(sum(map(len,blocks[:j])) for j in range(n))
            parents=[255]+[rng.randrange(i) for i in range(1,n)]
            if rng.randrange(5)==0:
                parents[rng.randrange(n)]=rng.randrange(n+1)
            ids=[0] if rng.randrange(5) else []
            data=fixture([(b''.join(blocks),roots,0)],[parents],ids)
            path.write_bytes(data)
            assert run(old,path)[0],case
            check(old,new,path,oracle(data),('random',case),stats)
    print(f'Generated morph: {sum(stats.values())} cases, {stats[True]} accepted, {stats[False]} rejected',flush=True)


def reference_targets(old,new,original):
    data=bytearray(original)
    models=list(payloads(data))
    ids=robot_models(data,len(models))
    candidates=set(ids)
    stats=Counter()
    maxima=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert oracle(data) and run(old,path)[0]
        check(old,new,path,True,'unaltered reference',stats)
        def trial(label, off, fmt, val):
            b=struct.pack(fmt,val)
            old_bytes=data[off:off+len(b)]
            data[off:off+len(b)]=b
            try:
                with path.open('r+b') as f:
                    f.seek(off)
                    f.write(b)
                check(old,new,path,oracle(data),label,stats)
            finally:
                data[off:off+len(b)]=old_bytes
                with path.open('r+b') as f:
                    f.seek(off)
                    f.write(old_bytes)
        for i,m in enumerate(ids):
            off=ROBOTS+4+i*STRIDE
            for v in (-1,0,len(models)-1,len(models),85,m):
                trial(('robot model',i,v),off,'<i',v)
        pos=MODELS+4+DESCRIPTOR*len(models)
        for i,(payload,roots,nt) in enumerate(models):
            if i in candidates:
                o=MODELS+4+DESCRIPTOR*i
                cs,_=graph(payload,roots,nt)
                for j,p in enumerate(roots):
                    c=cs[p]
                    maxima['end']=max(maxima['end'],c.first+c.count)
                    parent=data[o+PARENT_OFFSET+j]
                    for v in sorted({0,j,len(roots)-1,len(roots),255,parent}):
                        trial(('parent',i,j,v),o+PARENT_OFFSET+j,'<B',v)
                    if c.op==7:
                        for v in sorted({0, max(0,199-c.count),200-c.count,201-c.count,200,999,65535,c.first}):
                            trial(('root first',i,j,v),pos+p+4,'<H',v)
            pos+=len(payload)
        assert path.read_bytes()==original and data==original
    print(f'Targeted reference: {sum(stats.values())} cases, {stats[True]} accepted, {stats[False]} rejected; max original candidate end {maxima["end"]}',flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args=p.parse_args()
    old,new=args.baseline.resolve(),args.reader.resolve()
    print('Normal-only synthetic matrix:',flush=True)
    matrix(old,new,glow_fixture(),oracle)
    focused(old,new)
    generated(old,new)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        matches=0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                reference_targets(old,new,data)
                print('General reference matrix:',flush=True)
                matrix(old,new,data,oracle)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
