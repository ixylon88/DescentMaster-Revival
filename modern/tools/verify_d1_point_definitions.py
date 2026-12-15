#!/usr/bin/env python3
"""Normal point-definition differential tests against the #145 model.

The old reader supplies structural constraints. Python's per-instruction
reverse summaries and interval lifetimes are independent of the C89
entry-segment traversal and reference-counted slot pool.
"""
import argparse
from collections import Counter, defaultdict
from functools import lru_cache
import hashlib
from pathlib import Path
import random
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_polygon_commands import (
    EOF, graph, payloads, points, polygon, rod, sort, subcall, summarize,
)
from verify_d1_eclip_basics import REFERENCE
from verify_d1_polygon_commands import build, matrix
from verify_d1_sound_directory import check, run


def lifetimes(cs, roots, summaries):
    entries = {0, *roots, *(a for c in cs.values() for a in c.calls)}
    # The owner is the preceding entry. A call or a continuation into
    # another entry is a use by that owner. Last use in descending order
    # is the lowest-address consumer; repeated edges have same lifetime.
    consumers = defaultdict(set)
    for p, c in sorted(cs.items()):
        if p in entries:
            owner = p
        for a in c.calls:
            consumers[a].add(owner)
        if c.op and p+c.size in entries:
            consumers[p+c.size].add(owner)
    releases = Counter()
    for a, owners in consumers.items():
        if any(summaries[a][0]):
            releases[min(owners)] += 1
    live = maximum = 0
    for a in sorted(entries, reverse=True):
        live -= releases[a]
        assert live >= 0
        if consumers[a] and any(summaries[a][0]):
            live += 1
        maximum = max(maximum, live)
    assert live == 0
    return len(entries), maximum


@lru_cache(maxsize=512)
def model_ok(payload, roots, textures):
    try:
        cs, _ = graph(payload, roots, textures)
        ss = summarize(cs)
        if any(ss[p][0][0] for p in {0, *roots}):
            return False
        entries, live = lifetimes(cs, roots, ss)
        return entries <= 256 and live <= 32
    except (ValueError, struct.error):
        return False


def oracle(data):
    try:
        return all(model_ok(*m) for m in payloads(bytes(data)))
    except (ValueError, struct.error):
        return False


def synthetic():
    # Figure: prefix defines the points needed by either SORT order.
    figure = points(3,0)+sort(34,76)+EOF+points(3)+EOF+polygon((0,1,2))+EOF
    # Both call branches and the continuation consume the same suffix.
    shared = sort(32,32)+points(1)+EOF
    # Two children define different point ranges for a textured polygon
    # in the caller's continuation, with independently valid child entry.
    poly = polygon((997,998,999),0)
    a, b = points(1,997)+EOF, points(2,998)+EOF
    union = sort(34+len(poly),34+len(poly)+len(a))+poly+EOF+a+b
    misc = subcall(9,24)+EOF+b'\xff\xff'+points(4,996)+rod(1)
    misc += struct.pack('<2H',8,65535)+polygon((996,997,998,999),1)+EOF
    return build([(figure,(0,78),0), (shared,(0,32),0),
                  (union,(0,34+len(poly)),1), (misc,(24,0),2)])


def explicit(cs, root):
    """Execute small synthetic DAGs directly for both SORT orders.
    No required/defined summary composition; start with empty slots.
    On success the output set is independent of sort order.
    """
    def execute(pc, defined):
        while True:
            c = cs[pc]
            if not c.op:
                return defined
            if any(not defined & (1 << v) for v in c.vertices):
                return None
            if c.op in (1,7):
                defined |= ((1 << c.count)-1) << c.first
            if c.calls:
                outcomes = []
                orders = (c.calls, c.calls[::-1]) if len(c.calls)==2 else (c.calls,)
                for order in orders:
                    current = defined
                    for target in order:
                        current = execute(target, current)
                        if current is None:
                            return None
                    outcomes.append(current)
                assert all(x == outcomes[0] for x in outcomes)
                defined = outcomes[0]
            pc += c.size
    return execute(root,0) is not None


