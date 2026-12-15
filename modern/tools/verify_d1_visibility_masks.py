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
from inspect_d1_normals import FACE, UNIT, hog_levels, dos_dot
from inspect_d1_side_textures import mine_sides, take, u16, u32
from verify_d1_points import load, side_planes, outside, compare
from verify_d1_life_death import check_static
from inspect_d1_side_types import plane, side_type, QUAD, TRI02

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


def level_geometry(archive, stats):
    seen = set()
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
            yield sides, ids_table, coords


def reference(lib, archive):
    stats = Counter()
    for sides, ids_table, coords in level_geometry(archive, stats):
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


def static(archive,objdump,inspect,anchors=ANCHORS):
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
                for lo,hi,_ in anchors:
                    print(disassemble(path,objdump,lo,hi))
                continue
            for lo,hi,checks in anchors:
                listing = {}
                for line in disassemble(path,objdump,lo,hi).splitlines():
                    fields = line.split('\t')
                    if len(fields)>=3 and fields[0].strip().endswith(':'):
                        listing[int(fields[0].strip()[:-1],16)] = ' '.join(fields[2].split())
                for at,part in checks.items():
                    assert part in listing.get(at,''),(hex(at),part)
    assert seen
    print('Distinct matching executables:',len(seen),'new static anchors:',sum(len(x[2]) for x in anchors))


INTERSECTION_ANCHORS = (
    (0x2e100,0x2e240,{
        0x2e114:'call 0x66fa3',0x2e12c:'call 0x672b1',
        0x2e139:'call 0x672b1',0x2e142:'neg ecx',0x2e144:'sub esi,ebx',
        0x2e148:'je 0x2e163',0x2e14e:'jg 0x2e163',
        0x2e154:'sar eax,0xf',0x2e159:'jge 0x2e163',
        0x2e161:'jge 0x2e16a',0x2e17b:'sar eax,0xf',
        0x2e187:'cmp ebx,eax',0x2e189:'jl 0x2e196',
        0x2e19c:'sar edx,0x10',0x2e19f:'shl eax,0x10',
        0x2e1a2:'idiv ebx',0x2e1b6:'imul ebx',
        0x2e1b8:'sar edx,0xf',0x2e1bb:'or dx,dx',0x2e1be:'setne al',
        0x2e1d9:'imul ebx',0x2e1fc:'imul ebx',
        0x2e221:'call 0x670a9',0x2e22a:'call 0x66f88'}),
    (0x2e240,0x2e3c0,{
        0x2e293:'cmp ecx,ebx',0x2e295:'jle 0x2e29f',
        0x2e297:'cmp ecx,eax',0x2e299:'jle 0x2e2aa',
        0x2e29f:'cmp ebx,eax',0x2e2a1:'jle 0x2e2aa',
        0x2e2bc:'test ebx,ebx',0x2e2be:'jle 0x2e2ce',
        0x2e2c0:'mov ecx,DWORD PTR [eax+0x7098]',
        0x2e2ce:'mov ecx,DWORD PTR [eax+0x709c]',
        0x2e376:'imul edx',0x2e378:'shrd eax,edx,0x10',
        0x2e384:'imul edx',0x2e386:'shrd eax,edx,0x10',
        0x2e38a:'sub ebp,eax',0x2e38e:'jge 0x2e3a3',
        0x2e39b:'shl eax,cl',0x2e39d:'or edx,eax'}),
    (0x2e504,0x2e624,{
        0x2e571:'cmp DWORD PTR [esp+0x30],0x2',
        0x2e57f:'cmp eax,ecx',0x2e596:'cmp edx,esi',
        0x2e5cd:'call 0x2e100',0x2e5e5:'test edx,edx',
        0x2e5f3:'neg ecx',0x2e5f5:'call 0x67082',
        0x2e615:'call 0x2e3c0'}),
    (0x670a9,0x670ce,{
        0x670ab:'or ecx,ecx',0x670b1:'imul ebx',0x670b3:'idiv ecx',
        0x670ba:'imul ebx',0x670bc:'idiv ecx',
        0x670c4:'imul ebx',0x670c6:'idiv ecx'}),
)


