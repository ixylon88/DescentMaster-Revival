#!/usr/bin/env python3
"""Independent raw-integer oracle for the player starting-overlap branch."""
import argparse
from collections import Counter
import ctypes as C
from pathlib import Path
import random

from inspect_d1_normals import FACE
from inspect_d1_side_types import QUAD, TRI02, side_type
from verify_d1_ordinary_contacts import Q, Contacts, checked, delta, length, model
from verify_d1_player_fvi_masks import CUBE, MIN, MAX, source_check, actual_faces, planes_for
from verify_d1_visibility_masks import edge_model, trunc, vector


def normalize(d):
    size = length(d)
    return (tuple(trunc(x*Q,size) for x in d) if size else d), size


def model_special(a,b,q,n,r,verts,stats):
    try:
        move = delta(b,a)
        projection = edge_model(verts,n,a)
        if projection is None:
            return -1,None
        mask,_ = projection
        if not mask:
            stats['ordinary fallback'] += 1
            code,hit = model(a,b,q,n,r,verts)
            return code,hit[0] if hit else None
        i = (mask & -mask).bit_length()-1
        v0,v1 = verts[i],verts[(i+1)%len(verts)]
        e,E = normalize(delta(v1,v0))
        w = delta(a,v0)
        m,M = normalize(move)
        c = tuple((e[j]*m[k]-e[k]*m[j])//Q for j,k in ((1,2),(2,0),(0,1)))
        den = sum(x*x for x in c)//Q
        if not den:
            stats['quantized cross' if any(c) else 'zero cross'] += 1
            return -2,None

        def determinant(u):
            x,y,z = w
            a,b,d = u
            p,q,r = c
            terms = ((x,b,r,1),(x,d,q,-1),(y,a,r,-1),
                     (y,d,p,1),(z,a,q,1),(z,b,p,-1))
            total = 0
            for v,u,component,sign in terms:
                inner = checked(u*component//Q)
                term = checked(v*inner//Q)
                total = checked(total+sign*term)
            return total

        ts=[]
        for u in (m,e):
            d = determinant(u)
            if d == MIN:
                raise OverflowError(d)
            if abs(d)*den >= 2**47:
                stats['guard '+str(len(ts))] += 1
                return -2,None
            ts.append(checked(trunc(d*Q,den)))
        t,s = ts
        if s < 0:
            stats['negative approach'] += 1
            return 0,None
        if s > checked(M+r):
            stats['past radius extension'] += 1
            return 0,None

        def sample(o,d,t):
            return tuple(checked(x+checked(y*t//Q)) for x,y in zip(o,d))

        X = sample(v0,e,min(max(t,0),E))
        Y = sample(a,m,min(s,M))
        dist = length(delta(X,Y))
        if r*15 > MAX:
            stats['radius product hold'] += 1
            return -1,None
        threshold = r*15//20
        stats['strict equality'] += dist == threshold
        if dist >= threshold:
            return 0,None
        stats['clamped edge hit'] += t < 0 or t > E
        stats['clamped move hit'] += s > M
        stats['backward hit'] += s < r
        return 2,sample(a,m,checked(s-r))
    except (OverflowError,ValueError):
        return -1,None


def call(lib,a,b,q,n,r,verts,stats):
    want = model_special(a,b,q,n,r,verts,stats)
    out = vector((99,98,97))
    got = lib.dms_d1_special_line_face(vector(a),vector(b),vector(q),vector(n),
        vector(tuple(x for v in verts for x in v)),len(verts),r,out)
    assert (got,tuple(out) if got>0 else None)==want,(a,b,q,n,r,verts,got,tuple(out),want)
    if got<=0:
        assert tuple(out)==(0,0,0)
    stats[{0:'none',1:'face',2:'edge',-1:'held',-2:'indeterminate'}[got]] += 1
    return got,tuple(out)


def segment(lib,ids,points,internal,external,a,b,r,stats,types):
    planes=planes_for(ids,points,internal)
    start,end=actual_faces(planes,a,r),actual_faces(planes,b,r)
    if start is None or end is None:
        stats['mask holds (not called)']+=1
        return
    tested=face=edge=0
    status=1
    for s,indices in enumerate(FACE):
        candidates=((start&end)>>(2*s))&3
        if not candidates or external&(1<<s):
            continue
        sid=[ids[i] for i in indices]
        pts=[points[i] for i in indices]
        kind,_,normals=side_type(sid,pts,bool(internal&(1<<s)),False)
        types[kind]+=1
        order=((0,1,2,3),) if kind==QUAD else ((0,1,2),(2,3,0)) if kind==TRI02 else ((3,0,1),(1,2,3))
        anchor=min(range(4) if kind==QUAD else (order[0][0],order[0][2]),key=sid.__getitem__)
        for f,idx in enumerate(order):
            if not candidates&(1<<f):
                continue
            code,_=model_special(a,b,pts[anchor],normals[f],r,tuple(pts[i] for i in idx),Counter())
            if code<0:
                status=2 if code==-2 else 0
                tested=face=edge=0
                break
            bit=1<<(2*s+f)
            tested|=bit
            if code==1: face|=bit
            if code==2: edge|=bit
        if status!=1: break
    c=Contacts(4095,4095,4095)
    got=lib.dms_d1_first_special_contacts((C.c_uint*8)(*ids),
        vector(tuple(x for p in points for x in p)),internal,external,vector(a),vector(b),r,start,end,C.byref(c))
    assert (got,c.tested,c.face,c.edge)==(status,tested,face,edge),(ids,points,a,b,r,start,end,got,c.tested,c.face,c.edge,status,tested,face,edge)
    stats['segment comparisons']+=1
    stats[{0:'profile holds',1:'checked',2:'undefined parameters'}[got]]+=1
    stats['tested faces']+=tested.bit_count()
    stats['face contacts']+=face.bit_count()
    stats['edge contacts']+=edge.bit_count()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('--source',type=Path)
    args=parser.parse_args()
    if args.source: source_check(args.source)
    lib=C.CDLL(str(args.library.resolve()))
    ptr=C.POINTER(C.c_long)
    lib.dms_d1_special_line_face.argtypes=[ptr,ptr,ptr,ptr,ptr,C.c_uint,C.c_ulong,ptr]
    lib.dms_d1_special_line_face.restype=C.c_int
    lib.dms_d1_first_special_contacts.argtypes=[C.POINTER(C.c_uint),ptr,C.c_uint,C.c_uint,ptr,ptr,C.c_ulong,C.c_uint,C.c_uint,C.POINTER(Contacts)]
    lib.dms_d1_first_special_contacts.restype=C.c_int
    rng=random.Random(248)
    q=(0,0,0); n=(0,0,Q); quad=((0,0,0),(Q,0,0),(Q,Q,0),(0,Q,0))
    stats=Counter()
    def test(a,b,r):
        return call(lib,a,b,q,n,r,quad,stats)
    for z,code in ((24575,2),(24576,0),(24577,0)):
        got=test((Q//2,-Q//4,z),(Q//2,Q//4,z),Q//2)
        assert got==(code,(Q//2,-Q//2,z) if code else (0,0,0))
    a=(Q//2,-Q//4,1)
    assert test(a,(a[0]+Q,a[1],1),Q//2)[0]==-2
    assert test(a,(a[0]+Q,a[1]+1,1),Q//2)[0]==-2
    assert test(a,a,Q//2)[0]==-2
    assert test((Q//2,Q//2,Q),(Q//2,Q//2,-Q),Q//2)[0]==1
    assert test(a,(a[0],Q//4,1),MAX//15)[0]==2
    assert test(a,(a[0],Q//4,1),MAX//15+1)[0]==-1
    assert test(a,(a[0],-Q//2,1),MAX)[0]==0
    assert test((Q//2,-Q//2,0),(Q//2,-Q//4,0),3*Q//8)==(2,(Q//2,-3*Q//8,0))
    # Tiny diagonal edges can normalize to components of magnitude Q;
    # neither exact-parallel nor near-parallel is required for a failed
    # historical guard. These independently target each assignment.
    tiny=((0,0,0),(1,1,0),(0,2,0))
    for a,b,key in (((0,-500000000,1),(1,-500000001,1),'guard 0'),
                    ((400000000,-400000000,1),(400000001,-400000001,1),'guard 1')):
        before=stats[key]
        assert call(lib,a,b,q,n,0,tiny,stats)[0]==-2
        assert stats[key]==before+1
    for i in range(24000):
        if i%4==0:
            scale=1<<(i%31)
            def point(): return tuple(rng.randrange(-scale,scale) for _ in range(3))
            a,b=point(),point()
            verts=tuple(point() for _ in range(3+i%2))
            normal=tuple(rng.randrange(-Q,Q+1) for _ in range(3))
            r=rng.choice((0,1,Q,MAX//15,MAX))
        else:
            scale=rng.choice((Q,2*Q,16*Q,256*Q))
            verts=tuple(tuple(x*scale//Q for x in v) for v in quad)
            a=(rng.randrange(-scale,2*scale),rng.randrange(-scale,scale),rng.randrange(-scale,scale))
            b=tuple(checked(x+rng.randrange(-scale,scale+1)) for x in a)
            if i%11==0: b=(a[0]+Q,a[1]+rng.choice((0,1)),a[2])
            normal=n
            r=rng.choice((rng.randrange(scale+1),MAX//15+1,0))
        call(lib,a,b,q,normal,r,verts,stats)
    assert all(stats[x] for x in ('none','face','edge','held','indeterminate','zero cross','quantized cross',
                                  'ordinary fallback','strict equality','clamped move hit','backward hit','radius product hold'))
    print('24013 primitive special-contact comparisons:',dict(stats))
    stats=Counter(); types=Counter()
    for i in range(6000):
        scale=(1,4,50,100,1000)[i%5]
        points=[tuple(x*scale for x in p) for p in CUBE]
        if i%2: points[0]=(0,0,scale*Q+rng.randrange(-scale*Q//2,scale*Q//2))
        ids=rng.sample(range(3600),8)
        internal=rng.randrange(64); external=rng.randrange(64)&~internal
        a=tuple(rng.randrange(-scale*Q//2,3*scale*Q//2) for _ in range(3))
        b=tuple(x+rng.randrange(-scale*Q//2,scale*Q//2) for x in a)
        r=rng.randrange(scale*Q+1)
        segment(lib,ids,points,internal,external,a,b,r,stats,types)
    for vy,external in ((0,0),(1,0),(Q//5,0),(0,16)):
        segment(lib,list(range(8)),CUBE,0,external,(Q//2,-1,Q//8),
                (Q//2+Q//5,-1+vy,Q//8),Q//4,stats,types)
    assert all(stats[x] for x in ('profile holds','undefined parameters','face contacts','edge contacts'))
    assert len(types)==3
    print('First-segment special outcomes:',dict(stats),'layouts:',dict(types))


if __name__=='__main__':
    main()
