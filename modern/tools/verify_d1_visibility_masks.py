#!/usr/bin/env python3
"""Validate geometry mask prerequisites for D1 visibility, not a ray caster."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from pathlib import Path
import random
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_normal_profile import code_object, disassemble
from inspect_d1_normals import FACE, UNIT, hog_levels
from inspect_d1_side_textures import mine_sides, take, u16, u32
from verify_d1_points import load, side_planes, outside, compare
from verify_d1_life_death import check_static
from inspect_d1_side_types import plane

RADIUS = 16
MIN32, MAX32 = -(2**31), 2**31-1


class Masks(C.Structure):
    _fields_ = [('face', C.c_uint), ('side', C.c_uint), ('center', C.c_uint)]


def bind(lib):
    for name in ('dms_d1_side_masks', 'dms_d1_point_masks'):
        fn = getattr(lib, name)
        fn.argtypes = [C.POINTER(C.c_uint), C.POINTER(C.c_long),
                       C.c_int if name == 'dms_d1_side_masks' else C.c_uint,
                       C.POINTER(C.c_long), C.c_ulong, C.POINTER(Masks)]
        fn.restype = C.c_int


def mask_model(planes, point, radius):
    anchor, normals, either = planes
    distances = [plane(n, anchor, point) for n in normals]
    if not 0 <= radius <= MAX32 or any(d-radius < MIN32 for d in distances):
        return None
    face = sum((d-radius < -250) << i for i, d in enumerate(distances))
    side = bool(face) if either else face == (1 << len(distances))-1
    return face, int(side), int(outside(planes, point))


def invoke(fn, ids, points, internal, point, radius):
    result = Masks(4095, 63, 63)
    v = (C.c_long * (3*len(ids)))(*(x for p in points for x in p))
    ok = fn((C.c_uint * len(ids))(*ids), v, internal,
            (C.c_long*3)(*point), radius, C.byref(result))
    value = result.face, result.side, result.center
    if not ok:
        assert value == (0,0,0)
        return None
    return value


def side_check(lib, ids, points, internal, point, radius, stats):
    planes = side_planes(ids, points, internal)
    want = mask_model(planes, point, radius)
    got = invoke(lib.dms_d1_side_masks, ids, points, internal, point, radius)
    assert got == want, (got, want, radius)
    stats['side queries'] += 1
    if got is not None:
        stats['side/center differ'] += got[1] != got[2]
        if radius == RADIUS:
            stats['r16 side/center differ'] += got[1] != got[2]
        stats['face set side clear'] += bool(got[0]) and not got[1]
    else:
        stats['rejected arithmetic'] += 1


def synthetic(lib):
    stats = Counter()
    rng = random.Random(174)
    for i in range(6000):
        ids = rng.sample(range(3600), 4)
        height = rng.randrange(-UNIT, UNIT)
        points = [(0,0,0),(UNIT,0,0),(UNIT,UNIT,0),(0,UNIT,height)]
        selected = tuple(rng.randrange(-UNIT,2*UNIT) for _ in range(3))
        for internal in (False, True):
            for radius in (0, RADIUS, 250, UNIT, MAX32):
                side_check(lib, ids, points, internal, selected, radius, stats)
    # Axial exact thresholds: each raw unit around the center and
    # radius-16 boundary; both orientations and all six dominant axes.
    for axis in range(3):
        for sign in (-1,1):
            other = [i for i in range(3) if i != axis]
            pts = []
            for a,b in ((0,0),(UNIT,0),(UNIT,UNIT),(0,UNIT)):
                v = [0,0,0]; v[other[0]],v[other[1]] = a,b
                pts.append(tuple(v))
            if sign < 0:
                pts.reverse()
            ids = list(range(4))
            for distance in range(-270,-219):
                p = [UNIT//2]*3; p[axis] = distance*sign
                for radius in (0, RADIUS):
                    side_check(lib,ids,pts,True,p,radius,stats)
    return stats


def segment_check(lib, ids, points, internal, planes, point, radius, stats):
    local = [mask_model(p,point,radius) for p in planes]
    want = None if None in local else tuple(sum(m[k] << ((2 if k == 0 else 1)*side)
                                                for side,m in enumerate(local)) for k in range(3))
    got = invoke(lib.dms_d1_point_masks,ids,points,internal,point,radius)
    assert got == want, (got,want,radius)
    stats['segment queries'] += 1
    if got is not None:
        stats['side/center differ'] += got[1] != got[2]
        if radius == RADIUS:
            stats['r16 side/center differ'] += got[1] != got[2]
        stats['face set corresponding side clear'] += any(
            got[0] & (3 << (2*s)) and not got[1] & (1 << s) for s in range(6))
        if radius == 0:
            compare(lib.dms_d1_point_mask, ids, points, internal, point, got[2])
            stats['old center API comparisons'] += 1


def reference(lib, archive):
    seen = set(); stats = Counter()
    for name,data in archive_entries(archive,lambda n:n.lower().endswith(('.hog','.rdl'))):
        try:
            levels = list(hog_levels(data)) if name.lower().endswith('.hog') else [('',data)]
        except (ValueError,UnicodeError):
            stats['unreadable container candidates'] += 1
            continue
        for _,rdl in levels:
            digest = hashlib.sha256(rdl).digest()
            if digest in seen:
                continue
            seen.add(digest)
            ids_table = []
            try:
                sides = mine_sides(rdl, segment_vertices=ids_table)
                mine = u32(rdl,8)
                count = u16(rdl,mine+1)
                coords = list(struct.iter_unpack('<iii',take(rdl,mine+5,count*12)))
                if any(len(set(ids)) != 8 or any(i>=count for i in ids) for ids in ids_table):
                    raise ValueError('invalid vertex IDs')
                if any(s[0]<65534 and s[0]>=len(ids_table) for s in sides):
                    raise ValueError('invalid child')
            except (ValueError,struct.error):
                stats['unsupported distinct candidate levels'] += 1
                continue
            stats['supported distinct candidate levels'] += 1
            for seg,ids in enumerate(ids_table):
                points = [coords[i] for i in ids]
                internal = sum((sides[seg*6+j][0]<65534)<<j for j in range(6))
                planes = [side_planes([ids[k] for k in face],[points[k] for k in face],
                                      bool(internal & (1<<j))) for j,face in enumerate(FACE)]
                center = tuple(sum(p[k] for p in points)//8 for k in range(3))
                # Center, vertex, a face-center and a point beyond the cube.
                face_center = tuple(sum(points[k][j] for k in FACE[0])//4 for j in range(3))
                far = (max(p[0] for p in points)+UNIT,center[1],center[2])
                for point in (center,points[0],face_center,far):
                    for radius in (0,RADIUS):
                        segment_check(lib,ids,points,internal,planes,point,radius,stats)
                stats['segments'] += 1
    assert stats['supported distinct candidate levels']
    return stats


ANCHORS = (
    (0xe9d0,0xea5a,{
        0xe9e3:'add edx,0x12',0xe9f0:'mov edx,0x10',
        0xea18:'idiv ecx',0xea3b:'call 0x2ebbc',
        0xea40:'cmp eax,0x1',0xea45:'test eax,eax',
        0xea49:'mov eax,0x1',0xea50:'xor eax,eax'}),
    (0x2ebbc,0x2ee44,{
        0x2ebe8:'call 0x26578',0x2ebf8:'mov DWORD PTR [ebp+0x0],0x3',
        0x2ec96:'call 0x2ee44',0x2ec9b:'mov DWORD PTR [esp+0x24],eax',
        0x2ed13:'cmp esi,0xffffffff',0x2ed41:'push 0x0',
        0x2ed52:'call 0x2ee44'}),
    (0x26578,0x26830,{
        0x2662e:'cmp eax,0xfa',0x26633:'setg al',
        0x26670:'cmp eax,0xffffff06',0x26678:'sub eax,DWORD PTR [esp+0x1c]',
        0x2667c:'cmp eax,0xffffff06',0x2668b:'or esi,eax',
        0x2669b:'add edi,edi',0x266ba:'cmp ecx,0x2',
        0x266c3:'cmp ebp,0x2',0x266d9:'test ecx,ecx',0x266e1:'test ebp,ebp',
        0x26726:'cmp eax,0xffffff06',0x26735:'sub eax,DWORD PTR [esp+0x1c]',
        0x26739:'cmp eax,0xffffff06',0x26757:'shl DWORD PTR [esp+0x44],0x2',
        0x2677a:'cmp ebp,0x6'}),
    (0x2ee44,0x2f750,{
        0x2f136:'cmp BYTE PTR [eax+0xcadc0],0x0',
        0x2f13f:'xor edi,edi',0x2f141:'mov DWORD PTR [ebp+0x76],edi',
        0x2f14d:'call 0x26578',0x2f155:'cwde',0x2f15f:'call 0x26578',
        0x2f173:'sar eax,0x18',0x2f31f:'call 0x28054',
        0x2f324:'test al,0x1',0x2f328:'cmp eax,0x6',
        0x2f337:'test cl,0x2',0x2f33c:'test cl,0x4',
        0x2f351:'call 0x2fa0c',0x2f3c4:'mov WORD PTR [ebx*2+0x136530],cx',
        0x2f3d1:'cmp eax,0x64',0x2f3d4:'jge 0x2f5dc'}),
)


def static(archive,objdump,inspect):
    seen = set()
    for _,data in archive_entries(archive,lambda n:n.lower().endswith('.exe')):
        digest = hashlib.sha256(data).digest()
        if digest in seen or not check_static(data,objdump):
            continue
        seen.add(digest)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)/'code.bin'
            path.write_bytes(code_object(data)[3])
            if inspect:
                for lo,hi in ((0xe9d0,0xea5a),(0x2ebbc,0x2ee44),(0x26578,0x26830),(0x2ee44,0x2f750)):
                    print(disassemble(path,objdump,lo,hi))
                continue
            for lo,hi,checks in ANCHORS:
                listing = {}
                for line in disassemble(path,objdump,lo,hi).splitlines():
                    fields = line.split('\t')
                    if len(fields)>=3 and fields[0].strip().endswith(':'):
                        listing[int(fields[0].strip()[:-1],16)] = ' '.join(fields[2].split())
                for at,part in checks.items():
                    assert part in listing.get(at,''),(hex(at),part)
    assert seen
    print('Distinct matching executables:',len(seen),'new static anchors:',sum(len(x[2]) for x in ANCHORS))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--static-only',action='store_true')
    p.add_argument('--inspect',action='store_true',help='local disassembly only; do not publish')
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    if not args.static_only:
        lib=load(args.library); bind(lib)
        print('Synthetic:',dict(synthetic(lib)),flush=True)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        if not args.static_only:
            print('Private level candidates:',dict(reference(lib,args.archive)),flush=True)
        static(args.archive,args.objdump,args.inspect)
        assert hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Archive unchanged')
    elif args.static_only:
        p.error('--static-only requires --archive')


if __name__=='__main__':
    main()
