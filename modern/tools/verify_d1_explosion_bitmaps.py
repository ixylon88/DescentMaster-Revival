#!/usr/bin/env python3
"""Independent raw stage-2 clip bitmap / direct saved-object paging oracle."""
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
from verify_d1_explosion_payload import ExplosionMetadata
from verify_d1_streaming_positions import bitmap_fixture
from inspect_d1_normal_profile import code_object, disassemble


class BitmapMetadata(C.Structure):
    _fields_ = [('robot_exp2_pages', C.c_ubyte*30),
                ('vclip_pages_ok', C.c_ubyte*70),
                ('vclip_draw_ok', C.c_ubyte*70)]


def oracle(data):
    d, = struct.unpack_from('<I',data)
    n, = struct.unpack_from('<I',data,d)
    dims = [(64,64)]
    for j in range(n):
        h=data[d+8+17*j:d+25+17*j]
        dims.append((h[9]+256*bool(h[8]&128),h[10]))
    xlat=struct.unpack_from('<1800H',data,d-3600)
    pages,draw=[],[]
    for c in range(70):
        off=22912+82*c
        count,=struct.unpack_from('<i',data,off+4)
        rod=bool(struct.unpack_from('<I',data,off+12)[0]&1)
        ids=struct.unpack_from('<30H',data,off+18)[:max(0,count)]
        actual=[]
        for i in ids:
            if not 0<=i<=n or (i and xlat[i]>n):
                actual=None
                break
            actual.extend((dims[i],dims[xlat[i] if i else 0]))
        pages.append(actual is not None)
        draw.append(count>0 and actual is not None and all(
            shape==(64,64) if rod else min(shape)>0 for shape in actual))
    signs=[struct.unpack_from('<h',data,38444+486*i+116)[0]>=0 for i in range(30)]
    return signs,pages,draw


def bind(lib):
    lib.dms_d1_pig_metadata_with_explosion.argtypes=[C.c_char_p,C.POINTER(PigMetadata),C.POINTER(ExplosionMetadata)]
    lib.dms_d1_pig_metadata_with_explosion.restype=C.c_int
    f=lib.dms_d1_pig_metadata_with_explosion_bitmaps
    f.argtypes=[C.c_char_p,C.POINTER(PigMetadata),C.POINTER(ExplosionMetadata),C.POINTER(BitmapMetadata)]
    f.restype=C.c_int
    f=lib.dms_d1_resource_secondary_preload
    f.argtypes=[C.POINTER(ExplosionMetadata),C.POINTER(BitmapMetadata),C.POINTER(C.c_ubyte)]
    f.restype=C.c_int
    f=lib.dms_d1_resource_explosion_spawn_bitmaps
    f.argtypes=[C.POINTER(PigMetadata),C.POINTER(ExplosionMetadata),C.POINTER(BitmapMetadata),C.POINTER(C.c_ubyte),C.c_int]
    f.restype=C.c_int


