#!/usr/bin/env python3
"""Verify normal scalar GLOW safety using per-instruction set relations.

Merged #149 supplies all earlier predicates. The independent Python
oracle uses reverse command order and sets, plus direct small-DAG
execution with concrete unsigned operands and both facing outcomes.
Private PIG mutations are limited to restored temporary copies.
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
from inspect_d1_polygon_commands import (
    EOF, MODELS, DESCRIPTOR, graph, payloads, points, polygon, rod, sort, subcall,
)
from verify_d1_eclip_basics import REFERENCE
from verify_d1_polygon_commands import build, matrix
from verify_d1_polygon_execution import synthetic as execution_fixture
from verify_d1_sound_directory import check, run

OFF, ZERO, BAD, ERROR = -1, 0, 1, -2
STATES = (OFF,ZERO,BAD)


def summaries(cs):
    def advance(values, relation):
        return frozenset(x for v in values
                         for x in ({ERROR} if v==ERROR else relation[v]))
    ss={}
    for pc,c in sorted(cs.items(),reverse=True):
        relation={}
        for incoming in STATES:
            out={incoming}
            if c.op==8:
                out={ZERO if c.glow==0 else BAD}
            elif c.op==3:
                out.add(ERROR if incoming==BAD else OFF)
            elif c.calls:
                out=set()
                orders=(c.calls,c.calls[::-1]) if len(c.calls)==2 else (c.calls,)
                for order in orders:
                    current={incoming}
                    for target in order:
                        current=advance(current,ss[target])
                    out.update(current)
            relation[incoming]=advance(out,ss[pc+c.size]) if c.op else frozenset(out)
        ss[pc]=relation
    return ss


@lru_cache(maxsize=512)
def model_ok(payload,roots,textures):
    try:
        cs,_=graph(payload,roots,textures)
        ss=summaries(cs)
        return all(ERROR not in ss[p][OFF] for p in {0,*roots})
    except (ValueError,struct.error):
        return False


def oracle(data):
    try:
        return all(model_ok(*m) for m in payloads(bytes(data)))
    except (ValueError,struct.error):
        return False


def glow(n):
    return struct.pack('<2H',8,n)


def synthetic():
    models=[]
    # Same prior execution fixture, change its intentionally bad
    # consumed GLOW to zero so the tightened matrix starts valid.
    for payload,roots,nt in payloads(bytes(execution_fixture())):
        cs,_=graph(payload,roots,nt)
        data=bytearray(payload)
        for pc,c in cs.items():
            if c.op==8 and c.glow:
                struct.pack_into('<H',data,pc+2,0)
        models.append((bytes(data),roots,nt))
    tex=polygon((0,0,0),0)
    prefix=points(1)
    a,b=glow(0)+EOF,tex+EOF
    models.extend((
        (prefix+glow(65535)+glow(0)+tex+EOF,(0,),1),
        (prefix+sort(34,34+len(a))+EOF+a+b,(0,),1),
        (prefix+sort(34,34)+EOF+tex+glow(0)+EOF,(0,),1),
        (glow(65535)+EOF+prefix+tex+EOF,(6,),1),
    ))
    return build(models)


def direct(cs,root,incoming,enabled=True):
    """Explore actual operand values and all per-call SORT/facing
    outcomes on small synthetic DAGs. No abstract-state summaries.
    """
    @lru_cache(maxsize=None)
    def execute(pc,state):
        if state==ERROR:
            return frozenset((ERROR,))
        c=cs[pc]
        if not c.op:
            return frozenset((state,))
        out={state}
        if c.op==8 and enabled:
            out={c.glow}
        elif c.op==3:
            if state==OFF or state==0:
                out.add(OFF)
            else:
                out.add(ERROR)
        elif c.calls:
            out=set()
            orders=(c.calls,c.calls[::-1]) if len(c.calls)==2 else (c.calls,)
            for order in orders:
                possibilities={state}
                for target in order:
                    possibilities={r for v in possibilities for r in execute(target,v)}
                out.update(possibilities)
        return frozenset(r for v in out for r in execute(pc+c.size,v))
    return execute(root,incoming)


def abstract(values):
    return frozenset(v if v in (OFF,ZERO,ERROR) else BAD for v in values)


def random_program(rng):
    # Five blocks with valid independent point definitions so the
    # glow predicate is isolated from the earlier point-flow rule.
    items=(glow(0),glow(1),glow(32768),glow(65535),
           polygon((0,0,0),0),polygon((0,0,0)),rod(0))
    blocks,offsets,children,call_positions=[],[],[],[]
    pos=0
    for i in range(5):
        offsets.append(pos)
        prefix=points(1)+b''.join(rng.choice(items) for _ in range(rng.randrange(4)))
        suffix=b''.join(rng.choice(items) for _ in range(rng.randrange(4)))
        n=rng.randrange(3) if i<4 else 0
        targets=tuple(rng.randrange(i+1,5) for _ in range(n))
        children.append(targets)
        call_positions.append(len(prefix))
        block=prefix+bytes(20 if n==1 else 32 if n==2 else 0)+suffix+EOF
        blocks.append(bytearray(block))
        pos+=len(block)
    for i,targets in enumerate(children):
        start=call_positions[i]
        deltas=tuple(offsets[t]-offsets[i]-start for t in targets)
        cmd=sort(*deltas) if len(deltas)==2 else subcall(0,*deltas) if deltas else b''
        blocks[i][start:start+len(cmd)]=cmd
    roots=(0,offsets[rng.randrange(5)]) if rng.randrange(3)==0 else (0,)
    return b''.join(blocks),roots,1


def generated(old,new):
    stats=Counter()
    rng=random.Random(150)
    prefix,tex=points(1),polygon((0,0,0),0)
    a,b=glow(1)+EOF,tex+EOF
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        def trial(label,model,expected,baseline_required=False):
            data=build([model])
            path.write_bytes(data)
            assert oracle(data)==expected,label
            if baseline_required:
                assert run(old,path)[0],label
            check(old,new,path,expected,label,stats)

        for i in range(350):
            payload,roots,nt=random_program(rng)
            cs,_=graph(payload,roots,nt)
            ss=summaries(cs)
            expected=True
            for p in {0,*roots}:
                for incoming in (OFF,0,1,65535):
                    result=abstract(direct(cs,p,incoming))
                    key=incoming if incoming in (OFF,ZERO) else BAD
                    assert result==ss[p][key],(i,p,incoming)
                assert direct(cs,p,OFF,False)=={OFF}
                expected &= ERROR not in ss[p][OFF]
            trial(('generated',i),(payload,roots,nt),expected)

        cases=(
            ('zero scalar',prefix+glow(0)+tex+EOF,(0,),True),
            ('positive index',prefix+glow(1)+tex+EOF,(0,),False),
            ('unsigned high bit',prefix+glow(32768)+tex+EOF,(0,),False),
            ('not signed sentinel',prefix+glow(65535)+tex+EOF,(0,),False),
            ('unused at EOF',glow(65535)+EOF,(0,),True),
            ('overwritten before read',prefix+glow(65535)+glow(0)+tex+EOF,(0,),True),
            ('error not erased',prefix+glow(1)+tex+glow(0)+EOF,(0,),False),
            ('flat and rod do not consume',prefix+glow(1)+polygon((0,0,0))+rod(0)+EOF,(0,),True),
            ('glow survives flat and rod',prefix+glow(1)+polygon((0,0,0))+rod(0)+tex+EOF,(0,),False),
            ('child sets pending',prefix+subcall(0,22+len(tex))+tex+EOF+a,(0,),False),
            ('child reads pending',prefix+glow(1)+subcall(0,22)+EOF+b,(0,),False),
            ('sort A then B',prefix+sort(34,34+len(a))+EOF+a+b,(0,),False),
            ('sort B then A',prefix+sort(34+len(a),34)+EOF+a+b,(0,),False),
            ('both orders overwrite before consumption',
             prefix+sort(34,34+len(a))+EOF+a+glow(0)+b,(0,),True),
            ('child twice',prefix+sort(34,34)+EOF+tex+glow(1)+EOF,(0,),False),
            ('child once',prefix+sort(34,32)+EOF+tex+glow(1)+EOF,(0,),True),
            ('tail does not reset',glow(1)+prefix+tex+EOF,(4,),False),
            ('entry resets',glow(65535)+EOF+prefix+tex+EOF,(6,),True),
            # 14 doubled-call levels, fewer than 65536 expanded
            # opcodes; the bad index is only returned/overwritten.
            ('shared glow-only list',(sort(34,34)+EOF)*14+glow(65535)+EOF,(0,),True),
        )
        for label,payload,roots,expected in cases:
            trial(label,(payload,roots,1),expected,True)
    print(f'Generated DAGs and targeted glow cases: {sum(stats.values())} trials: '
          f'{stats[True]} accepted, {stats[False]} rejected',flush=True)


def inventory_and_targets(old,new,original):
    data=bytearray(original)
    models=list(payloads(bytes(data)))
    pos=MODELS+4+DESCRIPTOR*len(models)
    locations=[]
    inventory=Counter()
    for payload,roots,nt in models:
        cs,_=graph(payload,roots,nt)
        ss=summaries(cs)
        inventory['models containing GLOW']+=any(c.op==8 for c in cs.values())
        for pc,c in sorted(cs.items()):
            if c.op==8:
                locations.append(pos+pc+2)
                inventory[f'GLOW operand {c.glow}']+=1
        for kind,entries in (('whole',(0,)),('separate',roots)):
            for p in entries:
                outcomes=ss[p][OFF]
                inventory[f'{kind} entries possibly leaving zero pending']+=ZERO in outcomes
                inventory[f'{kind} entries possibly leaving invalid pending']+=BAD in outcomes
                inventory[f'{kind} entries with possible error']+=ERROR in outcomes
        pos+=len(payload)
    print(dict(sorted(inventory.items())),flush=True)
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        path.write_bytes(data)
        for loc in locations:
            saved=data[loc:loc+2]
            try:
                for v in (0,1,32767,32768,65535):
                    word=struct.pack('<H',v)
                    data[loc:loc+2]=word
                    with path.open('r+b') as f:
                        f.seek(loc)
                        f.write(word)
                    assert run(old,path)[0]
                    check(old,new,path,oracle(data),('glow operand',loc,v),stats)
            finally:
                data[loc:loc+2]=saved
                with path.open('r+b') as f:
                    f.seek(loc)
                    f.write(saved)
        assert data==original and path.read_bytes()==original
    print(f'All {len(locations)} reference GLOW operands: {sum(stats.values())} targeted '
          f'trials: {stats[True]} accepted, {stats[False]} rejected',flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args=p.parse_args()
    old,new=args.baseline.resolve(),args.reader.resolve()
    print('Synthetic glow PIG:',flush=True)
    matrix(old,new,synthetic(),oracle)
    generated(old,new)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        matches=0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                print('Fingerprint-matched PIG:',flush=True)
                inventory_and_targets(old,new,data)
                matrix(old,new,data,oracle)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
