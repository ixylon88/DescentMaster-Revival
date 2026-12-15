#!/usr/bin/env python3
"""Read-only D1 Registered morph producer/consumer inventory.

Robot model references conservatively cover all materialization flag
choices, not a level-by-level record of actual spawns. Reports counts
and numerical model IDs, not original geometry or textures.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path, PurePosixPath
import struct

from audit_d1_assets import archive_entries
from inspect_d1_polygon_commands import (
    graph, reachable, payloads, summarize, points, polygon, subcall, EOF,
    MORPH_CAPACITY,
)
from inspect_d1_object_bitmaps import MODELS, DESCRIPTOR
from verify_d1_eclip_basics import REFERENCE
from inspect_d1_wall_bitmaps import hog_levels

# DOS packed Registered records; see D1_PIG_METADATA.md.
ROBOTS, STRIDE, PARENT_OFFSET = 38440, 486, 452
# Unique choices from the pinned AI.C Super_boss_gate_list.
BOSS_TYPES = (0, 1, 8, 9, 10, 11, 12, 15, 16, 18, 19, 20, 22)


def robot_models(data, model_count):
    count, = struct.unpack_from('<I', data, ROBOTS)
    if count > 30:
        raise ValueError('robot count')
    ids = tuple(struct.unpack_from('<i', data, ROBOTS+4+i*STRIDE)[0]
                for i in range(count))
    if any(not 0 <= m < model_count for m in ids):
        raise ValueError('robot model index')
    return ids


def rooted(parents):
    # Morph scans every submodel for children, including index zero.
    # A self-parent root causes reactivation; require root not a child.
    n = len(parents)
    if not n or parents[0] < n:
        return False
    for i in range(1, n):
        seen = set()
        while i != 0:
            if i in seen or not 0 <= i < n:
                return False
            seen.add(i)
            i = parents[i]
    return True


def inspect(payload, roots, textures, parents):
    cs, _ = graph(payload, roots, textures)
    summaries = summarize(cs)
    stats = Counter()
    stats['models'] = 1
    stats['roots'] = len(roots)
    stats['root without initial points'] = 0
    stats['models with non-rooted parent tree'] = not rooted(parents)
    ranges = []
    union = set()
    for p in roots:
        entry = cs[p]
        reach = reachable(cs, p)
        union.update(reach)
        stats['root with subcall'] += any(cs[q].op == 6 for q in reach)
        stats['root with additional point definition'] += any(
            q != p and cs[q].op in (1, 7) for q in reach)
        stats['root requiring incoming rotated points'] += bool(summaries[p][0][0])
        if entry.op not in (1, 7):
            stats['root without initial points'] += 1
            continue
        start, end = entry.first, entry.first+entry.count
        ranges.append((start, end))
        stats['root end > 200'] += end > MORPH_CAPACITY
        stats['root end == 200'] += end == MORPH_CAPACITY
        stats['max exclusive point end'] = max(stats['max exclusive point end'], end)
        # Every morph definition reads from the same alternate input
        # base (entry.first), regardless of its destination index.
        for q in reach:
            c = cs[q]
            if c.op in (1, 7):
                stats['definition reads beyond root initialized prefix'] += (
                    c.count > entry.count)
                stats['definition reads beyond morph array'] += (
                    start+c.count > MORPH_CAPACITY)
    stats['overlapping root range pairs'] = sum(
        max(a,c) < min(b,d) for i,(a,b) in enumerate(ranges)
        for c,d in ranges[i+1:])
    for q in union:
        c = cs[q]
        stats['subcalls'] += c.op == 6
        stats['glows'] += c.op == 8
        stats['rods'] += c.op == 5
        if c.op in (2,3) and c.count > 3:
            stats['flat fans' if c.op == 2 else 'textured fans'] += 1
            stats['final extra index beyond payload'] += q+30+2*c.count+2 > len(payload)
            if c.op == 3:
                stats['final UV read beyond payload'] += q+c.size+8 > len(payload)
                stats['max final UV excess bytes'] = max(
                    stats['max final UV excess bytes'], q+c.size+8-len(payload))
    return stats


def factory_types(level, robot_count):
    # LVLP v1, game_fileinfo v25, packed 119 bytes. matcen_info
    # is 16 bytes; flags first, 20 slots in FUELCEN.H.
    if level[:8] != b'LVLP\x01\x00\x00\x00' or len(level) < 20:
        raise ValueError('unsupported RDL')
    game, = struct.unpack_from('<I', level, 12)
    if not 20 <= game <= len(level)-119:
        raise ValueError('game data boundary')
    if struct.unpack_from('<HHI', level, game) != (0x6705,25,119):
        raise ValueError('unsupported game fileinfo')
    off,n,size = struct.unpack_from('<iii',level,game+107)
    if not 0 <= n <= 20 or size != 16:
        raise ValueError('factory count/size')
    if n and not game+119 <= off <= len(level)-n*size:
        raise ValueError('factory record boundary')
    flags = [struct.unpack_from('<I',level,off+i*size)[0] for i in range(n)]
    mask = 0
    for f in flags:
        mask |= f
    if mask >> robot_count:
        raise ValueError('factory references undefined robot type')
    return set(i for i in range(robot_count) if mask & (1<<i)), n


def report(data, hogs=()):
    models = list(payloads(data))
    ids = robot_models(data, len(models))
    if any(t >= len(ids) for t in BOSS_TYPES):
        raise ValueError('boss gate robot index')
    boss = {ids[t] for t in BOSS_TYPES}
    candidates = set(ids)
    print('Declared robot types:', len(ids))
    print('Robot model IDs:', ', '.join(map(str, sorted(candidates))))
    print('Boss gate types:', len(BOSS_TYPES))
    print('Boss gate model IDs:', ', '.join(map(str, sorted(boss))))
    levels = {hashlib.sha256(level).digest():level
              for hog in hogs for level in hog_levels(hog)}
    factories, centers = set(), 0
    for level in levels.values():
        types, n = factory_types(level,len(ids))
        factories.update(types)
        centers += n
    factory_models = {ids[t] for t in factories}
    if levels:
        print(f'Distinct HOGs: {len(hogs)}; distinct RDLs: {len(levels)}; factory records: {centers}')
        print('Factory robot types:', ', '.join(map(str,sorted(factories))))
        print('Factory model IDs:', ', '.join(map(str,sorted(factory_models))))
    results = []
    for i,(payload, roots, nt) in enumerate(models):
        o = MODELS+4+DESCRIPTOR*i+PARENT_OFFSET
        results.append(inspect(payload, roots, nt, data[o:o+len(roots)]))
    groups = [('all', set(range(len(models)))),
                         ('robot candidates', candidates),
                         ('boss subset', boss),
                         ('non-robot models', set(range(len(models)))-candidates)]
    if levels:
        groups.extend([('factory subset',factory_models),
                       ('factory or boss subset',factory_models|boss)])
    for name, subset in groups:
        total = Counter()
        for i in subset:
            for k,v in results[i].items():
                if k.startswith('max '):
                    total[k] = max(total[k],v)
                else:
                    total[k] += v
        print(name+':')
        for k in sorted(total):
            print(f'  {k}: {total[k]}')
        for k in ('root end > 200', 'root end == 200',
                  'final UV read beyond payload', 'root with subcall',
                  'root with additional point definition',
                  'models with non-rooted parent tree',
                  'overlapping root range pairs'):
            print(f'  {k} / model IDs: '+', '.join(
                str(i) for i in sorted(subset) if results[i][k]))


def self_test():
    checks = 0
    def expect(condition):
        nonlocal checks
        assert condition
        checks += 1
    expect(rooted([255]))
    expect(rooted([255,0,1]))
    expect(rooted([255,2,0]))
    expect(not rooted([0]))
    expect(not rooted([255,1]))
    expect(not rooted([255,2,1]))
    expect(not rooted([255,3]))
    for end in (199,200,201):
        s = inspect(points(3,end-3)+EOF,[0],0,[255])
        expect(s['root end > 200'] == (end>200))
        expect(s['root end == 200'] == (end==200))
    for first,overlap in ((3,0),(2,1)):
        a,b = points(3)+EOF,points(3,first)+EOF
        s = inspect(a+b,[0,len(a)],0,[255,0])
        expect(s['overlapping root range pairs']==overlap)
    a,b = points(3)+EOF,points(4,3)+EOF
    a = points(3)+subcall(1,22)+EOF
    s = inspect(a+b,[0,len(a)],0,[255,0])
    expect(s['root with subcall']==1)
    expect(s['root with additional point definition']==1)
    expect(s['definition reads beyond root initialized prefix']==1)
    s = inspect(points(3,197)+points(4)+EOF,[0],0,[255])
    expect(s['definition reads beyond morph array']==1)
    for n in (3,4,5,25):
        a = points(n)+polygon(tuple(range(n)),0)+EOF
        for pad in (0,5,6):
            s = inspect(a+bytes(pad),[0],1,[255])
            expect(s['final UV read beyond payload']==(n>3 and pad<6))
            expect(s['final extra index beyond payload']==0)
    for n in (3,4,5):
        s = inspect(points(n)+polygon(tuple(range(n)))+EOF,[0],0,[255])
        expect(s['final extra index beyond payload']==0)
    s = inspect(EOF,[0],0,[255])
    expect(s['root without initial points']==1)
    # Independent small RDL game-info fixture. No original file bytes.
    lvl = bytearray(20+119+32)
    lvl[:8] = b'LVLP\x01\x00\x00\x00'
    struct.pack_into('<I',lvl,12,20)
    struct.pack_into('<HHI',lvl,20,0x6705,25,119)
    struct.pack_into('<iii',lvl,127,139,2,16)
    struct.pack_into('<I',lvl,139,5)
    struct.pack_into('<I',lvl,155,2)
    expect(factory_types(lvl,3)==({0,1,2},2))
    for bad,count in ((lvl[:-1],3),(lvl,2)):
        try:
            factory_types(bad,count)
        except ValueError:
            expect(True)
        else:
            raise AssertionError('expected factory rejection')
    struct.pack_into('<iii',lvl,127,-1,0,16)
    expect(factory_types(lvl,3)==(set(),0))
    print(f'PASS: {checks} synthetic morph inventory checks')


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
            raise ValueError('not fingerprint-matched Registered PIG')
        report(data)
        if hashlib.sha256(args.pig.read_bytes()).hexdigest()!=REFERENCE:
            raise ValueError('PIG changed')
        print('Reference SHA-256 unchanged')
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches, roots, hogs, pig = 0, set(), {}, None
        for name,data in archive_entries(args.archive,lambda n:
                n.lower().endswith(('.pig','descent.hog'))):
            p = PurePosixPath(name.replace('\\','/').casefold())
            if p.suffix == '.pig' and hashlib.sha256(data).hexdigest()==REFERENCE:
                matches += 1
                roots.add(p.parent)
                pig = data
            elif p.name == 'descent.hog':
                hogs[p.parent] = data
        if pig is None:
            raise ValueError('reference missing')
        selected = {hashlib.sha256(hogs[r]).digest():hogs[r]
                    for r in roots if r in hogs}
        print(f'Matching PIG roots: {len(roots)}; paired HOGs: {sum(r in hogs for r in roots)}')
        report(pig,list(selected.values()))
        if hashlib.sha256(args.archive.read_bytes()).digest()!=before:
            raise ValueError('archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
