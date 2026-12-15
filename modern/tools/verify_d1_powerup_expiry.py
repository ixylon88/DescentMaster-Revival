#!/usr/bin/env python3
"""Verify expiry consumers with raw fields, independent candidate sets and DOS anchors."""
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
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import bitmap_fixture


class Expiry(C.Structure):
    _fields_ = [('disappearance_sound_ok', C.c_ubyte)]


def bind(old,new):
    args=[C.c_char_p]+[C.POINTER(t) for t in
                      (PigMetadata,ExplosionMetadata,BitmapMetadata,Contents,PowerupBitmapMetadata)]
    old.dms_d1_pig_metadata_with_powerup_bitmaps.argtypes=args
    old.dms_d1_pig_metadata_with_powerup_bitmaps.restype=C.c_int
    new.dms_d1_pig_metadata_with_powerup_expiry.argtypes=args+[C.POINTER(Expiry)]
    new.dms_d1_pig_metadata_with_powerup_expiry.restype=C.c_int
    f=new.dms_d1_resource_saved_powerup_expiry
    f.argtypes=[C.POINTER(t) for t in (PigMetadata,BitmapMetadata,Expiry,C.c_ubyte)]
    f.restype=C.c_int
    f=new.dms_d1_resource_explosion_content_expiry
    f.argtypes=[C.POINTER(t) for t in (PigMetadata,Contents,BitmapMetadata,Expiry,C.c_ubyte)]+[C.c_int]
    f.restype=C.c_int


def expiry_oracle(data):
    off=22912+82*62
    play,=struct.unpack_from('<i',data,off)
    sound,=struct.unpack_from('<h',data,off+16)
    n,a=sound_map_offsets(data)
    valid=sound<0
    if 0<=sound<250:
        alt=data[a+sound]
        valid=data[n+sound]<250 and (alt==255 or alt<250 and data[n+alt]<250)
    _,_,draw=bitmap_oracle(data)
    return valid, bool(valid and clip_safe(data,62) and (play<=0 or draw[62]))


def finite_candidate(info,obj,spawn):
    if not spawn or obj[4]==255 or obj[13]&2:
        return False
    _,_,_,templates,_,_,_=info
    typ,child,count,creator=struct.unpack_from('<4b',bytes(obj),86)
    if count<=0:
        if obj[4]!=2 or obj[5]>=len(templates):
            return False
        child,count,probability,typ=templates[obj[5]]
        if count==0 or probability<=0:
            return False
    if typ!=7:
        return False
    choices={child}
    if child in (12,14,15,16):
        choices.add(1)
    elif child==13:
        choices.add(22)
    if creator==-1:
        choices.discard(1)
    return bool(choices & {1,2,10,11})


