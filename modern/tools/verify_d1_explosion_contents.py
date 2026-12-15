#!/usr/bin/env python3
"""Read-only contained-object candidate and PIG-summary differential checks."""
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
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_explosion_payload import ExplosionMetadata
from verify_d1_explosion_bitmaps import BitmapMetadata, static_anchors
from verify_d1_streaming_positions import bitmap_fixture
from inspect_d1_normal_profile import code_object, disassemble


class Contents(C.Structure):
    _fields_ = [('robot_contents', (C.c_ubyte*4)*30),
                ('powerup_vclip', C.c_ubyte*29),
                ('radius_model', C.c_ubyte)]


def bind(old, new):
    for lib in (old, new):
        f = lib.dms_d1_pig_metadata_with_explosion_bitmaps
        f.argtypes = [C.c_char_p, C.POINTER(PigMetadata),
                      C.POINTER(ExplosionMetadata), C.POINTER(BitmapMetadata)]
        f.restype = C.c_int
    f = new.dms_d1_pig_metadata_with_contained
    f.argtypes = old.dms_d1_pig_metadata_with_explosion_bitmaps.argtypes + [C.POINTER(Contents)]
    f.restype = C.c_int
    f = new.dms_d1_resource_explosion_contents
    f.argtypes = [C.POINTER(PigMetadata), C.POINTER(Contents),
                  C.POINTER(C.c_ubyte), C.c_int]
    f.restype = C.c_int


def raw(data):
    d, = struct.unpack_from('<I', data)
    robots, = struct.unpack_from('<I', data, 38440)
    powerups, = struct.unpack_from('<I', data, 61282)
    models, = struct.unpack_from('<I', data, 61750)
    templates = [struct.unpack_from('<4b', data, 38444+486*i+122) for i in range(robots)]
    clips = [struct.unpack_from('<i', data, 61286+16*i)[0] for i in range(29)]
    radius_id, = struct.unpack_from('<b', data, d-6640+2430)
    radius = struct.unpack_from('<i', data, 38444+486*radius_id)[0] if 0 <= radius_id < 30 else -1
    valid_clips = {i for i in range(70) if
                   1 <= struct.unpack_from('<i', data, 22916+82*i)[0] <= 30 and
                   struct.unpack_from('<i', data, 22920+82*i)[0] > 0}
    return robots, powerups, models, templates, clips, radius, valid_clips


def expected(info, obj, spawn):
    robots, powerups, models, templates, clips, radius, valid_clips = info
    if not spawn or obj[4] == 255 or obj[13]&2:
        return True
    typ, child, count, creator = struct.unpack_from('<4b', bytes(obj), 86)
    if count <= 0:
        if obj[4] != 2:
            return True
        if obj[5] >= robots:
            return False
        child, count, probability, typ = templates[obj[5]]
        # Probability buckets 0..15; the count draw at zero gives one
        # for every nonzero signed template count. No RNG trace assumed.
        if count == 0 or not any(bucket < probability for bucket in range(16)):
            return True
    if typ == 2:
        return 0 <= child < robots and 0 <= radius < models
    if typ != 7:
        return False
    alternatives = {child}
    alternatives.update({12: {1}, 13: {22}, 14: {1}, 15: {1}, 16: {1}}.get(child, set()))
    if creator == -1:
        alternatives.discard(1)
    return all(0 <= i < powerups and clips[i] in valid_clips for i in alternatives)