def random_program(rng):
    """Six independent synthetic blocks, only forward call targets.
    Layout is constructed from lengths before relative offsets are set.
    """
    blocks = []
    children = []
    offsets = []
    calls = []
    pos = 0
    for i in range(6):
        offsets.append(pos)
        prefix = points(8,0) if i==0 and rng.randrange(3)==0 else b''
        if rng.randrange(3):
            prefix += points(rng.randrange(1,5),rng.randrange(5))
        if rng.randrange(3)==0:
            prefix += polygon(tuple(rng.randrange(8) for _ in range(3)))
        suffix = polygon(tuple(rng.randrange(8) for _ in range(3))) if rng.randrange(2) else b''
        choice = rng.randrange(3) if i<5 else 0
        targets = tuple(rng.randrange(i+1,6) for _ in range(choice))
        children.append(targets)
        calls.append(pos+len(prefix))
        block = prefix+bytes(20 if choice==1 else 32 if choice==2 else 0)+suffix+EOF
        blocks.append(bytearray(block))
        pos += len(block)
    for i, targets in enumerate(children):
        deltas = tuple(offsets[t]-calls[i] for t in targets)
        cmd = sort(*deltas) if len(deltas)==2 else subcall(0,*deltas) if deltas else b''
        start = calls[i]-offsets[i]
        blocks[i][start:start+len(cmd)] = cmd
    roots = (0,offsets[rng.randrange(6)]) if rng.randrange(3)==0 else (0,)
    return b''.join(blocks),roots,0


def generated(old,new):
    stats = Counter()
    rng = random.Random(148)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        for i in range(300):
            payload,roots,nt = random_program(rng)
            cs,_ = graph(payload,roots,nt)
            expected = all(explicit(cs,p) for p in {0,*roots})
            assert expected == model_ok(payload,roots,nt)
            path.write_bytes(build([(payload,roots,nt)]))
            assert run(old,path)[0]
            check(old,new,path,expected,('generated',i),stats)
        # Shared double calls have exponentially many executions but a
        # small graph. The nonempty leaf summary is reused, not expanded.
        data=build([((sort(34,34)+EOF)*64+points(1)+EOF,(0,),0)])
        path.write_bytes(data)
        assert run(old,path)[0] and oracle(data)
        check(old,new,path,True,'exponential shared calls',stats)
        # 256 vs 257 memoized entries, and 32 vs 33 simultaneously
        # live nonempty summaries. Baseline has no such policy.
        for n in (256,257):
            stream=(subcall(0,22)+EOF)*(n-1)+EOF
            data=build([(stream,(0,),0)])
            path.write_bytes(data)
            assert run(old,path)[0] and oracle(data)==(n==256)
            check(old,new,path,n==256,('entry capacity',n),stats)
        for n in (32,33):
            child=points(1)+EOF
            stream=b''.join(subcall(0,20*n+2+(len(child)-20)*i)
                            for i in range(n))+EOF+child*n
            data=build([(stream,(0,),0)])
            path.write_bytes(data)
            assert run(old,path)[0] and oracle(data)==(n==32)
            check(old,new,path,n==32,('live capacity',n),stats)
    print(f'Generated DAGs and policy boundaries: {sum(stats.values())} trials: '
          f'{stats[True]} accepted, {stats[False]} rejected',flush=True)


def inventory(data):
    models = list(payloads(data))
    counts = [lifetimes(cs,roots,summarize(cs))
              for payload,roots,nt in models for cs,_ in [graph(payload,roots,nt)]]
    print(f'{len(models)} models; maximum entry count {max(x[0] for x in counts)}; '
          f'maximum live nonempty summaries {max(x[1] for x in counts)}',flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args=p.parse_args()
    old,new=args.baseline.resolve(),args.reader.resolve()
    print('Synthetic must-define PIG:',flush=True)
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
