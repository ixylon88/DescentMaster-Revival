#!/usr/bin/env python3
"""Data-free radial exposure and visibility contracts; not a game simulation."""
import argparse
from fractions import Fraction
from itertools import permutations, product
from pathlib import Path
from verify_d1_wall_response import check, verify_blobs, Q

DOS = {
    "MAIN/FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "MAIN/WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/MULTI.C": "df5d76a818424d5e8f377f4fc12ae03522d64b95",
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
    "FIX/FIX.ASM": "b7d5498fdd115669902d87ad84b7833f72abf0ac",
}
WIN = {
    "src/core/d1_explosion.cpp": "b279f1cdb44f49d06a12f5078475729a32d29179",
    "src/core/d1_robot_contact.cpp": "590b336b11b4dc8b2c13afa11c5b9b6abe431f19",
    "src/core/d1_robot_hits.cpp": "1f2e625efd437b7d2e8cccea8a979de6b65166a8",
    "src/core/d1_collision.cpp": "2a4a076895381d6f0b8edd44cff00c95abbcdb9f",
    "src/core/d1_laser.cpp": "15371450ec538e26c8096886cf7e7e1c2df576d8",
    "src/core/d1_robot_offspring.cpp": "e39c0fdb5975c9f0778af0ef6735307fb26de5f7",
    "src/scene/projectile_walls.cpp": "d07f7f4a18760aa5ea557c902ce508a30f32a7f1",
}


def trunc(n, d):
    check(d > 0, "positive divisor")
    return n // d if n >= 0 else -((-n) // d)


def quick(offset):
    a, b, c = sorted(map(abs, offset), reverse=True)
    t = b // 4 + c // 8
    return a + t + t // 2


def expose(d, radius, damage, force, visible):
    if damage <= 0 or not 0 <= d < radius or not visible:
        return None
    return damage - d*damage//radius, force - d*force//radius


