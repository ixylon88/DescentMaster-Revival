#!/usr/bin/env python3
"""Read only pinned original source; publish counts, not table entries."""
import argparse
import hashlib
from math import isqrt
from pathlib import Path
import random
import re

Q=65536
MAX32=(1<<31)-1
MIN32=-(1<<31)
BLOBS={
    'FIX/FIX.ASM':'b7d5498fdd115669902d87ad84b7833f72abf0ac',
    'FIX/FIX.INC':'3a3517d114e8f76c163c2bf08857df04e57abf3d',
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
    guesses=sources['FIX/FIX.ASM'].split('guess_table',1)[1].split('_DATA',1)[0]
    expanded=[]
    for count,value in re.findall(r'db\s+(\d+)\s+dup\s*\(\s*(\d+)\s*\)',guesses,re.I):
        expanded.extend([int(value)]*int(count))
    assert expanded==[max(1,isqrt(i)) for i in range(256)]
    # Maximum possible initial unsigned quotient in each long-sqrt
    # bucket; the highest byte of a positive signed long is <=127.
    for shift in (0,8,16,24):
        for byte in range(1,128 if shift==24 else 256):
            upper=((byte+1)<<shift)-1
            g=expanded[byte]<<(shift//2)
            assert upper//g<1<<16
    # Every phase, including the interpolated last entry of each window.
    def sincos(theta):
        i,k=divmod(theta%Q,256)
        def interp(j):
            return 4*(table[j]+(table[j+1]-table[j])*k//256)
        return interp(i),interp(i+64)
    for theta in range(Q):
        a,b=sincos(theta)
        assert abs(a)<=Q and abs(b)<=Q
        assert max(abs(a),abs(b))>=Q//2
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
    # Independent original-table sample of the nonzero-forward proof,
    # including a Gram lower-bound endpoint and imperfect basis matrices.
    for case in range(12000):
        mode=case%3
        if case%11==0:
            columns=((Q//2,Q//2,0),(-Q//2,Q//2,0),(0,0,Q))
        elif case%11==1:
            columns=((Q,0,0),(Q//8,Q,0),(0,0,Q))
        else:
            columns=tuple(tuple((Q if i==j else 0)+rng.randrange(-Q//64,Q//64+1)
                                for j in range(3)) for i in range(3))
        gram=[[sum(columns[i][k]*columns[j][k] for k in range(3))
               for j in range(3)] for i in range(3)]
        assert all(gram[i][i]>=Q*Q//2 for i in range(3))
        assert all(abs(gram[i][j])<=Q*Q//8 for i in range(3) for j in range(i))
        rows=list(zip(*columns))
        phase0,phase1,p,b,h=(rng.randrange(Q) for _ in range(5))
        if mode==2:
            rows=[row_product(row,matrix(0,-phase0,0)) for row in rows]
        m=matrix(p,b,h)
        rows=[row_product(row,m) for row in rows]
        forward=tuple(row[2] for row in rows)
        assert sum(v*v for v in forward)>=(Q//16-8)**2
        if mode:
            rows=[row_product(row,matrix(0,phase1,0)) for row in rows]
            assert tuple(row[2] for row in rows)==forward
    print('9 exact source blobs; 256 root guesses; 321 table words within signed 1.14 unit range; '
          '65536 interpolated phase pairs (max component >= Q/2); 65536 pure-bank matrices; '
          '12000 sampled general/combined row products; 12000 conditioned forward-column samples passed')


if __name__=='__main__':
    main()
