#!/usr/bin/env python3
"""Conditional D1 polygon-Homing branch witnesses; no game simulation or assets."""
import argparse
from collections import Counter
from pathlib import Path
import subprocess

from verify_d1_homing_cadence import reference_threshold
from verify_d1_homing_direction import ResearchArithmetic, ZERO, visit
from verify_d1_homing_visual_orientation import FORWARD, ROOT_BLOB, basis, blend
from verify_d1_linear_integration import Q
from verify_d1_player_weapon_relation import source_probe

UP = (0, Q, 0)
MAX_SPEED = 8 * Q


def selected(a, facing, target_offset, f, retain, search_phase):
    """Only numeric target tests; assume external type/visibility eligibility."""
    t, _ = a.direction(target_offset)
    dot = a.dot(facing, t)
    if retain and dot >= reference_threshold(f):
        return "retained", dot
    if search_phase and dot > 3*Q//4:
        return "searched", dot
    return "no-target", dot


def witness(a, facing, velocity, target_offset, f, *,
            life=Q, age=Q//8+1, slow_phase=False,
            retain=True, search_phase=False):
    """Finite branch classification and reached arithmetic.

    Inputs are synthetic ordinary finite lifetime, live physics polygon
    homing resource with positive max speed, no wrapping or side effects.
    Both phase predicates are provided separately (slot vs signature).
    Candidate is assumed to meet all nonangular conditions; not a search.
    No collision, game logic, cap, physics or explosion is executed.
    """
    assert 436 <= f <= 13107
    remaining = a.add(life, -f)
    if remaining < 0:
        return "pre-expired", remaining, None
    if slow_phase and a.mag(velocity) < 2*Q:
        return "slow-retired", remaining, None
    if age <= Q//8:
        return "straight", remaining, None
    target, dot = selected(a, facing, target_offset, f, retain, search_phase)
    if target == "no-target":
        return target, remaining, None
    v, turn_dot, deduction = visit(a, velocity, target_offset, 1, f, MAX_SPEED)
    remaining = a.add(remaining, -deduction)
    b, kind, m = blend(a, facing, v, f)
    status = "post-expired" if remaining < 0 else "before-physics"
    return status, remaining, (target, dot, turn_dot, v, b, kind, m)


