#!/usr/bin/env python3
"""Independent raw 16.16 homing retention and clock-phase research witness."""
import argparse
import ctypes as C
from pathlib import Path
import subprocess

from verify_d1_player_weapon_relation import source_probe

Q = 65536
RENDER_BLOB = "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7"


def reference_threshold(f):
    """Integer arithmetic before algebraic simplification."""
    if f <= Q // 16:
        return 3 * (Q - 3 * Q // 4) // 4 + 3 * Q // 4
    if f < Q // 4:
        return ((Q - 3 * Q // 4) * (Q - 4 * f)) // Q + 3 * Q // 4
    return 3 * Q // 4


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", type=Path, help="compiled dms_d1_object library")
    parser.add_argument("--source", type=Path, help="pinned original source checkout")
    args = parser.parse_args()
    if args.source:
        source_probe(args.source)
        def git(*cmd):
            return subprocess.check_output(
                ["git", "-C", str(args.source), *cmd], text=True).strip()
        assert git("rev-parse", "HEAD:MAIN/RENDER.C") == RENDER_BLOB
        assert git("hash-object", "MAIN/RENDER.C") == RENDER_BLOB
        print("Additional RENDER.C blob and working file match")
    f_c = None
    if args.library:
        lib = C.CDLL(str(args.library.resolve()))
        f_c = lib.dms_d1_homing_retention_dot_limit
        f_c.argtypes = [C.c_ulong, C.POINTER(C.c_ulong)]
        f_c.restype = C.c_int
    total = 0
    for f in range(436, 13108):
        expected = reference_threshold(f)
        assert expected == Q - max(f, Q // 16)
        assert 52429 <= expected <= 61440
        if f_c:
            got = C.c_ulong(77)
            assert f_c(f, C.byref(got)) == 1 and got.value == expected
        total += 1
    print(f"{total} ordinary frame thresholds agree" +
          (" with C89 diagnostic" if f_c else " with simplified formula"))
    if f_c:
        for bad in (0, 435, 13108, 0x7fffffff, 0xffffffff):
            got = C.c_ulong(77)
            assert not f_c(bad, C.byref(got)) and got.value == 77
        assert not f_c(4096, None)
        print("6 invalid calls preserve output or reject null")
    # Positive x/y axes: quick magnitude of (4Q,Q,0), then component
    # division. With (Q,0,0) forward the raw dot equals its x component.
    x, y = 4 * Q, Q
    q = y // 4
    mag = x + q + q // 2
    dot = x * Q // mag
    assert (mag, dot) == (286720, 59918)
    assert dot > 3 * Q // 4
    expected_rows = ((5, 52429, True), (10, 58983, True),
                     (15, 61167, False), (16, 61440, False),
                     (30, 61440, False), (60, 61440, False),
                     (120, 61440, False), (150, 61440, False))
    for hz, threshold, retains in expected_rows:
        f = Q // hz
        assert reference_threshold(f) == threshold
        assert (dot >= threshold) == retains
        print(f"{hz:3} Hz nominal: F={f:5}, limit={threshold}, "
              f"dot={dot}, retains angularly={retains}")
    # Deliberately hypothetical rendering-coupled schedule: at eight
    # simulation visits beginning at phase zero, inspect all four slot residues.
    for increment, expected in ((1, [2, 2, 2, 2]), (2, [4, 0, 4, 0]),
                                (4, [8, 0, 0, 0])):
        counts = [sum(((increment * i) ^ slot) % 4 == 0 for i in range(8))
                  for slot in range(4)]
        assert counts == expected
        print(f"counter increment {increment}: search opportunities {counts}")
    # At the reached retention boundary one raw unit changes the result.
    # This passes the angular retention comparison but asserts no visibility.
    for f in (436, 4096, 4097, 13107):
        limit = reference_threshold(f)
        assert [d >= limit for d in (limit-1, limit, limit+1)] == [
            False, True, True]


if __name__ == "__main__":
    main()
