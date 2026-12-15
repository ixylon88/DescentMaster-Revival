#!/usr/bin/env python3
"""Independent raw fixed-point explosion envelope and optional DOS anchor oracle."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_normal_profile import code_object, disassemble
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_life_death import Death, TYPES, check_static
from verify_d1_smart_creation import Smart
from verify_d1_smart_parent import U8, record
from verify_d1_streaming_positions import smart_child_fixture

U = 65536
MIN, MAX = -2**31, 2**31-1

class Force(C.Structure):
    _fields_ = [('strength', ((C.c_ubyte*4)*5)*30), ('radius',(C.c_ubyte*4)*30)]

class Limits(C.Structure):
    _fields_ = [('low',C.c_ulong*3),('high',C.c_ulong*3),
                ('radius',C.c_ulong),('strength',C.c_ulong),
                ('targets',C.c_uint),('robots',C.c_uint),('bad_mass',C.c_uint)]

def bind(old,new):
    args=[C.c_char_p]+[C.POINTER(t) for t in (*TYPES,Death,Smart)]
    old.dms_d1_pig_metadata_with_smart_children.argtypes=args
    old.dms_d1_pig_metadata_with_smart_children.restype=C.c_int
    new.dms_d1_pig_metadata_with_explosion_force.argtypes=args+[C.POINTER(Force)]
    new.dms_d1_pig_metadata_with_explosion_force.restype=C.c_int
    new.dms_d1_force_limits_init.argtypes=[C.POINTER(Limits)]
    new.dms_d1_force_limits_init.restype=None
    new.dms_d1_force_limits_record.argtypes=[C.POINTER(Limits),C.POINTER(C.c_ubyte)]
    new.dms_d1_force_limits_record.restype=None
    new.dms_d1_force_quick.argtypes=[C.c_ulong]*3+[C.POINTER(C.c_ulong)]
    new.dms_d1_force_quick.restype=C.c_int
    new.dms_d1_force_row.argtypes=[C.POINTER(Force),C.POINTER(Limits),C.c_uint,C.c_uint]
    new.dms_d1_force_row.restype=C.c_char_p
    new.dms_d1_force_sources.argtypes=[C.POINTER(PigMetadata),C.POINTER(Death),C.POINTER(C.c_ubyte)]
    new.dms_d1_force_sources.restype=C.c_ulong

def quick(x,y,z):
    a,b,c=sorted((x,y,z),reverse=True)
    t=b//4+c//8
    return a+t+t//2

def target(typ=4, movement=1, size=U, mass=U, velocity=(0,0,0), pos=(0,0,0),flags=0):
    r=record(typ,0,oid=0,ctrl=0,life=0x3fffffff,flags=flags)
    r[11]=movement
    struct.pack_into('<3i',r,18,*pos)
    struct.pack_into('<i',r,66,size)
    struct.pack_into('<3i',r,94,*velocity)
    struct.pack_into('<i',r,118,mass)
    return r

def limits(lib,records):
    result=Limits()
    lib.dms_d1_force_limits_init(C.byref(result))
    for r in records:
        lib.dms_d1_force_limits_record(C.byref(result),U8.from_buffer_copy(r))
    return result

def expected(records,radius,strength,diff):
    if diff>=5: return 'explosion force row'
    targets=[r for r in records if r[4] in (2,4,9)]
    if not radius or strength<=0 or not targets: return None
    points=[struct.unpack_from('<3i',r,18) for r in records if r[4]!=255]
    spans=[max(p[i] for p in points)-min(p[i] for p in points) for i in range(3)]
    if max(spans)>MAX or quick(*spans)>MAX:
        return 'explosion force distance'
    if radius<0: return None
    if any(not 0<struct.unpack_from('<i',r,66)[0]<=MAX-(radius-1) for r in targets):
        return 'explosion force size'
    if any(r[4]==2 for r in targets) and 2*(7-diff)*strength>MAX:
        return 'explosion force rotation'
    phys=[r for r in targets if r[4]!=9 and r[11]==1]
    masses=[struct.unpack_from('<i',r,118)[0] for r in phys]
    if any(m<3 for m in masses): return 'explosion force mass'
    for r,mass in zip(phys,masses):
        q=U*U//mass
        # Both signs of an impulse can occur. Negative fixmul uses
        # an arithmetic right shift: ceil magnitude is the bound.
        for v in struct.unpack_from('<3i',r,94):
            if (strength*q+U-1)//U > min(MAX-v,v-MIN):
                return 'explosion force velocity'
    return None

def force_row(lib,force,lim,oid,diff):
    result=lib.dms_d1_force_row(C.byref(force),C.byref(lim),oid,diff)
    return result.decode() if result else None

def arithmetic(lib):
    rng=random.Random(20261215)
    stats=Counter()
    samples=[0,1,2,3,4,7,8,9,U,MAX//2,MAX,MAX+1,2**32-1]
    for x in samples:
        for y in samples:
            for z in samples:
                result=C.c_ulong(0xffffffff)
                got=bool(lib.dms_d1_force_quick(x,y,z,C.byref(result)))
                want=max(x,y,z)<=MAX and quick(x,y,z)<=MAX
                assert got==want and (not got or result.value==quick(x,y,z))
                stats['quick distance comparisons']+=1
    for _ in range(1000):
        vec=[rng.randrange(2**32) for _ in range(3)]
        result=C.c_ulong()
        got=bool(lib.dms_d1_force_quick(*vec,C.byref(result)))
        assert got==(max(vec)<=MAX and quick(*vec)<=MAX)
        assert not got or result.value==quick(*vec)
        stats['quick distance comparisons']+=1
    scenes=[[],[target()],[target(2)],[target(9,mass=0)],
            [target(255,pos=(MIN,MIN,MIN)),target()],
            [target(4,flags=2,mass=0)], [target(2,movement=0,mass=0)],
            [target(4,mass=3)],[target(4,mass=2)],
            [target(4,mass=MAX,velocity=(MAX-1,0,0))],
            [target(4,velocity=(MIN,0,0))],[target(4,size=0)],
            [target(9,size=MAX)],[target(9,size=-1)],
            [target(pos=(MIN,0,0)),target(5,pos=(0,0,0))],
            [target(pos=(0,0,0)),target(5,pos=(MAX,MAX,MAX))]]
    for _ in range(180):
        scenes.append([target(rng.choice((2,4,5,9,11,255)),rng.choice((0,1,3)),
            rng.choice((MIN,-1,0,1,U,MAX)),rng.choice((MIN,0,2,3,U,MAX)),
            tuple(rng.choice((MIN,-U,0,U,MAX)) for _ in range(3)),
            tuple(rng.choice((-U,0,U)) for _ in range(3))) for _ in range(rng.randrange(1,6))])
    for records in scenes:
        lim=limits(lib,records)
        for diff in range(5):
            for radius in (-1,0,1,U,MAX):
                boundary=MAX//(2*(7-diff))
                for strength in (MIN,-1,0,1,U,boundary,boundary+1,MAX):
                    f=Force()
                    f.strength[17][diff][:]=struct.pack('<i',strength)
                    f.radius[17][:]=struct.pack('<i',radius)
                    want=expected(records,radius,strength,diff)
                    got=force_row(lib,f,lim,17,diff)
                    assert got==want,(radius,strength,diff,got,want)
                    stats['force envelope comparisons']+=1
                    stats['force envelope rejected']+=got is not None
    return stats

def matrix(old,new,original,reference=False):
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        p=Path(folder)/'candidate.pig'
        def trial(data,first=False):
            p.write_bytes(data)
            a,b=([t() for t in (*TYPES,Death,Smart)] for _ in range(2))
            f=Force()
            C.memset(C.byref(f),255,C.sizeof(f))
            x=old.dms_d1_pig_metadata_with_smart_children(os.fsencode(p),*map(C.byref,a))
            y=new.dms_d1_pig_metadata_with_explosion_force(os.fsencode(p),*map(C.byref,b),C.byref(f))
            assert x==y and [bytes(t) for t in a]==[bytes(t) for t in b]
            assert p.read_bytes()==data
            stats['PIG comparisons']+=1
            if not y:
                assert bytes(f)==bytes(C.sizeof(f))
                stats['PIG rejected']+=1
                return False
            for oid in range(30):
                off=57832+115*oid
                assert bytes(f.strength[oid])==data[off+45:off+65]
                assert bytes(f.radius[oid])==data[off+109:off+113]
                stats['physical row comparisons']+=1
            if first:
                m,g=PigMetadata(),Force()
                assert new.dms_d1_pig_metadata_with_explosion_force(os.fsencode(p),C.byref(m),*[None]*7,C.byref(g))
                assert bytes(m)==bytes(b[0]) and bytes(f)==bytes(g)
                if reference:
                    print('Reference rows with nonzero radius:',sum(any(r) for r in f.radius), 'of 30',flush=True)
                    print('Reference rows with positive radius/strength:',sum(
                        struct.unpack('<i',bytes(f.radius[i]))[0]>0 and any(
                            struct.unpack('<i',bytes(s))[0]>0 for s in f.strength[i]) for i in range(30)),flush=True)
            for typ,oid,ctrl,life,flags,owner in (
                (5,17,9,0x3fffffff,0,4),(5,17,2,0x3fffffff,0,2),(11,17,0,0,0,4),
                (255,17,9,0,0,4),(5,17,9,0,2,4),(5,29,9,0x3fffffff,0,4),
                (11,19,0,0,0,4),(11,19,0,0x3fffffff,0,4),
                (11,19,9,0x3fffffff,0,4),(5,30,9,0,0,4)):
                obj=record(typ,0,flags,oid,ctrl,life,owner)
                finite=ctrl!=2 and (life!=0x3fffffff or ctrl==9 and oid<30 and b[0].homing[oid])
                row=oid<30 and any(f.radius[oid]) and typ!=255 and not flags&2 and (typ==5 or finite)
                want=(1<<oid) if row else 0
                if row and oid==17: want|=1<<(19 if owner==4 else 29)
                got=new.dms_d1_force_sources(C.byref(b[0]),C.byref(b[6]),U8.from_buffer_copy(obj))
                assert got==want,(typ,oid,got,want)
                stats['producer comparisons']+=1
            return True
        if not trial(original,True): return stats
        for oid in (0,1,17,19,29):
            off=57832+115*oid
            for field in (45,49,53,57,61,109):
                for v in (MIN,-1,0,1,U,MAX):
                    changed=bytearray(original)
                    struct.pack_into('<i',changed,off+field,v)
                    trial(changed)
        for n in (0,19,20,29,30,31):
            changed=bytearray(original)
            struct.pack_into('<I',changed,57828,n)
            trial(changed)
    return stats

def saved_tables(archive):
    seen=set()
    tables=[]
    for _,data in archive_entries(archive,lambda n:bool(re.search(r'\.sg[0-9]$',n,re.I))):
        digest=hashlib.sha256(data).digest()
        if digest in seen: continue
        seen.add(digest)
        if len(data)<5187 or data[:8]!=b'DGSS\x07\0\0\0' or data[5028:5032]!=bytes(4):
            continue
        count,=struct.unpack_from('<I',data,5183)
        diff,=struct.unpack_from('<I',data,0x13a8+139)
        if not 1<=count<=350 or diff>=5 or len(data)<5187+264*count: continue
        tables.append(([data[5187+264*i:5187+264*(i+1)] for i in range(count)],diff))
    return tables

def reference_snapshots(new,data,tables):
    stats=Counter({'selected rows':0,'selected positive damage rows':0,'selected rejected':0})
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'candidate.pig'; path.write_bytes(data)
        b=[t() for t in (*TYPES,Death,Smart)]
        f=Force()
        assert new.dms_d1_pig_metadata_with_explosion_force(os.fsencode(path),*map(C.byref,b),C.byref(f))
        for records,diff in tables:
            stats['compatible-layout save tables']+=1
            lim=limits(new,records)
            sources=0
            for obj in records:
                typ,oid,ctrl,flags=obj[4],obj[5],obj[10],obj[13]
                life,=struct.unpack_from('<i',obj,90)
                owner,=struct.unpack_from('<h',obj,158)
                finite=ctrl!=2 and (life!=0x3fffffff or ctrl==9 and oid<b[0].weapons and data[57832+115*oid+19])
                row=oid<30 and any(f.radius[oid]) and typ!=255 and not flags&2 and (typ==5 or finite)
                want=1<<oid if row else 0
                if row and oid==17: want|=1<<(19 if owner==4 else 29)
                got=new.dms_d1_force_sources(C.byref(b[0]),C.byref(b[6]),U8.from_buffer_copy(obj))
                assert got==want
                stats['saved source comparisons']+=1
                sources|=got
            for oid in range(30):
                strength,=struct.unpack('<i',bytes(f.strength[oid][diff]))
                radius,=struct.unpack('<i',bytes(f.radius[oid]))
                want=expected(records,radius,strength,diff)
                got=force_row(new,f,lim,oid,diff)
                assert got==want
                stats['snapshot row comparisons']+=1
                if sources&(1<<oid):
                    stats['selected rows']+=1
                    stats['selected positive damage rows']+=strength>0 and radius>0
                    stats['selected rejected']+=got is not None
    return stats


# Registered code-object-relative checks, including the actual player
# component-halving branches and the signed arithmetic, not raw bytes.
ANCHORS=(
    (0x16bca,0x16c7f,{0x16bca:'[esp+0x68],0x0',0x16bcf:'jle 0x16eff',
     0x16c1b:'0x9',0x16c20:'0x4',0x16c25:'0x2',0x16c32:'0xb4198',
     0x16c41:'[ebp+0x5]',0x16c56:'call 0x6713c',0x16c61:'jge 0x16ed4',
     0x16c6b:'0x2',0x16c72:'call 0xe9d0',0x16c79:'je 0x16ed4'}),
    (0x16c7f,0x16cf2,{0x16c89:'imul edx',0x16c8b:'idiv ebx',0x16c91:'sub edx,eax',
     0x16c9f:'imul edx',0x16ca1:'idiv ebx',0x16ca7:'sub edx,eax',
     0x16cba:'call 0x67269',0x16cc5:'call 0x67005',
     0x16cca:'[ebp+0x42]',0x16cd0:'add ebx,esi',0x16cda:'idiv ebx'}),
    (0x16d14,0x16da4,{0x16d1a:'0x7',0x16d1f:'call 0x11798',
     0x16d2e:'add edx,edx',0x16d30:'sub ebx,edi',0x16d32:'neg edx',
     0x16d34:'imul edx,ebx',0x16d41:'sar eax,0x3',0x16d4c:'imul edx,ebx',
     0x16d68:'imul edx,ebx',0x16d86:'call 0x1199c'}),
    (0x16e34,0x16ec1,{0x16e37:'jle 0x16e78',0x16e43:'je 0x16e56',
     0x16e50:'sar eax,1',0x16e52:'[esp+0x18]',0x16e61:'sar eax,1',
     0x16e63:'[esp+0x1c]',0x16e72:'sar eax,1',0x16e74:'[esp+0x20]',
     0x16e83:'sar eax,1',0x16e94:'sar eax,1',0x16ea5:'sar eax,1',
     0x16eb1:'call 0x11798',0x16ebc:'call 0x1199c'}),
    (0x67119,0x6715d,{0x67119:'cmp eax,ebx',0x67122:'xchg ecx,ebx',
     0x67129:'sar ebx,0x2',0x6712c:'sar ecx,0x3',0x6712f:'add ebx,ecx',
     0x67131:'add eax,ebx',0x67133:'sar ebx,1',0x67135:'add eax,ebx',
     0x67141:'sub ebx',0x6714a:'sub ecx',0x67154:'sub eax',0x6715b:'jmp 0x67119'}),
    (0x11798,0x117c7,{0x117a0:'[eax+0xb],0x1',0x117a6:'0x10000',
     0x117ab:'[ecx+0x76]',0x117b6:'idiv ebx',0x117b8:'[ecx+0x5e]',
     0x117bd:'call 0x67082'}),
    (0x1199c,0x11a43,{0x119b0:'call 0x6715d',0x119bf:'sar eax,0x3',
     0x119c4:'0x100',0x119cb:'0x40000',0x119d5:'sar eax,0xe',
     0x119fa:'idiv ebx',0x11a06:'0x4000',0x11a13:'[ecx+0xa6],0x2',
     0x11a28:'0x8000',0x11a39:'call 0x11804'}),
)

def static(archive,objdump,inspect=False):
    before=hashlib.sha256(archive.read_bytes()).digest()
    seen=set()
    for _,data in archive_entries(archive,lambda n:n.lower().endswith('.exe')):
        digest=hashlib.sha256(data).digest()
        if digest in seen or not check_static(data,objdump): continue
        seen.add(digest)
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'code.bin'
            p.write_bytes(code_object(data)[3])
            if inspect:
                for lo,hi in ((0x16b40,0x16f08),(0x670fc,0x6718b),(0x11798,0x117e4),(0x1199c,0x11a50)):
                    print(disassemble(p,objdump,lo,hi))
                continue
            count=0
            for lo,hi,checks in ANCHORS:
                found={}
                for line in disassemble(p,objdump,lo,hi).splitlines():
                    fields=line.split('\t')
                    if len(fields)>=3 and fields[0].strip().endswith(':'):
                        found[int(fields[0].strip()[:-1],16)]=' '.join(fields[2].split())
                for pos,part in checks.items():
                    assert part in found.get(pos,''),(hex(pos),part,found.get(pos))
                    count+=1
            print('Verified force anchors:',count,flush=True)
    assert seen and hashlib.sha256(archive.read_bytes()).digest()==before
    print('Distinct matching executables:',len(seen),'archive unchanged',flush=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--static-only',action='store_true')
    p.add_argument('--inspect',action='store_true',help='local disassembly only')
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    if args.static_only:
        if not args.archive: p.error('--static-only requires --archive')
        static(args.archive,args.objdump,args.inspect)
        return
    old,new=map(load_resource_library,(args.baseline,args.reader))
    bind(old,new)
    print('Synthetic arithmetic:',dict(arithmetic(new)),flush=True)
    print('Synthetic PIG:',dict(matrix(old,new,smart_child_fixture())),flush=True)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        seen=set(); total=Counter(); snapshots=Counter(); tables=saved_tables(args.archive)
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            digest=hashlib.sha256(data).digest()
            if digest in seen: continue
            seen.add(digest)
            if len(data)<8 or struct.unpack_from('<I',data,4)[0]!=584: continue
            with tempfile.TemporaryDirectory() as folder:
                pth=Path(folder)/'candidate.pig'; pth.write_bytes(data)
                prev=[t() for t in (*TYPES,Death,Smart)]
                if not old.dms_d1_pig_metadata_with_smart_children(os.fsencode(pth),*map(C.byref,prev)):
                    continue
            total.update(matrix(old,new,data,True))
            snapshots.update(reference_snapshots(new,data,tables))
        assert total and hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Reference PIG:',dict(total),'archive unchanged',flush=True)
        print('Reference snapshot:',dict(snapshots),flush=True)

if __name__=='__main__':
    main()
