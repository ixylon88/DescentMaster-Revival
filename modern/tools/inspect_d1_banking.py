#!/usr/bin/env python3
"""Read only pinned original source; publish counts, not table entries."""
import argparse
import hashlib
from pathlib import Path
import random
import re

Q=65536
MAX32=(1<<31)-1
MIN32=-(1<<31)
BLOBS={
    'FIX/FIX.ASM':'b7d5498fdd115669902d87ad84b7833f72abf0ac',
    'FIX/FIX.H':'3cca4c8960b76939d38432c3f37b9b36dadb03eb',
    'MAIN/PHYSICS.C':'604b1fbc8448004ef84a8854af2d1d0951a66397',
    'MAIN/OBJECT.H':'8eba158be8a009a3813251c8ef04caabeb542788',
    'MAIN/GAME.C':'a8b96b8c0dab275761f8e181b8dd225f85a4e19d',
    'VECMAT/VECMAT.ASM':'7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4',
    'VECMAT/VECMAT.INC':'c2b7dcc6d0f5fd2bb6da8e2265b10ca890b45d37',
    'VECMAT/VECMAT.H':'af173a6e46e2526ed8bf15abb08509b9bb9a6299',
}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path,help='pinned D1 DOS source checkout')
    args=parser.parse_args()
    sources={}
    for path,sha in BLOBS.items():
        raw=(args.source/path).read_bytes()
        assert hashlib.sha1(b'blob '+str(len(raw)).encode()+b'\0'+raw).hexdigest()==sha,path
        sources[path]=raw.decode('ascii',errors='replace')
    text=sources['FIX/FIX.ASM'].split('sin_table\tdw',1)[1].split('asin_table\tdw',1)[0]
    table=[int(text.splitlines()[0].strip())]
    table.extend(int(v) for v in re.findall(r'(?m)^\s*(?:cos_table\s+)?dw\s+(-?\d+)\s*$',text))
    assert len(table)==321 and min(table)==-16384 and max(table)==16384
    assert table[:65]==table[256:]
    # Every phase, including the interpolated last entry of each window.
    def sincos(theta):
        i,k=divmod(theta%Q,256)
        def interp(j):
            return 4*(table[j]+(table[j+1]-table[j])*k//256)
        return interp(i),interp(i+64)
    for theta in range(Q):
        a,b=sincos(theta)
        assert abs(a)<=Q and abs(b)<=Q
    assert sincos(0)==(0,Q)
    assert sincos(Q//4)==(Q,0)
    assert sincos(Q//2)==(0,-Q)
    assert sincos(3*Q//4)==(-Q,0)
    def mul(a,b):
        return a*b//Q
    def matrix(p,b,h):
        sp,cp=sincos(p); sb,cb=sincos(b); sh,ch=sincos(h)
        # Row-major mathematical matrix, source computes nested products.
        return ((mul(cb,ch)+mul(mul(sb,sh),sp),mul(mul(cb,sh),sp)-mul(sb,ch),mul(sh,cp)),
                (mul(sb,cp),mul(cb,cp),-sp),
                (mul(mul(sb,ch),sp)-mul(cb,sh),mul(sb,sh)+mul(mul(cb,ch),sp),mul(ch,cp)))
    def row_product(row,m):
        out=[]
        for c in range(3):
            products=[row[i]*m[i][c] for i in range(3)]
            s=0
            for value in products:
                s+=value
                assert -(1<<63)<=s<(1<<63)
            x=s//Q
            assert MIN32<=x<=MAX32,(row,m,x)
            out.append(x)
        return out
    rng=random.Random(241)
    # Exhaust pure-bank matrices, including the antipodal phase.
    for phase in range(Q):
        m=matrix(0,phase,0)
        s,c=sincos(phase)
        assert m==((c,-s,0),(s,c,0),(0,0,Q))
    # Sample actual table-driven general rotations and independent
    # old/new banks, the latter a superset of the banking update.
    for case in range(12000):
        mode=case%3
        weights=((2,1,2),(4,2,4),(6,6,4))[mode]
        phase0,phase1,p,b,h=(rng.randrange(Q) for _ in range(5))
        row=[]; budget=MAX32
        order=list(range(3)); rng.shuffle(order)
        value=[0]*3
        for i in order:
            n=rng.randrange(budget//weights[i]+1)
            value[i]=n*rng.choice((-1,1))
            budget-=n*weights[i]
        # Include exact weighted envelope witnesses.
        if case%7==0:
            i=case%3
            value=[0]*3; value[i]=MAX32//weights[i]*rng.choice((-1,1))
        row=value
        if mode==2:
            row=row_product(row,matrix(0,-phase0,0))
        m=matrix(p,b,h)
        for i,j in ((0,0),(0,1),(2,0),(2,1)):
            assert abs(m[i][j])<=2*Q
        for i,j in ((0,2),(1,0),(1,1),(1,2),(2,2)):
            assert abs(m[i][j])<=Q
        row=row_product(row,m)
        if mode:
            row_product(row,matrix(0,phase1,0))
    print('8 exact source blobs; 321 table words within signed 1.14 unit range; '
          '65536 interpolated phase pairs; 65536 pure-bank matrices; '
          '12000 sampled general/combined row products passed')


if __name__=='__main__':
    main()