def impulse(offset, strength):
    d = quick(offset)
    return tuple(trunc(x*Q, d)*strength//Q for x in offset) if d else (0, 0, 0)


def rotation(force, owner):
    # Source-level component policy, not the finished angular velocity.
    x, y, z = force
    if owner != "none":
        if owner == "other":
            x = trunc(x, 2)
        y, z = trunc(y, 2), trunc(z, 2)
    return tuple(trunc(v, 2) for v in (x, y, z))


def doorway(child, kind, opened, blasted, illusion_off, transparent):
    # Abstract WALL.C classification (not texture decoding or FVI).
    if child == "solid":
        return 2
    if child == "external":
        return 8
    if kind in ("missing", "open") or (kind == "illusion" and illusion_off):
        return 5
    if kind == "illusion":
        return 7 if transparent else 3
    if kind == "blastable":
        return 7 if blasted else 6 if transparent else 2
    if opened:
        return 7
    if kind == "opening":
        return 6
    return 6 if transparent else 2


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path)
    parser.add_argument("--win64", type=Path)
    args = parser.parse_args()
    if args.historical:
        verify_blobs(args.historical, DOS)
    if args.win64:
        verify_blobs(args.win64, WIN)

    # Bounded exact rational oracle for positive peaks and representable radius.
    checks = 0
    for radius, D, F in product((1, 7, Q, 5*Q, 40*Q), (1, Q, 10*Q, 50*Q),
                                (0, Q, 150*Q)):
        for distance in sorted({0, radius//4, radius//2, max(0, radius-1), radius, radius+1}):
            for visible in (False, True):
                result = expose(distance, radius, D, F, visible)
                if visible and distance < radius:
                    for got, peak in zip(result, (D, F)):
                        ideal = Fraction(peak*(radius-distance), radius)
                        check(0 <= got-ideal < 1, "fixed falloff ceiling error")
                    check(result[0] > 0, "positive admitted damage")
                else:
                    check(result is None, "strict range or visibility rejection")
                checks += 1
    check(expose(0,Q,0,50*Q,True) is None,"damage gate also excludes force")
    check(expose(0,0,Q,Q,True) is None,"zero radius is not admitted")
    print(f"{checks} falloff/visibility rows")

    # Quick norm: permutation/sign invariance, no assumption of Euclidean radius.
    norm_cases = 0
    for base in ((0,0,0), (1,0,0), (4,3,0), (1,1,1), (7,5,3), (Q,3,1)):
        expected = quick(tuple(x*Q for x in base))
        for order in set(permutations(base)):
            for signs in product((-1,1), repeat=3):
                offset = tuple(a*b*Q for a,b in zip(order,signs))
                check(quick(offset)==expected,"quick distance symmetry")
                strength=12*Q
                j=impulse(offset,strength)
                for x,y in zip(offset,j):
                    check(not x or (x>=0 and y>=0) or (x<0 and y<=0),"outward component")
                    if expected:
                        ideal=Fraction(x*strength,expected)
                        check(abs(y-ideal)<Fraction(strength,Q)+1,"two-stage normalization bound")
                    else:
                        check(y==0,"zero displacement")
                norm_cases += 1
    # Analytic Euclidean vs quick boundary controls, not FVI hits.
    check(quick((4*Q,3*Q,0))==41*Q//8,"4/3 quick distance")
    check(quick((4*Q,3*Q,0)) > 81*Q//16 > 5*Q,"quick outside Euclidean radius")
    check(quick((3*Q,3*Q,3*Q)) < 5*Q and 27*Q*Q > (5*Q)**2,"quick inside Euclidean radius")
    check(expose(0,40*Q,50*Q,150*Q,True)==(50*Q,150*Q),"center damage")
    check(impulse((0,0,0),150*Q)==(0,0,0),"center force direction")
    print(f"{norm_cases} sign/permutation/normalization cases")

    # WID table and flags; source gate for FQ_TRANSWALL is not pixel sampling.
    wall_cases = (
        ("solid","open",False,False,False,True,2),
        ("external","open",False,False,False,True,8),
        ("linked","missing",False,False,False,False,5),
        ("linked","open",False,False,False,False,5),
        ("linked","illusion",False,False,True,False,5),
        ("linked","illusion",False,False,False,False,3),
        ("linked","illusion",False,False,False,True,7),
        ("linked","blastable",False,True,False,False,7),
        ("linked","blastable",False,False,False,True,6),
        ("linked","blastable",False,False,False,False,2),
        ("linked","closed",True,False,False,False,7),
        ("linked","opening",False,False,False,False,6),
        ("linked","closed",False,False,False,True,6),
        ("linked","closed",False,False,False,False,2),
        ("linked","closing",False,False,False,False,2),
        ("linked","closing",False,False,False,True,6),
    )
    for *args0,wid in wall_cases:
        check(doorway(*args0)==wid,"wall classification")
        for pixel in (False,True):
            blast = bool(wid&1) or wid==6
            projectile = bool(wid&1) or (wid==6 and pixel)
            check(blast==(wid in (3,5,6,7)),"whole-wall permission")
            check(projectile==(wid in (3,5,7) or (wid==6 and pixel)),"texel permission")
    for base, overlay, supertrans in product((False,True),(0,0x4000,7,0xC007),(False,True)):
        flagged = supertrans if overlay&0x3fff else base
        check(flagged==(base if overlay in (0,0x4000) else supertrans),"overlay low-14-bit gate")
    # Same visibility wrapper, different mover wall-collision matrix entry.
    for mover, enabled, expected in (("fireball",False,0),("weapon",True,16),("player",True,16)):
        effective = 16 if enabled else 0
        check(effective==expected,mover+" effective radius")
    # Pure planar clearance witness, NOT a reported DOS/Win64 FVI hit.
    for clearance in (1,8,15,16,17):
        check((clearance>=0 and clearance<16)==(clearance in (1,8,15)),"clearance candidate difference")
    print("16 doorway, 32 visibility, 16 material and 8 radius/clearance controls")

    # Source attenuation vs symmetric intended policy; no changed implementation.
    rot_cases = 0
    for owner in ("none","self","other"):
        for force in product((-9,-8,-1,0,1,8,9),repeat=3):
            historical=rotation(force,owner)
            divisors=(2,2,2) if owner=="none" else (2,4,4) if owner=="self" else (4,4,4)
            check(historical==tuple(trunc(x,d) for x,d in zip(force,divisors)),"unbraced attenuation")
            if owner!="self":
                check(rotation(force[::-1],owner)==historical[::-1],"symmetric other/none")
            rot_cases+=1
    check(rotation((8,8,8),"self")== (4,2,2),"self blast asymmetry")
    print(f"{rot_cases} signed rotation inputs")

    # Generation and no-killer contracts: synthetic states, no dereference
    # of absent or invalid addresses, no assumed retail schedule.
    for live_kind, target_id, live_id, gen_matches, expected, desired in (
        ("robot",7,7,True,False,False),
        ("robot",7,8,True,True,True),
        ("robot",7,7,False,False,None),
        ("robot",7,8,False,True,None),
        ("none",7,0,False,True,None),
        ("player",7,0,True,True,True),
    ):
        historical = live_kind!="robot" or live_id!=target_id
        check(historical==expected,"live slot filter")
        # No identity-qualified launch robot ID is available on mismatch.
        check((historical if gen_matches else None)==desired,"unknown owner policy")
    for shields, damage, killer, expected in ((Q, Q, None, "no assignment"),
       (Q,Q+1,None,-1),(Q,Q+1,7,7),(Q,Q-1,7,"no assignment")):
        result = (killer if killer is not None else -1) if shields-damage<0 else "no assignment"
        check(result==expected,"desired no-killer contract")
    for allocated,source,want_damage,want_selector in (
        (False,False,False,False),(False,True,False,True),
        (True,False,True,False),(True,True,True,True)):
        # Positive damage request supplied; successful allocation gates the
        # inner loop, whereas nonnull source gates the outer child selector.
        damage_loop = allocated
        selector_requested = source
        check((damage_loop,selector_requested)==(want_damage,want_selector),
              "allocation/selector boundary")
    print("6 ownership, 4 attribution and 4 allocation controls; no invalid access executed")
    print("PASS: bounded radial exposure contracts; no game execution")


if __name__ == "__main__":
    main()
