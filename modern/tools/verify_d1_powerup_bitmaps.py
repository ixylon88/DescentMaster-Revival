#!/usr/bin/env python3
"""Independent declared-powerup paging and contained-powerup blob oracle."""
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
from verify_d1_explosion_payload import ExplosionMetadata
from verify_d1_explosion_bitmaps import BitmapMetadata, static_anchors
from verify_d1_explosion_contents import Contents, raw, expected
from verify_d1_streaming_positions import bitmap_fixture


class PowerupBitmapMetadata(C.Structure):
    _fields_ = [('vclip_blob_ok', C.c_ubyte * 70), ('declared_pages_ok', C.c_ubyte)]


def bind(old, new):
    args = [C.c_char_p, C.POINTER(PigMetadata), C.POINTER(ExplosionMetadata),
            C.POINTER(BitmapMetadata), C.POINTER(Contents)]
    old.dms_d1_pig_metadata_with_contained.argtypes = args
    old.dms_d1_pig_metadata_with_contained.restype = C.c_int
    new.dms_d1_pig_metadata_with_powerup_bitmaps.argtypes = args + [C.POINTER(PowerupBitmapMetadata)]
    new.dms_d1_pig_metadata_with_powerup_bitmaps.restype = C.c_int
    f = new.dms_d1_resource_explosion_content_bitmaps
    f.argtypes = [C.POINTER(PigMetadata), C.POINTER(Contents),
                  C.POINTER(PowerupBitmapMetadata), C.POINTER(C.c_ubyte), C.c_int]
    f.restype = C.c_int
    f = new.dms_d1_resource_saved_powerup_preload
    f.argtypes = [C.POINTER(BitmapMetadata), C.POINTER(C.c_ubyte)]
    f.restype = C.c_int


def oracle(data):
    d, = struct.unpack_from('<I', data)
    n, = struct.unpack_from('<I', data, d)
    xlat = struct.unpack_from('<1800H', data, d-3600)
    # Bitmap 0 is special, not a directory entry. Build effective
    # normal/low-memory ID pairs rather than applying the C bitsets.
    dimensions = [(64,64)]
    for i in range(n):
        offset = d+8+17*i
        dimensions.append((data[offset+9]+256*(data[offset+8]>>7),data[offset+10]))
    page, blob = [], []
    for clip in range(70):
        off=22912+82*clip
        count, = struct.unpack_from('<i',data,off+4)
        frames=struct.unpack_from('<30H',data,off+18)[:max(0,count)]
        pairs=[(i,0 if i==0 else xlat[i] if i<1800 else -1) for i in frames]
        valid=all(0<=i<=n and 0<=j<=n for i,j in pairs)
        page.append(valid)
        blob.append(bool(count>0 and valid and all(
            dimensions[i][0]>0 and dimensions[i][1]>0
            for pair in pairs for i in pair)))
    count,=struct.unpack_from('<I',data,61282)
    selectors=[struct.unpack_from('<i',data,61286+16*i)[0] for i in range(count)]
    # A negative selector is skipped, whereas an unused clip with
    # signed frame count -1 has an empty paging loop.
    declared=all(v<0 or v<70 and page[v] for v in selectors)
    return page,blob,declared


