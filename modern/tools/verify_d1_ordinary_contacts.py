#!/usr/bin/env python3
"""Compare ordinary finite-radius face contacts with integer/source oracles."""
import argparse
from collections import Counter
import ctypes as C
from math import isqrt
from pathlib import Path
import random
import subprocess

from inspect_d1_normals import FACE, dos_dot, dos_sqrt
from inspect_d1_side_types import QUAD, TRI02, side_type
from verify_d1_player_fvi_masks import CUBE, MIN, MAX, REV, source_check, actual_faces, planes_for
from verify_d1_visibility_masks import Intersection, edge_model, intersection_model, trunc, vector

Q = 65536


class Contact(C.Structure):
    _fields_ = [('plane', Intersection), ('projected', C.c_long*3), ('edge_mask', C.c_uint)]


class Contacts(C.Structure):
    _fields_ = [('tested', C.c_uint), ('face', C.c_uint), ('edge', C.c_uint)]


def checked(x):
    if not MIN <= x <= MAX:
        raise OverflowError(x)
    return x


def delta(a, b):
    return tuple(checked(x-y) for x,y in zip(a,b))


def length(v):
    n = sum(x*x for x in v)
    if n > MAX*MAX:
        raise OverflowError(n)
    return dos_sqrt(n)


def model(a,b,origin,n,r,vertices):
    code, hit = intersection_model(a,b,origin,n,r)
    if code != 1:
        return code, None
    center,k = hit
    try:
        p = tuple(checked(x+((-y*r)//Q)) for x,y in zip(center,n))
        mask_result = edge_model(vertices,n,p)
        if mask_result is None:
            return -1,None
        mask,_ = mask_result
        contact = (center,k,p,mask)
        if not mask:
            return 1,contact
        e = (mask & -mask).bit_length()-1
        v0,v1 = vertices[e],vertices[(e+1)%len(vertices)]
        v = delta(v1,v0)
        w = delta(p,v0)
        m = length(v)
        t = tuple(trunc(x*Q,m) for x in v) if m else v
        d = dos_dot(t,w)
        if checked(d+r)<0 or checked(d-r)>m:
            return 0,None
        endpoint = not 0<=d<=m
        nearest = v0 if d<0 else v1 if d>m else tuple(
            checked(x+checked(y*d//Q)) for x,y in zip(v0,t))
        dist = length(delta(p,nearest))
        return (2,contact) if not endpoint and dist<=r else (0,None)
    except (OverflowError,ValueError):
        return -1,None


def call(lib,a,b,q,n,r,verts,stats):
    c=Contact(Intersection((1,2,3),4),(5,6,7),15)
    got=lib.dms_d1_line_face(vector(a),vector(b),vector(q),vector(n),
                            vector(tuple(x for v in verts for x in v)),len(verts),r,C.byref(c))
    expected=model(a,b,q,n,r,verts)
    values=(tuple(c.plane.point),c.plane.fraction,tuple(c.projected),c.edge_mask)
    assert (got,values if got>0 else None)==expected,(a,b,q,n,r,verts,got,values,expected)
    if got<=0:
        assert values==((0,0,0),0,(0,0,0),0)
    stats[{0:'none',1:'face',2:'edge',-1:'held'}[got]]+=1
    if got>0:
        stats['negative parameter']+=c.plane.fraction<0
        stats['negative projection floor differs']+=any(
            x != y-(z*r//Q) for x,y,z in zip(c.projected,c.plane.point,n))
    return got


def segment_model(ids,points,internal,external,a,b,r,start,end,types):
    tested=face=edge=0
    for s,indices in enumerate(FACE):
        if external&(1<<s):
            continue
        candidate=((end&~start)>>(2*s))&3
        if not candidate:
            continue
        sid=[ids[i] for i in indices]; pts=[points[i] for i in indices]
        kind,_,normals=side_type(sid,pts,bool(internal&(1<<s)),False)
        types[kind]+=1
        order = ((0,1,2,3),) if kind==QUAD else ((0,1,2),(2,3,0)) if kind==TRI02 else ((3,0,1),(1,2,3))
        anchor = min(range(4) if kind==QUAD else (order[0][0],order[0][2]),key=sid.__getitem__)
        for f,idx in enumerate(order):
            if not candidate&(1<<f):
                continue
            code,_=model(a,b,pts[anchor],normals[f],r,tuple(pts[i] for i in idx))
            if code<0:
                return None
            bit=1<<(2*s+f)
            tested|=bit
            if code==1: face|=bit
            if code==2: edge|=bit
    return tested,face,edge


def segment_call(lib,ids,points,internal,external,a,b,r,stats,types):
    planes=planes_for(ids,points,internal)
    start,end=actual_faces(planes,a,r),actual_faces(planes,b,r)
    if start is None or end is None:
        stats['mask holds (not called)']+=1
        return
    want=segment_model(ids,points,internal,external,a,b,r,start,end,types)
    c=Contacts(4095,4095,4095)
    ok=lib.dms_d1_first_ordinary_contacts((C.c_uint*8)(*ids),
        vector(tuple(x for p in points for x in p)),internal,external,vector(a),vector(b),r,start,end,C.byref(c))
    assert (bool(ok),(c.tested,c.face,c.edge) if ok else None)==(want is not None,want),(ids,points,a,b,r,start,end,want,c.tested,c.face,c.edge)
    if not ok:
        assert not(c.tested or c.face or c.edge)
        stats['ordinary profile holds']+=1
    else:
        stats['ordinary face tests']+=c.tested.bit_count()
        stats['face contacts']+=c.face.bit_count()
        stats['edge contacts']+=c.edge.bit_count()
    stats['segment comparisons']+=1


def roots(rng):
    # The source table is floor(sqrt(top byte)), with entry zero = 1.
    # For each possible leading byte and width, bound the *first*
    # unsigned division by the upper end of its entire integer interval.
    # Subsequent floor-Newton steps are >= floor sqrt, after the first.
    intervals=0
    for shift,width in [(0,16),(8,16),(16,16),(24,16),(32,32),(40,32),(48,32),(56,32)]:
        lo,hi=(1,2**31-1) if width==16 else (2**31,MAX*MAX)
        for top in range(256):
            if top==0 and shift!=32: continue
            lower=max(lo,top<<shift)
            upper=min(hi,((top+1)<<shift)-1)
            if lower>upper: continue
            g=max(1,isqrt(top))<<(shift//2)
            assert upper//g < (1<<width)
            intervals+=1
    # For n < 2^31, floor root <=46340; the largest subsequent
    # quotient (at floor root) <=46342. At MAX^2 it is <=MAX+2.
    assert isqrt(2**31-1)+2<2**16 and MAX+2<2**32
    values={0,1,2,3,MAX*MAX}
    for i in range(1,63):
        for d in (-1,0,1):
            if 0<=(1<<i)+d<=MAX*MAX: values.add((1<<i)+d)
    for s in [1,2,3,255,256,46340,46341,65535,65536,MAX-1,MAX]+[rng.randint(1,MAX-1) for _ in range(25000)]:
        values.update(n for n in (s*s-1,s*s,s*s+1,s*(s+1)-1,s*(s+1),s*(s+1)+1,(s+1)**2-1) if 0<=n<=MAX*MAX)
    for n in values:
        s=isqrt(n)
        assert dos_sqrt(n)==s+(n>s*(s+1)),n
    return intervals,len(values)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('library',type=Path); p.add_argument('--source',type=Path)
    args=p.parse_args()
    if args.source:
        source_check(args.source)
        for name,sha in {'FIX/FIX.ASM':'b7d5498fdd115669902d87ad84b7833f72abf0ac',
                         'FIX/FIX.INC':'3a3517d114e8f76c163c2bf08857df04e57abf3d'}.items():
            for command in (('rev-parse',f'{REV}:{name}'),('hash-object',name)):
                assert subprocess.check_output(['git','-C',str(args.source),*command],text=True).strip()==sha
        print('two additional fixed-point source blobs and working files match')
    lib=C.CDLL(str(args.library.resolve()))
    ptr=C.POINTER(C.c_long)
    lib.dms_d1_line_face.argtypes=[ptr,ptr,ptr,ptr,ptr,C.c_uint,C.c_ulong,C.POINTER(Contact)]
    lib.dms_d1_line_face.restype=C.c_int
    lib.dms_d1_first_ordinary_contacts.argtypes=[C.POINTER(C.c_uint),ptr,C.c_uint,C.c_uint,ptr,ptr,C.c_ulong,C.c_uint,C.c_uint,C.POINTER(Contacts)]
    lib.dms_d1_first_ordinary_contacts.restype=C.c_int
    rng=random.Random(247)
    intervals,n=roots(rng)
    print(f'{intervals} initial root-division intervals; {n} Newton/nearest-root boundary comparisons')
    stats=Counter(); q=(0,0,0); quad=((0,0,0),(Q,0,0),(Q,Q,0),(0,Q,0))
    for i in range(24000):
        scale=1<<(i%31) if i%3==0 else Q
        if i%3:
            # Known axis plane: include both interior and just-outside
            # polygon paths, tiny and large radii, representative skew.
            n=(rng.randrange(-Q//2,Q//2),rng.randrange(-Q//2,Q//2),Q) if i%3==2 else (0,0,Q)
            x,y=rng.randrange(-Q,2*Q),rng.randrange(-Q,2*Q)
            a=(x,y,Q); b=(x+rng.randrange(-Q,Q),y+rng.randrange(-Q,Q),-Q)
            r=rng.randrange(Q+1)
            verts=quad[:3+(i%2)]
            offset=rng.randrange(len(verts)); verts=verts[offset:]+verts[:offset]
        else:
            def point(): return tuple(rng.randrange(-scale,scale) for _ in range(3))
            a,b=point(),point(); n=tuple(rng.randrange(-Q,Q+1) for _ in range(3))
            r=(0,1,Q,MAX)[i%4]; verts=tuple(point() for _ in range(3+i%2))
        call(lib,a,b,q,n,r,verts,stats)
    for r in (0,1,2,16,Q//4,Q):
        for x in (-1,0,1,Q//2,Q-1,Q,Q+1):
            for y in (-r-1,-r,-r+1,0,Q,Q+r,Q+r+1):
                call(lib,(x,y,2*Q),(x,y,-2*Q),q,(0,0,Q),r,quad,stats)
    assert all(stats[x] for x in ('none','face','edge','held','negative parameter','negative projection floor differs'))
    print('ordinary contact outcomes:',dict(stats))
    stats=Counter(); types=Counter()
    for i in range(6000):
        scale=(1,4,50,100,1000)[i%5]
        points=[tuple(x*scale for x in p) for p in CUBE]
        if i%2:
            points[0]=(0,0,scale*Q+rng.randrange(-scale*Q//2,scale*Q//2))
        ids=rng.sample(range(3600),8)
        internal=rng.randrange(64); external=rng.randrange(64)&~internal
        a=(scale*Q//2,)*3
        b=tuple(rng.randrange(-scale*Q,2*scale*Q) for _ in range(3))
        r=rng.randrange(scale*Q+1)//2
        segment_call(lib,ids,points,internal,external,a,b,r,stats,types)
    assert all(stats[x] for x in ('ordinary face tests','face contacts','edge contacts','ordinary profile holds'))
    # Exact maximum-frame witness used by the streaming and installation
    # tests: x-side 3 of a 100Q cube, n=-x. The first projected edge
    # runs from (y,z)=(100Q,100Q) down to (100Q,0). The signed product
    # exceeds the lower 32-bit bound even though the endpoint masks fit.
    a=(99*Q+Q//2,50*Q,50*Q); v=(8*Q,16000*Q,0); r=Q//8
    b=tuple(x+u*13107//Q for x,u in zip(a,v))
    n=(-Q,0,0); origin=(100*Q,0,0)
    verts=tuple(tuple(x*100 for x in CUBE[j]) for j in FACE[3])
    code,hit=intersection_model(a,b,origin,n,r)
    assert code==1 and hit[0][1]==800*Q
    assert (hit[0][1]-100*Q)*(-100*Q)//Q == -70000*Q < MIN
    assert call(lib,a,b,origin,n,r,verts,Counter())==-1
    witness=Counter(); layouts=Counter(); points=[tuple(x*100 for x in p) for p in CUBE]
    segment_call(lib,list(range(8)),points,0,0,a,b,r,witness,layouts)
    segment_call(lib,list(range(8)),points,0,8,a,b,r,witness,layouts)
    assert witness['ordinary profile holds']==1 and witness['segment comparisons']==2
    print('wide-cube maximum-frame edge-product witness and external-entry control passed')
    assert len(types)==3
    print('initial segment outcomes:',dict(stats),'candidate side layouts:',dict(types))


if __name__=='__main__':
    main()
