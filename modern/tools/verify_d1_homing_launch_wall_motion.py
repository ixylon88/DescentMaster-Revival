#!/usr/bin/env python3
"""Source-conditioned, read-only arithmetic witnesses for D1 launch and wall response.

No FVI, actual resource tables, level, game execution, or game history is used.
"""
import argparse
from collections import Counter
from pathlib import Path
import subprocess

from verify_d1_homing_direction import ResearchArithmetic, ZERO
from verify_d1_homing_visual_orientation import FORWARD, ROOT_BLOB, unit, cross
from verify_d1_linear_integration import Q, checked, frame_axis
from verify_d1_player_weapon_relation import source_probe

UP = (0, Q, 0)
RIGHT = (Q, 0, 0)
AXIAL_BASIS = (RIGHT, UP, FORWARD)
AI_BLOB = "85a092e4844ff0f3ff17405438052a91883ce876"


def launch(a, direction, speed, thrust, parent_v=ZERO, *,
           smart=False, proximity=False, persistent=False, bounce=False):
    """Bounded scalar launch slice, with axial parent forward and boolean flags.

    Use the supplied direction for scaling; it is not normalized by the
    velocity producer. Only positive divisor cases of nonzero thrust.
    """
    assert not (smart and proximity)
    assert 0 <= speed <= 32*Q and 0 <= thrust <= 8*Q
    parent_speed = 0
    if proximity:
        parent_speed = a.mag(parent_v)
        if a.mul(parent_v[2], Q) < 0:
            parent_speed = -parent_speed
    scalar = speed//4 if smart else speed
    if thrust:
        scalar //= 2
    scalar = a.add(scalar, parent_speed)
    v = tuple(a.mul(x,scalar) for x in direction)
    t = ZERO
    if thrust:
        assert scalar > 0
        ratio=a.div(thrust,scalar)
        t=tuple(a.mul(x,ratio) for x in v)
    flags=(0x20 if persistent else 0) | (0x04 if smart or bounce else 0)
    return scalar,v,t,flags


