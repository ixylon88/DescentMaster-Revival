#!/usr/bin/env python3
"""Independent source-derived integer model of the local basis reconstruction."""
from math import isqrt
import random

from inspect_d1_normals import dos_sqrt, trunc_div, cross

Q=65536
S=(1<<31)-1


def vector_norm(v):
    n=sum(x*x for x in v)
    assert n<=S*S
    m=dos_sqrt(n)
    assert m>=max(map(abs,v)) and m<=S
    out=tuple(trunc_div(x*Q,m) for x in v) if m else v
    assert max(map(abs,out))<=Q
    return out


def fixed_cross(a,b):
    v=tuple(x//Q for x in cross(a,b))
    assert max(map(abs,v))<=2*Q
    return v


def reconstitute(f,u):
    """Model the forward+up entry, including the second normalization."""
    z=vector_norm(f)
    if not any(z):
        return 'zero-forward',None
    y=vector_norm(u)
    x=vector_norm(fixed_cross(y,z)) if any(y) else (0,0,0)
    if any(x):
        return 'up', (x,fixed_cross(z,x),z)
    z=vector_norm(z)
    if not z[0] and not z[2]:
        return 'vertical-fallback', ((Q,0,0),(0,0,-Q if z[1]>0 else Q),z)
    x=vector_norm((z[2],0,-z[0]))
    assert any(x)
    return 'forward-fallback',(x,fixed_cross(z,x),z)


def main():
    rng=random.Random(243)
    tested=0
    def check_root(n):
        nonlocal tested
        floor=isqrt(n)
        rounded=floor+int(n>floor*(floor+1))
        assert dos_sqrt(n)==rounded,(n,dos_sqrt(n),rounded)
        tested+=1
    for n in range(65536):
        check_root(n)
    for k in range(8,63):
        for delta in (-2,-1,0,1,2):
            n=(1<<k)+delta
            if 0<=n<=S*S:
                check_root(n)
    for r in (1,2,255,256,32767,32768,46340,46341,65535,65536,S-1,S):
        for v in (r*r,r*(r+1),(r+1)**2):
            for d in (-1,0,1):
                if 0<=v+d<=S*S:
                    check_root(v+d)
    for _ in range(50000):
        n=rng.randrange(S*S+1)
        check_root(n)
        r=rng.randrange(1,S)
        check_root(r*(r+1)+rng.choice((0,1)))
    cases=0
    for f in ((0,0,Q),(0,Q,0),(0,-Q,0),(1,0,0),(1,1,1),(S,0,0)):
        for u in ((0,0,0),f,tuple(-v for v in f)):
            kind,result=reconstitute(f,u)
            assert kind==('vertical-fallback' if f[0]==f[2]==0 else 'forward-fallback')
            assert result and all(any(v) for v in result)
            cases+=1
    assert reconstitute((0,0,0),(0,Q,0))==('zero-forward',None)
    assert reconstitute((0,0,Q),(0,Q,0))==('up',((Q,0,0),(0,Q,0),(0,0,Q)))
    assert reconstitute((0,Q,0),(0,0,0))[1]==((Q,0,0),(0,0,-Q),(0,Q,0))
    assert reconstitute((0,-Q,0),(0,0,0))[1]==((Q,0,0),(0,0,Q),(0,-Q,0))
    cases+=4
    # General inputs in the proven length domain; verify every output
    # component and the source's forward / cross fallback existence.
    for _ in range(12000):
        f=tuple(rng.randrange(-S//2,S//2+1) for _ in range(3))
        u=tuple(rng.randrange(-S//2,S//2+1) for _ in range(3))
        kind,result=reconstitute(f,u)
        assert kind!='zero-forward' and result and all(any(v) for v in result)
        assert all(abs(x)<=2*Q for v in result for x in v)
        cases+=1
    print(f'{tested} source-Newton root comparisons (including signed root limit); '
          f'{cases} basis reconstruction models (zero, parallel, vertical, ordinary and sampled vectors)')


if __name__=='__main__':
    main()
