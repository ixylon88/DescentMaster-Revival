#!/usr/bin/env python3
"""Read-only D1 Registered polygon command inventory and structural model.

Independent command decoder derived from 3D/INTERP.ASM. Reports aggregate
counts, not model geometry or raw data. The must-define analysis models
normal drawing, not transforms, visibility, morphing or cache lifetime.
"""
import argparse
from collections import Counter
from dataclasses import dataclass
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import archive_entries
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR, read_layout
from verify_d1_eclip_basics import REFERENCE

NAMES = ('EOF', 'DEFPOINTS', 'FLATPOLY', 'TMAPPOLY', 'SORTNORM',
         'RODBM', 'SUBCALL', 'DEFP_START', 'GLOW')
POINTS = 1000
POLY_CAPACITY = 25
ANGLE_CAPACITY = 10
MORPH_CAPACITY = 200
COST_CAP = (1 << 63) - 1


@dataclass(frozen=True)
class Command:
    op: int
    size: int
    count: int = 0
    first: int = 0
    vertices: tuple = ()
    calls: tuple = ()
    texture: int = -1
    angle: int = -1
    glow: int = -1


def decode(data, off, textures):
    def need(size):
        if not 0 <= off <= len(data)-size:
            raise ValueError('truncated command')
    def word(rel):
        need(rel+2)
        return struct.unpack_from('<H', data, off+rel)[0]
    def target(rel):
        delta = word(rel)
        if not delta or off+delta > len(data)-2:
            raise ValueError('non-forward or out-of-range call')
        return off+delta

    op = word(0)
    if op == 0:
        return Command(op, 2)
    if op in (1, 7):
        n = word(2)
        first = word(4) if op == 7 else 0
        if not 1 <= n <= POINTS or first >= POINTS or n > POINTS-first:
            raise ValueError('point definition outside physical table')
        size = (8 if op == 7 else 4)+12*n
        need(size)
        return Command(op, size, count=n, first=first)
    if op in (2, 3):
        n = word(2)
        if not 3 <= n <= POLY_CAPACITY:
            raise ValueError('polygon vertex count')
        base = 30+2*((n & ~1)+1)
        size = base+12*n if op == 3 else base
        need(size)
        vertices = struct.unpack_from(f'<{n}H', data, off+30)
        if any(i >= POINTS for i in vertices):
            raise ValueError('polygon point outside physical table')
        t = word(28) if op == 3 else -1
        if t >= textures:
            raise ValueError('polygon texture outside local list')
        return Command(op,size,count=n,vertices=vertices,texture=t)
    if op == 4:
        need(32)
        return Command(op,32,calls=(target(28),target(30)))
    if op == 5:
        need(36)
        t = word(2)
        if t >= textures:
            raise ValueError('rod texture outside local list')
        return Command(op,36,texture=t)
    if op == 6:
        need(20)
        angle = word(2)
        if angle >= ANGLE_CAPACITY:
            raise ValueError('subcall animation angle outside physical table')
        return Command(op,20,calls=(target(16),),angle=angle)
    if op == 8:
        return Command(op,4,glow=word(2))
    raise ValueError('unknown polygon command')


def graph(data, roots, textures):
    """Follow entry points and both call/continuation edges once.
    A positive displacement and positive instruction size imply a DAG.
    Overlapping decoded spans are a structural ambiguity, not padding.
    """
    if not roots or not 0 <= textures <= 50:
        raise ValueError('invalid model root/texture count')
    work = list(set((0,*roots)))
    commands = {}
    while work:
        off = work.pop()
        if off in commands:
            continue
        cmd = decode(data, off, textures)
        commands[off] = cmd
        work.extend(cmd.calls)
        if cmd.op:
            work.append(off+cmd.size)
    end = 0
    gaps = []
    for off,cmd in sorted(commands.items()):
        if off < end:
            raise ValueError('overlapping command spans')
        if off > end:
            gaps.append(off-end)
        end = off+cmd.size
    if end < len(data):
        gaps.append(len(data)-end)
    return commands,gaps


def reachable(commands, root):
    work = [root]
    seen = set()
    while work:
        off = work.pop()
        if off in seen:
            continue
        seen.add(off)
        cmd = commands[off]
        work.extend(cmd.calls)
        if cmd.op:
            work.append(off+cmd.size)
    return seen


def compose(a,b):
    """Sequential must-define summaries: (required incoming, defined)."""
    ra,da = a
    rb,db = b
    return ra | (rb & ~da), da | db