def smart_direction(a, target_offset, draws):
    """Supplied 15-bit RNG values, not a proof of an actual RNG sequence."""
    assert all(0 <= r < 32768 for r in draws)
    seed=((draws[0]-16384)|1,draws[1]-16384,draws[2]-16384)
    noise,_=a.direction(seed)
    t,_=a.direction(target_offset)
    s=tuple(a.add(x,a.mul(y,Q//4)) for x,y in zip(t,noise))
    d,_=a.direction(s)
    return seed,noise,s,d


def axial_launch_basis(a,d):
    """Reached up-hint path for this nondegenerate supplied direction."""
    z=unit(a,d)
    u=unit(a,UP)
    r=unit(a,cross(a,u,z))
    return r,cross(a,z,r),z


def launch_cases(a):
    s=32*Q
    for smart, thrust, expected in ((False,0,32),(False,3*Q,16),
                                    (True,0,8),(True,3*Q,4)):
        scalar,v,t,flags=launch(a,FORWARD,s,thrust,smart=smart)
        assert scalar==expected*Q and v==(0,0,scalar)
        assert t==(0,0,thrust) and flags==(4 if smart else 0)
        assert not flags & 0x40
        print(f"launch smart={smart}, resource thrust={thrust}: scalar={scalar}, "
              f"v={v}, stored thrust={t}, flags={flags:#04x}")
    # Proximity takes the signed quick MAGNITUDE of the parent (not a dot
    # projection), positive even at exactly perpendicular parent motion.
    for p, expected in (((0,0,4*Q),12), ((0,0,-4*Q),4),
                        ((4*Q,0,0),12),((0,0,-8*Q),0)):
        v=launch(a,FORWARD,8*Q,0,p,proximity=True)[1]
        assert v==(0,0,expected*Q)
        assert launch(a,FORWARD,8*Q,0,p)[1]==(0,0,8*Q)
    # Flags from declared boolean persistent/bounce are independent of
    # the resource thrust value; no PF_USES_THRUST in the launch path.
    for smart in (False,True):
        for bounce in (False,True):
            for persistent in (False,True):
                for thrust in (0,3*Q):
                    _,_,_,flag=launch(a,FORWARD,s,thrust,smart=smart,
                                      bounce=bounce,persistent=persistent)
                    assert flag==(32*int(persistent)+4*int(smart or bounce))
                    assert flag & 0x40 == 0
    # Illustrate the velocity effect using the pre-existing physics
    # witness: same stored thrust, drag, mass, differing USES_THRUST.
    v=16*Q
    for flag,expected in ((False,917504),(True,1089536)):
        v1,d=frame_axis(v,3*Q,Q,Q//8,flag,1024)
        assert v1==expected and d==expected//64
        # Independently express this full 1/64 s, no remainder case in
        # the checked existing primitive library (not a C engine replay).
        term=a.mul(3*Q,a.div(Q,Q)) if flag else 0
        assert a.mul(a.add(v,term),Q-Q//8)==v1
        print(f"one drag interval uses_thrust={flag}: v={v1}, displacement={d}")
    # A caller direction isn't re-normalized by the velocity producer.
    direction=(Q,Q,0)
    assert launch(a,direction,8*Q,0)[1]==(8*Q,8*Q,0)


def bounce_axis(a, F, v, hit):
    """One exact-axis supplied wall contact, then one unobstructed retry.

    All preceding eligibility/geometry/rotation/cap/drag conditions and
    the FVI results are supplied or excluded. Positive distance and
    remaining-time computation match the reached arithmetic on this axis.
    """
    assert v>0
    attempted=a.mul(v,F)
    assert 0<hit<attempted
    # For exact axial displacement the historical integer length of a
    # nonnegative raw component is exactly that component.
    rem=checked(F*(attempted-hit)//attempted)
    moved=F-rem
    assert 0<moved<=F
    # Inward axis normal -z => single-term dot, doubled for PF_BOUNCE.
    wall_part=a.mul(-Q,v)
    reflected=a.add(v,a.mul(-Q,-2*wall_part))
    assert reflected==-v
    # Positive hit-speed branch. The callback returns for PF_BOUNCE.
    speed=a.div(hit,moved)
    assert speed>0
    retried=a.mul(reflected,rem)
    net=a.add(hit,retried)
    average=a.mul(net,a.div(Q,F))
    return rem,reflected,net,average


def bounce_cases(a):
    # Connect a conditionally generated Smart child (supplied RNG draws)
    # to the straight initial interval and the wall arithmetic.
    seed,noise,s,d=smart_direction(a,(0,0,32*Q),(16384,16384,32704))
    assert (seed,noise,s,d)==((1,0,16320),(4,0,Q),(1,0,81920),FORWARD)
    assert axial_launch_basis(a,d)==AXIAL_BASIS
    scalar,v,t,flags=launch(a,d,32*Q,0,smart=True)
    assert (scalar,v,t,flags)==(8*Q,(0,0,8*Q),ZERO,4)
    # Synthetic age==8192: not yet tracking, so the child retains bounce.
    # No thrust/cap, drag, rotation, or levelling in this supplied slice.
    assert scalar>=2*Q and flags & 4 and not flags & (0x40|0x02)
    for hit,expected in ((2048,(768,-8*Q,-4096,-4*Q)),
                         (4095,(512,-8*Q,-1,-64)),
                         (4096,(512,-8*Q,0,0)),
                         (4097,(511,-8*Q,9,576)),
                         (6144,(256,-8*Q,4096,4*Q))):
        row=bounce_axis(a,1024,v[2],hit)
        assert row==expected,(hit,row,expected)
        print(f"hit={hit}: remaining={row[0]}, reflected={row[1]}, "
              f"net={row[2]}, final={row[3]}, forward={FORWARD}")
    counts=Counter()
    for hit in range(1,8192):
        rem,reflected,net,avg=bounce_axis(a,1024,v[2],hit)
        # Independent exact scalar reduction of the two-leg motion.
        expected=2*hit-8192+(8192-hit)%8
        assert rem==(8192-hit)//8 and net==expected
        assert avg==64*expected and reflected==-8*Q
        counts[(avg>0)-(avg<0)]+=1
    assert counts=={-1:4095,0:1,1:4095}
    print("8191 interior supplied contacts:",dict(sorted(counts.items())))
    # No contact: the end-of-visit distinction is already present
    # from two different fixed operations. No collision is simulated.
    for f in (1024,1092,1093):
        delta=a.mul(8*Q,f)
        final=a.mul(delta,a.div(Q,f))
        assert final<=8*Q and final>=8*Q-1
        print(f"no-contact F={f}: displacement={delta}, reconstructed v={final}")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library",type=Path,help="compiled normal/resources/PIG shared library")
    parser.add_argument("--source",type=Path,help="pinned DOS source checkout")
    args=parser.parse_args()
    if args.source:
        source_probe(args.source)
        for path,blob in (("FIX/FIX.ASM",ROOT_BLOB),("MAIN/AI.C",AI_BLOB)):
            for cmd in (("rev-parse","HEAD:"+path),("hash-object",path)):
                assert subprocess.check_output(["git","-C",str(args.source),*cmd],
                                               text=True).strip()==blob
        print("Additional FIX.ASM and AI.C blobs and working files match")
    a=ResearchArithmetic(args.library)
    launch_cases(a)
    bounce_cases(a)
    root=a.counts.pop("root_model")
    print(root,"independent root-model checks;",sum(a.counts.values()),
          "primitive comparisons",dict(a.counts),
          "(C89 differential)" if a.lib else "(Python arithmetic only)")


if __name__=="__main__":
    main()
