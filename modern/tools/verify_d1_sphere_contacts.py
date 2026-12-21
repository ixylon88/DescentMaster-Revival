#!/usr/bin/env python3
"""Independent raw-integer oracle for D1 vector-to-sphere contacts."""
import argparse
from collections import Counter
import ctypes as C
from math import isqrt
from pathlib import Path
import random
import subprocess

from inspect_d1_normals import dos_dot, dos_sqrt
from verify_d1_ordinary_contacts import Q, checked, delta, length
from verify_d1_player_fvi_masks import MIN, MAX, REV, source_check
from verify_d1_visibility_masks import trunc, vector

SQUARE_LIMIT = isqrt((MAX+1)*Q-1)
EXTRA_BLOBS = {
    'FIX/FIX.ASM': 'b7d5498fdd115669902d87ad84b7833f72abf0ac',
    'FIX/FIX.INC': '3a3517d114e8f76c163c2bf08857df04e57abf3d',
    'MAIN/ROBOT.H': '348df42c7122178906a5cd9ca2f56ad3f080a4d8',
    'MAIN/LASER.C': '4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647',
    'MAIN/BM.C': '07f0c5dc309cbe5afad84d82c0836b707683d99e',
    'MAIN/OBJECT.C': 'abecf7abceb472073d56a69375a301185520a731',
}


class Sphere(C.Structure):
    _fields_ = [('distance', C.c_long), ('point', C.c_long*3), ('point_written', C.c_uint)]


def compose(a,sa,b,sb):
    def reduce(n,scale):
        if not 0<=n<=MAX or scale not in (0,1,2):
            raise OverflowError(n)
        if scale==0:
            return n
        if scale==1:
            return n//2
        return checked(3*n)//4
    try:
        return 1,checked(reduce(a,sa)+reduce(b,sb))
    except OverflowError:
        return 0,0


