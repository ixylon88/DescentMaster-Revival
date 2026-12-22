#!/usr/bin/env python3
"""Read-only, source-conditioned save boundary witness, not a game simulator."""
import argparse
import ctypes as C
from itertools import product
from pathlib import Path
import struct
import subprocess

from verify_d1_player_weapon_relation import source_probe

Q = 65536
RENDER_BLOB = "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7"


def weapon(signature, life, creation, *, flags=0):
    # Only relevant packed fields; not a valid complete DGSS file or object.
    r = bytearray(264)
    struct.pack_into("<i", r, 0, signature)
    r[4], r[10], r[13] = 5, 9, flags
    struct.pack_into("<i", r, 90, life)
    struct.pack_into("<hHiihH", r, 158, 4, 0, 100, creation, -1, 65535)
    return r


def clock_and_slots(lib):
    # One previous movement visit with no intervening reuse or deletion.
    # Supplied no-splash branch: expiration before controller or afterwards.
    t, f = 2*Q, 1024
    expired = weapon(21, f-1, Q)
    post_controller = weapon(22, f+1, Q)
    zero = weapon(23, f, Q)
    hole = weapon(24, f, Q)
    survivor = weapon(25, Q, Q)
    for r, controller_loss in ((expired, 0), (post_controller, 2), (zero, 0)):
        life = struct.unpack_from("<i", r, 90)[0] - f
        if life >= 0:
            life -= controller_loss
        struct.pack_into("<i", r, 90, life)
        if life < 0:
            r[13] |= 2
    # Deleted internal slot: type and signature changed, other bytes stale.
    hole[4] = 255
    struct.pack_into("<i", hole, 0, -1)
    player = bytearray(264)
    player[4] = 4
    struct.pack_into("<i", player, 0, 100)
    # Same-input secondary creation happens before save; primary firing later.
    launched = weapon(26, Q, t)
    slots = [player, expired, post_controller, zero, hole, survivor, launched]
    block = struct.pack("<i", len(slots)) + b"".join(slots)
    assert len(block) == 4 + 7*264 == 1852
    for i, typ, flags, life, creation in (
            (1, 5, 2, -1, Q), (2, 5, 2, -1, Q),
            (3, 5, 0, 0, Q), (4, 255, 0, f, Q),
            (5, 5, 0, Q, Q), (6, 5, 0, Q, t)):
        r = block[4+i*264:4+(i+1)*264]
        assert (r[4], r[13], struct.unpack_from("<i", r, 90)[0],
                struct.unpack_from("<i", r, 166)[0]) == (typ, flags, life, creation)
    print("save: 7 slots, 1852-byte count+table; two pending life=-1, one zero-life unflagged,")
    print("      one internal hole, survivor, new secondary creation=GameTime")
    # Next ordinary sweep, non-player only; higher slots remain occupied.
    for r in slots[1:]:
        if r[4] != 255 and r[13] & 2:
            r[4] = 255
            struct.pack_into("<i", r, 0, -1)
    assert [r[4] for r in slots] == [4, 255, 255, 5, 255, 5, 5]
    assert slots[1][13] == 2  # stale bit is not a live-object condition
    assert t + f - struct.unpack_from("<i", launched, 166)[0] == f
    print("next sweep: types 4,255,255,5,255,5,5; first movement age of new secondary=1024")
    if lib:
        ident = lib.dms_d1_parent_identity
        ident.argtypes = [C.c_void_p, C.c_uint, C.c_void_p]
        ident.restype = C.c_int
        # Independently supplied parent reference to a pending, then free slot.
        source = weapon(27, Q, Q)
        struct.pack_into("<Hi", source, 160, 1, 21)
        pending = block[4+264:4+2*264]
        assert ident(bytes(source), 7, pending) == 4  # DMS_D1_ID_PENDING
        assert ident(bytes(source), 7, bytes(slots[1])) == 3  # DMS_D1_ID_FREE
        print("2 C89 identity comparisons: PENDING, FREE")


def cadence(lib):
    if lib:
        phase = lib.dms_d1_tracking_phase
        phase.argtypes = [C.c_void_p, C.c_uint, C.c_uint, C.c_int,
                          C.c_ulong, C.c_ulong, C.c_int, C.c_int]
        phase.restype = C.c_int
    comparisons = 0
    shifts = 0
    for n, index, sig in product(range(4), repeat=3):
        # n is the low phase immediately before the thumbnail.
        # Independently gate slow deletion and lost-target search, not a
        # claim both execute: slow deletion returns before tracking.
        before = (n == sig, n == index)
        after = ((n+1)%4 == sig, (n+1)%4 == index)
        assert before != after or before == (False, False)
        shifts += int(before != after)
        for thumbnail in (0, 1):
            frame = 100 + n + thumbnail
            slow = ((frame ^ sig) & 3) == 0
            search = ((frame ^ index) & 3) == 0
            assert (slow, search) == (before if not thumbnail else after)
            # Supplied old, alive, positive-speed weapon, no target. With
            # slow guard bypassed (speed >= threshold), cadence is observed.
            if lib:
                r = weapon(100+sig, Q, Q)
                assert phase(bytes(r), 4+index, 9, 1, 2*Q, frame, 0, 1) == (
                    7 if search else 6)
                comparisons += 1
    assert shifts == 48
    print("128 independent phase pairs; 48/64 triples change at least one potential gate")
    print("example n=3, slot residue=0, signature residue=3: (delete,search) -> (skip,search eligible)")
    print("          without thumbnail=(true,false), with thumbnail=(false,true)")
    print(f"{comparisons} C89 tracking comparisons (slow guard supplied bypassed)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="pinned DOS source checkout")
    parser.add_argument("--library", type=Path, help="fresh C89 object shared library")
    args = parser.parse_args()
    if args.source:
        source_probe(args.source)
        for cmd in (["rev-parse", "HEAD:MAIN/RENDER.C"], ["hash-object", "MAIN/RENDER.C"]):
            assert subprocess.check_output(["git", "-C", str(args.source), *cmd],
                                           text=True).strip() == RENDER_BLOB
        print("14th source blob and working file match (RENDER.C)")
    lib = C.CDLL(str(args.library.resolve())) if args.library else None
    clock_and_slots(lib)
    cadence(lib)
    print("PASS: synthetic observation-boundary witness; no full DGSS or original game execution")


if __name__ == "__main__":
    main()
