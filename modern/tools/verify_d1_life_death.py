#!/usr/bin/env python3
"""Raw independent negative-life weapon payload and declared impact paging oracle."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import itertools
import os
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_normal_profile import code_object, disassemble
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_explosion_contents import Contents, raw, expected
from verify_d1_explosion_payload import ExplosionMetadata, clip_safe
from verify_d1_explosion_bitmaps import BitmapMetadata, oracle as bitmap_oracle, static_anchors
from verify_d1_powerup_bitmaps import PowerupBitmapMetadata
from verify_d1_powerup_expiry import Expiry
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import bitmap_fixture


class Death(C.Structure):
    _fields_=[('impact',C.c_ubyte*30),('positive_strength',C.c_ubyte*30),('sound_ok',C.c_ubyte)]


TYPES=(PigMetadata,ExplosionMetadata,BitmapMetadata,Contents,PowerupBitmapMetadata,Expiry)


def bind(old,new):
    args=[C.c_char_p]+[C.POINTER(t) for t in TYPES]
    old.dms_d1_pig_metadata_with_powerup_expiry.argtypes=args
    old.dms_d1_pig_metadata_with_powerup_expiry.restype=C.c_int
    new.dms_d1_pig_metadata_with_life_death.argtypes=args+[C.POINTER(Death)]
    new.dms_d1_pig_metadata_with_life_death.restype=C.c_int
    f=new.dms_d1_resource_life_death
    f.argtypes=[C.POINTER(t) for t in (PigMetadata,BitmapMetadata,Death,C.c_ubyte)]+[C.c_uint]
    f.restype=C.c_int
    f=new.dms_d1_resource_death_preload
    f.argtypes=[C.POINTER(t) for t in (PigMetadata,BitmapMetadata,Death)]
    f.restype=C.c_int
    f=new.dms_d1_resource_explosion_content_death
    f.argtypes=[C.POINTER(t) for t in (PigMetadata,Contents,BitmapMetadata,Death,C.c_ubyte)]+[C.c_int,C.c_uint]
    f.restype=C.c_int


def rows(data):
    return [(struct.unpack_from('<b',data,57832+115*i+7)[0],
             struct.unpack_from('<5i',data,57832+115*i+45),
             struct.unpack_from('<i',data,57832+115*i+109)[0])
            for i in range(30)]


def oracle(data):
    weapons=rows(data)
    normal,alt=sound_map_offsets(data)
    a=data[alt+11]
    sound=data[normal+11]<250 and (a==255 or a<250 and data[normal+a]<250)
    _,pages,draw=bitmap_oracle(data)
    n,=struct.unpack_from('<I',data,57828)
    global_ok=all(not r or hit<0 or hit<70 and pages[hit] for hit,_,r in weapons[:n])

    def payload(i,diff,parent):
        if i>=30 or diff>=5:
            return False
        hit,strength,radius=weapons[i]
        if radius==0:
            return True
        if not sound or not clip_safe(data,hit):
            return False
        play,=struct.unpack_from('<i',data,22912+82*hit)
        if play>0 and not draw[hit]:
            return False
        return (strength[diff]<=0 and i!=17) or 0<=parent<350

    def saved(obj,diff):
        typ,oid,ctrl,flags=obj[4],obj[5],obj[10],obj[13]
        life,=struct.unpack_from('<i',bytes(obj),90)
        parent,=struct.unpack_from('<h',bytes(obj),160)
        if typ==255 or flags&2:
            return True
        if life-13107 < -2**31:
            return False
        if ctrl==2:
            return True
        homing=oid<n and oid<30 and data[57832+115*oid+19]!=0
        if life==0x3fffffff and not (ctrl==9 and homing):
            return True
        return payload(oid,diff,parent)

    return weapons,sound,global_ok,payload,saved


def candidate_ids(info,obj,spawn):
    if not spawn or obj[4]==255 or obj[13]&2:
        return set()
    templates=info[3]
    typ,child,count,creator=struct.unpack_from('<4b',bytes(obj),86)
    if count<=0:
        if obj[4]!=2 or obj[5]>=len(templates):
            return set()
        child,count,probability,typ=templates[obj[5]]
        if count==0 or probability<=0:
            return set()
    if typ!=7:
        return set()
    possible={child}|{12:{1},13:{22},14:{1},15:{1},16:{1}}.get(child,set())
    if creator==-1:
        possible.discard(1)
    return possible & {1,2,10,11}


def matrix(old,new,original):
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'candidate.pig'

        def trial(data,full=False):
            path.write_bytes(data)
            before,after=[t() for t in TYPES],[t() for t in TYPES]
            x=Death(); C.memset(C.byref(x),255,C.sizeof(x))
            name=os.fsencode(path)
            a=old.dms_d1_pig_metadata_with_powerup_expiry(name,*map(C.byref,before))
            b=new.dms_d1_pig_metadata_with_life_death(name,*map(C.byref,after),C.byref(x))
            assert a==b and list(map(bytes,before))==list(map(bytes,after))
            assert path.read_bytes()==data
            stats['PIG comparisons']+=1
            if not a:
                assert bytes(x)==bytes(C.sizeof(x))
                stats['PIG rejected']+=1
                return
            m,_,v,c,_,_=after
            weapons,sound,page,payload,saved=oracle(data)
            assert bool(x.sound_ok)==sound
            assert list(x.impact)==[0 if r==0 else hit+1 if 0<=hit<70 else 71 if hit<0 else 255 for hit,_,r in weapons]
            assert list(x.positive_strength)==[sum(1<<j for j,s in enumerate(strength) if s>0) for _,strength,_ in weapons]
            stats['physical row comparisons']+=30
            actual=bool(new.dms_d1_resource_death_preload(C.byref(m),C.byref(v),C.byref(x)))
            assert actual==page
            stats['global preload comparisons']+=1
            stats['global preload rejected']+=not actual
            info=raw(data)
            if full:
                m_only=PigMetadata();x_only=Death()
                assert new.dms_d1_pig_metadata_with_life_death(name,C.byref(m_only),None,None,None,None,None,C.byref(x_only))
                assert bytes(m_only)==bytes(m) and bytes(x_only)==bytes(x)
            for oid,life,ctrl,parent,diff in itertools.product(
                    range(256) if full else (1,2,10,11,17,28,29,30,255),
                    (-2**31,-2**31+13107,-1,0,0x3fffffff,0x40000000),
                    (0,2,9,13),(0,349,350,65535),(0,4)):
                obj=(C.c_ubyte*264)()
                obj[4],obj[5],obj[10]=11,oid,ctrl
                obj[90:94]=struct.pack('<i',life)
                obj[160:162]=struct.pack('<H',parent)
                actual=bool(new.dms_d1_resource_life_death(C.byref(m),C.byref(v),C.byref(x),obj,diff))
                assert actual==saved(obj,diff)
                stats['saved comparisons']+=1
                stats['saved rejected']+=not actual
            for typ,flags in itertools.product((7,255),(0,2)):
                obj=(C.c_ubyte*264)();obj[4],obj[5],obj[13]=typ,255,flags
                actual=bool(new.dms_d1_resource_life_death(C.byref(m),C.byref(v),C.byref(x),obj,0))
                assert actual==saved(obj,0)
                stats['saved comparisons']+=1
                stats['saved rejected']+=not actual
            for child,creator,spawn in itertools.product(
                    range(256) if full else (0,1,2,10,11,12,13,14,15,16,22,255),(0,255),(0,1)):
                obj=(C.c_ubyte*264)();obj[4],obj[86],obj[87],obj[88],obj[89]=11,7,child,1,creator
                want=expected(info,obj,spawn) and all(payload(i,0,0) for i in candidate_ids(info,obj,spawn))
                actual=bool(new.dms_d1_resource_explosion_content_death(C.byref(m),C.byref(c),C.byref(v),C.byref(x),obj,spawn,0))
                assert actual==want
                stats['candidate comparisons']+=1
                stats['candidate rejected']+=not actual
            for robot in range(30) if full else (0,23,29):
                obj=(C.c_ubyte*264)();obj[4],obj[5]=2,robot
                want=expected(info,obj,1) and all(payload(i,4,0) for i in candidate_ids(info,obj,1))
                actual=bool(new.dms_d1_resource_explosion_content_death(C.byref(m),C.byref(c),C.byref(v),C.byref(x),obj,1,4))
                assert actual==want
                stats['candidate comparisons']+=1
                stats['candidate rejected']+=not actual

        trial(original,True)
        off=22912+82*69
        normal,alt=sound_map_offsets(original)
        directory,=struct.unpack_from('<I',original)
        count,=struct.unpack_from('<I',original,directory)
        # Physical/declaration boundary, signed radius and hit selectors.
        for i,radius,hit in itertools.product((1,2,10,11,17,29),(0,1,-1),(-128,-1,0,69,70,127)):
            data=bytearray(original)
            row=57832+115*i
            struct.pack_into('<i',data,row+109,radius)
            struct.pack_into('<b',data,row+7,hit)
            struct.pack_into('<iiiIh',data,off,100,3,1,0,-1)
            data[off+18:off+78]=bytes(60)
            trial(data)
        for n in (0,1,17,29,30):
            data=bytearray(original);struct.pack_into('<I',data,57828,n)
            data[57832+115*29+7]=70;struct.pack_into('<i',data,57832+115*29+109,1)
            trial(data)
        # Vclip arithmetic, rendering and both sound mappings.
        for play,flag,bm in itertools.product((-2**31,-2**31+13107,0,100,2**31-1),(0,1),(0,min(count,3),count+1)):
            data=bytearray(original);row=57832+115*2
            data[row+7]=69;struct.pack_into('<i',data,row+109,1)
            struct.pack_into('<iiiIh',data,off,play,3,1,flag,-1)
            data[off+18:off+78]=bytes(60);struct.pack_into('<H',data,off+22,bm)
            trial(data)
        for direct,alternate,indirect in itertools.product((0,249,255),(0,249,255),(0,255)):
            data=bytearray(original);row=57832+115*2
            data[row+7]=69;struct.pack_into('<i',data,row+109,1)
            struct.pack_into('<iiiIh',data,off,100,1,1,0,-1);data[off+18:off+78]=bytes(60)
            data[normal+11]=direct;data[alt+11]=alternate
            if alternate<250:data[normal+alternate]=indirect
            trial(data)
        for i,diff,strength in itertools.product((2,29),(0,4),(-2**31,-1,0,1,2**31-1)):
            data=bytearray(original);row=57832+115*i
            data[row+7]=69;struct.pack_into('<i',data,row+109,1)
            struct.pack_into('<i',data,row+45+4*diff,strength)
            struct.pack_into('<iiiIh',data,off,100,1,1,0,-1);data[off+18:off+78]=bytes(60)
            trial(data)
    return stats


ANCHORS=(
    (0xdbdf,0xdc01,{0xdbdf:'[ebx+0x5a],0x0',0xdbe3:'jge 0xdc01',0xdbe7:'[ebx+0x5]',
     0xdbea:'0x73',0xdbed:'[ebx+0xd],0x2',0xdbf1:'0x135815',0xdbfc:'call 0x16f6c'}),
    (0xf34c,0xf382,{0xf357:'[eax+0x5a],0x0',0xf35b:'jge 0xf382',0xf35d:'[eax+0xd],0x2',
     0xf363:'[ebp+0x5]',0xf366:'0x73',0xf369:'0x135815',0xf378:'call 0x16f6c'}),
    (0x16f6c,0x17002,{0x16f84:'[eax+0x5]',0x16f8f:'0x73',0x16f9c:'0xb',
     0x16fa7:'call 0x22c54',0x16fb6:'[edi+0x29]',0x16fb9:'[edi+0x4]',
     0x16fc0:'[edi+edx*4+0x2d]',0x16fc4:'[edi+0x6d]',0x16fc7:'[esi+0x9e]',
     0x16fcd:'sar edi,0x10',0x16fd6:'sar ebp,0x18',0x16fe4:'call 0x16b40',
     0x16feb:'test esi,esi',0x16ff1:'call 0xfd8c'}),
    (0xfd8c,0xfdd4,{0xfdb8:'[ebp+0x9c]',0xfdbe:'sar eax,0x10',0xfdcb:'cmp dl,0x11',0xfdce:'jne 0xffc0'}),
    (0x55c18,0x55c4c,{0x55c18:'0x73',0x55c1b:'0x135815',0x55c22:'je 0x55c4c',
     0x55c24:'0x1357ac',0x55c2a:'sar ebx,0x18',0x55c30:'jle 0x55c4c',0x55c47:'call 0x55990'}),
    (0x56130,0x5614d,{0x56130:'0x7064',0x5613d:'call 0x55b74',0x5614b:'jl 0x5613b'}),
)


def check_static(data,objdump):
    if not static_anchors(data,objdump): return 0
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'code.bin';path.write_bytes(code_object(data)[3])
        for lo,hi,checks in ANCHORS:
            listing={}
            for line in disassemble(path,objdump,lo,hi).splitlines():
                fields=line.split('\t')
                if len(fields)>=3 and fields[0].strip().endswith(':'):
                    listing[int(fields[0].strip()[:-1],16)]=' '.join(fields[2].split())
            for at,part in checks.items():
                assert part in listing.get(at,''),(hex(at),part,listing.get(at))
    return sum(len(g[2]) for g in ANCHORS)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path);p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path);p.add_argument('--static-only',action='store_true')
    p.add_argument('--objdump',default='objdump');a=p.parse_args()
    if a.static_only:
        if not a.archive:p.error('--static-only requires --archive')
        before=hashlib.sha256(a.archive.read_bytes()).digest();seen=set()
        for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.exe')):
            digest=hashlib.sha256(data).digest()
            if digest in seen:continue
            count=check_static(data,a.objdump)
            if count:seen.add(digest);print('Verified life death anchors:',count)
        assert seen and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct matching executables:',len(seen),'archive unchanged')
        return
    old,new=map(load_resource_library,(a.baseline,a.reader));bind(old,new)
    print('Synthetic:',dict(matrix(old,new,bitmap_fixture())),flush=True)
    if a.archive:
        before=hashlib.sha256(a.archive.read_bytes()).digest();seen=set();compatible=0
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'candidate.pig'
            for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.pig')):
                digest=hashlib.sha256(data).digest()
                if digest in seen:continue
                seen.add(digest);path.write_bytes(data)
                if not old.dms_d1_pig_metadata(os.fsencode(path),C.byref(PigMetadata())):continue
                compatible+=1
                print('Reference finite child IDs with nonzero overlaid radius:',
                      sum(rows(data)[i][2]!=0 for i in (1,2,10,11)), 'of 4',flush=True)
                print('Reference:',dict(matrix(old,new,data)),flush=True)
        assert compatible and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct compatible PIGs:',compatible,'archive unchanged')


if __name__=='__main__':
    main()
