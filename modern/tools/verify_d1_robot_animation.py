#!/usr/bin/env python3
"""Read-only, bounded D1 joint/animation-state witnesses.

Synthetic angle rows and reached phases only; no original resource,
game executable, animation renderer or full AI frame is run.
"""
import argparse
from itertools import product
from pathlib import Path
import math
import subprocess

from verify_d1_homing_direction import Q, ResearchArithmetic
from verify_d1_player_weapon_relation import REV
from verify_d1_robot_fire import tick

BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/ROBOT.C": "d26a561ffb0b267f6afe396164fdf1284b27958f",
    "MAIN/ROBOT.H": "348df42c7122178906a5cd9ca2f56ad3f080a4d8",
    "MAIN/POLYOBJ.H": "7bd62b7bb5126dea7f483be3a94c0147fcf10114",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "VECMAT/VECMAT.H": "af173a6e46e2526ed8bf15abb08509b9bb9a6299",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "FIX/FIX.INC": "3a3517d114e8f76c163c2bf08857df04e57abf3d",
}

HALF = Q//2
REST, LOCK, FLIN, FIRE, RECO = 1,3,4,5,6
POSES = ("rest","rest","alert","alert","flinch","fire","recoil","rest")


def probe(path):
    def git(*args):
        return subprocess.check_output(["git","-C",str(path),*args]).decode().strip()
    assert git("rev-parse","HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse",f"HEAD:{name}") == blob, name
        assert git("hash-object",name) == blob, name
    print(f"{len(BLOBS)} pinned source blobs and working files match")


def signed16(x):
    return (x+HALF)%Q-HALF


def speed_scale(state, melee):
    return 24 if melee else 4 if state in (FLIN,RECO) else 1