def matrix(old,new,original,reference=False):
    stats=Counter()
    with tempfile.TemporaryDirectory() as tmp:
        path=Path(tmp)/'candidate.pig'
        def trial(data, full=False):
            path.write_bytes(data)
            a,b=PigMetadata(),PigMetadata()
            e,f=ExplosionMetadata(),ExplosionMetadata()
            v=BitmapMetadata()
            C.memset(C.byref(v),255,C.sizeof(v))
            x=bool(old.dms_d1_pig_metadata_with_explosion(os.fsencode(path),C.byref(a),C.byref(e)))
            y=bool(new.dms_d1_pig_metadata_with_explosion_bitmaps(os.fsencode(path),C.byref(b),C.byref(f),C.byref(v)))
            assert x==y and bytes(a)==bytes(b) and bytes(e)==bytes(f)
            assert path.read_bytes()==data
            stats['PIG comparisons']+=1
            if not y:
                assert bytes(v)==bytes(C.sizeof(v))
                stats['PIG rejected']+=1
                return
            signs,pages,draw=oracle(data)
            assert list(v.robot_exp2_pages)==signs and list(v.vclip_pages_ok)==pages and list(v.vclip_draw_ok)==draw
            stats['clip comparisons']+=70
            if full and reference:
                print('Reference physical clips:',sum(pages),'page-safe,',sum(draw),'draw-safe,',sum(signs),'direct robot selectors')
            choices=range(256) if full else (0,1,23,29,30,255)
            for typ in (2,4,11,255):
                for i in choices:
                    selected=f.robot_exp2_vclip[i] if typ==2 and i<30 else 255 if typ==2 else f.player_exp_vclip if typ==4 else 2
                    preload=(typ not in (2,4) or typ==2 and i<30 and not signs[i] or selected<70 and pages[selected])
                    for flags,spawn in ((0,0),(0,1),(2,1),(16,128)):
                        o=(C.c_ubyte*264)()
                        o[4],o[5],o[13]=typ,i,flags
                        active=spawn and typ!=255 and not flags&2
                        expected=(not active or selected<70 and b.vclip_frames[selected]>0 and (
                            struct.unpack_from('<i',data,22912+82*selected)[0]<=0 or draw[selected]))
                        got1=bool(new.dms_d1_resource_secondary_preload(C.byref(f),C.byref(v),o))
                        got2=bool(new.dms_d1_resource_explosion_spawn_bitmaps(C.byref(b),C.byref(f),C.byref(v),o,spawn))
                        assert (got1,got2)==(bool(preload),bool(expected)),(typ,i,flags,spawn,selected)
                        stats['target comparisons']+=1
                        stats['preload rejected']+=not got1
                        stats['draw rejected']+=not got2
        trial(original,True)
        d,=struct.unpack_from('<I',original)
        n,=struct.unpack_from('<I',original,d)
        value_set=(0,1,2,3,n,min(n+1,65535),1799,1800,65535)
        # Independent single and combined mutations; final active frame, unused
        # capacity, unsigned high IDs, zero translation, no recursive mapping.
        # A smaller, directed reference matrix avoids rereading every
        # compressed payload thousands of times. The full synthetic
        # matrix still includes every physical/unused boundary.
        choices=(0,2,69) if not reference else tuple(dict.fromkeys((2,struct.unpack_from('<h',original,38444+116)[0],69)))
        for clip in choices:
            if not 0<=clip<70:
                continue
            for count in ((1,3,30) if not reference else (3,)):
                for frame in ((0,count-1,count if count<30 else 29) if not reference else (count-1,)):
                    for i in sorted(set(value_set if not reference else (0,1,n,n+1,1800,65535))):
                        data=bytearray(original)
                        off=22912+82*clip
                        struct.pack_into('<i',data,off+4,count)
                        struct.pack_into('<H',data,off+18+2*frame,i)
                        trial(data)
                        if 0<i<=n and i<1800:
                            for target in sorted(set(value_set if not reference else (0,n,n+1,65535))):
                                for flag in (0,1):
                                    changed=bytearray(data)
                                    struct.pack_into('<H',changed,d-3600+2*i,target)
                                    struct.pack_into('<I',changed,off+12,flag)
                                    trial(changed)
        if not reference:
            for raw in (-32768,-1,0,2,69,70,32767):
                for play in (-1,0,100):
                    data=bytearray(original)
                    struct.pack_into('<h',data,38444+116,raw)
                    struct.pack_into('<i',data,22912+82*2,play)
                    struct.pack_into('<H',data,22912+82*2+18,4)
                    trial(data)
    return stats


# Code-object-relative static anchors for the matching Registered DOS build.
# Match the actual call chain, not a private executable fingerprint.
ANCHORS = (
    (0x55990,0x559cc,{0x55996:'[eax+0x4]',0x5599d:'jle 0x559c7',
     0x559a3:'[edx+0x12]',0x559a7:'0x14',0x559aa:'0x1192cd',
     0x559b7:'call 0x25c88',0x559c0:'add edx,0x2',0x559c5:'jl 0x559a1'}),
    (0x55d09,0x55d37,{0x55d09:'0x1e6',0x55d0f:'0x12977a',
     0x55d15:'sar ebx,0x10',0x55d1b:'jle 0x55d37',0x55d32:'call 0x55990'}),
    (0x55e40,0x55e74,{0x55e42:'xor edx,edx',0x55e44:'call 0x17cf0',
     0x55e61:'call 0x55990',0x55e6f:'call 0x55ccc'}),
    (0x2d6ff,0x2d743,{0x2d70f:'edx*2',0x2d716:'0x134148',
     0x2d71e:'test dl,0x1',0x2d725:'0x13414e',0x2d72e:'call 0xbf80',
     0x2d735:'0x13414e',0x2d73e:'call 0xbf00'}),
    (0xbf00,0xbf7d,{0xbf08:'mov ax,dx',0xbf24:'test bl,0x10',
     0xbf2b:'call 0x25c88',0xbf30:'[edi+0x4]',0xbf34:'[edi+0x6]',
     0xbf51:'idiv ebx',0xbf6d:'idiv ebx'}),
    (0xbf80,0xbfbb,{0xbf91:'mov dx,cx',0xbfab:'0x1192cd',0xbfb6:'call 0x25c88'}),
    (0x25c88,0x25d05,{0x25c91:'0xffff',0x25c9a:'cmp eax,0x1',
     0x25ca3:'0x708',0x25cae:'0x5ab0',0x25cba:'0x1172bc',
     0x25cd5:'0x10f3fc',0x25cdd:'0xffff',0x25cfd:'[ebp+0x9]'}),
    (0x25ed0,0x25f0a,{0x25ee1:'cmp eax,ecx',0x25ef8:'0x1192c4',0x25f05:'movs'}),
    (0x25af3,0x25b05,{0x25af3:'0x200000'}),
    (0x5a649,0x5a65a,{0x5a650:'call 0x25f70'}),
)


