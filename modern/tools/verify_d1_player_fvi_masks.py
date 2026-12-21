#!/usr/bin/env python3
"""Independent signed projection/box oracle for the first player FVI masks."""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import random
import subprocess

from inspect_d1_normals import FACE, UNIT
from verify_d1_points import side_planes

MIN, MAX = -(1 << 31), (1 << 31) - 1
REV = 'f6fb1c30a06725b403dfa7db4b251ecea1c3efc1'
BLOBS = {
    'MAIN/PHYSICS.C': '604b1fbc8448004ef84a8854af2d1d0951a66397',
    'MAIN/FVI.C': 'b80747581e13ce2c2af220b410a66d2cd896d925',
    'MAIN/GAMESEG.C': '8d58e7ec4decb4ea60e936fcca00799379361b96',
    'MAIN/COLLIDE.C': 'a1f69c859ffda308c8f0b5a688f857d7c70c600c',
    'MAIN/OBJECT.H': '8eba158be8a009a3813251c8ef04caabeb542788',
    'MAIN/STATE.C': '49acde87f394f336ab9167b3970d701ad7494204',
    'VECMAT/VECMAT.ASM': '7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4',
}
CUBE = [(0,0,UNIT),(UNIT,0,UNIT),(UNIT,UNIT,UNIT),(0,UNIT,UNIT),
        (0,0,0),(UNIT,0,0),(UNIT,UNIT,0),(0,UNIT,0)]


class Bounds(C.Structure):
    _fields_ = [('possible', C.c_uint), ('certain', C.c_uint)]


def source_check(path):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(path), *args], text=True).strip()
    assert git('rev-parse', 'HEAD') == REV
    for name, sha in BLOBS.items():
        assert git('rev-parse', f'HEAD:{name}') == sha
        # Also compare the actual working file, not just its commit.
        assert git('hash-object', name) == sha
    print(f'{len(BLOBS)} pinned original source blobs and working files match')


def planes_for(ids, points, internal):
    return [(2*s+i, anchor, normal)
            for s, face in enumerate(FACE)
            for anchor, normals, _ in [side_planes([ids[k] for k in face],
                                                 [points[k] for k in face],
                                                 bool(internal & (1 << s)))]
            for i, normal in enumerate(normals)]


def sat(d):
    return -MAX if d < MIN else MAX if d > MAX else d


def projection(anchor, normal, p):
    delta=[a-b for a,b in zip(p,anchor)]
    if not all(MIN<=x<=MAX for x in delta):
        raise OverflowError(delta)
    return sum(a*b for a,b in zip(normal,delta))//UNIT


def actual_faces(planes, p, radius):
    mask=0
    try:
        for i,anchor,n in planes:
            d=sat(projection(anchor,n,p))
            if d-radius < MIN:
                return None
            if d-radius < -250:
                mask |= 1<<i
    except OverflowError:
        return None
    return mask


def expected_box(planes, low, high, radius):
    """Use analytic affine extrema from normal signs, not eight C corners."""
    if not 0<=radius<=MAX or any(a>b for a,b in zip(low,high)):
        return None
    # Guard the isolated MIN32 dip of the original saturating dot.
    guard=2 if radius==1 and low!=high else radius
    poss=certain=0
    try:
        for i,anchor,n in planes:
            if any(not MIN<=a-o<=b-o<=MAX for a,b,o in zip(low,high,anchor)):
                return None
            left=tuple(a if x>=0 else b for a,b,x in zip(low,high,n))
            right=tuple(b if x>=0 else a for a,b,x in zip(low,high,n))
            minimum,maximum=map(sat,(projection(anchor,n,left),projection(anchor,n,right)))
            if minimum-guard<MIN:
                return None
            if minimum-radius < -250:
                poss|=1<<i
            if maximum-radius < -250:
                certain|=1<<i
    except OverflowError:
        return None
    return poss,certain


