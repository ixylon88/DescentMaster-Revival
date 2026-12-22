#!/usr/bin/env python3
"""Bounded read-only models of D1 render-fed acquisition and danger state.

Render visits, current-slot identities and visibility are supplied, not
calculated by a renderer or a game. No original assets or executable.
"""
import argparse
from itertools import permutations, product
from pathlib import Path
import struct
import subprocess

from verify_d1_homing_direction import ResearchArithmetic, Q
from verify_d1_restored_attachments import checker
from verify_d1_restored_object_order import excerpt
from verify_d1_player_weapon_relation import REV

BLOBS = {
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/LASER.H": "a45d375468243db7f18c52c2623d6f363fea4e14",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "3D/POINTS.ASM": "dae20fb492114fb88e3e71c2acba5bac20d91042",
    "3D/SETUP.ASM": "4d0acdff75a87cc3761d48262541bd193e93ae3a",
    "3D/MATRIX.ASM": "1ad25187ee0ecd478dca67d06c2abc49d5f97032",
    "2D/GR.C": "8b0f5c455062e85bb2d008fcfbe85061a87b4422",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "FIX/FIX.INC": "3a3517d114e8f76c163c2bf08857df04e57abf3d",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
}
MIN_DOT = 3*Q//4


def probe(path):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(path), *args]).decode().strip()
    assert git("rev-parse", "HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse", f"HEAD:{name}") == blob
        assert git("hash-object", name) == blob
    print(f"{len(BLOBS)} pinned source blobs and working files match")


def cache_witness(a):
    # A finite prefix (no pixels, no geometry) of eligible render calls.
    # Going from length 50 to 25 does not shift any entries.
    cache = []
    for n in range(351):
        if n:
            if len(cache) == 50:
                cache = cache[:25]
            cache.append(n-1)
        if n <= 50:
            expected = list(range(n))
        else:
            tail = 1+(n-51)%25
            expected = list(range(25))+list(range(n-tail, n))
        assert cache == expected
        if n in (50,51,75,76):
            print(f"{n} eligible calls: {len(cache)} retained, "
                  f"last retained suffix starts at {cache[25]+1}")
    # Render list uses raw index, neither signature nor current type
    # restriction except local-player skip / cloaked current robot.
    # Complete search in this fixture uses current robots, distance <250Q.
    def select(order, dots, eligible, visible):
        # Declarative selection: maximum dot, first visited at equality.
        good = [i for i in order if i in eligible and i in visible and dots[i] > MIN_DOT]
        return max(good, key=dots.get, default=-1)

    ncases = 0
    for order, values, mask, vis in product(permutations(range(3)),
            product((MIN_DOT-1, MIN_DOT, MIN_DOT+1, Q), repeat=3), range(8), range(8)):
        dots = dict(enumerate(values))
        eligible = {i for i in range(3) if mask & (1 << i)}
        visible = {i for i in range(3) if vis & (1 << i)}
        result = select(order[::-1], dots, eligible, visible)
        # Independently compute the maximum (dot, original position).
        pairs = [(dots[i], j, i) for j,i in enumerate(order)
                 if i in eligible & visible and dots[i] > MIN_DOT]
        assert result == (max(pairs)[2] if pairs else -1)
        ncases += 1
    # Target at slot 26 (26th call) is best, but discarded at 51st.
    candidates = list(range(1,52))
    dots = {i:MIN_DOT+1 for i in candidates}
    dots[26] = Q
    qualified = set(candidates)
    assert select(candidates[:50][::-1], dots, qualified, qualified) == 26
    assert select((candidates[:25]+candidates[50:])[::-1], dots, qualified, qualified) == 51
    # Exact same axial dot at 100 and 300 units. Initial cache has no
    # explicit distance bound; complete search does have one.
    near, far = (100*Q,0,0), (300*Q,0,0)
    dv1,d1 = a.direction(near)
    dv2,d2 = a.direction(far)
    assert (d1,d2)==(100*Q,300*Q)
    dots = {2:a.dot(dv1,(Q,0,0)),5:a.dot(dv2,(Q,0,0))}
    assert dots == {2:Q,5:Q}
    assert select([5,2],dots,{2,5},{2,5})==5
    assert select([2,5],dots,{i for i,d in ((2,d1),(5,d2)) if d<250*Q},{2,5})==2
    # Supplied current nonrobot reuse: fast query's eligibility does not
    # itself reject changed type; full query's supplied type mask does.
    assert select([5,2],dots,{2,5},{2,5})==5
    assert select([2,5],dots,{2},{2,5})==2
    print(f"351 cache prefixes, {ncases} ordered acquisition reductions; "
          "best 26 -> 51 at overflow; 300Q tie can win initial not complete search")