def setup(current, requested, old_goal, old_rate, scale):
    assert -HALF <= current < HALF and -HALF <= requested < HALF
    if current == requested:
        # Stored goal and rate are not refreshed on an equal component.
        return old_goal,old_rate
    d = requested-current
    sign = -1 if d >= HALF or -HALF <= d < 0 else 1
    return requested,sign*(Q//16//16)*scale


def residual(d):
    assert -Q < d < Q
    if d > HALF-1:
        return d-Q
    if d < -HALF+1:
        return d+Q
    return d


def step(a,current,goal,rate,frame):
    d = residual(goal-current)
    if not d:
        return current
    move = a.mul(rate,frame)*16
    return goal if abs(d)<abs(move) else signed16(current+move)


def wrap_witness():
    # Exhaust all possible signed-short differences, not all angle pairs.
    for d in range(-Q+1,Q):
        c = -HALF if d>=0 else HALF-1
        g = c+d
        target,v = setup(c,g,111,222,1)
        if not d:
            assert (target,v)==(111,222)
        else:
            assert target==g
            expected = signed16(d)
            assert v == (256 if expected>0 else -256)
        r = residual(d)
        assert abs(r)==abs(signed16(d)) and (r-d)%Q==0
        if d == -HALF:
            assert r==HALF
        elif d == HALF:
            assert r==-HALF
        else:
            assert r==signed16(d)
    print("131071 raw signed angle differences; half-turn rate negative on both ties; residual signs differ")


def motion_witness(a):
    values = (-HALF,-HALF+1,-16384,-257,-1,0,1,257,16384,HALF-1)
    count = 0
    for c,g,scale,f in product(values,values,(1,4,24),(436,546,1092,2184,13107)):
        target,rate = setup(c,g,c,0,scale)
        n = step(a,c,target,rate,f)
        dist = abs(signed16(target-c))
        units = abs(rate*f//Q*16)
        assert abs(signed16(target-n)) == max(0,dist-units)
        count += 1
    print(f"{count} bounded single-component steps")
    for s,melee in product(range(8),(False,True)):
        assert speed_scale(s,melee)==(24 if melee else (4 if POSES[s] in ("flinch","recoil") else 1))
    print("16 scale cases")
    for hz,expected in ((30,(128,114)),(60,(256,205)),(120,(512,342)),(150,(1024,512))):
        f=Q//hz
        counts=[]
        steps=[]
        for goal in (16384,-16384):
            c=0
            rate=setup(c,goal,c,0,1)[1]
            stride=a.mul(rate,f)*16
            steps.append(stride)
            expected_count=math.ceil(abs(goal)/abs(stride))
            n=0
            while c!=goal:
                c=step(a,c,goal,rate,f)
                n+=1
                assert n<=expected_count
            assert n==expected_count
            counts.append(n)
        assert tuple(counts)==expected
        print(f"{hz} nominal Hz, raw F={f}: strides {steps}, visits {counts}, "
              f"seconds {[round(n*f/Q,6) for n in counts]}")
    # Once a new desired pose coincides with live angle, stale controller
    # values can survive even though the completion label is latched.
    c=step(a,0,8192,256,1092)
    assert c==64
    g,r=setup(c,c,8192,256,1)
    assert (g,r)==(8192,256)
    n=step(a,c,g,r,1092)
    assert n==128
    g,r=setup(n,64,g,r,1)
    assert step(a,n,g,r,1092)==64
    print("retarget-equal witness: 0 -> 64 (new row=64) -> 128 -> 64")


def ownership(parents,guns):
    # Synthetic rooted tree, root excluded, later gun owns shared ancestors.
    owner=[-1]+[len(guns)]*(len(parents)-1)
    for i,leaf in enumerate(guns):
        while leaf:
            owner[leaf]=i
            leaf=parents[leaf]
    return owner


def ancestors(parents,leaf):
    path=set()
    while leaf:
        path.add(leaf)
        leaf=parents[leaf]
    return path


def ownership_witness():
    count=0
    for n in range(2,6):
        for p in product(*(range(i) for i in range(1,n))):
            parents=(0,*p)
            for guns in product(range(1,n),repeat=2):
                paths=[ancestors(parents,g) for g in guns]
                expect=[-1]+[max((i for i,path in enumerate(paths) if j in path),default=-1)
                             for j in range(1,n)]
                expect=[2 if v==-1 and i else v for i,v in enumerate(expect)]
                assert ownership(parents,guns)==expect
                count+=1
    assert ownership((0,0,1,1,0),(2,3))==[-1,1,0,1,2]
    print(f"{count} synthetic hierarchy assignments; shared joint 1 owned by later gun 1")


def completion(mismatches,goal_states,old,current,global_goal):
    # Each group receives the same latch (only group zero can clear it).
    at_goal=not mismatches[0]
    if not at_goal:
        return old,goal_states,current
    next_goal=tuple(FIRE if g==RECO else LOCK if g==FLIN else g for g in goal_states)
    return goal_states,next_goal,global_goal


def state_witness():
    count=0
    for n in range(1,9):
        goals=tuple((RECO,FLIN,FIRE)[i%3] for i in range(n+1))
        old=(REST,)*(n+1)
        for mask in product((False,True),repeat=n+1):
            attained,g,current=completion(mask,goals,old,REST,FIRE)
            assert attained==(old if mask[0] else goals)
            assert current==(REST if mask[0] else FIRE)
            assert g==(goals if mask[0] else tuple({RECO:FIRE,FLIN:LOCK}.get(x,x) for x in goals))
            count+=1
    print(f"{count} completion masks; other groups may latch before their joints arrive")
    assert completion((False,True,True),(RECO,FLIN,FIRE),(REST,)*3,REST,FIRE)==((RECO,FLIN,FIRE),(FIRE,LOCK,FIRE),FIRE)
    # Source gates: near with zero guns returns 0 without copying state;
    # distance bypass copies global state but not joint pose/latches.
    for d,guns in product((100*Q-1,100*Q,100*Q+1),(0,1,2,8)):
        near=d<100*Q
        animates=near and guns>0
        current=FIRE if not near else REST  # pending group zero if called
        assert (animates,current)==((guns!=0,REST) if near else (False,FIRE))
    print("12 distance/zero-gun boundary cases")


def cloak_witness(a):
    # Non-boss type-2 flag phase, after the reached countdown.
    count=0
    for f,after,skip,prior in product((436,1092,13107),(Q//2-1,Q//2,Q//2+1,0,-1),(False,True),(0,1)):
        before=after+f
        t=tick(a,before,f,skip)
        flag=prior if skip else int(t<Q//2)
        assert (t,flag)==((before,prior) if skip else (after,int(after<Q//2)))
        count+=1
    print(f"{count} cloak boundary cases; before/at threshold visible flag 0, below threshold flag 1")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True)
    parser.add_argument("--library",type=Path)
    args=parser.parse_args()
    probe(args.source)
    a=ResearchArithmetic(args.library)
    wrap_witness()
    motion_witness(a)
    ownership_witness()
    state_witness()
    cloak_witness(a)
    print("arithmetic",dict(a.counts),"total",sum(a.counts.values()),
          "(C89 compared)" if a.lib else "(Python-only)")
    print("PASS: bounded D1 robot animation witnesses")


if __name__=="__main__":
    main()
