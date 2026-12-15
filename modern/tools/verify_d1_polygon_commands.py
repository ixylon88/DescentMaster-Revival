#!/usr/bin/env python3
"""Differential structural command validation against the #145 decoder.

The baseline supplies all earlier PIG checks. Private bytes are used only
in restored temporary copies; results contain aggregate counts.
"""
import argparse
from collections import Counter
from functools import lru_cache
import hashlib
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_polygon_commands import (
    MODELS, DESCRIPTOR, EOF, graph, payloads, points, polygon, sort, subcall, rod,
)
from verify_d1_eclip_basics import REFERENCE, fixture
from verify_d1_sound_directory import check, run


def frontier(commands, roots):
    # Independent set-based reference, not the C89 ordered-array queue.
    pending = {0, *roots}
    maximum = len(pending)
    for off, cmd in sorted(commands.items()):
        assert off in pending
        pending.remove(off)
        pending.update(cmd.calls)
        if cmd.op:
            pending.add(off+cmd.size)
        maximum = max(maximum, len(pending))
    assert not pending
    return maximum


@lru_cache(maxsize=512)
def model_ok(payload, roots, textures):
    try:
        cs, _ = graph(payload, roots, textures)
        return len(cs) <= 65536 and frontier(cs, roots) <= 128
    except (ValueError, struct.error):
        return False


def oracle(data):
    try:
        return all(model_ok(*model) for model in payloads(bytes(data)))
    except (ValueError, struct.error):
        return False


def build(models):
    data = fixture(wall_bitmaps=True)
    d, = struct.unpack_from('<I', data)
    desc = bytearray(len(models)*DESCRIPTOR)
    for i, (payload, roots, nt) in enumerate(models):
        o = i*DESCRIPTOR
        struct.pack_into('<ii', desc, o, len(roots), len(payload))
        struct.pack_into(f'<{len(roots)}i', desc, o+12, *roots)
        struct.pack_into('<BH', desc, o+730, nt, 0)
    block = desc+b''.join(m[0] for m in models)
    data[MODELS+4:MODELS+4] = block
    struct.pack_into('<I', data, 0, d+len(block))
    struct.pack_into('<I', data, MODELS, len(models))
    return data


def synthetic():
    figure = points(3)+sort(34,72)+EOF+polygon((0,1,2))+EOF+polygon((0,1,2),0)+EOF
    # Normal entry, independent point-list entry, ignored gap, and
    # deliberately undefined physical point slots (not a structural check).
    stream = subcall(9,24)+EOF+b'\xff\xff'+points(4,996)+rod(1)
    stream += struct.pack('<2H',8,65535)+polygon((0,1,998,999),1)+EOF
    return build([(figure,(0,74,112),1), (stream,(24,0),2),
                  (sort(34,34)+EOF+EOF,(0,),0)])