def model(a,b,c,r,stats):
    try:
        if not 0<=r<=MAX:
            raise OverflowError(r)
        d=delta(b,a)
        w=delta(c,a)
        m=length(d)
        if not m:
            dist=length(w)
            stats['stationary']+=1
            stats['stationary zero']+=dist==0
            return 1,dist if dist<r else 0,a
        u=tuple(trunc(x*Q,m) for x in d)
        s=dos_dot(u,w)
        if s<0:
            stats['behind']+=1
            return 1,0,None
        if s>checked(m+r):
            stats['past extension']+=1
            return 1,0,None

        def sample(t):
            return tuple(checked(x+checked(y*t//Q)) for x,y in zip(a,u))

        dist=length(delta(sample(s),c))
        if dist>=r:
            stats['tangent']+=dist==r
            stats['outside']+=1
            return 1,0,None
        n=checked(checked(r*r//Q)-checked(dist*dist//Q))
        # Historical fix_sqrt = 256 times its rounded integer long_sqrt.
        shortened=dos_sqrt(n)*256
        floor=isqrt(n)
        assert shortened==(floor+(n>floor*(floor+1)))*256
        stats['coarse root differs']+=shortened!=dos_sqrt(n*Q)
        t=checked(s-shortened)
        if t<0 or t>m:
            stats['before start' if t<0 else 'past end']+=1
            return 1,1,a
        stats['zero return despite point']+=t==0
        stats['computed point']+=1
        return 1,t,sample(t)
    except (ValueError,OverflowError):
        stats['arithmetic held']+=1
        return 0,0,None


def call(lib,a,b,c,r,stats):
    expected=model(a,b,c,r,stats)
    out=Sphere(77,(98,99,100),1)
    ok=lib.dms_d1_vector_sphere(vector(a),vector(b),vector(c),r,C.byref(out))
    actual=ok,out.distance,tuple(out.point) if out.point_written else None
    assert actual==expected,(a,b,c,r,actual,expected)
    if not out.point_written:
        assert tuple(out.point)==(0,0,0)
    stats['sphere comparisons']+=1
    return actual


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path); parser.add_argument('--source',type=Path)
    args=parser.parse_args()
    if args.source:
        source_check(args.source)
        for name,sha in EXTRA_BLOBS.items():
            for cmd in (('rev-parse',f'{REV}:{name}'),('hash-object',name)):
                assert subprocess.check_output(['git','-C',str(args.source),*cmd],text=True).strip()==sha,name
        print(f'{len(EXTRA_BLOBS)} additional pinned source blobs and working files match')

    lib=C.CDLL(str(args.library.resolve()))
    ptr=C.POINTER(C.c_long)
    lib.dms_d1_vector_sphere.argtypes=[ptr,ptr,ptr,C.c_long,C.POINTER(Sphere)]
    lib.dms_d1_vector_sphere.restype=C.c_int
    lib.dms_d1_sphere_radius.argtypes=[C.c_long,C.c_int,C.c_long,C.c_int,ptr]
    lib.dms_d1_sphere_radius.restype=C.c_int
    rng=random.Random(249)
    stats=Counter()
    z=(0,0,0); b=(10*Q,0,0)
    assert call(lib,z,b,(5*Q,3*Q,0),3*Q,stats)==(1,0,None)
    assert call(lib,z,b,(5*Q,3*Q,0),3*Q+1,stats)==(1,5*Q-512,(5*Q-512,0,0))
    assert call(lib,z,b,(3*Q,0,0),3*Q,stats)==(1,0,z)
    assert call(lib,z,z,z,Q,stats)==(1,0,z)
    assert call(lib,z,z,(Q//2,0,0),Q,stats)==(1,Q//2,z)
    assert call(lib,z,z,(Q,0,0),Q,stats)==(1,0,z)
    assert call(lib,z,b,(Q,0,0),3*Q,stats)==(1,1,z)
    assert call(lib,z,b,(11*Q,Q-1,0),Q,stats)==(1,1,z)
    assert call(lib,z,b,(-Q,0,0),MAX,stats)==(1,0,None)
    assert call(lib,z,b,(Q,0,0),SQUARE_LIMIT,stats)==(1,1,z)
    assert call(lib,z,b,(Q,0,0),SQUARE_LIMIT+1,stats)==(0,0,None)
    assert call(lib,z,b,(Q,0,0),MAX,stats)==(0,0,None)
    assert call(lib,z,b,(MIN,0,0),Q,stats)==(1,0,None)
    # Generated integer inputs: axis, diagonal and wide-domain cases.
    for i in range(24000):
        if i%4==0:
            scale=1<<(i%31)
            def point(): return tuple(rng.randrange(-scale,scale) for _ in range(3))
            a,b,c=point(),point(),point()
            r=rng.choice((0,1,Q,MAX,SQUARE_LIMIT,SQUARE_LIMIT+1))
        else:
            scale=rng.choice((1,Q,4*Q,64*Q,150*Q))
            def point(): return tuple(rng.randrange(-scale,scale+1) for _ in range(3))
            a,b,c=point(),point(),point()
            if i%17==0: b=a
            if i%19==0: c=a
            r=rng.choice((rng.randrange(scale+1),0,SQUARE_LIMIT,SQUARE_LIMIT+1))
        call(lib,a,b,c,r,stats)
    assert all(stats[x] for x in ('stationary','stationary zero','behind','past extension','tangent',
        'outside','coarse root differs','before start','past end','zero return despite point',
        'computed point','arithmetic held'))
    for i in range(12000):
        if i%2:
            a,b=rng.randrange(MIN,MAX+1),rng.randrange(MIN,MAX+1)
        else:
            bounds=(0,1,2,Q,MAX//3,MAX//3+1,MAX,MIN,SQUARE_LIMIT)
            a,b=rng.choice(bounds),rng.choice(bounds)
        sa,sb=rng.randrange(4),rng.randrange(4)
        out=C.c_long(87)
        ok=lib.dms_d1_sphere_radius(a,sa,b,sb,C.byref(out))
        assert (ok,out.value)==compose(a,sa,b,sb),(a,sa,b,sb,ok,out.value)
        stats['radius comparisons']+=1
        stats['radius holds']+=not ok
    print('Sphere and radius results:',dict(stats))


if __name__=='__main__':
    main()