def summarize(commands):
    """Summaries in reverse byte order. SORTNORM runs both child lists
    in either order; SUBCALL only runs one. EOF returns to its caller.
    Cost counts repeated calls, capped to keep hostile graphs bounded.
    Depth counts nested calls, not tail jumps; instance depth counts
    only SUBCALL-created contexts, not the caller's external context.
    """
    summaries = {}
    for off,cmd in sorted(commands.items(),reverse=True):
        if not cmd.op:
            summaries[off] = ((0,0),1,0,0)
            continue
        next_summary,cost,depth,inst = summaries[off+cmd.size]
        local = (sum(1 << i for i in set(cmd.vertices)),
                 ((1 << cmd.count)-1) << cmd.first if cmd.op in (1,7) else 0)
        if len(cmd.calls)==2:
            front,back = (summaries[p][0] for p in cmd.calls)
            a,b = compose(front,back),compose(back,front)
            local = compose(local,(a[0]|b[0],a[1]|b[1]))
        elif cmd.calls:
            local = compose(local,summaries[cmd.calls[0]][0])
        cost = min(COST_CAP,1+cost+sum(summaries[p][1] for p in cmd.calls))
        for p in cmd.calls:
            depth = max(depth,1+summaries[p][2])
            inst = max(inst,(cmd.op==6)+summaries[p][3])
        summaries[off] = (compose(local,next_summary),cost,depth,inst)
    return summaries


def payloads(data):
    models,_,_,_,_,tail = read_layout(data)
    pos = MODELS+4+DESCRIPTOR*len(models)
    for i,(nt,_,_) in enumerate(models):
        o = MODELS+4+DESCRIPTOR*i
        count,size = struct.unpack_from('<ii',data,o)
        if not 1 <= count <= 10 or not 1 <= size <= tail-pos:
            raise ValueError('descriptor/payload bounds')
        roots = struct.unpack_from(f'<{count}i',data,o+12)
        yield data[pos:pos+size], roots, nt
        pos += size
    if pos != tail:
        raise ValueError('payload tail mismatch')


def report(data):
    counts, stats, maxima = Counter(),Counter(),Counter()
    for payload,roots,nt in payloads(data):
        cs,gaps = graph(payload,roots,nt)
        summaries = summarize(cs)
        stats['models'] += 1
        stats['declared submodel roots'] += len(roots)
        stats['root[0] != 0'] += roots[0]!=0
        stats['repeated root addresses'] += len(roots)-len(set(roots))
        stats['payload bytes'] += len(payload)
        stats['gap bytes'] += sum(gaps)
        stats['gap runs'] += len(gaps)
        stats['models with gaps'] += bool(gaps)
        maxima['payload bytes per model'] = max(maxima['payload bytes per model'],len(payload))
        maxima['unique commands per model'] = max(maxima['unique commands per model'],len(cs))
        maxima['submodels per model'] = max(maxima['submodels per model'],len(roots))
        stats['full root missing definitions'] += bool(summaries[0][0][0])
        full = reachable(cs,0)
        stats['commands only reachable from separate roots'] += len(cs)-len(full)
        stats['declared roots not reachable from full root'] += sum(p not in full for p in roots)
        stats['full root entry '+NAMES[cs[0].op]] += 1
        stats['full entries with repeated command execution'] += summaries[0][1]>len(full)
        stats['two-byte gap runs'] += sum(n==2 for n in gaps)
        stats['trailing gap bytes'] += len(payload)-max(p+c.size for p,c in cs.items())
        root_summaries = [summaries[p] for p in roots]
        stats['submodel roots missing definitions'] += sum(bool(s[0][0]) for s in root_summaries)
        stats['submodel roots not starting with point definition'] += sum(cs[p].op not in (1,7) for p in roots)
        stats['root point definitions beyond morph capacity'] += sum(
            cs[p].op in (1,7) and cs[p].first+cs[p].count>MORPH_CAPACITY for p in roots)
        stats['root point definitions exactly at morph capacity'] += sum(
            cs[p].op in (1,7) and cs[p].first+cs[p].count==MORPH_CAPACITY for p in roots)
        for _,cost,depth,inst in [summaries[0],*root_summaries]:
            maxima['executed commands per entry'] = max(maxima['executed commands per entry'],cost)
            maxima['nested calls per entry'] = max(maxima['nested calls per entry'],depth)
            maxima['nested SUBCALL contexts per entry'] = max(maxima['nested SUBCALL contexts per entry'],inst)
        maxima['SUBCALL contexts from full root'] = max(maxima['SUBCALL contexts from full root'],summaries[0][3])
        maxima['SUBCALL contexts from separate roots'] = max(maxima['SUBCALL contexts from separate roots'],max(s[3] for s in root_summaries))
        if nt:
            t = [c.texture for c in cs.values() if c.texture>=0]
            stats['models with unused highest texture slots'] += not t or max(t)+1!=nt
        for p,summary in zip(roots,root_summaries):
            stats['separate roots with repeated command execution'] += summary[1]>len(reachable(cs,p))
        for off,c in cs.items():
            counts[NAMES[c.op]] += 1
            stats['odd command addresses'] += bool(off&1)
            for child in c.calls:
                maxima['relative call delta'] = max(maxima['relative call delta'],child-off)
            if c.op in (1,7):
                maxima['points per definition'] = max(maxima['points per definition'],c.count)
                maxima['point definition exclusive end'] = max(maxima['point definition exclusive end'],c.first+c.count)
            if c.op == 3 and c.count > 3:
                stats['non-triangle textured polygons'] += 1
                # Morph's fan loop performs one additional U/V read
                # after the final triangle (not used for drawing).
                stats['hypothetical morph final UV read beyond payload'] += (
                    off+c.size+8 > len(payload))
            if c.vertices:
                maxima['vertices per polygon'] = max(maxima['vertices per polygon'],c.count)
                maxima['referenced point index'] = max(maxima['referenced point index'],max(c.vertices))
            if c.texture>=0:
                maxima['local texture index'] = max(maxima['local texture index'],c.texture)
            if c.angle>=0:
                maxima['subcall angle index'] = max(maxima['subcall angle index'],c.angle)
                stats['subcall angle beyond declared submodels'] += c.angle>=len(roots)
                different = c.angle>=len(roots) or c.calls[0]!=roots[c.angle]
                stats['subcall target differs from matching declared root'] += different
                if different:
                    stats['differing subcall entry '+NAMES[cs[c.calls[0]].op]] += 1
                    stats['differing subcall still reaches matching root'] += (
                        c.angle<len(roots) and roots[c.angle] in reachable(cs,c.calls[0]))
            if c.op == 4:
                stats['sort calls share target'] += c.calls[0]==c.calls[1]
            if c.glow>=0:
                maxima['glow index'] = max(maxima['glow index'],c.glow)
        stats['decoded bytes'] += sum(c.size for c in cs.values())
    for name in NAMES:
        print(f'{name}: {counts[name]}')
    print(f'Unique commands: {sum(counts.values())}')
    for name in sorted(stats):
        print(f'{name}: {stats[name]}')
    for name in sorted(maxima):
        print(f'maximum {name}: {maxima[name]}')