def opposition(a):
    f = 1092
    v0, t = (0, 0, -8*Q), (0, 0, 32*Q)
    _, old = basis(a, FORWARD)
    expect = ("retained", Q, -Q, ZERO, FORWARD, "general", old)
    assert witness(a, FORWARD, v0, t, f, slow_phase=True) == (
        "before-physics", Q-5*f, expect)
    # Retention is relative to forward; an opposing target offset fails.
    assert witness(a, FORWARD, v0, (0,0,-32*Q), f, search_phase=True)[0] == "no-target"
    assert witness(a, FORWARD, v0, t, f, retain=False)[0] == "no-target"
    result = witness(a, FORWARD, v0, t, f, retain=False, search_phase=True)
    assert result[2] == ("searched", *expect[1:])
    # Two distinct death checks; crossing below zero in the controller
    # does not suppress the reached matrix call, but stops later physics.
    for life, status, remaining in (
        (f-1, "pre-expired", -1),
        (f, "post-expired", -4*f),
        (5*f-1, "post-expired", -1),
        (5*f, "before-physics", 0),
        (5*f+1, "before-physics", 1),
    ):
        result = witness(a, FORWARD, v0, t, f, life=life)
        assert result[:2] == (status, remaining)
        assert result[2] == (None if status == "pre-expired" else expect)
        print(f"lifetime L={life}: {status}, remaining={remaining}")
    assert witness(a, FORWARD, v0, t, f, age=Q//8)[0] == "straight"
    assert witness(a, FORWARD, v0, t, f, age=Q//8+1)[2] == expect
    for phase in range(4):
        # For a hypothetical subsequent visit with v still zero, not
        # a claim about intervening physics or occurrence of this phase.
        result = witness(a, FORWARD, ZERO, t, f, slow_phase=(phase==0))
        if phase == 0:
            assert result[0] == "slow-retired" and result[2] is None
        else:
            assert result[0] == "before-physics"
            assert result[2][3] == (0,0,8*(f//2))
        print(f"hypothetical subsequent zero-speed visit, XOR residue {phase}: {result[0]}")
    for w in (1, 2):
        v, dot, loss = visit(a,v0,t,w,f,MAX_SPEED)
        assert (v,dot,loss) == ((ZERO if w == 1 else (0,0,8*Q)), -Q, 4*f)
    print("Opposing flight with forward target: retained, zero steering velocity, nonzero matrix blend.")


def pole(a):
    v0=(24,8*Q,24)
    t=(96,32*Q,96)
    old=( (Q,0,0), (0,0,-Q), UP )
    assert basis(a,UP) == ("vertical", old)
    expected_bad=((Q,0,-Q),(-Q,2,-Q),(1,Q,1))
    for f, b, matrix in (
        (1023,(1,131008,1),old),
        (1024,(2,131072,2),expected_bad),
        (1025,(2,131136,2),old),
        (1092,(2,135424,2),old),
        (1093,(2,135488,2),old),
    ):
        status, rem, vals = witness(a,UP,v0,t,f,slow_phase=True)
        target,dot,vdot,v,bv,kind,m = vals
        assert (status,rem,target,dot,vdot,v,bv,m) == (
            "before-physics",Q-f,"retained",65534,65532,
            (16,524292,16), b, matrix)
        assert kind == ("vertical" if m == old else "general")
        print(f"pole case F={f}: retained dot={dot}, v={v}, b={bv}, matrix={m}")
    # Nominal 60-Hz increments also reach the pathological matrix from
    # an exact starting basis with slightly different supplied input.
    for f, b in ((1092,(3,135425,3)),(1093,(3,135489,3))):
        status,rem,vals=witness(a,UP,(32,8*Q,32),(128,32*Q,128),f)
        assert (status,rem,vals[0],vals[1],vals[3],vals[4],vals[6]) == (
            "before-physics",Q-f,"retained",65533,(24,524297,24),b,expected_bad)
        print(f"second pole case F={f}: retained dot={vals[1]}, b={b}, matrix={vals[6]}")
    # In absence of rotation velocity/thrust, source rotational physics
    # returns before check_and_fix_matrix. No general repair assertion.


def scan(a):
    """Exhaust all ordinary raw F for one supplied near-axis pair."""
    rows=Counter()
    intervals=[]
    for f in range(436,13108):
        status,_,vals=witness(a,UP,(24,8*Q,24),(96,32*Q,96),f)
        assert status=="before-physics" and vals[0]=="retained"
        m=vals[6]
        assert m is not None
        key=(m[2][0],m[2][2])
        rows[key]+=1
        if not intervals or intervals[-1][2]!=key:
            intervals.append([f,f,key])
        else:
            intervals[-1][1]=f
    print("full ordinary raw F scan:",dict(rows))
    print("intervals:",intervals)
    return rows,intervals


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library",type=Path,help="compiled normal/resources/PIG shared library")
    parser.add_argument("--source",type=Path,help="pinned DOS source checkout")
    args=parser.parse_args()
    if args.source:
        source_probe(args.source)
        for cmd in (("rev-parse","HEAD:FIX/FIX.ASM"),("hash-object","FIX/FIX.ASM")):
            assert subprocess.check_output(["git","-C",str(args.source),*cmd],
                                           text=True).strip()==ROOT_BLOB
        print("Additional FIX.ASM root blob and working file match")
    a=ResearchArithmetic(args.library)
    opposition(a)
    pole(a)
    rows,intervals=scan(a)
    assert rows == {(0,0):1099,(1,1):11573}
    assert intervals == [[436,1023,(0,0)],[1024,1024,(1,1)],
                         [1025,1535,(0,0)],[1536,13107,(1,1)]]
    root=a.counts.pop("root_model")
    print(root,"independent root-model checks;",sum(a.counts.values()),
          "primitive comparisons",dict(a.counts),
          "(C89 differential)" if a.lib else "(Python arithmetic only)")


if __name__=="__main__":
    main()