def matrix(old,new,original):
    stats=Counter()
    types=(PigMetadata,ExplosionMetadata,BitmapMetadata,Contents,PowerupBitmapMetadata)
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'candidate.pig'

        def trial(data,full=False):
            path.write_bytes(data)
            before,after=[t() for t in types],[t() for t in types]
            x=Expiry(255)
            name=os.fsencode(path)
            a=old.dms_d1_pig_metadata_with_powerup_bitmaps(name,*map(C.byref,before))
            b=new.dms_d1_pig_metadata_with_powerup_expiry(name,*map(C.byref,after),C.byref(x))
            assert a==b and list(map(bytes,before))==list(map(bytes,after))
            assert path.read_bytes()==data
            stats['PIG comparisons']+=1
            if not a:
                assert x.disappearance_sound_ok==0
                stats['PIG rejected']+=1
                return
            m,_,v,c,_=after
            sound,ok=expiry_oracle(data)
            assert bool(x.disappearance_sound_ok)==sound
            stats['expiry predicate comparisons']+=1
            stats['expiry predicate rejected']+=not ok
            info=raw(data)
            if full:
                m_only=PigMetadata(); x_only=Expiry()
                assert new.dms_d1_pig_metadata_with_powerup_expiry(name,C.byref(m_only),None,None,None,None,C.byref(x_only))
                assert bytes(m_only)==bytes(m) and bytes(x_only)==bytes(x)
            for typ,ctrl,flags,life in itertools.product(
                    (3,7,255),(0,13),(0,2),(-2**31,-2**31+13106,-2**31+13107,-1,0,1,0x3fffffff,0x40000000,2**31-1)):
                obj=(C.c_ubyte*264)()
                obj[4],obj[10],obj[13]=typ,ctrl,flags
                obj[90:94]=struct.pack('<i',life)
                want=typ==255 or ctrl!=13 or flags&2 or life==0x3fffffff or (life-13107>=-2**31 and ok)
                actual=bool(new.dms_d1_resource_saved_powerup_expiry(C.byref(m),C.byref(v),C.byref(x),obj))
                assert actual==bool(want)
                stats['saved comparisons']+=1
                stats['saved rejected']+=not actual
            ids=range(256) if full else (0,1,2,10,11,12,13,14,15,16,22,27,28,255)
            for child,creator,spawn in itertools.product(ids,(0,255),(0,1)):
                obj=(C.c_ubyte*264)()
                obj[4],obj[86],obj[87],obj[88],obj[89]=11,7,child,1,creator
                want=expected(info,obj,spawn) and (ok or not finite_candidate(info,obj,spawn))
                actual=bool(new.dms_d1_resource_explosion_content_expiry(C.byref(m),C.byref(c),C.byref(v),C.byref(x),obj,spawn))
                assert actual==want
                stats['candidate comparisons']+=1
                stats['candidate rejected']+=not actual
            for robot,flags in itertools.product(range(30) if full else (0,23,29),(0,2)):
                obj=(C.c_ubyte*264)()
                obj[4],obj[5],obj[13]=2,robot,flags
                want=expected(info,obj,1) and (ok or not finite_candidate(info,obj,1))
                actual=bool(new.dms_d1_resource_explosion_content_expiry(C.byref(m),C.byref(c),C.byref(v),C.byref(x),obj,1))
                assert actual==want
                stats['candidate comparisons']+=1
                stats['candidate rejected']+=not actual

        trial(original,True)
        off=22912+82*62
        d,=struct.unpack_from('<I',original)
        n,a=sound_map_offsets(original)
        count,=struct.unpack_from('<I',original,d)
        for frames,play in itertools.product((-1,1,2,30),(-2**31,-2**31+13106,-2**31+13107,-1,0,1,2**31//29,2**31//29+1,2**31-1)):
            data=bytearray(original)
            struct.pack_into('<iiiIh',data,off,play,frames,1,0,-1)
            data[off+18:off+78]=bytes(60)
            trial(data)
        for sound,normal,alt in itertools.product((-32768,-1,0,249,250,32767),(0,249,255),(0,249,255)):
            data=bytearray(original)
            struct.pack_into('<iiiIh',data,off,100,1,1,0,sound)
            data[off+18:off+78]=bytes(60)
            if 0<=sound<250:
                data[n+sound]=normal
                data[a+sound]=alt
                # Also exercise the low-memory indirection independently.
                if alt<250 and alt!=sound:
                    data[n+alt]=255
            trial(data)
        for flag,frame,translated in itertools.product((0,1),(0,1,min(count,3),count+1),(0,1,min(count,3),count+1)):
            data=bytearray(original)
            struct.pack_into('<iiiIh',data,off,100,3,1,flag,-1)
            data[off+18:off+78]=bytes(60)
            struct.pack_into('<H',data,off+22,frame)
            if frame and frame<1800:
                struct.pack_into('<H',data,d-3600+2*frame,translated)
            trial(data)
    return stats


ANCHORS=(
    (0x1f8e7,0x1f938,{0x1f8e7:'[esi+0x5a],0x0',0x1f8eb:'jg 0x1f938',
     0x1f8ed:'0x38000',0x1f8f2:'0x3e',0x1f900:'call 0x16f0c',
     0x1f905:'0x135526',0x1f90b:'sar ebx,0x10',0x1f911:'jle 0x1f938',
     0x1f927:'0x10000',0x1f931:'xor ebx,ebx',0x1f933:'call 0x22c54'}),
    (0x17a4b,0x17a83,{0x17a4b:'cmp al,0x1',0x17a4f:'cmp al,0x2',
     0x17a53:'cmp al,0xa',0x17a57:'cmp al,0xb',0x17a60:'shl eax,0x6',
     0x17a63:'0xc00000',0x17a68:'[ebx+0x5a]',0x17a7e:'sar eax,1'}),
    (0xdb27,0xdc01,{0xdb2a:'0x3fffffff',0xdb39:'sub edx,eax',
     0xdb60:'call 0x1f880',0xdbdf:'[ebx+0x5a],0x0',0xdbe3:'jge 0xdc01',
     0xdbea:'0x73',0xdbed:'[ebx+0xd],0x2',0xdbf1:'0x135815',
     0xdbfc:'call 0x16f6c'}),
    (0x16b40,0x16bd5,{0x16b4c:'push 0x2',0x16b4e:'push 0x0',
     0x16b50:'push 0x2',0x16b68:'call 0xcec4',0x16b6f:'jge 0x16b78',
     0x16ba3:'0x13413c',0x16baa:'[edx+0x9e],0xffffffff',
     0x16bb4:'[edx+0xa6],0xffff',0x16bbd:'[edx+0xa2],0xffffffff',
     0x16bc7:'[edx+0x5a]',0x16bcf:'jle 0x16eff'}),
    (0x16f0c,0x16f2c,{0x16f12:'push 0xffffffff',0x16f14:'push 0x0',
     0x16f16:'push 0x0',0x16f18:'push 0x0',0x16f24:'call 0x16b40'}),
    (0x22c54,0x22c62,{0x22c54:'0x1000000',0x22c5c:'call 0x229e4'}),
)


def check_static(data,objdump):
    if not static_anchors(data,objdump):
        return 0
    with tempfile.TemporaryDirectory() as folder:
        p=Path(folder)/'code.bin';p.write_bytes(code_object(data)[3])
        for lo,hi,checks in ANCHORS:
            rows={}
            for line in disassemble(p,objdump,lo,hi).splitlines():
                fields=line.split('\t')
                if len(fields)>=3 and fields[0].strip().endswith(':'):
                    rows[int(fields[0].strip()[:-1],16)]=' '.join(fields[2].split())
            for at,value in checks.items():
                assert value in rows.get(at,''),(hex(at),value,rows.get(at))
    return sum(len(g[2]) for g in ANCHORS)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path);p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path);p.add_argument('--static-only',action='store_true')
    p.add_argument('--objdump',default='objdump')
    a=p.parse_args()
    if a.static_only:
        if not a.archive:
            p.error('--static-only requires --archive')
        before=hashlib.sha256(a.archive.read_bytes()).digest();seen=set()
        for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.exe')):
            digest=hashlib.sha256(data).digest()
            if digest in seen: continue
            count=check_static(data,a.objdump)
            if count:
                seen.add(digest);print('Verified powerup expiry anchors:',count)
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
                if digest in seen: continue
                seen.add(digest);path.write_bytes(data)
                if not old.dms_d1_pig_metadata(os.fsencode(path),C.byref(PigMetadata())): continue
                compatible+=1
                play,frames,frame_time,flags,sound=struct.unpack_from('<iiiIh',data,22912+82*62)
                print('Reference clip 62 profile (raw fixed point):',
                      dict(play_time=play,frames=frames,frame_time=frame_time,
                           rod=bool(flags&1),sound=sound),flush=True)
                print('Reference:',dict(matrix(old,new,data)),flush=True)
        assert compatible and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct compatible PIGs:',compatible,'archive unchanged')


if __name__=='__main__':
    main()
