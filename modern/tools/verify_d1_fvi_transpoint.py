#!/usr/bin/env python3
"""Independent, bounded 16.16 model of the ordinary FVI face/texel path.

No game assets, emulator, or original game code are executed. Pass the
historical DOS and the pinned Win64 source roots for Git-blob verification.
"""
import argparse
import hashlib
from pathlib import Path

ONE = 65536
DOS = {
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/FVI.H": "9072a48d9807be59597367b6133def832e4e8498",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/GAMESEG.C": "8d58e7ec4decb4ea60e936fcca00799379361b96",
    "MAIN/WALL.C": "1112ebf08c652a60a7de5b42269fd1e0400de4f9",
    "MAIN/TEXMERGE.C": "38c33e1cac076df73014ba84488ea6e6a6abc754",
    "2D/RLE.C": "a73034f8c2be35446eedda36336c248046096747",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
}
PORT = {
    "src/core/d1_collision.cpp": "2a4a076895381d6f0b8edd44cff00c95abbcdb9f",
    "src/scene/projectile_walls.cpp": "d07f7f4a18760aa5ea557c902ce508a30f32a7f1",
}


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def verify_blobs(root, expected):
    for path, digest in expected.items():
        data = (root / path).read_bytes()
        header = f"blob {len(data)}\0".encode("ascii")
        require(hashlib.sha1(header + data).hexdigest() == digest, path)


def checked(n):
    require(-(1 << 31) <= n < (1 << 31), "fixture outside signed 32-bit domain")
    return n


def truncdiv(a, b):
    require(b != 0, "zero divisor")
    q = abs(a) // abs(b)
    return checked(-q if (a < 0) != (b < 0) else q)


def mul(a, b):
    return checked((a * b) >> 16)


def div(a, b):
    return truncdiv(a * ONE, b)


def dot(a, b):
    return checked(sum(x * y for x, y in zip(a, b)) >> 16)


def add(a, b):
    return tuple(checked(x + y) for x, y in zip(a, b))


def sub(a, b):
    return tuple(checked(x - y) for x, y in zip(a, b))


def units(*v):
    return tuple(x * ONE for x in v)


def cross(a, b):
    return checked(mul(a[0], b[1]) - mul(a[1], b[0]))


def uv(point, points, normal):
    # Solve the two-dimensional affine coordinates in the dominant-axis chart.
    major = max(range(3), key=lambda k: abs(normal[k]))
    i, j = (k for k in range(3) if k != major)
    chart = lambda p: (p[i], p[j])
    a, b, c = map(chart, points[:3])
    e0, e1 = sub(a, b), sub(c, b)
    p = chart(point)
    k1 = -div(cross(p, e0) + cross(e0, b), cross(e0, e1))
    axis = 0 if e0[0] else 1
    k0 = div(mul(-k1, e1[axis]) + p[axis] - b[axis], e0[axis])
    # UV(A)=(0,0), UV(B)=(1,0), UV(C)=(1,1).
    return ONE + mul(k0, -ONE), mul(k1, ONE)


def texel(coordinate, size=64):
    return ((checked(coordinate * size) >> 16) & 0xFFFFFFFF) % size


def solve(tilted, radius):
    normal = (div(3*ONE, 5*ONE), 0, div(4*ONE, 5*ONE)) if tilted else units(0, 0, 1)
    z = -3 if tilted else 0
    points = (units(0, 0, 0), units(4, 0, z), units(4, 4, z), units(0, 4, 0))
    start, end = units(2, 2, 2), units(2, 2, -5)
    d = sub(end, start)
    # Ordinary face branch: start outside endmask, end beyond the face.
    num = dot(normal, sub(start, points[0])) - radius
    den = -dot(normal, d)
    require(num >= -250 and dot(normal, sub(end, points[0])) - radius < -250,
            "ordinary face masks")
    require(0 < num < den, "finite, approaching intersection")
    center = add(start, tuple(truncdiv(x * num, den) for x in d))
    contact = add(center, tuple(mul(n, -radius) for n in normal))
    # Positive dominant z: inside-test chart (y,x), unlike UV chart (x,y).
    chart = lambda p: (p[1], p[0])
    projected = [chart(p) for p in points]
    for a, b in zip(projected, projected[1:] + projected[:1]):
        require(cross(sub(chart(contact), a), sub(b, a)) > 0, "strict interior IT_FACE")
    require(abs(dot(normal, sub(contact, points[0]))) <= 4, "contact on plane within raw rounding")
    native_uv, contact_uv = uv(center, points, normal), uv(contact, points, normal)
    native = tuple(map(texel, native_uv))
    physical = tuple(map(texel, contact_uv))
    print(f"tilted={tilted} radius={radius}: masks={num},{dot(normal, end)-radius} "
          f"center={center} contact={contact} uv={native_uv}/{contact_uv} texels={native}/{physical}")
    return native, physical


def run_cases():
    native, physical = solve(True, ONE//4)
    require((native, physical) == ((32, 32), (29, 32)), "tilted witness")
    for hole in (native, physical):
        bitmap = bytearray([42] * 4096)
        bitmap[hole[1]*64+hole[0]] = 255
        passes = lambda p: bitmap[p[1]*64+p[0]] == 255
        require(passes(native) != passes(physical), "opposite decision")
        require(passes(native) == (hole == native), "hole identity")
    for tilted, radius in ((True, 0), (False, ONE//4), (False, 0)):
        a, b = solve(tilted, radius)
        require(a == b == (32, 32), "point/axis control")
    for c in (-2*ONE, -ONE-1, -ONE, -ONE+1, -1025, -1024, -1, 0, 1, 1024, ONE-1, ONE, 2*ONE):
        require(texel(c) == (c >> 10) % 64 == ((c & 0xFFFFFFFF) >> 10) & 63,
                "64-wide unsigned wrap parity")
    print("PASS: tilted face, both hole arrangements, 3 controls, 13 wrap cases")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dos-root", type=Path, required=True)
    parser.add_argument("--win64-root", type=Path, required=True)
    args = parser.parse_args()
    verify_blobs(args.dos_root, DOS)
    verify_blobs(args.win64_root, PORT)
    print(f"PASS: {len(DOS) + len(PORT)} pinned Git blobs")
    run_cases()


if __name__ == "__main__":
    main()