def matrix(old,new,original,reference):
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'candidate.pig'

        def trial(data,full=False):
            path.write_bytes(data)
            a,b=PigMetadata(),PigMetadata()
            e,f=ExplosionMetadata(),ExplosionMetadata()
            v,w=BitmapMetadata(),BitmapMetadata()
            c,k=Contents(),Contents()
            p=PowerupBitmapMetadata()
            C.memset(C.byref(p),255,C.sizeof(p))
            name=os.fsencode(path)
            x=old.dms_d1_pig_metadata_with_contained(name,C.byref(a),C.byref(e),C.byref(v),C.byref(c))
            y=new.dms_d1_pig_metadata_with_powerup_bitmaps(name,C.byref(b),C.byref(f),C.byref(w),C.byref(k),C.byref(p))
            assert x==y and bytes(a)==bytes(b) and bytes(e)==bytes(f) and bytes(v)==bytes(w) and bytes(c)==bytes(k)
            stats['PIG comparisons']+=1
            assert path.read_bytes()==data
            if not x:
                assert bytes(p)==bytes(C.sizeof(p))
                stats['PIG rejected']+=1
                return
            page,blob,declared=oracle(data)
            assert list(w.vclip_pages_ok)==page
            assert list(p.vclip_blob_ok)==blob and bool(p.declared_pages_ok)==declared
            stats['clip comparisons']+=70
            stats['table rejected']+=not declared
            stats['unconditional expiry page rejected']+=not page[62]
            info=raw(data)
            # The previous raw candidate oracle checks initial animation
            # requirements. Intersect valid clips with the independent
            # bitmap predicate, retaining exactly the previous dispatch.
            combined=(*info[:-1],info[-1]&{i for i,ok in enumerate(blob) if ok})
            choices=range(256) if full else (0,1,2,12,13,14,15,16,22,27,28,29,255)
            for child,creator,spawn in itertools.product(choices,(0,255),(0,1)):
                obj=(C.c_ubyte*264)()
                obj[4],obj[86],obj[87],obj[88],obj[89]=11,7,child,1,creator
                got=bool(new.dms_d1_resource_explosion_content_bitmaps(C.byref(b),C.byref(k),C.byref(p),obj,spawn))
                assert got==expected(combined,obj,spawn)
                stats['candidate comparisons']+=1
                stats['candidate rejected']+=not got
            for robot in range(30) if full else (0,23,29):
                obj=(C.c_ubyte*264)()
                obj[4],obj[5]=2,robot
                got=bool(new.dms_d1_resource_explosion_content_bitmaps(C.byref(b),C.byref(k),C.byref(p),obj,1))
                assert got==expected(combined,obj,1)
                stats['candidate comparisons']+=1
                stats['candidate rejected']+=not got
            for clip,typ,render in itertools.product(
                    (range(-2,72) if full else (-2147483648,-2,-1,0,2,62,69,70,2147483647)),
                    (7,255),(0,5)):
                obj=(C.c_ubyte*264)()
                obj[4],obj[12]=typ,render
                obj[188:192]=struct.pack('<i',clip)
                got=bool(new.dms_d1_resource_saved_powerup_preload(C.byref(w),obj))
                assert got==bool(typ==255 or render!=5 or clip<0 or clip<70 and page[clip])
                stats['saved comparisons']+=1
            if full:
                only=PowerupBitmapMetadata(); m=PigMetadata()
                assert new.dms_d1_pig_metadata_with_powerup_bitmaps(name,C.byref(m),None,None,None,C.byref(only))
                assert bytes(m)==bytes(b) and bytes(only)==bytes(p)

        trial(original,True)
        # Signed selectors, declared versus physical count, inactive slots.
        for slot,selector in itertools.product((0,1,27,28),(-2147483648,-2,-1,0,2,62,69,70,2147483647)):
            data=bytearray(original)
            struct.pack_into('<i',data,61286+16*slot,selector)
            trial(data)
        for count in (0,1,28,29,30):
            data=bytearray(original)
            struct.pack_into('<I',data,61282,count)
            struct.pack_into('<i',data,61286+16*28,70)
            trial(data)
        d,=struct.unpack_from('<I',original)
        n,=struct.unpack_from('<I',original,d)
        clip_choices=(2,62,69) if reference else (0,2,62,69)
        for clip,frame_count in itertools.product(clip_choices,(-1,1,3,30)):
            data=bytearray(original)
            struct.pack_into('<i',data,61286,clip)
            off=22912+82*clip
            struct.pack_into('<iii',data,off,100,frame_count,1)
            # Distinguish active final frame from first unused word.
            tests=(0,max(0,frame_count-1),min(29,max(0,frame_count)))
            for frame,bm in itertools.product(sorted(set(tests)),(0,1,n,n+1,1800,65535)):
                changed=bytearray(data)
                struct.pack_into('<H',changed,off+18+2*frame,bm)
                struct.pack_into('<I',changed,off+12,1)
                trial(changed)
                if 0<bm<=n and bm<1800:
                    struct.pack_into('<H',changed,d-3600+2*bm,n+1)
                    trial(changed)
        # Change the renderer flag alone, then change normal/translated
        # bitmap geometry independently, without copying asset pixels.
        if not reference:
            for flag,source,target in itertools.product((0,1),(0,1,2,3),(0,1,2,3,4)):
                data=bytearray(original)
                struct.pack_into('<i',data,61286,69)
                off=22912+82*69
                struct.pack_into('<I',data,off+12,flag)
                struct.pack_into('<H',data,off+18+4,source)
                struct.pack_into('<H',data,d-3600+2*source,target)
                trial(data)
    return stats