class Intersection(C.Structure):
    _fields_ = [('point',C.c_long*3),('fraction',C.c_long)]


def bind_intersection(lib):
    ptr = C.POINTER(C.c_long)
    lib.dms_d1_plane_intersection.argtypes = [ptr,ptr,ptr,ptr,C.c_ulong,C.POINTER(Intersection)]
    lib.dms_d1_plane_intersection.restype = C.c_int
    lib.dms_d1_projected_edges.argtypes = [ptr,C.c_uint,ptr,ptr,C.POINTER(C.c_uint)]
    lib.dms_d1_projected_edges.restype = C.c_int


def i32(x):
    return MIN32 <= x <= MAX32


def trunc(n,d):
    return (-1 if (n<0)!=(d<0) else 1)*(abs(n)//abs(d))


def intersection_model(a,b,q,n,r):
    if not any(n) or any(abs(v)>UNIT for v in n) or not 0<=r<=MAX32:
        return -1,None
    d = tuple(y-x for x,y in zip(a,b))
    w = tuple(x-y for x,y in zip(a,q))
    if not all(map(i32,a+b+q+d+w)):
        return -1,None
    num = dos_dot(n,w)-r
    den = -dos_dot(n,d)
    if not MIN32<num<=MAX32 or not i32(den):
        return -1,None
    if not den or num*den>den*den or abs(num)//32768>=abs(den):
        return 0,None
    k = trunc(num*UNIT,den)
    if not MIN32<k<=MAX32 or MIN32 in d:
        return -1,None
    if any(abs(x*k)>=2**47 for x in d):
        return 0,None
    step = tuple(trunc(x*num,den) for x in d)
    p = tuple(x+y for x,y in zip(a,step))
    if not all(map(i32,step+p)):
        return -1,None
    return 1,(p,k)


def edge_model(vertices,n,p):
    if not any(n) or any(abs(v)>UNIT for v in n) or len(vertices) not in (3,4):
        return None
    if not all(map(i32,p+tuple(x for v in vertices for x in v))):
        return None
    axis = max(range(3),key=lambda i:(abs(n[i]),i))
    i,j = ((2,1),(0,2),(1,0))[axis]
    if n[axis]<0:
        i,j = j,i
    bits = 0
    different = False
    for e,v in enumerate(vertices):
        w=vertices[(e+1)%len(vertices)]
        ui,uj=p[i]-v[i],p[j]-v[j]
        ei,ej=w[i]-v[i],w[j]-v[j]
        f,g=(ui*ej)//UNIT,(uj*ei)//UNIT
        if not all(map(i32,(ui,uj,ei,ej,f,g,f-g))):
            return None
        bits |= (f<g)<<e
        different |= (f<g)!=(ui*ej<uj*ei)
    return bits,different


def vector(v):
    return (C.c_long*len(v))(*v)


def intersection_check(lib,a,b,q,n,r,stats):
    expected=intersection_model(a,b,q,n,r)
    result=Intersection((1,1,1),1)
    code=lib.dms_d1_plane_intersection(vector(a),vector(b),vector(q),vector(n),r,C.byref(result))
    got=(tuple(result.point),result.fraction)
    assert (code,got if code==1 else None)==expected
    stats['plane queries']+=1
    if code==1:
        stats['plane intersections']+=1
        stats['negative fraction']+=result.fraction<0
        rounded=tuple(x+(y-x)*result.fraction//UNIT for x,y in zip(a,b))
        stats['rounded parameter differs']+=rounded!=got[0]
        return got[0]
    assert got==((0,0,0),0)
    stats['guarded no intersection' if code==0 else 'unsupported plane']+=1
    return None


def edge_check(lib,vertices,n,p,stats):
    want=edge_model(vertices,n,p)
    mask=C.c_uint(15)
    ok=lib.dms_d1_projected_edges(vector(tuple(x for v in vertices for x in v)),
                                len(vertices),vector(n),vector(p),C.byref(mask))
    assert (bool(ok),mask.value)==(want is not None,want[0] if want is not None else 0)
    stats['edge queries']+=1
    if want is None:
        stats['unsupported edges']+=1
    else:
        stats['edge mask zero']+=not want[0]
        stats['real determinant sign differs']+=want[1]


def intersection_synthetic(lib):
    stats=Counter()
    rng=random.Random(175)
    for i in range(16000):
        scale=(1<<(i%31)) if i%2 else UNIT
        def point():
            return tuple(rng.randrange(-scale,scale) for _ in range(3))
        n=tuple(rng.randrange(-UNIT,UNIT+1) for _ in range(3))
        a,b,q=point(),point(),point()
        intersection_check(lib,a,b,q,n,(0,16,UNIT,MAX32)[i%4],stats)
        vertices=tuple(point() for _ in range(3+i%2))
        edge_check(lib,vertices,n,a,stats)
    # All dominant axes, ties, signs, and quantization near subunit edges.
    for n in ((0,0,UNIT),(0,0,-UNIT),(UNIT,0,0),(-UNIT,0,0),
              (0,UNIT,0),(0,-UNIT,0),(UNIT,UNIT,0),(UNIT,UNIT,UNIT),
              (-UNIT,UNIT,-UNIT)):
        for y in range(-4,5):
            for x in range(-4,5):
                vertices=((0,0,0),(3,2,1),(6,7,3),(1,9,4))
                edge_check(lib,vertices,n,(x,y,1),stats)
    # Explicit negative fraction and differently quantized reversed lines.
    for z in range(-32,33):
        for dz in range(-32,33):
            intersection_check(lib,(0,0,z),(200000,0,z+dz),(0,0,0),(0,0,UNIT),0,stats)
    return stats


def intersection_reference(lib,archive):
    stats=Counter()
    for sides,table,coords in level_geometry(archive,stats):
        for s,ids in enumerate(table):
            points=[coords[i] for i in ids]
            center=tuple(sum(p[i] for p in points)//8 for i in range(3))
            j=s%6
            f=FACE[j]
            p=[points[k] for k in f]
            v=[ids[k] for k in f]
            internal=sides[6*s+j][0]<65534
            kind,_,normals=side_type(v,p,internal,False)
            if kind==QUAD:
                order=((0,1,2,3),)
                anchor=p[min(range(4),key=v.__getitem__)]
            elif kind==TRI02:
                order=((0,1,2),(2,3,0))
                anchor=p[min((0,2),key=v.__getitem__)]
            else:
                order=((3,0,1),(1,2,3))
                anchor=p[min((1,3),key=v.__getitem__)]
            for indices,n in zip(order,normals):
                vertices=tuple(p[k] for k in indices)
                face_center=tuple(sum(p[i] for p in vertices)//len(vertices) for i in range(3))
                beyond=tuple(2*b-a for a,b in zip(center,face_center))
                for rad in (0,16):
                    hit=intersection_check(lib,center,beyond,anchor,n,rad,stats)
                    if hit is not None and rad==0:
                        edge_check(lib,vertices,n,hit,stats)
                edge_check(lib,vertices,n,vertices[0],stats)
            stats['segments']+=1
    assert stats['supported distinct candidate levels']
    return stats


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--intersections',action='store_true',help='plane and projected-edge diagnostics')
    p.add_argument('--static-only',action='store_true')
    p.add_argument('--inspect',action='store_true',help='local disassembly only; do not publish')
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    if not args.static_only:
        lib=load(args.library); bind(lib)
        if args.intersections:
            bind_intersection(lib)
        print('Synthetic:',dict(intersection_synthetic(lib) if args.intersections else synthetic(lib)),flush=True)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        if not args.static_only:
            print('Private level candidates:',dict(intersection_reference(lib,args.archive) if args.intersections else reference(lib,args.archive)),flush=True)
        static(args.archive,args.objdump,args.inspect,INTERSECTION_ANCHORS if args.intersections else ANCHORS)
        assert hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Archive unchanged')
    elif args.static_only:
        p.error('--static-only requires --archive')


if __name__=='__main__':
    main()
