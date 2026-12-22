#!/usr/bin/env python3
"""Read-only, bounded research witness for the Homing facing-matrix path."""
import argparse
from math import atan2, degrees, isqrt
from pathlib import Path
import random
import subprocess

from inspect_d1_normals import dos_sqrt
from verify_d1_homing_direction import ResearchArithmetic, ZERO, visit
from verify_d1_linear_integration import Q
from verify_d1_player_weapon_relation import source_probe

FORWARD = (0, 0, Q)
ROOT_BLOB = "b7d5498fdd115669902d87ad84b7833f72abf0ac"


def unit(a, v):
    """Ordinary length path, independently check nearest integer root."""
    square = sum(x*x for x in v)
    floor = isqrt(square)
    root = floor + int(square > floor*(floor+1))
    assert 0 < root <= 2147483647
    assert dos_sqrt(square) == root
    a.counts["root_model"] += 1
    return tuple(a.div(x, root) for x in v)


def cross(a, u, v):
    # A cross component is a wide dot of two reordered signed pairs.
    # This checks the single final shift, not two separately rounded products.
    return tuple(a.dot((u[j], u[k], 0), (v[k], -v[j], 0))
                 for j,k in ((1,2),(2,0),(0,1)))


def basis(a, q):
    """Only-forward constructor: old right and up are not inputs."""
    if not any(q):
        return "zero-forward", None
    z = unit(a,q)
    if z[0] == z[2] == 0:
        return "vertical", ((Q,0,0), (0,0,-Q if z[1]>0 else Q), z)
    x = unit(a,(z[2],0,-z[0]))
    y = cross(a,z,x)
    return "general", (x,y,z)


def blend(a, facing, velocity, frame):
    """Selected polygon controller's supplied, already speed-scaled velocity."""
    assert 436 <= frame <= 13107
    assert all(-Q <= x <= Q for x in facing)
    w = 8*frame
    b = tuple(a.add(x,a.mul(y,w)) for x,y in zip(facing,velocity))
    q,_ = a.direction(b)
    kind,m = basis(a,q)
    return b,kind,m


def partition(total, n):
    t,r = divmod(total,n)
    frames = [t+(i<r) for i in range(n)]
    assert sum(frames)==total and all(436<=f<=13107 for f in frames)
    return frames


def angle(v):
    """Degrees from +x in the x/z plane; visualization only."""
    return degrees(atan2(v[2],v[0]))


def cadence(a):
    rows={}
    for speed in (1,8,20):
        for n in (1,2,4,8,10):
            facing=FORWARD
            for f in partition(4369,n):
                _,kind,m=blend(a,facing,(speed*Q,0,0),f)
                assert kind=="general" and m is not None
                facing=m[2]
            rows[speed,n]=(facing[0],facing[2])
            print(f"fixed velocity {speed:2} visits {n:2} ({15*n:3} Hz): "
                  f"forward {facing}, error {angle(facing):.6f} deg")
    return rows


def coupled(a):
    rows={}
    for n in (1,2,4,8,10):
        facing,velocity=FORWARD,(0,0,8*Q)
        for f in partition(4369,n):
            velocity,_,_=visit(a,velocity,(Q,0,0),1,f,8*Q)
            _,kind,m=blend(a,facing,velocity,f)
            assert kind=="general" and m is not None
            facing=m[2]
        rows[n]=(velocity[0],velocity[2],facing[0],facing[2])
        print(f"coupled visits {n:2} ({15*n:3} Hz): velocity {velocity}, "
              f"forward {facing}, angles {angle(velocity):.6f}/{angle(facing):.6f}")
    return rows


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library",type=Path,help="compiled normal/resources/PIG shared library")
    parser.add_argument("--source",type=Path,help="pinned original source checkout")
    args=parser.parse_args()
    if args.source:
        source_probe(args.source)
        def git(*cmd):
            return subprocess.check_output(["git","-C",str(args.source),*cmd],text=True).strip()
        assert git("rev-parse","HEAD:FIX/FIX.ASM")==ROOT_BLOB
        assert git("hash-object","FIX/FIX.ASM")==ROOT_BLOB
        print("Additional FIX.ASM root blob and working file match")
    a=ResearchArithmetic(args.library)
    rows=cadence(a)
    assert rows == {
        (1,1):(30839,57826), (1,2):(31255,57602), (1,4):(31570,57430),
        (1,8):(31757,57327), (1,10):(31798,57304),
        (8,1):(63807,14954), (8,2):(64906,9064), (8,4):(65298,5572),
        (8,8):(65432,3692), (8,10):(65452,3312),
        (20,1):(65249,6116), (20,2):(65507,1910), (20,4):(65533,472),
        (20,8):(65536,110), (20,10):(65536,70),
    }
    print("15 exact fixed-direction outcomes matched")
    pairs=coupled(a)
    assert pairs == {
        1:(381296,381296,39530,52270), 2:(452786,190645,53935,37226),
        4:(506404,47654,62883,18457), 8:(523142,2967,65148,7116),
        10:(523966,735,65310,5430),
    }
    print("5 exact coupled outcomes matched")
    for f in (1023,1024,1025):
        b,kind,m=blend(a,FORWARD,(0,0,-8*Q),f)
        assert b==(0,0,Q-64*f)
        if f==1024:
            assert kind=="zero-forward" and m is None
        else:
            assert kind=="general" and m[2]==(0,0,Q if f<1024 else -Q)
        print(f"opposition F={f}: sum={b}, {kind}, forward={m[2] if m else None}")
    for sign in (-1,1):
        kind,m=basis(a,(0,sign*Q,0))
        assert kind=="vertical" and m==((Q,0,0),(0,0,-sign*Q),(0,sign*Q,0))
    assert basis(a,ZERO)==("zero-forward",None)
    kind,m=basis(a,(1,Q,1))
    assert kind=="general" and m==((Q,0,-Q),(-Q,2,-Q),(1,Q,1))
    print("near-pole input (1,Q,1): basis",m,
          "right squared length / Q^2",sum(x*x for x in m[0])/Q**2)
    for speed in (1,8,20):
        b,kind,m=blend(a,FORWARD,(speed*Q,0,0),1092)
        assert b==(8*1092*speed,0,Q) and kind=="general"
        assert m[2]=={1:(8659,0,64961),8:(47805,0,44828),20:(61361,0,23015)}[speed]
        print(f"one 60-Hz-sized visit, speed {speed}: sum={b}, forward={m[2]}, "
              f"turn={90-angle(m[2]):.6f} deg")
    rng=random.Random(256)
    for _ in range(5000):
        seed=tuple(rng.randint(-Q,Q) for _ in range(3))
        if not any(seed):
            seed=FORWARD
        fwd=unit(a,seed)
        velocity=tuple(rng.randint(-20*Q,20*Q) for _ in range(3))
        _,kind,m=blend(a,fwd,velocity,rng.randint(436,13107))
        assert m is not None and kind in ("general","vertical")
        assert m[0][1]==0 and all(any(v) for v in m)
        assert all(abs(x)<=2*Q for v in m for x in v)
    root=a.counts.pop("root_model")
    print("5000 bounded signed-vector visits;",root,"independent root-model checks;",
          sum(a.counts.values()),"primitive operations",dict(a.counts),
          "(compared with C89)" if a.lib else "(integer oracle only)")


if __name__=="__main__":
    main()
