#!/usr/bin/env python3
"""Verify normal polygon execution budgets against #145's DAG summaries.

The merged #148 reader supplies every earlier predicate. Compare
per-instruction Python summaries and direct small-graph execution to
the C89 segmented summaries. No original bytes are exported.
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
    EOF, graph, payloads, points, sort, subcall, summarize,
)
from verify_d1_eclip_basics import REFERENCE
from verify_d1_point_definitions import random_program, synthetic as flow_fixture
from verify_d1_polygon_commands import build, matrix
from verify_d1_sound_directory import check, run

EXECUTIONS = 65536
CALLS = 64
INSTANCE_SLOTS = 5


@lru_cache(maxsize=512)
def model_ok(payload, roots, textures):
    try:
        cs, _ = graph(payload, roots, textures)
        summaries = summarize(cs)
        for p, external in [(0,1), *((r,2) for r in roots)]:
            _,cost,depth,inst = summaries[p]
            if cost>EXECUTIONS or depth>CALLS or inst+external>INSTANCE_SLOTS:
                return False
        return True
    except (ValueError, struct.error):
        return False


def oracle(data):
    try:
        return all(model_ok(*model) for model in payloads(bytes(data)))
    except (ValueError, struct.error):
        return False


def subchain(depth, prefix=0, separate=0):
    return bytes(prefix)+(subcall(0,22)+EOF)*depth+EOF,(separate,),0


def sortchain(depth, prefix=0):
    glow = struct.pack('<2H',8,0)
    return (glow if prefix else b'')+(sort(36,34)+EOF+EOF)*depth+EOF,(prefix,),0


def expanded(pad):
    glow = struct.pack('<2H',8,0)
    # C(0)=2, C(k)=2+2*C(k-1); 14 levels give 65534.
    return (sort(34+4*pad,34+4*pad)+glow*pad+EOF+
            (sort(34,34)+EOF)*13+glow+EOF),(0,),0


def synthetic():
    # Reuse all four point-flow models; add exact boundary shapes.
    models=list(payloads(bytes(flow_fixture())))
    models.extend((subchain(4,0,22),sortchain(64,4),expanded(2)))
    return build(models)


def direct(cs, root):
    """Independent expanded trace for *small* generated programs only.
    Count actual visits and active contexts, not graph summaries.
    Both orders have identical cost/peak because each child returns
    before its sibling executes. Test both global order choices.
    """
    def simulate(reverse):
        cost = depth = inst = 0
        def execute(pc, nested, contexts):
            nonlocal cost,depth,inst
            depth=max(depth,nested)
            inst=max(inst,contexts)
            while True:
                cmd=cs[pc]
                cost+=1
                if not cmd.op:
                    return
                for a in (cmd.calls[::-1] if reverse else cmd.calls):
                    execute(a,nested+1,contexts+(cmd.op==6))
                pc+=cmd.size
        execute(root,0,0)
        return cost,depth,inst
    a,b=simulate(False),simulate(True)
    assert a==b
    return a


def generated(old,new):
    stats=Counter()
    rng=random.Random(149)
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        def trial(label, model, expected, old_accepts=None):
            data=build([model])
            path.write_bytes(data)
            assert oracle(data)==expected, label
            if old_accepts is not None:
                assert run(old,path)[0]==old_accepts,label
            check(old,new,path,expected,label,stats)

        for i in range(300):
            payload,roots,nt=random_program(rng)
            cs,_=graph(payload,roots,nt)
            ss=summarize(cs)
            expected=True
            for p,outer in [(0,1),*((r,2) for r in roots)]:
                cost,depth,inst=direct(cs,p)
                assert (cost,depth,inst)==ss[p][1:]
                expected &= cost<=EXECUTIONS and depth<=CALLS and inst+outer<=INSTANCE_SLOTS
            trial(('generated',i),(payload,roots,nt),expected)

        cases=(
            ('full/separate alias at depth three',subchain(3),True),
            ('whole four, separate three',subchain(4,0,22),True),
            ('full/separate alias at depth four',subchain(4),False),
            ('whole five, separate three',subchain(5,0,44),False),
            ('separate only three',subchain(3,2,2),True),
            ('separate only four',subchain(4,2,2),False),
            ('64 nested sort calls',sortchain(64),True),
            ('65 nested sort calls',sortchain(65),False),
            ('tail continuation, 64 nested calls',sortchain(64,4),True),
            ('65536 expanded commands',expanded(2),True),
            ('65537 expanded commands',expanded(3),False),
            ('shared exponential child',((sort(34,34)+EOF)*64+points(1)+EOF,(0,),0),False),
            ('returning sibling instances',
             (subcall(0,42)+subcall(0,22)+EOF+(subcall(0,22)+EOF)*2+EOF,(0,),0),True),
            # An EOF-only target has empty point sets but cost one.
            # Both calls and the tail continuation execute it.
            ('three uses of same suffix',(sort(32,32)+EOF,(0,32),0),True),
            # Mix SORT (depth only) and SUBCALL (both depths) in the
            # same chain; 63+1 calls, but just one instance.
            ('mixed 64',((sort(36,34)+EOF+EOF)*63+subcall(0,22)+EOF+EOF,(0,),0),True),
            ('mixed 65',((sort(36,34)+EOF+EOF)*64+subcall(0,22)+EOF+EOF,(0,),0),False),
        )
        for label,model,expected in cases:
            trial(label,model,expected,True)
    print(f'Generated DAGs and execution limits: {sum(stats.values())} trials: '
          f'{stats[True]} accepted, {stats[False]} rejected',flush=True)


def inventory(data):
    whole=[0,0,0]
    separate=[0,0,0]
    for payload,roots,nt in payloads(data):
        cs,_=graph(payload,roots,nt)
        ss=summarize(cs)
        for j,value in enumerate(ss[0][1:]):
            whole[j]=max(whole[j],value)
        for r in roots:
            for j,value in enumerate(ss[r][1:]):
                separate[j]=max(separate[j],value)
    print(f'Maximum executed commands / nested calls / nested instances: '
          f'whole {whole}; separate {separate}',flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args=p.parse_args()
    old,new=args.baseline.resolve(),args.reader.resolve()
    print('Synthetic execution PIG:',flush=True)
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
                inventory(data)
                matrix(old,new,data,oracle)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
