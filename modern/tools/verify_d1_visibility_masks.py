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
from inspect_d1_normals import FACE, UNIT, hog_levels, dos_dot, dos_sqrt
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


# Control-flow anchors supplement the earlier wall/mask anchors.
PORTAL_ANCHORS = (
    (0x2ebbc,0x2eca0,{
        0x2ec44:'push 0xfffffffe',0x2ec96:'call 0x2ee44'}),
    (0x2f170,0x2f253,{
        0x2f176:'test eax,eax',0x2f17a:'mov eax,DWORD PTR [ebp+0x46]',
        0x2f1dc:'test eax,esi',0x2f1f3:'sar eax,0x10',
        0x2f1f6:'cmp eax,edi',0x2f1f8:'je 0x2f594',
        0x2f1fe:'test DWORD PTR [ebp+0x16],esi',
        0x2f224:'call 0x2e7b0',0x2f24c:'call 0x2e504'}),
    (0x2f380,0x2f42d,{
        0x2f3a3:'mov edx,DWORD PTR [eax+0x13652e]',
        0x2f3ac:'cmp ecx,edx',0x2f3ae:'jne 0x2f38e',
        0x2f3b9:'cmp eax,ebx',0x2f3bb:'jne 0x2f594',
        0x2f3c1:'lea eax,[ebx+0x1]',0x2f3c4:'mov WORD PTR [ebx*2+0x136530],cx',
        0x2f3cc:'mov ds:0x13661c,eax',0x2f3d1:'cmp eax,0x64',
        0x2f3d4:'jge 0x2f5dc',0x2f40c:'call 0x2ee44',
        0x2f415:'je 0x2f4c8',0x2f424:'call 0x670ce',
        0x2f429:'cmp eax,ebx',0x2f42b:'jge 0x2f4b0'}),
    (0x2f4c8,0x2f5dc,{
        0x2f4d6:'cmp edi,0xffffffff',0x2f4d9:'je 0x2f4de',
        0x2f4db:'mov DWORD PTR [ebp+0x1a],edi',
        0x2f529:'call 0x670ce',0x2f52e:'cmp eax,ebx',
        0x2f530:'jge 0x2f594',0x2f565:'mov DWORD PTR [ebp+0x2a],ecx',
        0x2f5d6:'jge 0x2f18f'}),
)

EXTERNAL, BOUNDARY = 65534,65535


class PortalNode(C.Structure):
    _fields_ = [('children',C.c_ushort*6),('face_mask',C.c_ushort),
                ('center_mask',C.c_ushort),('pass_mask',C.c_ushort),
                ('wall_mask',C.c_ushort),('unknown_mask',C.c_ushort),
                ('distance',C.c_ulong*12)]


class PortalReport(C.Structure):
    _fields_ = [(k,C.c_uint) for k in ('discovered','entered','entry_skips','visited_skips',
        'endpoint','wall_segment','wall_face','stop_segment','stop_face')]+[('nearest',C.c_ulong)]


def new_node(children,center=1):
    n=PortalNode()
    n.children[:]=children
    n.center_mask=center
    return n


def mark(n,face,kind,distance=0):
    bit=1<<face
    n.face_mask |= bit
    setattr(n,kind+'_mask',getattr(n,kind+'_mask')|bit)
    n.distance[face]=distance


def valid_node(n,s,count):
    masks=(n.pass_mask,n.wall_mask,n.unknown_mask)
    if n.face_mask>4095 or n.center_mask>63 or sum(masks)!=(masks[0]|masks[1]|masks[2]):
        return False
    if any(m&~n.face_mask for m in masks):
        return False
    for j,c in enumerate(n.children):
        if c==s or count<=c<EXTERNAL or (c>=count and n.pass_mask&(3<<(2*j))):
            return False
    return not any(n.wall_mask&(1<<j) and x>MAX32 for j,x in enumerate(n.distance))


def report_default():
    return [0,0,0,0,BOUNDARY,BOUNDARY,BOUNDARY,BOUNDARY,BOUNDARY,MAX32]


class WalkStop(Exception):
    pass