def static_anchors(data,objdump):
    try:
        code=code_object(data)[3]
    except (ValueError,struct.error):
        return 0
    with tempfile.TemporaryDirectory() as folder:
        p=Path(folder)/'code.bin'
        p.write_bytes(code)
        found=0
        for lo,hi,expected in ANCHORS:
            if hi>len(code):
                return 0
            rows={}
            for line in disassemble(p,objdump,lo,hi).splitlines():
                fields=line.split('\t')
                if len(fields)>=3 and fields[0].strip().endswith(':'):
                    rows[int(fields[0].strip()[:-1],16)]=' '.join(fields[2].split())
            if not all(part in rows.get(at,'') for at,part in expected.items()):
                return 0
            found+=len(expected)
        return found


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    g=p.add_mutually_exclusive_group()
    g.add_argument('--pig',type=Path)
    g.add_argument('--archive',type=Path,help='optional supplied 7z; test distinct baseline-compatible PIGs, no member identifiers in output')
    p.add_argument('--exe',type=Path,help='caller-supplied matching DOS build for static anchors')
    p.add_argument('--static-only',action='store_true',help='skip matrices; an archive or executable is required')
    p.add_argument('--objdump',default='objdump')
    a=p.parse_args()
    if a.static_only and not (a.exe or a.archive):
        p.error('--static-only requires --exe or --archive')
    if a.exe:
        executable=a.exe.read_bytes()
        anchors=static_anchors(executable,a.objdump)
        assert anchors and a.exe.read_bytes()==executable
        print('Static executable anchors:',anchors,'input unchanged')
    if a.static_only:
        if a.archive:
            before=hashlib.sha256(a.archive.read_bytes()).digest()
            found=set()
            for _,data in archive_entries(a.archive,lambda name: name.lower().endswith('.exe')):
                digest=hashlib.sha256(data).digest()
                if digest in found:
                    continue
                anchors=static_anchors(data,a.objdump)
                if anchors:
                    found.add(digest)
                    print('Static executable anchors:',anchors,flush=True)
            assert found and hashlib.sha256(a.archive.read_bytes()).digest()==before
            print('Distinct matching executables:',len(found),'archive unchanged')
        return
    old,new=map(load_resource_library,(a.baseline,a.reader))
    # Bind old only to its existing interface.
    old.dms_d1_pig_metadata_with_explosion.argtypes=[C.c_char_p,C.POINTER(PigMetadata),C.POINTER(ExplosionMetadata)]
    old.dms_d1_pig_metadata_with_explosion.restype=C.c_int
    bind(new)
    print('Synthetic:',dict(matrix(old,new,bitmap_fixture())))
    if a.pig:
        data=a.pig.read_bytes()
        print('Caller-supplied reference:',dict(matrix(old,new,data,True)))
        assert a.pig.read_bytes()==data
        print('Reference unchanged')
    if a.archive:
        seen=set()
        compatible=0
        original_digest=hashlib.sha256(a.archive.read_bytes()).digest()
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'reference.pig'
            for _,data in archive_entries(a.archive,lambda name: name.lower().endswith('.pig')):
                digest=hashlib.sha256(data).digest()
                if digest in seen:
                    continue
                seen.add(digest)
                path.write_bytes(data)
                m=PigMetadata()
                if not old.dms_d1_pig_metadata(os.fsencode(path),C.byref(m)):
                    continue
                compatible+=1
                print('Caller-supplied distinct compatible reference:',dict(matrix(old,new,data,True)),flush=True)
        assert hashlib.sha256(a.archive.read_bytes()).digest()==original_digest
        print('Distinct baseline-compatible PIGs:',compatible,'archive unchanged')
        assert compatible>0


if __name__=='__main__':
    main()
