#!/usr/bin/env python3
"""Read-only D1 Registered model-LOD and alternate-list inventory.

Mathematical threshold checks use exact Python integers, not a DOS
renderer or a simulation of overflow. Only numerical metadata and
aggregate command counts are printed; no original assets are exported.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import archive_entries
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR, read_layout, lod_chain
from inspect_d1_polygon_commands import payloads, graph, reachable
from verify_d1_eclip_basics import REFERENCE

ONE = 65536
INT_MAX = (1 << 31) - 1
SCALES = (2, 4, 5, 8, 16, 50)  # 5 is pre-menu initializer
WEAPONS, WEAPON_STRIDE = 57828, 115


def thresholds(chain, radii, scale):
    return tuple(k*scale*radii[i] for k,i in enumerate(chain[:-1], 1))


def select(chain, radii, scale, depth, flags=0):
    """Independent threshold model, with explicit non-overflowing domain."""
    if flags:
        return chain[0]
    for i,t in zip(chain, thresholds(chain,radii,scale)):
        if not 0 <= t <= INT_MAX:
            raise ValueError('threshold outside nonnegative signed 32-bit domain')
        if depth <= t:
            return i
    return chain[-1]


def weapon_refs(data, model_count):
    count, = struct.unpack_from('<I',data,WEAPONS)
    if count > 30:
        raise ValueError('weapon count')
    result = []
    for i in range(count):
        render,outer,inner = struct.unpack_from('<bbb',data,WEAPONS+4+i*WEAPON_STRIDE)
        if render != 2:
            continue
        if not 0 <= outer < model_count or not -1 <= inner < model_count:
            raise ValueError('weapon polygon model reference')
        result.append((i,outer,inner))
    return result


def list_outliers(models, chains):
    # Override caller initializes exactly the starting count in ten slots.
    # LOD can consume fewer but not more, including indirect descendants.
    return [i for i,chain in enumerate(chains) if models[i][0] > 10 or
            any(models[j][0] > models[i][0] for j in chain)]


def report(data):
    models,obj,ptr,ship,multi,_ = read_layout(data)
    n = len(models)
    if not 0 <= ship < n:
        raise ValueError('player ship model')
    radii = [struct.unpack_from('<i',data,MODELS+4+DESCRIPTOR*i+726)[0]
             for i in range(n)]
    chains = [list(lod_chain(models,i)) for i in range(n)]
    edges = [(i,c[1]) for i,c in enumerate(chains) if len(c)>1]
    parents = {j for _,j in edges}
    starts = [i for i,_ in edges if i not in parents]
    print('Models:',n,'links:',len(edges),'max chain:',max(map(len,chains)))
    print('Nonterminal chains by length:',dict(sorted(Counter(len(c) for c in chains if len(c)>1).items())))
    print('Maximal chains:')
    for i in starts:
        c=chains[i]
        print('  '+' -> '.join(map(str,c))+
              '; radii(raw)='+','.join(str(radii[j]) for j in c)+
              '; textures='+','.join(str(models[j][0]) for j in c))
    print('Nonforward links:',sum(j<=i for i,j in edges))
    print('Nonpositive radii (all / linked sources):',sum(r<=0 for r in radii),
          sum(radii[i]<=0 for i,_ in edges))
    print('Larger target radius:',sum(radii[j]>radii[i] for i,j in edges))
    print('Texture count changes (decrease / equal / increase):',
          *(sum(op(models[j][0],models[i][0]) for i,j in edges)
            for op in (lambda a,b:a<b,lambda a,b:a==b,lambda a,b:a>b)))
    print('Submodel count changes (edges):', end=' ')
    all_payloads=list(payloads(data))
    print(sum(len(all_payloads[i][1])!=len(all_payloads[j][1]) for i,j in edges))
    print('Payload byte size changes (decrease / equal / increase):',
          *(sum(op(len(all_payloads[j][0]),len(all_payloads[i][0])) for i,j in edges)
            for op in (lambda a,b:a<b,lambda a,b:a==b,lambda a,b:a>b)))
    print('Same texture-prefix IDs in normal initial lists:',sum(
        [obj[ptr[models[i][1]+k]] for k in range(min(models[i][0],models[j][0]))]==
        [obj[ptr[models[j][1]+k]] for k in range(min(models[i][0],models[j][0]))]
        for i,j in edges),'of',len(edges))
    # Distinguish the whole entry used by LOD from separately drawn roots.
    used=[]
    for payload,roots,nt in all_payloads:
        commands,_=graph(payload,roots,nt)
        used.append({commands[p].texture for p in reachable(commands,0)
                     if commands[p].texture>=0})
    print('Whole-entry texture slots beyond source initialized count:',
          sum(any(k>=models[i][0] for k in used[j]) for i,c in enumerate(chains) for j in c))
    print('Override starting-list outliers:',list_outliers(models,chains))
    largest=max(t for c in chains for t in thresholds(c,radii,max(SCALES)))
    bad=sum(t<0 or t>INT_MAX for c in chains for s in SCALES for t in thresholds(c,radii,s))
    nonincreasing=sum(any(b<=a for a,b in zip(ts,ts[1:])) for c in chains
                      for ts in (thresholds(c,radii,8),))
    print('Max threshold at scale 50 (raw):',largest,'outside signed domain:',bad)
    print('Chains with nonincreasing thresholds (scale 8):',nonincreasing)
    for i in starts:
        c=chains[i]
        if len(c)>2:
            ts=thresholds(c,radii,8)
            print('Scale 8 chain',c,'thresholds(raw)',ts)
    print('Ship chain:',chains[ship],'texture counts:',[models[j][0] for j in chains[ship]])
    print('Ship base count exactly 6:',models[ship][0]==6,
          'ship LOD counts <= 6:',all(models[j][0]<=6 for j in chains[ship]))
    print('Ship initial texture prefix matches across chain:',all(
        models[j][0]<=models[ship][0] and
        [obj[ptr[models[ship][1]+k]] for k in range(models[j][0])]==
        [obj[ptr[models[j][1]+k]] for k in range(models[j][0])]
        for j in chains[ship]))
    print('Network block first:',multi,'physical bounds:',0<=multi<=196)
    weapons=weapon_refs(data,n)
    print('Declared polygon weapons:',len(weapons),'inner models:',sum(inner>=0 for _,_,inner in weapons))
    count, = struct.unpack_from('<I',data,WEAPONS)
    nonpoly=[(i,*struct.unpack_from('<bbb',data,WEAPONS+4+i*WEAPON_STRIDE))
             for i in range(count) if i not in {w for w,_,_ in weapons}]
    print('Non-polygon slots with nonnegative inner (ID, render, outer, inner):',
          [t for t in nonpoly if t[3]>=0])
    for w,outer,inner in weapons:
        if inner>=0:
            print('  weapon',w,'outer',chains[outer],'inner',chains[inner],
                  'texture counts',models[outer][0],models[inner][0])


def self_test():
    checks=0
    def expect(ok):
        nonlocal checks
        assert ok
        checks+=1
    def rejects(fn,*args):
        nonlocal checks
        try:
            fn(*args)
        except ValueError:
            checks+=1
            return
        raise AssertionError('invalid synthetic case accepted')
    m=[(6,0,2),(4,6,3),(2,10,0)]
    c=list(lod_chain(m,0))
    r=[3*ONE,2*ONE,ONE]
    expect(c==[0,1,2])
    expect(thresholds(c,r,8)==(24*ONE,32*ONE))
    for depth,want in [(-ONE,0),(0,0),(24*ONE,0),(24*ONE+1,1),
                       (32*ONE,1),(32*ONE+1,2),(INT_MAX,2)]:
        expect(select(c,r,8,depth)==want)
        expect(select(c,r,8,depth,flags=1)==0)
    expect(thresholds(c[1:],r,8)==(16*ONE,))
    expect(select(c[1:],r,8,16*ONE+1)==2)
    # Radius shrinks enough to make the second threshold smaller.
    # The intermediate model has no interval in this chain.
    expect(select(c,[4*ONE,ONE,ONE],8,32*ONE)==0)
    expect(select(c,[4*ONE,ONE,ONE],8,32*ONE+1)==2)
    expect(list_outliers(m,[list(lod_chain(m,i)) for i in range(3)])==[])
    grow=[(2,0,2),(1,2,3),(3,3,0)]
    expect(list_outliers(grow,[list(lod_chain(grow,i)) for i in range(3)])==[0,1])
    expect(list_outliers([(11,0,0)],[[0]])==[0])
    expect(select([0],[INT_MAX],50,INT_MAX)==0) # no link, no multiplication
    rejects(select,c,[INT_MAX,ONE,ONE],50,0)
    rejects(select,c,[-1,ONE,ONE],8,0)
    expect(select(c,[INT_MAX,ONE,ONE],50,INT_MAX,1)==0)
    rejects(lambda: list(lod_chain([(0,0,2)],0)))
    rejects(lambda: list(lod_chain([(0,0,1)],0)))
    rejects(lambda: list(lod_chain([(0,0,2),(0,0,1)],0)))
    d=bytearray(WEAPONS+4+30*WEAPON_STRIDE)
    struct.pack_into('<I',d,WEAPONS,2)
    struct.pack_into('<bbb',d,WEAPONS+4,2,0,1)
    struct.pack_into('<bbb',d,WEAPONS+4+WEAPON_STRIDE,1,127,127)
    expect(weapon_refs(d,3)==[(0,0,1)])
    struct.pack_into('<b',d,WEAPONS+6,-1)
    expect(weapon_refs(d,3)==[(0,0,-1)])
    struct.pack_into('<b',d,WEAPONS+6,3)
    rejects(weapon_refs,d,3)
    struct.pack_into('<b',d,WEAPONS+6,-2)
    rejects(weapon_refs,d,3)
    print(f'PASS: {checks} synthetic LOD, alternate-list and weapon-reference checks')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test',action='store_true')
    g=p.add_mutually_exclusive_group()
    g.add_argument('--archive',type=Path)
    g.add_argument('--pig',type=Path)
    a=p.parse_args()
    if not (a.self_test or a.archive or a.pig):
        p.error('provide --self-test and/or a reference input')
    if a.self_test:
        self_test()
    if a.pig:
        data=a.pig.read_bytes()
        if hashlib.sha256(data).hexdigest()!=REFERENCE:
            raise ValueError('not the known Registered reference PIG')
        report(data)
        assert hashlib.sha256(a.pig.read_bytes()).hexdigest()==REFERENCE
        print('Reference SHA-256 unchanged')
    if a.archive:
        before=hashlib.sha256(a.archive.read_bytes()).digest()
        matches=0
        for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                report(data)
        if not matches or hashlib.sha256(a.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