ANCHORS=(
    (0x560fc,0x56130,{0x560fc:'0x5368',0x5610a:'0x107b08',
     0x56113:'jle 0x56122',0x56115:'0x52',0x5611d:'call 0x55990',
     0x56129:'add edx,0x10',0x5612e:'jl 0x5610a'}),
    (0x5614d,0x56180,{0x5614d:'0x5368',0x5615a:'0x107b08',
     0x56163:'jle 0x56172',0x56165:'0x52',0x5616d:'call 0x55990',
     0x56179:'add edx,0x10',0x5617e:'jl 0x5615a'}),
    (0x561b6,0x561ca,{0x561c0:'0x135518',0x561c5:'call 0x55990'}),
    (0x55dfa,0x55e27,{0x55dfa:'[edx+0xbc]',0x55e03:'jle 0x55e27',
     0x55e1d:'0x13413c',0x55e22:'call 0x55990'}),
    (0x1f896,0x1f8e7,{0x1f896:'[eax+0xc0]',0x1f8ae:'sub ecx,ebx',
     0x1f8bd:'[edx+0x8]',0x1f8c3:'add ecx,ebx',0x1f8cb:'inc bl',
     0x1f8d3:'[edx+0x4]',0x1f8dd:'[eax+0x8],0x0',0x1f8e5:'jl 0x1f8bd'}),
    (0x1f940,0x1f976,{0x1f944:'[eax+0xbc]',0x1f958:'[edx+0xc1]',
     0x1f960:'sar eax,0x18',0x1f963:'0x13414e',0x1f96f:'call 0xbf00'}),
)


def check_static(data,objdump):
    if not static_anchors(data,objdump):
        return 0
    with tempfile.TemporaryDirectory() as folder:
        p=Path(folder)/'code.bin'
        p.write_bytes(code_object(data)[3])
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
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline',type=Path)
    parser.add_argument('reader',type=Path)
    group=parser.add_mutually_exclusive_group()
    group.add_argument('--pig',type=Path)
    group.add_argument('--archive',type=Path)
    parser.add_argument('--static-only',action='store_true')
    parser.add_argument('--objdump',default='objdump')
    a=parser.parse_args()
    if a.static_only:
        if not a.archive:
            parser.error('--static-only requires --archive')
        before=hashlib.sha256(a.archive.read_bytes()).digest()
        seen=set()
        for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.exe')):
            digest=hashlib.sha256(data).digest()
            if digest in seen:
                continue
            count=check_static(data,a.objdump)
            if count:
                seen.add(digest)
                print('Verified powerup bitmap anchors:',count)
        assert seen and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct matching executables:',len(seen),'archive unchanged')
        return
    old,new=map(load_resource_library,(a.baseline,a.reader))
    bind(old,new)
    print('Synthetic:',dict(matrix(old,new,bitmap_fixture(),False)),flush=True)
    if a.pig:
        data=a.pig.read_bytes()
        print('Reference:',dict(matrix(old,new,data,True)),flush=True)
        assert a.pig.read_bytes()==data
    if a.archive:
        before=hashlib.sha256(a.archive.read_bytes()).digest()
        seen=set();compatible=0
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'candidate.pig'
            for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.pig')):
                digest=hashlib.sha256(data).digest()
                if digest in seen:
                    continue
                seen.add(digest);p.write_bytes(data)
                if not old.dms_d1_pig_metadata(os.fsencode(p),C.byref(PigMetadata())):
                    continue
                compatible+=1
                print('Reference:',dict(matrix(old,new,data,True)),flush=True)
        assert compatible and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct compatible PIGs:',compatible,'archive unchanged')


if __name__=='__main__':
    main()