def matrix(old, new, original):
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        p = Path(folder)/'candidate.pig'

        def trial(data, full=False):
            p.write_bytes(data)
            a,b=PigMetadata(),PigMetadata()
            e,f=ExplosionMetadata(),ExplosionMetadata()
            v,w=BitmapMetadata(),BitmapMetadata()
            c=Contents()
            C.memset(C.byref(c),255,C.sizeof(c))
            args=(os.fsencode(p), C.byref(b), C.byref(f), C.byref(w))
            x=old.dms_d1_pig_metadata_with_explosion_bitmaps(os.fsencode(p),C.byref(a),C.byref(e),C.byref(v))
            y=new.dms_d1_pig_metadata_with_contained(*args,C.byref(c))
            assert x==y and bytes(a)==bytes(b) and bytes(e)==bytes(f) and bytes(v)==bytes(w)
            assert p.read_bytes()==data
            stats['PIG comparisons']+=1
            if not x:
                assert bytes(c)==bytes(C.sizeof(c))
                stats['PIG rejected']+=1
                return
            info=raw(data)
            robots,powerups,models,templates,clips,radius,_=info
            assert bytes(c.robot_contents)==b''.join(struct.pack('<4b',*t) for t in templates)+bytes(4*(30-robots))
            assert list(c.powerup_vclip)==[i if 0<=i<70 else 255 for i in clips]
            assert c.radius_model==(radius if 0<=radius<85 else 255)

            def compare(typ, oid, flags, spawn, ctype, child, count, creator):
                obj=(C.c_ubyte*264)()
                obj[4],obj[5],obj[13]=typ,oid,flags
                obj[86:90]=[ctype&255,child&255,count&255,creator&255]
                result=bool(new.dms_d1_resource_explosion_contents(C.byref(b),C.byref(c),obj,spawn))
                assert result==expected(info,obj,spawn), (typ,oid,flags,spawn,ctype,child,count,creator)
                stats['candidate comparisons']+=1
                stats['rejected candidates']+=not result
            ids=range(256) if full else (0,1,12,13,14,16,22,23,27,28,29,30,127,128,255)
            for typ,child,creator in itertools.product((2,7,255),ids,(0,255)):
                compare(11,0,0,1,typ,child,1,creator)
            for oid in range(30) if full else (0,23,29):
                for count,flags,spawn in itertools.product((0,128,255,1),(0,2),(0,1)):
                    compare(2,oid,flags,spawn,255,255,count,0)
            if full:
                for typ,ctype,count in itertools.product((2,11,255),range(256),(-128,-1,0,1,127)):
                    compare(typ,0,0,1,ctype,0,count,0)
                # Same optional metadata independently of older outputs.
                m=PigMetadata(); only=Contents()
                assert new.dms_d1_pig_metadata_with_contained(os.fsencode(p),C.byref(m),None,None,C.byref(only))
                assert bytes(m)==bytes(b) and bytes(only)==bytes(c)
        trial(original,True)
        d,=struct.unpack_from('<I',original)
        # Stored metadata mutations are not real saved spawn states.
        for count,prob,typ in itertools.product(
                (0,1,127,128,255), (0,1,16,17,127,128,255), (2,7,255)):
            data=bytearray(original)
            data[38444+122:38444+126]=bytes((255,count,prob,typ))
            trial(data)
        for child,typ in itertools.product((0,1,13,22,23,24,28,29,127,128,255),(2,7)):
            data=bytearray(original)
            data[38444+122:38444+126]=bytes((child,255,1,typ))
            trial(data)
        for radius_id in (0,23,24,29,30,127,128,255):
            for model in (0,84,85,-1,256):
                data=bytearray(original)
                data[d-6640+2430]=radius_id
                if radius_id<30:
                    struct.pack_into('<i',data,38444+486*radius_id,model)
                trial(data)
        for p_id,clip in itertools.product((1,2,12,13,22,28),(-1,0,2,69,70,256)):
            data=bytearray(original)
            struct.pack_into('<i',data,61286+16*p_id,clip)
            trial(data)
    return stats


