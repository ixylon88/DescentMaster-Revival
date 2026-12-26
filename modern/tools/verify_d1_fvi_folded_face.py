#!/usr/bin/env python3
"""Independent bounded model: folded-side mask, ordinary edge and UV lineage.

--self-test is data-free and suitable for the public research CI.
Optional pinned source roots verify byte-identical historical/port inputs;
--run-win64-probe executes only the actual host collision core on synthetic data.
"""
import argparse
from fractions import Fraction
from math import isqrt
from pathlib import Path
import subprocess
import tempfile

from verify_d1_fvi_transpoint import (
    DOS, PORT, ONE as Q, add, checked, cross, div, dot, mul, require,
    sub, texel, truncdiv, units, verify_blobs,
)

DOS_EXTRA = {"FIX/FIX.ASM": "b7d5498fdd115669902d87ad84b7833f72abf0ac"}
PORT_EXTRA = {
    "src/core/d1_collision.h": "dffc86ccffe52455e913e1497229b767e9c5b214",
    "src/core/fixed_math.h": "7cc4cddd17197cab171267545ed0aa797bb7c921",
    "src/core/fixed_math.cpp": "00554fa155416c9183ba90adc075ea83abeb18e7",
    "src/core/fixed_vector.h": "0ef4ef819289c8c82c0eb41999b8d9986dba3376",
    "src/core/fixed_vector.cpp": "7aed203e8d97da058c2d2cb9e6201fe5bf5b8060",
    "src/core/d1_effects.h": "722bd99ad20d9e2fd041776bf158b95bfb840e1d",
    "src/core/d1_sine_table.h": "631db762bacf6e826ea372e556d750cc47969740",
    "src/core/d1_acos_table.h": "33f290432ca90ae994f83d4fa9e25a5b5ece474d",
}
LAYOUTS = {"02": ((0, 1, 2), (2, 3, 0)), "13": ((3, 0, 1), (1, 2, 3))}
VERTS = (units(0, 0, 0), units(4, 0, 0), units(4, 4, 0), units(0, 4, -1))
UVS = ((0, 0), (Q, Q//4), (Q, Q), (Q//4, Q))


def length(v):
    square = sum(x*x for x in v)
    r = isqrt(square)
    return checked(r + (square > r*(r+1)))


def normalized(v):
    n = length(v)
    return tuple(div(x, n) for x in v) if n else v


def scaled(v):
    # Bounded 4-unit fixture: only the historical two-bit right shift is reached.
    spread = abs(v[0]) | abs(v[1]) | abs(v[2])
    require(Q//2 <= spread <= 5*Q, "normal resize outside fixture")
    return tuple(x >> 2 for x in v) if spread >= 4*Q else v


def surface(a, b, c):
    x, y = scaled(sub(b, a)), scaled(sub(c, b))
    return normalized(tuple(checked((x[(k+1)%3]*y[(k+2)%3] -
                                     x[(k+2)%3]*y[(k+1)%3]) >> 16)
                            for k in range(3)))


def point_mask(point, vertices, normal):
    # Membership favors the late tied dominant axis; sign fixes winding.
    major = max(range(3), key=lambda k: (abs(normal[k]), k))
    i, j = ((2, 1), (0, 2), (1, 0))[major]
    if normal[major] <= 0:
        i, j = j, i
    chart = lambda p: (p[i], p[j])
    mask = 0
    for k, (a, b) in enumerate(zip(vertices, vertices[1:] + vertices[:1])):
        if cross(sub(chart(point), chart(a)), sub(chart(b), chart(a))) < 0:
            mask |= 1 << k
    return mask


def ordinary(start, end, vertices, normal, anchor, radius):
    num = dot(normal, sub(start, anchor)) - radius
    den = -dot(normal, sub(end, start))
    require(0 < num <= den, "not a bounded approaching ordinary contact")
    center = add(start, tuple(truncdiv(x*num, den) for x in sub(end, start)))
    plane = add(center, tuple(mul(n, -radius) for n in normal))
    mask = point_mask(plane, vertices, normal)
    if not mask:
        return "FACE", center, plane, None
    e = (mask & -mask).bit_length() - 1
    a, b = vertices[e], vertices[(e+1)%len(vertices)]
    edge = sub(b, a)
    l, d = length(edge), normalized(edge)
    along = dot(d, sub(plane, a))
    if along + radius < 0 or along - radius > l:
        return "NONE", center, plane, None
    t = min(l, max(0, along))
    closest = add(a, tuple(mul(x, t) for x in d))
    # Endpoint branch explicitly suppresses IT_POINT, even within radius.
    if along < 0 or along > l:
        return "NONE", center, plane, closest
    return ("EDGE" if length(sub(plane, closest)) <= radius else "NONE",
            center, plane, closest)


def affine_uv(point, vertices, uv, normal):
    major = max(range(3), key=lambda k: abs(normal[k]))
    i, j = (k for k in range(3) if k != major)
    chart = lambda p: (p[i], p[j])
    a, b, c = map(chart, vertices)
    e0, e1 = sub(a, b), sub(c, b)
    p = chart(point)
    k1 = -div(cross(p,e0)+cross(e0,b), cross(e0,e1))
    axis = 0 if e0[0] else 1
    k0 = div(mul(-k1,e1[axis])+p[axis]-b[axis], e0[axis])
    return tuple(uv[1][k]+mul(k0, uv[0][k]-uv[1][k])+mul(k1, uv[2][k]-uv[1][k])
                 for k in range(2))


def face_uv(layout, face, p, verts=VERTS, uv=UVS):
    ids = LAYOUTS[layout][face]
    v = tuple(verts[i] for i in ids)
    return affine_uv(p, v, tuple(uv[i] for i in ids), surface(*v))


def run_cases():
    a, b, c, d = VERTS
    n0, n1 = surface(a,b,c), surface(a,c,d)
    require(n0 == (0,0,Q) and n1 == (-15447,15447,61788), "normals")
    # Reciprocal connected side picks smallest global ID on diagonal 02;
    # neither signed opposite-face distance falls within detriangulation band.
    require(dot(n0,sub(d,a)) < -251 and dot(n1,sub(b,a)) < -251, "fold retained")
    start, end, radius = (3*Q//2,2*Q,2*Q), (3*Q//2,2*Q,7*Q//16), Q//2
    mask = lambda p,r: sum(1<<i for i,n in enumerate((n0,n1))
                           if dot(n,sub(p,a))-r < -250)
    require(mask(start,radius)==0 and mask(end,radius)==1 and mask(end,0)==0,
            "only ordinary face 0 selected")
    require(min(start[0],end[0],4*Q-start[0],4*Q-end[0],start[1],end[1],
                4*Q-start[1],4*Q-end[1],4*Q-start[2],4*Q-end[2]) > radius,
            "other five sides clear")
    kind, center, projected, edge = ordinary(start,end,(a,b,c),n0,a,radius)
    require(kind=="EDGE" and center==(3*Q//2,2*Q,Q//2), "historical hit")
    require(point_mask(projected,(a,b,c),n0)==4, "diagonal only")
    # Exact independent Euclidean proof on the complete sweep:
    # at smallest z, distance^2 to face 0 is z^2+(y-x)^2/2;
    # to the infinite plane of face 1 it is (z+(y-x)/4)^2/(9/8).
    # Both increase for larger positive z.
    z, delta, r = Fraction(7,16), Fraction(1,2), Fraction(1,2)
    flat_sq = z*z + delta*delta/2
    sloped_sq = (z+delta/4)**2 / Fraction(9,8)
    require(flat_sq==Fraction(81,256) and sloped_sq==Fraction(9,32)
            and min(flat_sq,sloped_sq)>r*r, "entire sweep truly clear")
    print(f"normals={n0}/{n1}; end margins={dot(n0,end)-radius},{dot(n1,end)-radius}")
    print(f"{kind}: center={center}, projected={projected}, edge={edge}, "
          f"plane-distance={length(sub(projected,edge))}, spatial-distance={length(sub(center,edge))}")
    print(f"minimum squared distances: {flat_sq} and >= {sloped_sq}; radius squared {r*r}")
    require(mask(end,0)==0 and mask((start[0],start[1],3*Q//4),radius)==0, "clear controls")
    true_start,true_end=(5*Q//2,2*Q,2*Q),(5*Q//2,2*Q,7*Q//16)
    require(ordinary(true_start,true_end,(a,b,c),n0,a,radius)[0]=="FACE", "true face control")
    # A vertex-only case with negative along-edge projection.
    p0,p1=(-Q//8,-Q//8,Q),(-Q//8,-Q//8,0)
    require(ordinary(p0,p1,(a,b,c),n0,a,Q//4)[0]=="NONE", "suppressed endpoint")
    # Both halves and both layouts: exact shared seam and all six vertex occurrences.
    for layout, faces in LAYOUTS.items():
        common = set(faces[0]) & set(faces[1])
        for f, ids in enumerate(faces):
            for i in ids:
                require(face_uv(layout,f,VERTS[i])==UVS[i], "UV corner mapping")
        i,j=sorted(common)
        for k in (0,1,2,3,4):
            p=tuple((a*(4-k)+b*k)//4 for a,b in zip(VERTS[i],VERTS[j]))
            expected=tuple((a*(4-k)+b*k)//4 for a,b in zip(UVS[i],UVS[j]))
            require(face_uv(layout,0,p)==face_uv(layout,1,p)==expected, "shared diagonal UV")
    # Off-triangle extrapolation: one side-wide UV table, two distinct affine charts.
    uv0 = face_uv("02",0,projected)
    uv1 = face_uv("02",1,projected)
    uve = face_uv("02",0,edge)
    require(uv0==(24576,30720) and uv1==(26624,32768), "outside chart disagreement")
    print(f"off-face UVs={uv0}/{uv1}; selected edge UV={uve}; "
          f"texels={tuple(map(texel,uv0))}/{tuple(map(texel,uv1))}")
    print("PASS: folded masks, false/true face, endpoint/clear controls, 12 corners, 10 seams, UV extrapolation")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--dos-root", type=Path)
    parser.add_argument("--win64-root", type=Path)
    parser.add_argument("--run-win64-probe", action="store_true")
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    if not (args.self_test or (args.dos_root and args.win64_root)):
        parser.error("use --self-test or provide both source roots")
    if args.dos_root or args.win64_root:
        if not (args.dos_root and args.win64_root):
            parser.error("provide both source roots")
        verify_blobs(args.dos_root, {**DOS, **DOS_EXTRA})
        verify_blobs(args.win64_root, {**PORT, **PORT_EXTRA})
        print("PASS: 22 pinned source blobs")
    run_cases()
    if args.run_win64_probe:
        if not args.win64_root:
            parser.error("probe requires pinned source roots")
        core=args.win64_root.resolve()/"src/core"
        probe=Path(__file__).with_name("probe_d1_win64_folded_face.cpp")
        with tempfile.TemporaryDirectory(prefix="fvi-folded-") as work:
            exe=Path(work)/"probe"
            subprocess.run([args.cxx,"-std=c++17","-Wall","-Wextra","-Werror","-pedantic",
                            "-fsanitize=undefined","-fno-sanitize-recover=all","-I",str(core),
                            str(probe),*(str(core/(name+".cpp")) for name in
                                         ("d1_collision","fixed_math","fixed_vector")),
                            "-o",str(exe)],check=True)
            subprocess.run([str(exe)],check=True)


if __name__=="__main__":
    main()
