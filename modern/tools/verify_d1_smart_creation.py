#!/usr/bin/env python3
"""Raw Smart-child creation and independent declared-row paging oracle."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_life_death import Death, TYPES
from verify_d1_smart_parent import U8, record
from inspect_d1_normal_profile import code_object, disassemble
from verify_d1_life_death import check_static
from verify_d1_explosion_bitmaps import BitmapMetadata, oracle as bitmap_oracle
from verify_d1_explosion_payload import clip_safe
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import smart_child_fixture

F = 65536//5
MIN, MAX = -2**31, 2**31-1

class Row(C.Structure):
    _fields_ = [(x, C.c_ubyte) for x in ('render','model','flash','wall')]+[
        ('bitmap',C.c_ubyte*2),('picture',C.c_ubyte*2),('life',C.c_ubyte*4)]+[
        (x,C.c_ubyte) for x in ('sound_ok','flash_size_ok','shape_ok','physics_ok','paging_ok')]

class Smart(C.Structure):
    _fields_ = [('row',Row*2)]

def at(data,fmt,off):
    return struct.unpack_from('<'+fmt,data,off)[0]

def trunc(n,d):
    return (abs(n)//d)*(-1 if n<0 else 1)

def div_ok(n,d):
    return d>0 and MIN<=trunc(n*65536,d)<=MAX

def raw(data):
    directory=at(data,'I',0)
    count=at(data,'I',directory)
    n=at(data,'I',57828)
    models=at(data,'I',61750)
    normal,alt=sound_map_offsets(data)
    _,pages,draw=bitmap_oracle(data)
    def shape(i):
        if i==0:
            return (64,64)
        h=directory+8+17*(i-1)
        return (data[h+9]+256*bool(data[h+8]&128),data[h+10])
    def translation(i):
        return at(data,'H',directory-3600+2*i) if i else 0
    def page(i):
        return 0<=i<=count and (not i or translation(i)<=count)
    def blob(i):
        return page(i) and min(*shape(i),*shape(translation(i)))>0
    def clip_page(i):
        return i>=128 or i<70 and pages[i]
    def clip_time(i,t):
        play,nf=struct.unpack_from('<ii',data,22912+82*i)
        product=(nf-1)*t
        return play>0 and MIN<=product<=MAX and div_ok(product,play)
    for oid in (19,29):
        o=57832+115*oid
        b=data[o:o+115]
        mode,model,inner,persist,flash=b[:5]
        wall,vc,homing=b[10],b[15],b[19]
        bitmap,picture=at(b,'H',31),at(b,'H',113)
        life=at(b,'i',105)
        sound=at(b,'h',5)
        sound_ok=sound<0 or sound<250 and data[normal+sound]<250 and (
            data[alt+sound]==255 or data[alt+sound]<250 and data[normal+data[alt+sound]]<250)
        flash_size=at(b,'i',37)>0
        shape_ok=mode==255 or mode in (1,3) and at(b,'i',33)>0
        if mode==1:
            shape_ok=shape_ok and blob(bitmap)
        if mode==2 and model<models:
            radius=at(data,'i',61754+734*model+726)
            ratio=at(b,'i',97)
            shape_ok=0<radius<=MAX//2 and div_ok(radius,ratio) and trunc(radius*65536,ratio)>0
        mass,drag,thrust=struct.unpack_from('<iii',b,85)
        mask=0
        if persist<=1 and mass>=3 and 0<=drag<=65536:
            for diff,speed in enumerate(struct.unpack_from('<5i',b,65)):
                if speed>=0 and (not thrust or div_ok(thrust,speed//8)):
                    mask|=1<<diff
        paging=oid>=n or (page(picture) and clip_page(flash) and clip_page(wall) and (
            mode!=1 or page(bitmap)) and (mode!=2 or model<models) and (mode!=3 or clip_page(vc)))
        expected=bytes((mode,model,flash,wall))+b[31:33]+b[113:115]+b[105:109]+bytes((
            sound_ok,flash_size,shape_ok,mask,paging))
        for typ in (5,11,255):
            for diff in range(5):
                if typ==255: error=None
                elif oid>=n: error='smart child resource'
                elif not shape_ok or mode==2 and inner<128 and inner>=models or mode==3 and (
                    vc>=70 or not draw[vc]): error='smart child render'
                elif typ!=5 and flash<128 and (not clip_safe(data,flash) or
                    at(data,'i',22912+82*flash)>0 and (not flash_size or not draw[flash])):
                    error='smart child flash'
                elif not sound_ok: error='smart child sound'
                elif life<MIN+F: error='smart child lifetime'
                elif mode==3 and (not clip_time(vc,life-F if life<0 else min(life,at(data,'i',22912+82*vc))) or
                    life>=0 and (homing or life!=0x3fffffff) and not clip_time(vc,-F*(4 if homing else 1))):
                    error='smart child lifetime'
                elif not mask & (1<<diff): error='smart child physics'
                else: error=None
                yield oid,expected,typ,diff,error

def bind(old,new):
    args=[C.c_char_p]+[C.POINTER(t) for t in TYPES]+[C.POINTER(Death)]
    old.dms_d1_pig_metadata_with_life_death.argtypes=args
    old.dms_d1_pig_metadata_with_life_death.restype=C.c_int
    new.dms_d1_pig_metadata_with_smart_children.argtypes=args+[C.POINTER(Smart)]
    new.dms_d1_pig_metadata_with_smart_children.restype=C.c_int
    f=new.dms_d1_resource_smart_creation
    f.argtypes=[C.POINTER(t) for t in (PigMetadata,BitmapMetadata,Death,Smart,C.c_ubyte)]+[C.c_uint]
    f.restype=C.c_char_p
    new.dms_d1_resource_smart_preload.argtypes=[C.POINTER(Smart)]
    new.dms_d1_resource_smart_preload.restype=C.c_int

def matrix(old,new,original,reference=False):
    stats=Counter()
    with tempfile.TemporaryDirectory() as tmp:
        path=Path(tmp)/'candidate.pig'
        def trial(data,baseline=False):
            path.write_bytes(data)
            a,b=([t() for t in (*TYPES,Death)] for _ in range(2))
            smart=Smart()
            C.memset(C.byref(smart),255,C.sizeof(smart))
            ok1=old.dms_d1_pig_metadata_with_life_death(os.fsencode(path),*map(C.byref,a))
            ok2=new.dms_d1_pig_metadata_with_smart_children(os.fsencode(path),*map(C.byref,b),C.byref(smart))
            assert ok1==ok2 and [bytes(x) for x in a]==[bytes(x) for x in b]
            assert path.read_bytes()==data
            stats['PIG comparisons']+=1
            if not ok2:
                assert bytes(smart)==bytes(C.sizeof(smart))
                stats['PIG rejected']+=1
                return False
            if baseline and reference:
                print('Reference child rows:',sum(i<b[0].weapons for i in (19,29)),
                      'of 2; rendered Vclips:',sum(r.render==3 for r in smart.row),flush=True)
            # Optional predecessor structures can be omitted.
            if baseline:
                m,s=PigMetadata(),Smart()
                assert new.dms_d1_pig_metadata_with_smart_children(os.fsencode(path),C.byref(m),*[None]*6,C.byref(s))
                assert bytes(m)==bytes(b[0]) and bytes(s)==bytes(smart)
            for oid,expected,typ,diff,error in raw(data):
                r=smart.row[oid==29]
                assert bytes(r)==expected,(oid,list(bytes(r)),list(expected))
                if not b[-1].impact[17]:
                    error=None
                obj=U8.from_buffer_copy(record(typ,0,owner=4 if oid==19 else 2))
                actual=new.dms_d1_resource_smart_creation(C.byref(b[0]),C.byref(b[2]),C.byref(b[-1]),C.byref(smart),obj,diff)
                assert actual==(error.encode() if error else None),(oid,typ,diff,actual,error)
                stats['creation comparisons']+=1
                stats['creation rejected']+=actual is not None
            assert bool(new.dms_d1_resource_smart_preload(C.byref(smart)))==all(r.paging_ok for r in smart.row)
            stats['row comparisons']+=2
            stats['paging comparisons']+=1
            return True
        if not trial(original,True):
            return stats
        base=bytearray(original)
        struct.pack_into('<i',base,57832+115*17+109,1)
        # Use independent row changes (not a random search). Include signed limits,
        # both selected rows, every difficulty, and all render dispatch values.
        for oid in (19,29):
            o=57832+115*oid
            for off,fmt,values in (
                (0,'B',(0,1,2,3,4,127,128,255)),(1,'B',(0,84,85,255)),
                (2,'B',(0,84,85,255)),(3,'B',(0,1,2,255)),(4,'B',(0,69,70,127,128,255)),
                (5,'h',(-32768,-1,0,249,250,32767)),(10,'B',(0,69,70,128,255)),
                (15,'B',(0,2,69,70,255)),(19,'B',(0,1,255)),(31,'H',(0,1,2,3,1800,65535)),
                (33,'i',(MIN,-1,0,1,MAX)),(37,'i',(MIN,0,1,MAX)),
                (65,'i',(MIN,-1,0,7,8,MAX)),(81,'i',(-1,0,8,MAX)),
                (85,'i',(MIN,0,1,2,3,MAX)),(89,'i',(-1,0,65536,65537)),
                (93,'i',(MIN,-32769,-32768,0,1,32768,MAX)),(97,'i',(MIN,0,1,65536,MAX)),
                (105,'i',(MIN,MIN+F-1,MIN+F,-1,0,1,0x3fffffff,MAX)),(113,'H',(0,1,3,1800,65535))):
                for v in values:
                    changed=bytearray(base)
                    struct.pack_into('<'+fmt,changed,o+off,v)
                    trial(changed)
            for mode in (1,2,3):
                for x in (0,1,65536,MAX):
                    changed=bytearray(base)
                    changed[o]=mode
                    changed[o+1]=0
                    changed[o+2]=255
                    changed[o+15]=69
                    struct.pack_into('<i',changed,o+33,65536)
                    struct.pack_into('<i',changed,o+97,x)
                    struct.pack_into('<i',changed,61754+726,x)
                    if mode==3:
                        struct.pack_into('<i',changed,22912+82*69,x)
                    trial(changed)
        for count in (19,20,29,30,31):
            changed=bytearray(base)
            struct.pack_into('<I',changed,57828,count)
            trial(changed)
    return stats

# Matching registered executable, code-object-relative instruction anchors.
ANCHORS = (
    (0xe500,0xe577,{0xe504:'0x13',0xe509:'0x1d',0xe50e:'[ebp+0x9c],0x4',
     0xe51a:'0x2',0xe542:'0x2de',0xe548:'0x135809',0xe55c:'idiv',0xe56e:'add edx,edx'}),
    (0xe577,0xe5e8,{0xe57c:'0x1357fd',0xe582:'[ebp+0x76]',0xe585:'0x135801',
     0xe58b:'[ebp+0x7a]',0xe5c9:'0x1357d5',0xe5d0:'[ebp+0x46]',
     0xe5db:'0x135811',0xe5e5:'[ebp+0x5a]'}),
    (0xe6a2,0xe770,{0xe6bf:'je 0xe6f4',0xe6c1:'0x5',0xe6c8:'je 0xe6f4',
     0xe6ef:'call 0x16f0c',0xe6fc:'0x1357ab',0xe702:'sar ebx,0x10',
     0xe70f:'[esp+0x34],0x0',0xe714:'je 0xe76f',0xe753:'call 0x22000',
     0xe76a:'call 0x22eb4'}),
    (0xe84c,0xe8e4,{0xe84c:'xor ebx,ebx',0xe85c:'0x1357e9',0xe866:'0x13',
     0xe86a:'0x1d',0xe878:'sar eax,0x2',0xe885:'0x135805',0xe895:'sar eax,1',
     0xe8b5:'je 0xe8e4',0xe8ca:'0x135805',0xe8d2:'sar edx,0x10',
     0xe8d5:'shl eax,0x10',0xe8d8:'idiv ebx'}),
)

def static(archive,objdump):
    before=hashlib.sha256(archive.read_bytes()).digest()
    seen=set()
    for _,data in archive_entries(archive,lambda n:n.lower().endswith('.exe')):
        digest=hashlib.sha256(data).digest()
        if digest in seen or not check_static(data,objdump):
            continue
        seen.add(digest)
        count=0
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'code.bin'
            path.write_bytes(code_object(data)[3])
            for lo,hi,checks in ANCHORS:
                found={}
                for line in disassemble(path,objdump,lo,hi).splitlines():
                    fields=line.split('\t')
                    if len(fields)>=3 and fields[0].strip().endswith(':'):
                        found[int(fields[0].strip()[:-1],16)]=' '.join(fields[2].split())
                for pos,part in checks.items():
                    assert part in found.get(pos,''),(hex(pos),part,found.get(pos))
                    count+=1
        print('Verified creation anchors:',count,flush=True)
    assert seen and hashlib.sha256(archive.read_bytes()).digest()==before
    print('Distinct matching executables:',len(seen),'archive unchanged',flush=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--static-only',action='store_true')
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    if args.static_only:
        if not args.archive: p.error('--static-only requires --archive')
        static(args.archive,args.objdump)
        return
    old,new=map(load_resource_library,(args.baseline,args.reader))
    bind(old,new)
    print('Synthetic:',dict(matrix(old,new,smart_child_fixture())),flush=True)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        seen=set()
        total=Counter()
        for _,data in archive_entries(args.archive,lambda n:n.lower().endswith('.pig')):
            digest=hashlib.sha256(data).digest()
            if digest in seen: continue
            seen.add(digest)
            if at(data,'I',4)!=584: continue
            # Accept only the bounded registered layout.
            with tempfile.TemporaryDirectory() as folder:
                path=Path(folder)/'candidate.pig'
                path.write_bytes(data)
                previous=[t() for t in (*TYPES,Death)]
                if not old.dms_d1_pig_metadata_with_life_death(os.fsencode(path),*map(C.byref,previous)):
                    continue
            total.update(matrix(old,new,data,True))
        assert total and hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Reference:',dict(total),'archive unchanged',flush=True)

if __name__=='__main__':
    main()