def recursive_audit(nodes,start,get_node=None):
    # Reference is recursive, unlike the C explicit stack. The visited list
    # is global for the query. The safe cap aborts the ENTIRE walk.
    seen=set()
    r=report_default()
    if get_node is None:
        get_node=nodes.__getitem__
    def walk(s,entry):
        n=get_node(s)
        if not valid_node(n,s,len(nodes)):
            raise WalkStop(0)
        seen.add(s)
        r[0]+=1
        r[1]+=1
        if n.center_mask==0:
            r[4]=s
        for f in range(12):
            bit=1<<f
            if not n.face_mask&bit:
                continue
            child=n.children[f//2]
            if child==entry:
                r[2]+=1
            elif n.unknown_mask&bit:
                r[7:9]=[s,f]
                raise WalkStop(5)
            elif n.wall_mask&bit:
                if n.distance[f]<r[9]:
                    r[5:7]=[s,f]
                    r[9]=n.distance[f]
            elif n.pass_mask&bit:
                if child in seen:
                    r[3]+=1
                elif len(seen)==99:
                    r[0]+=1
                    r[7:9]=[s,f]
                    raise WalkStop(4)
                else:
                    walk(child,s)
    try:
        walk(start,EXTERNAL)
    except WalkStop as e:
        outcome=e.args[0]
        return outcome,report_default() if outcome==0 else r
    return (2 if r[5]!=BOUNDARY else 1 if r[4]!=BOUNDARY else 3),r


def portal_compare(lib,nodes,start,stats,get_node=None):
    expected,r=recursive_audit(nodes,start,get_node)
    # Lazily generated reference ray nodes not reached by the oracle are
    # deliberately invalid, so unexpected C traversal cannot silently pass.
    table=(PortalNode*len(nodes))()
    for i,n in enumerate(nodes):
        if n is None:
            table[i].face_mask=4096
        else:
            table[i]=n
    report=PortalReport()
    code=lib.dms_d1_portal_audit(table,len(nodes),start,C.byref(report))
    got=[getattr(report,k) for k,_ in PortalReport._fields_]
    assert (code,got)==(expected,r),(code,got,expected,r)
    stats['audits']+=1
    stats[('invalid','endpoint','wall','unresolved','limit','unknown')[code]]+=1
    for label,val in zip(('discoveries','entries','entry skips','visited skips'),got[:4]):
        stats[label]+=val


def legacy_cap_attempt():
    # Abstract conditional witness only. Simulate the source order of visits:
    # at 100, quit current frame, then a caller may see an unseen sibling.
    # Never perform the out-of-range write.
    nodes=[[] for _ in range(101)]
    for i in range(99):
        nodes[i].append(i+1)
    nodes[0].append(100)
    visited=[0]
    attempted=[]
    def source_order(s):
        for c in nodes[s]:
            if c in visited:
                continue
            if len(visited)>=100:
                attempted.append(len(visited))
                return
            visited.append(c)
            if len(visited)>=100:
                return
            source_order(c)
    source_order(0)
    assert len(visited)==100 and attempted==[100]
    return len(attempted)


def portal_synthetic(lib):
    stats=Counter()
    rng=random.Random(176)
    for i in range(2500):
        count=rng.randrange(1,141)
        nodes=[]
        for j in range(count):
            choices=[k for k in range(count) if k!=j]+[EXTERNAL,BOUNDARY]
            n=new_node([rng.choice(choices) for _ in range(6)],int(rng.randrange(10)!=0))
            for f,c in enumerate(n.children):
                for bit in (2*f,2*f+1):
                    if rng.randrange(4)==0:
                        continue
                    if c<count:
                        mark(n,bit,'pass' if rng.randrange(6) else 'wall',rng.randrange(4))
                    else:
                        mark(n,bit,'wall',rng.choice((0,1,MAX32)))
                    if i%13==0 and rng.randrange(8)==0:
                        n.pass_mask&=~(1<<bit)
                        n.wall_mask&=~(1<<bit)
                        mark(n,bit,'unknown')
            nodes.append(n)
        portal_compare(lib,nodes,rng.randrange(count),stats)
    # 99, 100, and 101 discoveries: explicit witnesses, not random chances.
    for count in (1,2,98,99,100,101):
        nodes=[new_node([BOUNDARY]*6) for _ in range(count)]
        nodes[-1].center_mask=0
        for j in range(count-1):
            nodes[j].children[0]=j+1
            mark(nodes[j],0,'pass')
        if count==101:
            nodes[0].children[1]=100
            mark(nodes[0],2,'pass')
        portal_compare(lib,nodes,0,stats)
    stats['conditional legacy index-100 attempts (abstract)']=legacy_cap_attempt()
    return stats


def ray_node(s,sides,table,coords,a,b):
    ids=table[s]
    vertices=[coords[i] for i in ids]
    children=[sides[6*s+j][0] for j in range(6)]
    n=new_node(children,0)
    for j,face in enumerate(FACE):
        p=[vertices[k] for k in face]
        v=[ids[k] for k in face]
        internal=children[j]<EXTERNAL
        kind,_,normals=side_type(v,p,internal,False)
        planes=side_planes(v,p,internal)
        start,end=mask_model(planes,a,0),mask_model(planes,b,0)
        if start is None or end is None:
            n.face_mask=4096
            return n
        n.face_mask|=end[0]<<(2*j)
        n.center_mask|=end[2]<<j
        order=((0,1,2,3),) if kind==QUAD else ((0,1,2),(2,3,0)) if kind==TRI02 else ((3,0,1),(1,2,3))
        for f,(indices,normal) in enumerate(zip(order,normals)):
            if not end[0]&(1<<f):
                continue
            face_no=2*j+f
            polygon=tuple(p[k] for k in indices)
            # Special starting-face and nonzero projected-edge contacts
            # are intentionally unsupported, not guessed as nonintersections.
            if start[0]&(1<<f):
                initial=edge_model(polygon,normal,a)
                if initial is None or initial[0]:
                    mark(n,face_no,'unknown')
                    continue
            code,hit=intersection_model(a,b,planes[0],normal,0)
            if code<0:
                mark(n,face_no,'unknown')
            elif code==1:
                point,_=hit
                edges=edge_model(polygon,normal,point)
                if edges is None or edges[0]:
                    mark(n,face_no,'unknown')
                elif internal:
                    mark(n,face_no,'pass')
                else:
                    delta=[x-y for x,y in zip(point,a)]
                    try:
                        distance=dos_sqrt(sum(x*x for x in delta))
                        if distance>MAX32 or not all(map(i32,delta)):
                            raise ValueError()
                        mark(n,face_no,'wall',distance)
                    except ValueError:
                        mark(n,face_no,'unknown')
    return n


def portal_reference(lib,archive):
    stats,topology,rays=Counter(),Counter(),Counter()
    for sides,table,coords in level_geometry(archive,stats):
        count=len(table)
        # Deliberately hypothetical: every real child is a candidate
        # portal. Topological stress, not visibility.
        nodes=[]
        for s in range(count):
            n=new_node([sides[6*s+j][0] for j in range(6)],int(s!=count-1))
            for j,c in enumerate(n.children):
                if c<count:
                    mark(n,2*j,'pass')
            nodes.append(n)
        for start in sorted({0,count//2,count-1}):
            portal_compare(lib,nodes,start,topology)
        # At most four deterministic neighboring-center rays per level.
        # Preclassify only nodes explored by the independent oracle.
        # All real child links are hypothetically open, regardless of
        # actual wall/bitmap state; this is not a game visibility verdict.
        chosen=0
        for s in range(count):
            children=[sides[6*s+j][0] for j in range(6)]
            candidates=[c for c in children if c<count and c!=s]
            if not candidates:
                continue
            child=candidates[0]
            def center(j):
                return tuple(sum(coords[v][k] for v in table[j])//8 for k in range(3))
            a,b=center(s),center(child)
            nodes=[None]*count
            def get(j):
                if nodes[j] is None:
                    nodes[j]=ray_node(j,sides,table,coords,a,b)
                return nodes[j]
            portal_compare(lib,nodes,s,rays,get)
            chosen+=1
            if chosen==4:
                break
        stats['segments']+=count
    assert stats['supported distinct candidate levels']
    return {'candidates':dict(stats),'topology':dict(topology),'hypothetical radius-zero rays':dict(rays)}


def bind_portal(lib):
    lib.dms_d1_portal_audit.argtypes=[C.POINTER(PortalNode),C.c_uint,C.c_uint,C.POINTER(PortalReport)]
    lib.dms_d1_portal_audit.restype=C.c_int


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--portals',action='store_true',help='preclassified portal traversal audit')
    p.add_argument('--intersections',action='store_true',help='plane and projected-edge diagnostics')
    p.add_argument('--static-only',action='store_true')
    p.add_argument('--inspect',action='store_true',help='local disassembly only; do not publish')
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    if args.intersections and args.portals:
        p.error("choose only one diagnostic mode")
    if not args.static_only:
        lib=load(args.library); bind(lib)
        if args.intersections:
            bind_intersection(lib)
        if args.portals:
            bind_portal(lib)
        print('Synthetic:',dict(portal_synthetic(lib) if args.portals else intersection_synthetic(lib) if args.intersections else synthetic(lib)),flush=True)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        if not args.static_only:
            print('Private level candidates:',dict(portal_reference(lib,args.archive) if args.portals else intersection_reference(lib,args.archive) if args.intersections else reference(lib,args.archive)),flush=True)
        static(args.archive,args.objdump,args.inspect,PORTAL_ANCHORS if args.portals else INTERSECTION_ANCHORS if args.intersections else ANCHORS)
        assert hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Archive unchanged')
    elif args.static_only:
        p.error('--static-only requires --archive')


if __name__=='__main__':
    main()