# Synthetic encoders are independent of real model assets.
def points(n, first=None):
    return struct.pack('<HH',1,n)+bytes(12*n) if first is None else (
        struct.pack('<4H',7,n,first,0)+bytes(12*n))


def polygon(vertices, texture=None):
    n = len(vertices)
    op = 2 if texture is None else 3
    # Four-byte alignment of the header+index span: even n gets one
    # ignored index word. UVLs are 12 bytes per actual vertex.
    return (struct.pack('<2H',op,n)+bytes(24)+struct.pack('<H',texture or 0)
            +struct.pack(f'<{n}H',*vertices)+bytes(2 if n%2==0 else 0)
            +bytes(12*n if texture is not None else 0))


def sort(front,back):
    return struct.pack('<2H',4,0)+bytes(24)+struct.pack('<2H',front,back)


def subcall(angle,delta):
    return struct.pack('<2H',6,angle)+bytes(12)+struct.pack('<2H',delta,0)


def rod(tex):
    return struct.pack('<2H',5,tex)+bytes(32)


EOF = bytes(2)


def self_test():
    checks = 0
    def expect(ok):
        nonlocal checks
        assert ok
        checks += 1
    def rejects(fn,*args):
        nonlocal checks
        try:
            fn(*args)
        except ValueError:
            checks += 1
        else:
            raise AssertionError('expected structural rejection')

    for cmd,op,size in ((EOF,0,2),(points(3),1,40),(polygon((0,1,2)),2,36),
                         (polygon((0,1,2,3)),2,40),
                         (polygon((0,1,2),0),3,72),
                         (polygon((0,1,2,3),0),3,88),(rod(0),5,36),
                         (points(3,5),7,44),(struct.pack('<2H',8,0),8,4)):
        c = decode(cmd,0,1)
        expect((c.op,c.size)==(op,size))
        for length in (0,1,size-1):
            rejects(decode,cmd[:length],0,1)

    expect(decode(points(1,999),0,0).first==999)
    expect(decode(points(1000),0,0).count==1000)
    rejects(decode,points(0),0,0)
    rejects(decode,points(1001),0,0)
    rejects(decode,points(2,999),0,0)
    rejects(decode,points(1,1000),0,0)
    rejects(decode,polygon((0,1)),0,0)
    expect(decode(polygon(tuple(range(25))),0,0).count==25)
    rejects(decode,polygon(tuple(range(26))),0,0)
    rejects(decode,polygon((0,1,1000)),0,0)
    rejects(decode,polygon((0,1,2),1),0,1)
    rejects(decode,rod(1),0,1)
    rejects(decode,struct.pack('<H',9),0,0)
    rejects(graph,points(3),[0],0)  # missing EOF
    rejects(graph,subcall(0,0)+EOF,[0],0)
    rejects(graph,subcall(10,22)+EOF+EOF,[0],0)
    rejects(graph,subcall(0,24)+EOF,[0],0)
    rejects(graph,subcall(0,2)+EOF,[0],0)  # entry inside operand
    rejects(graph,points(3)+EOF,[-1],0)
    # Figure: 0 DEFPOINTS (40), 40 SORT (32), 72 EOF,
    # 74 flat triangle (36), 110 EOF, 112 tmap triangle (72), 184 EOF.
    stream = points(3)+sort(34,72)+EOF+polygon((0,1,2))+EOF+polygon((0,1,2),0)+EOF
    cs,gaps = graph(stream,[0],1)
    expect(sorted(cs)==[0,40,72,74,110,112,184])
    expect(not gaps and len(stream)==186)
    expect(cs[40].calls==(74,112))
    s = summarize(cs)
    expect(s[0]==((0,7),7,1,0))
    expect(s[74][0][0]==7 and s[112][0][0]==7)
    # SORT both orders: one branch defines points, the other consumes
    # them. They are not guaranteed defined before the consumer.
    branch1 = points(3)+EOF
    branch2 = polygon((0,1,2))+EOF
    stream = sort(34,34+len(branch1))+EOF+branch1+branch2
    cs,_ = graph(stream,[0],0)
    expect(summarize(cs)[0][0]==(7,7))
    # Two calls of the same routine are legal graph sharing and execute
    # it twice. The continuation can read the now-defined indices.
    continuation = polygon((0,1,2))+EOF
    stream = sort(32+len(continuation),32+len(continuation))+continuation+branch1
    cs,_ = graph(stream,[0],0)
    expect(summarize(cs)[0]==((0,7),7,1,0))
    stream = subcall(1,22)+EOF+points(3)+EOF
    cs,_ = graph(stream,[0,22],0)
    expect(summarize(cs)[0]==((0,7),4,1,1))
    expect(cs[0].angle==1)
    expect(reachable(cs,22)=={22,62})
    # A whole-object wrapper can call a separate point-list entry.
    # The descriptor's first entry need not be byte zero.
    cs,_ = graph(stream,[22],0)
    expect(reachable(cs,0)=={0,20,22,62})
    expect(summarize(cs)[22][0]==(0,7))
    # Opposite sort orders both guarantee definitions to continuation
    # (even when one direction needs already defined incoming points).
    stream = sort(34,34+len(branch1))+EOF+branch1+branch2
    cs,_ = graph(stream,[0],0)
    expect(reachable(cs,0)==set(cs))
    expect(summarize(cs)[0][0][1]==7)
    # A SUBCALL may enter a SORTNORM wrapper before reaching the
    # corresponding separate descriptor entry.
    inner = sort(34,34+len(branch1))+EOF+branch1+branch2
    stream = subcall(1,22)+EOF+inner
    separate = 22+34
    cs,_ = graph(stream,[0,separate],0)
    expect(cs[cs[0].calls[0]].op==4 and cs[0].calls[0]!=separate)
    expect(separate in reachable(cs,cs[0].calls[0]))
    # Repeated forward calls can have exponential execution cost even
    # though the graph itself is tiny. Analysis must not expand them.
    stream = (sort(34,34)+EOF)*64+EOF
    cs,_ = graph(stream,[0],0)
    expect(len(cs)==129 and summarize(cs)[0][1]==COST_CAP)
    expect(summarize(cs)[0][2]==64)
    rejects(decode,sort(32,34)[:31],0,0)
    rejects(decode,subcall(0,20)[:19],0,0)
    # Two skipped bytes are not instructions. Do not require a canonical
    # gap content or alignment beyond actual non-overlapping spans.
    stream = subcall(0,24)+EOF+b'\xff\xff'+EOF
    _,gaps = graph(stream,[0],0)
    expect(gaps==[2])
    print(f'PASS: {checks} synthetic opcode, bounds, call graph and must-define checks')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--self-test',action='store_true')
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--pig',type=Path)
    group.add_argument('--archive',type=Path)
    args = parser.parse_args()
    if not (args.self_test or args.pig or args.archive):
        parser.error('supply --self-test and/or private reference')
    if args.self_test:
        self_test()
    if args.pig:
        data = args.pig.read_bytes()
        if hashlib.sha256(data).hexdigest()!=REFERENCE:
            raise ValueError('not the fingerprint-matched Registered PIG')
        report(data)
        assert hashlib.sha256(args.pig.read_bytes()).hexdigest()==REFERENCE
        print('Reference SHA-256 unchanged')
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                report(data)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