# Code-object-relative checks for the already identified retail DOS
# executable. No reference fingerprints or code bytes are embedded.
ANCHORS = (
    (0x17fed,0x1807d,{
        0x17fed:'[ebp+0x58]',0x17ff5:'jle 0x18013',
        0x18000:'[ebp+0x56],0x7',0x18013:'[ebp+0x4],0x2',
        0x18027:'0x1e6',0x18033:'[edx+0x7b]',0x1803e:'shl eax,0x4',
        0x18044:'sar eax,0xf',0x18047:'sar ebx,0x18',0x1804c:'jge 0x1807d',
        0x18051:'sar ebx,0x18',0x18059:'imul eax,ebx',0x1805c:'sar eax,0xf',
        0x1805f:'inc eax',0x18060:'[ebp+0x58],al',
        0x18063:'[edx+0x7d]',0x18069:'[edx+0x7a]',0x18078:'call 0x17cb4'}),
    (0x17818,0x178a5,{
        0x1781d:'0x4000',0x17831:'[esi+0x57],0x16',
        0x17837:'[esi+0x57],0xc',0x17880:'[esi+0x57],0x1',
        0x17890:'0xffffffff',0x178a1:'[esi+0x58],0x0'}),
    (0x17996,0x17a4b,{
        0x1799f:'sar eax,0x18',0x179a4:'shl eax,0x4',
        0x179a9:'0x107b10',0x179c5:'call 0xcec4',
        0x17a26:'0x107b08',0x17a32:'0x52',0x17a35:'0x134144',
        0x17a44:'[ebx+0xc4],0x0'}),
    (0x17b37,0x17b81,{
        0x17b37:'[ebp+0x53]',0x17b3a:'sar eax,0x18',
        0x17b3d:'0xd05c5',0x17b43:'sar eax,0x18',
        0x17b46:'0x1e6',0x17b4c:'0x2de',0x17b60:'0xddb92',
        0x17b79:'[ebp+0x57]',0x17b7c:'call 0xcec4'}),
    (0x17cb4,0x17ce7,{
        0x17cbf:'[eax+0x56]',0x17cc2:'cmp dl,0x2',
        0x17cd3:'cmp dl,0x7',0x17cd6:'jne 0x17c92'}),
)


def check_static(data,objdump,inspect=None):
    if not static_anchors(data,objdump):
        return 0
    with tempfile.TemporaryDirectory() as folder:
        p=Path(folder)/'code.bin'
        p.write_bytes(code_object(data)[3])
        if inspect:
            print(disassemble(p,objdump,*inspect))
            return 1
        for lo,hi,checks in ANCHORS:
            rows={}
            for line in disassemble(p,objdump,lo,hi).splitlines():
                fields=line.split('\t')
                if len(fields)>=3 and fields[0].strip().endswith(':'):
                    rows[int(fields[0].strip()[:-1],16)]=' '.join(fields[2].split())
            for at,value in checks.items():
                assert value in rows.get(at,''),(hex(at),value)
    return sum(len(g[2]) for g in ANCHORS)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline',type=Path)
    parser.add_argument('reader',type=Path)
    group=parser.add_mutually_exclusive_group()
    group.add_argument('--pig',type=Path)
    group.add_argument('--archive',type=Path)
    parser.add_argument('--inspect-static',nargs=2,type=lambda v:int(v,0),metavar=('START','END'),
                        help='local-only code-object disassembly of matching reference executable')
    parser.add_argument('--static-only',action='store_true')
    parser.add_argument('--objdump',default='objdump')
    a=parser.parse_args()
    if a.inspect_static or a.static_only:
        if not a.archive:
            parser.error('static modes require --archive')
        before=hashlib.sha256(a.archive.read_bytes()).digest()
        seen=set()
        for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.exe')):
            digest=hashlib.sha256(data).digest()
            if digest in seen:
                continue
            count=check_static(data,a.objdump,a.inspect_static)
            if count:
                seen.add(digest)
                if not a.inspect_static:
                    print('Verified contained-object anchors:',count)
                else:
                    break
        assert seen and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct matching executables:',len(seen),'archive unchanged')
        return
    old,new=map(load_resource_library,(a.baseline,a.reader))
    bind(old,new)
    print('Synthetic:',dict(matrix(old,new,bitmap_fixture())),flush=True)
    if a.pig:
        data=a.pig.read_bytes()
        print('Reference:',dict(matrix(old,new,data)),flush=True)
        assert a.pig.read_bytes()==data
    if a.archive:
        before=hashlib.sha256(a.archive.read_bytes()).digest()
        seen=set(); compatible=0
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)/'candidate.pig'
            for _,data in archive_entries(a.archive,lambda n:n.lower().endswith('.pig')):
                digest=hashlib.sha256(data).digest()
                if digest in seen:
                    continue
                seen.add(digest); p.write_bytes(data)
                if not old.dms_d1_pig_metadata(os.fsencode(p),C.byref(PigMetadata())):
                    continue
                compatible+=1
                print('Reference:',dict(matrix(old,new,data)),flush=True)
        assert compatible and hashlib.sha256(a.archive.read_bytes()).digest()==before
        print('Distinct compatible PIGs:',compatible,'archive unchanged')


if __name__=='__main__':
    main()