def invoke(lib, ids, points, internal, low, high, radius):
    b=Bounds(4095,4095)
    fn=lib.dms_d1_box_faces
    ok=fn((C.c_uint*8)(*ids),(C.c_long*24)(*(x for p in points for x in p)),
          internal,(C.c_long*3)(*low),(C.c_long*3)(*high),radius,C.byref(b))
    if not ok:
        assert (b.possible,b.certain)==(0,0)
        return None
    return b.possible,b.certain


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library', type=Path)
    parser.add_argument('--source', type=Path)
    args=parser.parse_args()
    if args.source:
        source_check(args.source)
    lib=C.CDLL(str(args.library.resolve()))
    lib.dms_d1_box_faces.argtypes=[C.POINTER(C.c_uint),C.POINTER(C.c_long),
                                C.c_uint,C.POINTER(C.c_long),C.POINTER(C.c_long),
                                C.c_ulong,C.POINTER(Bounds)]
    lib.dms_d1_box_faces.restype=C.c_int
    rng=random.Random(245)
    boxes=interior=held=0
    for i in range(1600):
        ids=rng.sample(range(3600),8)
        points=[(x-y,x+y,z) if i%2 else (x,y,z) for x,y,z in CUBE]
        if i%3==0:
            points[0]=tuple(x+rng.randrange(-UNIT//4,UNIT//4) for x in points[0])
        internal=rng.randrange(64)
        planes=planes_for(ids,points,internal)
        scale=UNIT*4 if i%4 else MAX
        lo=[]; hi=[]
        for _ in range(3):
            a,b=sorted((rng.randrange(-scale,scale),rng.randrange(-scale,scale)))
            lo.append(a); hi.append(b)
        low,high=tuple(lo),tuple(hi)
        for radius in (0,1,16,UNIT,MAX):
            want=expected_box(planes,low,high,radius)
            got=invoke(lib,ids,points,internal,low,high,radius)
            assert got==want,(i,low,high,radius,got,want)
            boxes+=1
            if got is None:
                held+=1
                continue
            corners=[actual_faces(planes,p,radius) for p in product(*zip(low,high))]
            assert None not in corners
            union,intersection=0,4095
            for mask in corners:
                union|=mask; intersection&=mask
            assert got==(union,intersection)
            for _ in range(16):
                p=tuple(rng.randint(a,b) for a,b in zip(low,high))
                m=actual_faces(planes,p,radius)
                assert m is not None and m&~union==0 and intersection&~m==0
                interior+=1
    # The source saturation is not a monotone clamp at its very
    # negative endpoint: raw MIN-1 -> -MAX, raw MIN -> MIN, raw
    # MIN+1 -> -MAX. Both box corners can pass radius=1 while an
    # interior point underflows the subsequent subtraction.
    ids=list(range(8))
    points=[(x-y,x+y,z) for x,y,z in CUBE]
    planes=planes_for(ids,points,0)
    _,a,n=next(row for row in planes if row[2][0]>0 and row[2][1]>0)
    y,z=-1500000000,UNIT//2
    rhs=MIN*UNIT-n[1]*(y-a[1])-n[2]*(z-a[2])
    x=a[0]+(-(-rhs//n[0]))
    middle=(x,y,z); low=(x-4,y,z); high=(x+4,y,z)
    assert projection(a,n,middle)==MIN
    assert actual_faces(planes,low,1) is not None and actual_faces(planes,high,1) is not None
    assert actual_faces(planes,middle,1) is None
    assert invoke(lib,ids,points,0,low,high,1) is None
    assert invoke(lib,ids,points,0,low,low,1)==expected_box(planes,low,low,1)
    assert invoke(lib,ids,points,0,middle,middle,1) is None
    assert invoke(lib,ids,points,0,low,high,0)==expected_box(planes,low,high,0)
    print(f'{boxes} independent analytic box comparisons ({held} held), {interior} interior queries; '
          'radius-one saturation dip and singleton controls passed')


if __name__=='__main__':
    main()