def camera_witness(a):
    # 320x200 configured screen, same view/zoom; supplied full-size canvas
    # and the actual 100x50 save thumbnail. Identity orientation, no
    # overflow; exact arithmetic in the already-scaled view basis.
    aspect = a.div(320*3,200*4)
    assert aspect == 78643
    def scales(w,h):
        ratio = a.div(aspect*h,w*Q)
        if ratio <= Q:
            return ratio, Q, 0x9000
        return Q, a.div(Q,ratio), 0x9000

    def warn_point(x,y,z):
        # CC_BEHIND means z<=0 in this bounded domain; x/y tested
        # before perspective projection, not normalized by depth.
        return z > 0 and abs(x) < 4*Q and abs(y) < 4*Q

    def transform(v, scale):
        return tuple(a.mul(x,s) for x,s in zip(v,scale))

    full, thumb = scales(320,200), scales(100,50)
    assert full == (49151,Q,36864) and thumb == (39321,Q,36864)
    position = (6*Q,0,20*Q)
    p1,p2 = transform(position,full),transform(position,thumb)
    assert p1 == (294906,0,737280) and p2 == (235926,0,737280)
    assert not warn_point(*p1) and warn_point(*p2)
    assert all(abs(p[0]) < p[2] for p in (p1,p2))  # inside lateral clip
    count,changed = 0,0
    for x in range(-8*Q,8*Q+1,Q//16):
        for y,z in product((-4*Q,-4*Q+1,0,4*Q-1,4*Q),(-Q,0,20*Q)):
            r1,r2 = transform((x,y,z),full),transform((x,y,z),thumb)
            got1,got2 = warn_point(*r1),warn_point(*r2)
            # Independent signed floor interval (-4Q,4Q); y unchanged.
            expected = lambda scale: (z > 0 and -4*Q < y < 4*Q and
                                   (-4*Q+1)*Q <= x*scale[0] < 4*Q*Q)
            assert got1==expected(full) and got2==expected(thumb)
            count += 1
            changed += got1!=got2
    edges=0
    for scale in (full,thumb):
        s=scale[0]
        lo = -((4*Q-1)*Q//s)
        hi = (4*Q*Q-1)//s
        for x,wanted in ((lo-1,False),(lo,True),(hi,True),(hi+1,False)):
            assert warn_point(*transform((x,0,20*Q),scale))==wanted
            edges+=1
    print(f"view coordinates full {p1}, thumbnail {p2}; warning no -> yes")
    print(f"{count} paired camera samples, {changed} change predicate; {edges} exact edges")


def danger_witness(a, valid):
    # The reference check is the consumer's first gate, not evidence that
    # the outer AI controller reaches ai_move_relative_to_player.
    def reaction(refmatch, sees, heading, distance, attack, evade_only):
        if refmatch:
            return ("evade" if sees and heading>7*Q//8 and distance<80*Q
                    else "return-retain")
        return "return-stale" if not attack and evade_only else "clear-normal"

    count = 0
    for match, sees, heading, distance, attack, only in product(
            (False,True),(False,True),(7*Q//8-1,7*Q//8,7*Q//8+1),
            (80*Q-1,80*Q,80*Q+1),(0,1),(False,True)):
        got=reaction(match,sees,heading,distance,attack,only)
        expected = ("clear-normal" if not match and (attack or not only)
                  else "return-stale" if not match
                  else "evade" if (int(sees)+int(heading>7*Q//8)+int(distance<80*Q)==3)
                  else "return-retain")
        assert got==expected
        count+=1
    # Reached branch, robot looking at weapon, exact axial geometry.
    towards_weapon,dist = a.direction((10*Q,0,0))
    towards_robot,_ = a.direction((-10*Q,0,0))
    assert a.dot(towards_weapon,(Q,0,0))==Q
    # Polyobj takes orientation, others normalized velocity; supplied
    # opposite vectors produce opposite threat decisions.
    poly = a.dot((-Q,0,0),towards_robot)
    sprite = a.dot(a.direction((Q,0,0))[0],towards_robot)
    assert (poly,sprite)==(Q,-Q)
    assert reaction(True,True,poly,dist,0,False)=="evade"
    assert reaction(True,True,sprite,dist,0,False)=="return-retain"
    # Observer state saved inside AI union; existing structural helper
    # bounds the index to array capacity, not saved prefix or identity.
    checks=0
    for ref, sig in product((-1,0,1,2,349,350,-2),(-1,37,38,2147483647)):
        records=[excerpt(1,4,0),excerpt(2,2,0),excerpt(37,5,0)]
        records[1][10]=1
        records[2][10]=9
        struct.pack_into("<i",records[1],182,sig)
        struct.pack_into("<h",records[1],186,ref)
        struct.pack_into("<H",records[2],160,0)
        if valid:
            assert valid(records)==(ref==-1 or 0<=ref<350)
            checks+=1
    # Packed saved pair; after the ordinary read, slot/signature
    # identity remains evidence even when the transient source is absent.
    robot = excerpt(11,2,0)
    robot[10] = 1
    struct.pack_into("<ih",robot,182,37,2)
    raw = bytes(robot)
    restored = bytearray(raw)
    w = excerpt(37,5,0)
    typ_sig_cases = ((5,37,True),(5,38,False),(8,37,False),(255,-1,False))
    for typ,sig,expected in typ_sig_cases:
        w[4] = typ
        struct.pack_into("<i",w,0,sig)
        stored_sig,slot=struct.unpack_from("<ih",restored,182)
        assert slot==2
        matched=(w[4]==5 and struct.unpack_from("<i",w,0)[0]==stored_sig)
        assert matched==expected
        assert reaction(matched,False,Q,10*Q,0,False)==(
            "return-retain" if expected else "clear-normal")
        assert bytes(restored)==raw
    print("4 saved-reference current-type/signature cases")
    print(f"{count} bounded danger consumer cases; {checks} existing C89 record checks")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path)
    parser.add_argument("--library",type=Path,help="existing arithmetic/resource C89 shared library")
    parser.add_argument("--object-library",type=Path,help="existing C89 record helper")
    args=parser.parse_args()
    if args.source:
        probe(args.source)
    a=ResearchArithmetic(args.library)
    cache_witness(a)
    camera_witness(a)
    danger_witness(a,checker(args.object_library))
    print("Arithmetic operations:",dict(a.counts),"total:",sum(a.counts.values()),
          "(C89 compared)" if a.lib else "(Python only)")
    print("PASS: bounded render-cache witnesses; no original game run")


if __name__=="__main__":
    main()
