#!/usr/bin/env python3
"""Data-free collision-response arithmetic witnesses; not an engine simulator."""
import argparse
from fractions import Fraction as F
from hashlib import sha1
from pathlib import Path

from verify_d1_swept_triangle_reference import earliest, vec, dot, sub, scale, norm2

Q = 65536
DOS = {
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/FVI.H": "9072a48d9807be59597367b6133def832e4e8498",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "FIX/FIX.ASM": "b7d5498fdd115669902d87ad84b7833f72abf0ac",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
}
WIN = {"src/core/ship_movement.cpp": "c2c96a9900330d8a26b36548875833a8256acaa7"}


def check(ok, label):
    if not ok:
        raise AssertionError(label)


def verify_blobs(root, expected):
    for name, digest in expected.items():
        data = (root / name).read_bytes()
        actual = sha1(b"blob " + str(len(data)).encode() + b"\0" + data).hexdigest()
        check(actual == digest, f"source mismatch: {name}")
    print(f"{len(expected)} byte-exact Git blobs verified")


def trunc(n, d):
    check(d > 0, "positive divisor")
    return n // d if n >= 0 else -((-n) // d)


def mul(a, b):
    return a * b // Q


def remaining_time(t, a, h):
    """Bounded axial forward distance supplied independently; no hit selection."""
    check(t > 0 and a > 0 and h >= 0, "time/distance domain")
    candidate = trunc(t * (a-h), a)
    return candidate if 0 <= candidate <= t else t


def axial_witness(t, speed, h, policy):
    """Assume one accepted wall center and no side effects; next retry clear."""
    check(speed > 0 and speed % Q == 0, "integer axial speed")
    a = mul(speed, t)
    check(0 <= h <= a, "forward finite contact")
    r = remaining_time(t, a, h)
    elapsed = t-r
    impact = trunc(h*Q,elapsed) if elapsed and h else 0
    immediate = {"slide": 0, "bounce": speed, "stick": 0}[policy]
    # Movement is along -z before contact, +z (or zero) afterward.
    net = -h + (mul(immediate,r) if policy != "stick" else 0)
    final = 0 if policy == "stick" else mul(net,trunc(Q*Q,t))
    return r, elapsed, impact, immediate, net, final


def reflect(v, n, k):
    check(norm2(n) == 1, "unit rational normal")
    return sub(v, scale(n,k*dot(v,n)))


def test():
    # Reuse the independent prior geometric reference, not a game query.
    tri = (vec(0,0,0),vec(4,0,0),vec(0,4,0))
    p,end,r = vec(2,F(-3,8),2),vec(2,F(-3,8),0),F(5,8)
    edge = earliest(p,end,r,[tri])
    check(edge.exact and edge.lower == F(3,4), "edge time")
    check(len(edge.contacts)==1 and edge.contacts[0].feature=="edge01", "edge feature")
    n = edge.contacts[0].normal
    check(n == vec(0,F(-3,5),F(4,5)), "edge radial normal")
    face_n, v = vec(0,0,1), vec(0,0,-1)
    check(reflect(v,face_n,1)==vec(0,0,0), "face slide")
    check(reflect(v,face_n,2)==vec(0,0,1), "face bounce")
    slide,bounce = reflect(v,n,1),reflect(v,n,2)
    check(slide==vec(0,F(-12,25),F(-9,25)), "radial slide")
    check(bounce==vec(0,F(-24,25),F(7,25)), "radial bounce")
    check(dot(slide,n)==0 and dot(bounce,n)==-dot(v,n) and norm2(bounce)==norm2(v), "orthogonality and energy")
    # Conditional separating post-callback velocity: no sign gate in projection.
    check(reflect(vec(0,0,1),face_n,2)==vec(0,0,-1), "separating reflection algebra")
    # FVI-09: exact independent geometry says clear; supplied source result at z=1/2.
    abc = (vec(0,0,0),vec(4,0,0),vec(4,4,0))
    cda = (vec(4,4,0),vec(0,4,-1),vec(0,0,0))
    p,end = vec(F(3,2),2,2),vec(F(3,2),2,F(7,16))
    check(earliest(p,end,F(1,2),[abc,cda]).state=="clear", "FVI-09 geometric control")
    t,speed,h = Q//16,25*Q,3*Q//2
    a = mul(speed,t)
    check(a==25*Q//16 and h*25==a*24, "FVI-09 axial geometry and scale")
    rows={mode:axial_witness(t,speed,h,mode) for mode in ("slide","bounce","stick")}
    check(rows["slide"]==(163,3933,1638050,0,-98304,-1572864), "false slide")
    check(rows["bounce"]==(163,3933,1638050,25*Q,-94229,-1507664), "false bounce")
    check(rows["stick"]==(163,3933,1638050,0,-98304,0), "false stick")
    check(mul(-a,trunc(Q*Q,t))==-speed, "clear control")
    # All axial centers in this bounded synthetic interval: independent ceil
    # formula for elapsed, independent net-displacement formula for each policy.
    for h in range(a+1):
        m=(t*h+a-1)//a
        rr=t-m
        for mode,sign in (("slide",0),("bounce",1),("stick",0)):
            got=axial_witness(t,speed,h,mode)
            net=-h+sign*25*rr
            check(got[0]==rr and got[1]==m and got[4]==net, "time/net property")
            check(got[5]==(0 if mode=="stick" else 16*net), "whole-frame reconstruction")
    check(axial_witness(t,speed,0,"bounce")[2]==0, "zero travel => scrape")
    check(remaining_time(t,a,a+24)==0 and remaining_time(t,a,a+25)==t, "truncation before range guard")
    # Two hypothetical damaging scrape callbacks charge the same original F,
    # not elapsed or residual movement time. This does not demonstrate reachability.
    dmg=mul(8*Q,t)
    check(dmg==Q//2 and 2*dmg==Q, "callback-local damage arithmetic")
    print(f"{a+1} supplied axial positions x 3 policies; exact radial/face and clear controls PASS")
    print("FVI-09 conditional raw rows (remaining, elapsed, impact, immediate, net, final):")
    for mode,row in rows.items():
        print(mode,row)
    print("zero travel, elapsed-range rounding, separating-normal algebra and two supplied scrape charges PASS")


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path, help="exact detached DOS source export")
    parser.add_argument("--win64", type=Path, help="exact detached Win64 source export")
    args=parser.parse_args()
    if args.historical:
        verify_blobs(args.historical,DOS)
    if args.win64:
        verify_blobs(args.win64,WIN)
    test()