def matrix(old, new, original, predicate=oracle):
    data = bytearray(original)
    models = list(payloads(data))
    stats = Counter()
    maxima = Counter()
    coverage = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert predicate(data) and run(old,path)[0]
        check(old,new,path,True,'original',stats)

        def trial(label, *patches):
            saved = []
            with path.open('r+b') as f:
                for o,fmt,value in patches:
                    block = struct.pack(fmt,value)
                    assert 0 <= o <= len(data)-len(block)
                    saved.append((o,data[o:o+len(block)]))
                    data[o:o+len(block)] = block
                    f.seek(o)
                    f.write(block)
            try:
                check(old,new,path,predicate(bytes(data)),label,stats)
            finally:
                with path.open('r+b') as f:
                    for o,block in reversed(saved):
                        data[o:o+len(block)] = block
                        f.seek(o)
                        f.write(block)

        pos = MODELS+4+len(models)*DESCRIPTOR
        for i,(payload,roots,nt) in enumerate(models):
            o = MODELS+4+i*DESCRIPTOR
            cs,_ = graph(payload,roots,nt)
            maxima['commands'] = max(maxima['commands'],len(cs))
            maxima['frontier'] = max(maxima['frontier'],frontier(cs,roots))
            for j,root in enumerate(roots):
                for v in sorted({-1,0,root-1,root+1,len(payload)-2,len(payload)-1,len(payload)}):
                    trial(('root',i,j,v),(o+12+4*j,'<i',v))
            for v in (0,1,10,11):
                trial(('root count',i,v),(o,'<i',v))
            for v in (0,9,65535):
                trial(('entry opcode',i,v),(pos,'<H',v))
            # At most two representative occurrences of each opcode per
            # selected model, with every opcode covered globally.
            for op in range(9):
                choices = sorted(p for p,c in cs.items() if c.op==op)
                if not choices or (i not in (0,1,2,len(models)//2,len(models)-1)
                                   and coverage[op]):
                    continue
                for p in sorted({choices[0],choices[-1]}):
                    c = cs[p]
                    a = pos+p
                    coverage[op] += 1
                    def word(rel, values):
                        for v in sorted(set(values)):
                            trial(('command',i,p,op,rel,v),(a+rel,'<H',v))
                    word(0,(0,1,7,9,65535))
                    if op in (1,7):
                        word(2,(0,1,1000,1001,65535))
                        if op==7:
                            word(4,(0,999,1000,65535))
                            word(6,(65535,))
                    if op in (2,3):
                        word(2,(2,3,25,26,65535))
                        for j in {0,c.count-1}:
                            word(30+2*j,(0,999,1000,65535))
                        if c.count%2==0:
                            word(30+2*c.count,(65535,))
                    if op in (3,5):
                        word(28 if op==3 else 2,(0,max(0,nt-1),nt,65535))
                    if op in (4,6):
                        for rel in ((28,30) if op==4 else (16,)):
                            word(rel,(0,1,2,c.size,min(65535,len(payload)-p-2),
                                      min(65535,len(payload)-p),65535))
                    if op==6:
                        word(2,(0,9,10,65535))
                    if op==8:
                        word(2,(0,32768,65535))
            # Shift the boundary between adjacent blocks, preserving the
            # total payload area so the earlier tail check cannot mask it.
            if i+1<len(models) and i in (0,len(models)-2):
                next_size=len(models[i+1][0])
                for delta in (-2,-1,1,2):
                    if len(payload)+delta>0 and next_size-delta>0:
                        trial(('boundary',i,delta),(o+4,'<i',len(payload)+delta),
                              (o+DESCRIPTOR+4,'<i',next_size-delta))
            pos+=len(payload)
        assert path.read_bytes()==original and data==original
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, {stats[False]} rejected; '
          f'{len(models)} models; maximum frontier {maxima["frontier"]}, '
          f'maximum distinct commands {maxima["commands"]}; '
          f'command mutation coverage {dict(sorted(coverage.items()))}',flush=True)


def budgets(old,new):
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'copy.pig'
        # 64 SORTs, continuation, and 127/128 distinct child EOFs.
        for children in (127,128):
            stream=b''.join(sort(2050+4*i-32*i,
                                 (2052+4*i if i*2+1<children else 2050+4*i)-32*i)
                            for i in range(64))+EOF+EOF*children
            data=build([(stream,(0,),0)])
            path.write_bytes(data)
            assert run(old,path)[0]
            assert oracle(data)==(children==127)
            check(old,new,path,children==127,('frontier',children),stats)
        for count in (65535,65536):
            data=build([(struct.pack('<2H',8,0)*count+EOF,(0,),0)])
            path.write_bytes(data)
            assert run(old,path)[0]
            assert oracle(data)==(count==65535)
            check(old,new,path,count==65535,('command budget',count),stats)
    print(f'Policy boundaries: {sum(stats.values())} trials: '
          f'{stats[True]} accepted, {stats[False]} rejected',flush=True)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    args=p.parse_args()
    old,new=args.baseline.resolve(),args.reader.resolve()
    print('Synthetic PIG:',flush=True)
    matrix(old,new,synthetic())
    budgets(old,new)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        matches=0
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest()!=REFERENCE:
                continue
            matches+=1
            if matches==1:
                print('Fingerprint-matched PIG:',flush=True)
                matrix(old,new,data)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__=='__main__':
    main()
