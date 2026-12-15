#!/usr/bin/env python3
"""Read-only D1 Registered model texture indirection and paging inventory.

Only aggregate counts and synthetic metadata tests are printed.
Does not interpret POF commands, establish all reachable runtime states,
or modify the game/editor. The optional multiplayer path is separate.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import archive_entries
from inspect_d1_wall_bitmaps import (
    E, ES, bitmap_headers, candidate_stats, i32, resolve, wall_candidates,
)
from verify_d1_eclip_basics import REFERENCE, fixture

MODELS = 61750
DESCRIPTOR = 734
SLOTS = 210
LIST_CAPACITY = 50
TAIL = 6640
OBJ_OFFSET = 2*80 + 2*85*4
PTR_OFFSET = OBJ_OFFSET + SLOTS*2
SHIP_OFFSET = PTR_OFFSET + SLOTS*2
MULTI_OFFSET = SHIP_OFFSET + 132 + 4 + 4*2 + 2*250 + 4 + 100*6
MULTI_SLOTS = 2*(8-1)


def read_layout(data):
    d, = struct.unpack_from('<I', data)
    n, = struct.unpack_from('<I', data, MODELS)
    start = MODELS+4
    if n > 85 or not start+n*DESCRIPTOR <= d-TAIL or d > len(data)-8:
        raise ValueError('model descriptor bounds')
    models = []
    end = start+n*DESCRIPTOR
    for i in range(n):
        o = start+DESCRIPTOR*i
        size = i32(data,o+4)
        if not 1 <= size <= d-TAIL-end:
            raise ValueError('model payload bounds')
        end += size
        models.append(struct.unpack_from('<BHB',data,o+730))
    if end+TAIL != d:
        raise ValueError('model payload / fixed tail boundary')
    obj = struct.unpack_from('<210H',data,end+OBJ_OFFSET)
    ptr = struct.unpack_from('<210H',data,end+PTR_OFFSET)
    ship = i32(data,end+SHIP_OFFSET)
    multi = i32(data,end+MULTI_OFFSET)
    return models,obj,ptr,ship,multi,end


def model_slots(count, first):
    if not 0 <= count <= LIST_CAPACITY:
        raise ValueError('temporary model texture list capacity')
    if count == 0:
        return ()
    if not 0 <= first < SLOTS or count > SLOTS-first:
        raise ValueError('model pointer slice outside array')
    return tuple(range(first,first+count))


def slot_map(slots, ptr):
    if any(not 0 <= s < SLOTS or not 0 <= ptr[s] < SLOTS for s in slots):
        raise ValueError('consumed pointer outside object bitmap table')
    return {ptr[s] for s in slots}


def network_slots(first):
    # -1 is the producer's initial no-block sentinel. It is NOT
    # tested by the network consumer before indexing the arrays.
    if first == -1:
        return ()
    if not 0 <= first <= SLOTS-MULTI_SLOTS:
        raise ValueError('multiplayer pointer range')
    return tuple(range(first,first+MULTI_SLOTS))


def lod_chain(models, i):
    visited = set()
    while True:
        if not 0 <= i < len(models):
            raise ValueError('simpler model outside declared models')
        if i in visited:
            raise ValueError('cyclic simpler-model links')
        visited.add(i)
        yield i
        link = models[i][2]
        if not link:
            return
        i = link-1


def effect_candidates(data, consumed):
    n, = struct.unpack_from('<I',data,E-4)
    if n > 60:
        raise ValueError('effect count')
    direct, critical = {}, {}
    active = skipped = 0

    def frames(o):
        count = i32(data,o+4)
        if not 1 <= count <= 30:
            raise ValueError('effect frame count')
        return set(struct.unpack_from(f'<{count}H',data,o+18))

    for i in range(n):
        o = E+ES*i
        w,obj = struct.unpack_from('<hh',data,o+90)
        if obj == -1:
            continue
        if obj not in consumed:
            skipped += 1
            continue
        active += 1
        direct.setdefault(obj,set()).update(frames(o))
        flags,alt = struct.unpack_from('<Ii',data,o+94)
        if flags&1 or alt == -1:
            continue
        if not 0 <= alt < n:
            raise ValueError('critical effect target')
        q = E+ES*alt
        dest = struct.unpack_from('<hh',data,q+90)
        if dest != (-1,-1):
            ids = frames(q)
        else:
            current = i32(data,q+86)
            if not 0 <= current < 30:
                raise ValueError('static critical frame')
            ids = {struct.unpack_from('<H',data,q+18+2*current)[0]}
        critical.setdefault(obj,set()).update(ids)
    return direct,critical,active,skipped


def union(mapping):
    return set().union(*mapping.values())


def choices(i, obj, direct, critical):
    return {obj[i]} | direct.get(i,set()) | critical.get(i,set())


def stored_sizes(data, records):
    d, = struct.unpack_from('<I',data)
    b, n = struct.unpack_from('<II',data,d)
    assert b+1 == len(records)
    p = d+8+17*b+20*n
    sizes = [0]  # built-in placeholder is not pageable disk data
    for i in range(1,b+1):
        w,h,rle = records[i]
        o = i32(data,d+8+17*(i-1)+13)
        sizes.append(i32(data,p+o) if rle else w*h)
    return sizes


def report(data):
    records,xlat,basic = bitmap_headers(data)
    if basic['directory invalid offset'] or basic['directory invalid span']:
        raise ValueError('bitmap header/span outlier')
    models,obj,ptr,ship,multi,end = read_layout(data)
    slices = [model_slots(n,f) for n,f,_ in models]
    normal_slots = set().union(*map(set,slices))
    normal_entries = slot_map(normal_slots,ptr)
    multi_slots = set(network_slots(multi))
    multi_entries = slot_map(multi_slots,ptr)
    all_slots = normal_slots | multi_slots
    entries = normal_entries | multi_entries
    direct,critical,active,skipped = effect_candidates(data,entries)
    md,mc,ma,ms = effect_candidates(data,normal_entries)
    xd,xc,xa,xs = effect_candidates(data,multi_entries)
    normal = {obj[i] for i in normal_entries}
    alternate = {obj[i] for i in multi_entries}
    normal_all = normal | union(md) | union(mc)
    multi_all = alternate | union(xd) | union(xc)
    full = normal_all | multi_all
    chains = [list(lod_chain(models,i)) for i in range(len(models))]
    print(f'Models: {len(models)}, empty texture lists: {sum(n==0 for n,_,_ in models)}, '
          f'max texture count: {max((n for n,_,_ in models),default=0)}')
    print(f'Model payload end: {end}, fixed metadata tail: {TAIL}')
    print(f'Model slot occurrences: {sum(map(len,slices))}, distinct normal pointer slots: {len(normal_slots)}')
    print(f'Distinct normal ObjBitmaps entries: {len(normal_entries)}, independent network pointer slots: {len(multi_slots-normal_slots)}')
    print(f'Network ObjBitmaps entries: {len(multi_entries)}, union pointer slots: {len(all_slots)}, union object entries: {len(entries)}')
    print(f'Unused pointer slots: {SLOTS-len(all_slots)}, unused object entries: {SLOTS-len(entries)}')
    print(f'Unused pointer slots outside physical bound: {sum(ptr[i]>=SLOTS for i in set(range(SLOTS))-all_slots)}')
    print(f'Unused object entries outside directory: {sum(obj[i]>=len(records) for i in set(range(SLOTS))-entries)}')
    print(f'Object effect sources consumed: {active}, unconsumed: {skipped}; normal={ma}, network-range={xa}')
    print(f'LOD links: {sum(bool(s) for _,_,s in models)}, maximum chain length: {max(map(len,chains),default=0)}')
    if not 0 <= ship < len(models):
        raise ValueError('player ship model outside declared models')
    print(f'Player ship texture count: {models[ship][0]}, '
          f'ship LOD maximum texture count: {max(models[i][0] for i in chains[ship])}, '
          f'network range present: {bool(multi_slots)}')
    groups = [('normal initial',normal),('normal direct effect frames',union(md)),
              ('normal critical substitutes',union(mc)),('normal union',normal_all),
              ('network extra initial',alternate),('network extra direct frames',union(xd)),
              ('network extra critical substitutes',union(xc)),('network extra union',multi_all),
              ('combined object union',full)]
    for name,ids in groups:
        print(f'{name}: {len(ids)} distinct original IDs')
        for low in (False,True):
            s = candidate_stats(ids,records,xlat,low)
            print('  '+('low' if low else 'normal')+': '+', '.join(
                f'{k}={s[k]}' for k in ('distinct targets','64x64','other dimensions','RLE',
                                        'placeholder','remapped','bad input','bad target')))
            if s['bad input'] or s['bad target']:
                raise ValueError('model bitmap reference outside registered directory')
    wall = set.union(*wall_candidates(data))
    print(f'Object/wall source overlap: {len(full&wall)}; combined sources: {len(full|wall)}')
    lw,lo = ({resolve(i,xlat,True) for i in a} for a in (wall,full))
    print(f'Object/wall low-memory overlap: {len(lw&lo)}; combined low-memory targets: {len(lw|lo)}')

    # Registered-only global xlat inventory, not an added acceptance rule.
    positive = range(1,len(records))
    translated = [i for i in positive if xlat[i]!=i]
    good = [i for i in translated if 0<=xlat[i]<len(records)]
    print(f'Registered nonidentity translations: {len(translated)}, out of directory: {len(translated)-len(good)}, '
          f'to placeholder: {sum(xlat[i]==0 for i in good)}, '
          f'positive non-idempotent targets: {sum(xlat[i]!=0 and xlat[xlat[i]]!=xlat[i] for i in good)}, '
          f'different dimensions: {sum(records[i][:2]!=records[xlat[i]][:2] for i in good)}')
    print(f'Unused (unregistered) xlat entries outside registered directory: '
          f'{sum(xlat[i]>=len(records) for i in range(len(records),len(xlat)))}')

    # Conservative per-model disk-byte sum: per list slot take the
    # largest possible normal/translated record, counting duplicates.
    # This does NOT simulate paging order, copied descriptors or cache flush.
    sizes = stored_sizes(data,records)
    def bytes_for(slots,low):
        return sum(max(sizes[resolve(i,xlat,low)] for i in
                       choices(ptr[s],obj,direct,critical)) for s in slots)
    for low in (False,True):
        normal_bound = max((bytes_for(slots,low) for slots in slices),default=0)
        ship_slots = slices[ship]
        # Multiplayer copies six ship textures then replaces the last two.
        if len(ship_slots)==6 and multi_slots:
            variants = [ship_slots[:4]+pair for pair in
                        (tuple(range(multi+j,multi+j+2)) for j in range(0,MULTI_SLOTS,2))]
            net_bound = max(bytes_for(slots,low) for slots in variants)
        else:
            net_bound = 0
        print(f'Conservative per-model stored byte sum ({"low" if low else "normal"}): '
              f'{normal_bound}; multiplayer variants: {net_bound}')

    # The observed values are expected to satisfy the fixed mapper rule;
    # fail visibly on a reference outlier rather than silently hiding it.
    for i in full | {resolve(i,xlat,True) for i in full}:
        if records[i][:2] != (64,64):
            raise ValueError('non-64x64 object texture candidate: investigate')


def self_test():
    checks = 0
    def expect(value):
        nonlocal checks
        assert value
        checks += 1
    def rejects(fn,*args):
        nonlocal checks
        try:
            fn(*args)
        except ValueError:
            checks += 1
            return
        raise AssertionError('invalid synthetic input accepted')

    expect(model_slots(0,65535)==())
    expect(model_slots(1,209)==(209,))
    expect(len(model_slots(50,160))==50)
    rejects(model_slots,51,0)
    rejects(model_slots,2,209)
    rejects(model_slots,1,210)
    ptr = [65535]*SLOTS
    ptr[0]=7; ptr[1]=7; ptr[209]=209
    expect(slot_map((0,1,209),ptr)=={7,209})
    expect(slot_map((),ptr)==set())
    rejects(slot_map,(2,),ptr)
    rejects(slot_map,(210,),ptr)
    expect(network_slots(-1)==())
    expect(network_slots(196)==tuple(range(196,210)))
    rejects(network_slots,197)
    rejects(network_slots,-2)
    expect(list(lod_chain([(1,0,2),(1,1,0)],0))==[0,1])
    rejects(lambda: list(lod_chain([(1,0,2)],0)))
    rejects(lambda: list(lod_chain([(1,0,2),(1,1,1)],0)))

    data = fixture(wall_bitmaps=True)
    old_d, = struct.unpack_from('<I',data)
    start = MODELS+4
    desc = bytearray(2*DESCRIPTOR)
    for i,(n,f,link) in enumerate(((1,0,2),(1,1,0))):
        o = i*DESCRIPTOR
        struct.pack_into('<ii',desc,o,1,1)
        struct.pack_into('<BHB',desc,o+730,n,f,link)
    data[start:start] = desc+bytes(2)
    d = old_d+len(desc)+2
    struct.pack_into('<I',data,0,d)
    struct.pack_into('<I',data,MODELS,2)
    end = start+len(desc)+2
    struct.pack_into('<H',data,end+OBJ_OFFSET+2*7,2)
    struct.pack_into('<2H',data,end+PTR_OFFSET,7,7)
    struct.pack_into('<i',data,end+MULTI_OFFSET,-1)
    models,obj,ptr,ship,multi,actual_end = read_layout(data)
    expect(actual_end==end and models==[(1,0,2),(1,1,0)])
    expect(ship==0 and multi==-1)
    used=slot_map((0,1),ptr)
    expect(used=={7} and obj[7]==2)
    # Destination 7 animates a used slot; static critical target has
    # two frames but only the current one can be substituted.
    struct.pack_into('<I',data,E-4,3)
    struct.pack_into('<hhii',data,E+90,-1,7,0,1)
    struct.pack_into('<i',data,E+ES+4,2)
    struct.pack_into('<2H',data,E+ES+18,1,2)
    struct.pack_into('<i',data,E+ES+86,1)
    struct.pack_into('<hhii',data,E+ES+90,-1,-1,0,-1)
    struct.pack_into('<hhii',data,E+2*ES+90,-1,8,0,-1)
    m,c,a,s = effect_candidates(data,used)
    expect(m=={7:{0,2}} and c=={7:{2}} and a==1 and s==1)
    expect(choices(7,obj,m,c)=={0,2})
    struct.pack_into('<h',data,E+ES+92,8)
    m,c,a,s = effect_candidates(data,used)
    expect(c=={7:{1,2}})
    struct.pack_into('<i',data,E+94,1)
    expect(effect_candidates(data,used)[1]=={})
    struct.pack_into('<ii',data,E+94,0,3)
    rejects(effect_candidates,data,used)
    struct.pack_into('<i',data,MODELS,86)
    rejects(read_layout,data)
    struct.pack_into('<I',data,MODELS,2)
    struct.pack_into('<i',data,start+4,0)
    rejects(read_layout,data)
    struct.pack_into('<i',data,start+4,1)
    struct.pack_into('<I',data,0,d+1)
    rejects(read_layout,data)

    xlat = [65535,2,3,65535]
    expect(resolve(0,xlat,True)==0)
    expect(resolve(1,xlat,True)==2)
    expect(resolve(2,xlat,True)==3)
    expect(resolve(1,xlat,False)==1)
    mock = [(64,64,False),(64,64,True),(8,8,False),(64,64,False)]
    expect(candidate_stats({1},mock,xlat,False)['64x64']==1)
    expect(candidate_stats({1},mock,xlat,True)['other dimensions']==1)
    expect(candidate_stats({3},mock,xlat,True)['bad target']==1)
    expect(candidate_stats({0},mock,xlat,True)['placeholder']==1)
    expect(candidate_stats({4},mock,xlat,False)['bad input']==1)
    # Exact synthetic indirection shown in the SVG.
    diagram_ptr = [65535]*SLOTS
    diagram_obj = [0]*SLOTS
    diagram_ptr[:3] = [5,9,5]
    diagram_obj[5] = 43
    diagram_obj[9] = 77
    expect(slot_map(model_slots(2,0),diagram_ptr)=={5,9})
    expect(slot_map(model_slots(1,2),diagram_ptr)=={5})
    expect(choices(5,diagram_obj,{5:{42,43,44}}, {})=={42,43,44})
    diagram_xlat = list(range(1800))
    diagram_xlat[43] = 42
    expect(resolve(diagram_obj[diagram_ptr[2]],diagram_xlat,True)==42)
    print(f'PASS: {checks} synthetic layout, indirection, effect, LOD and translation checks')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test',action='store_true')
    g = p.add_mutually_exclusive_group()
    g.add_argument('--archive',type=Path)
    g.add_argument('--pig',type=Path)
    args = p.parse_args()
    if not (args.self_test or args.archive or args.pig):
        p.error('provide --self-test and/or a reference input')
    if args.self_test:
        self_test()
    if args.pig:
        data=args.pig.read_bytes()
        if hashlib.sha256(data).hexdigest()!=REFERENCE:
            raise ValueError('not the known Registered reference PIG')
        report(data)
        assert hashlib.sha256(args.pig.read_bytes()).hexdigest()==REFERENCE
        print('Reference SHA-256 unchanged')
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        matches=0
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
