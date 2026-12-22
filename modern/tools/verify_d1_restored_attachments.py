#!/usr/bin/env python3
"""Read-only synthetic attachment and debris-bookkeeping witnesses.

Neither a complete save parser nor a simulation of rendering, physics,
allocation, or original gameplay. Existing C89 attachment checks are optional.
"""
import argparse
from collections import Counter
import ctypes as C
from itertools import permutations, product
from pathlib import Path
import struct
import subprocess

from verify_d1_player_weapon_relation import REV
from verify_d1_restored_object_order import excerpt, i16, rebuild, set_link_fields

BLOBS = {
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "MAIN/FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/VCLIP.C": "745a6a8e598ff47c359384b3a690ea209380f383",
    "MAIN/MENU.C": "5c2ebafe2c577f505324e5400514c130441f1e21",
    "MAIN/CONFIG.C": "63dae315f34a849d44fb6688bd3d945e8ebc57e6",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
}
Q = 65536
LIMIT = 350
NONE = -1
PENDING, ATTACHED = 2, 16
FIREBALL, DEBRIS, FREE = 1, 8, 255


def probe(path):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(path), *args]).decode().strip()
    assert git("rev-parse", "HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse", f"HEAD:{name}") == blob
        assert git("hash-object", name) == blob
    print(f"{len(BLOBS)} pinned source blobs and working files match")


class Link(C.Structure):
    _fields_ = [(name, C.c_ushort) for name in ("head", "parent", "prev", "next")]


class Refs(C.Structure):
    _fields_ = [("links", Link * LIMIT)]


def checker(path):
    if path is None:
        return None
    lib = C.CDLL(str(path.resolve()))
    lib.dms_d1_object_record.argtypes = [C.POINTER(Refs), C.c_uint, C.c_uint,
                                        C.POINTER(C.c_ubyte)]
    lib.dms_d1_object_record.restype = C.c_int
    lib.dms_d1_object_links.argtypes = [C.POINTER(Refs), C.c_uint]
    lib.dms_d1_object_links.restype = C.c_int

    def valid(records):
        refs = Refs()
        before = tuple(map(bytes, records))
        ok = all(lib.dms_d1_object_record(C.byref(refs), len(records), i,
                  (C.c_ubyte * 264).from_buffer(r)) for i, r in enumerate(records))
        ok = ok and bool(lib.dms_d1_object_links(C.byref(refs), len(records)))
        assert before == tuple(map(bytes, records))
        return ok
    return valid


def put(r, offset, value):
    struct.pack_into("<h", r, offset, value)


def children(records, parent):
    order = []
    node = i16(records[parent], 16)
    while node != NONE:
        assert 0 <= node < len(records) and node not in order
        r = records[node]
        assert r[4] == FIREBALL and r[10] == 2 and r[13] & ATTACHED
        assert i16(r, 168) == parent
        assert i16(r, 170) == (order[-1] if order else NONE)
        order.append(node)
        node = i16(r, 172)
    return order


def assign(records, parent, order):
    """Declarative expected chain, not a copy of the engine unlink routine."""
    put(records[parent], 16, order[0] if order else NONE)
    for i, node in enumerate(order):
        r = records[node]
        r[13] |= ATTACHED
        struct.pack_into("<hhh", r, 168, parent,
                         order[i-1] if i else NONE,
                         order[i+1] if i+1 < len(order) else NONE)


def detach(records, parent, removed):
    # For well-formed lists, normal detach leaves a stale parent index.
    order = children(records, parent)
    for node in removed:
        assert node in order
        r = records[node]
        r[13] &= ~ATTACHED
        struct.pack_into("<hh", r, 170, NONE, NONE)
    assign(records, parent, [node for node in order if node not in removed])


def fixture(order, pending):
    records = [excerpt(i+1, FREE, -1) for i in range(10)]
    records[0] = excerpt(1, 4, 0)
    records[2] = excerpt(3, 2, 0, (5*Q, 0, 0))
    for node, seg in zip((3, 5, 7), (0, 1, 0)):
        records[node] = excerpt(node+1, FIREBALL, seg,
                                (5*Q, (node-5)*Q//4, 0),
                                PENDING if node in pending else 0)
        r = records[node]
        r[10], r[11], r[12] = 2, 0, 2  # CT_EXPLOSION, MT_NONE, RT_FIREBALL
        struct.pack_into("<ii", r, 158, -1, -1)
        struct.pack_into("<hhhh", r, 166, -1, -1, -1, -1)
        struct.pack_into("<i", r, 90, 0 if node in pending else Q//4)
    for node in (4, 6, 9):
        records[node] = excerpt(node+1, DEBRIS, 0, flags=PENDING if node == 4 else 0)
        records[node][10:13] = bytes((12, 1, 1))
        struct.pack_into("<i", records[node], 90, 0 if node == 4 else Q)
    assign(records, 2, order)
    set_link_fields(records, {0: [2, 9, 3, 4, 7, 6, 0], 1: [5]})
    return records


def render_candidates(records, parent, order):
    # The segment-list collector skips OF_ATTACHED; a reached normal
    # parent render calls render_object on its attachment chain directly.
    # This is not a full visibility/sorting/pixel simulation.
    roots = [node for node in order if not records[node][13] & ATTACHED]
    assert parent in roots
    return roots, [parent] + children(records, parent)


def attachment_witness(valid):
    stats = Counter()

    def check(records, expected=True):
        if valid is not None:
            assert valid(records) == expected
            stats["c89"] += 1

    for order, mask in product(permutations((3, 5, 7)), range(8)):
        pending = {node for i, node in enumerate((3, 5, 7)) if mask & (1 << i)}
        records = fixture(order, pending)
        raw = struct.pack("<i", len(records))+b"".join(records)
        assert len(raw) == 2644
        check(records)
        loaded, groups = rebuild(records)
        assert children(loaded, 2) == list(order)
        for old, new in zip(records, loaded):
            # Only segment link fields are modeled by rebuild; actual
            # loader additionally sets unrelated alt_textures to -1.
            assert old[16:] == new[16:] and old[10:14] == new[10:14]
        check(loaded)
        roots0, calls = render_candidates(loaded, 2, groups[0])
        assert calls == [2] + list(order) and not ({3, 7} & set(roots0))
        assert not [node for node in groups[1] if not loaded[node][13] & ATTACHED]
        # Independent removal of prefix/middle/tail or all subsets.
        for deletion in range(8):
            removed = {node for i, node in enumerate((3, 5, 7)) if deletion & (1 << i)}
            post = [bytearray(r) for r in loaded]
            detach(post, 2, removed)
            assert children(post, 2) == [node for node in order if node not in removed]
            for node in removed:
                assert i16(post[node], 168) == 2  # inactive stale parent
                assert not post[node][13] & ATTACHED
                assert i16(post[node], 170) == i16(post[node], 172) == -1
                assert post[node][18:30] == loaded[node][18:30]
                assert post[node][90:94] == loaded[node][90:94]
                # Whole stale union parent field is inactive, even if
                # now out of bounds; list safety must not trust it.
                put(post[node], 168, 32767)
            check(post)
            stats["detach"] += 1
        # Parent removal detaches all children but doesn't delete them.
        post = [bytearray(r) for r in loaded]
        detach(post, 2, set(order))
        post[2][4] = FREE
        assert all(post[node][4] == FIREBALL for node in order)
        check(post)
        stats["parent deletion"] += 1
        assert raw == struct.pack("<i", len(records))+b"".join(records)
        stats["restore"] += 1

    # Six intentional defects of otherwise well-formed active chains.
    for slot, offset, value in ((2, 16, 8), (3, 168, 0), (5, 170, -1),
                                (7, 172, 3), (2, 16, -1), (3, 172, 3)):
        bad = fixture((3, 5, 7), set())
        put(bad[slot], offset, value)
        check(bad, False)
        stats["negative"] += 1

    w = fixture((5, 3, 7), {7})
    loaded, groups = rebuild(w)
    assert groups == {0: [9, 7, 6, 4, 3, 2, 0], 1: [5]}
    assert children(loaded, 2) == [5, 3, 7]
    assert sum(r[4] == DEBRIS for r in loaded) == 3
    assert sum(r[4] == DEBRIS and bool(r[13] & PENDING) for r in loaded) == 1
    print("2644-byte partial table: attachment order 5,3,7 retained; segment lists rebuilt")
    print("parent render-call order retains attachment across segment IDs; pending child remains linked")
    print(f"{stats['restore']} restore cases; {stats['detach']} detach subsets; "
          f"{stats['parent deletion']} parent deletions; {stats['negative']} malformed active chains")
    print(f"{stats['c89']} C89 checks (0 in Python-only mode)")


def debris_witness():
    # N counts all occupied type-8 slots, including pending and inert.
    # The supplied capacity excludes non-debris occupants.
    # No creation failure other than quota/capacity is modeled here.
    cases = transitions = 0
    for limit, capacity in product((2, 4, 7, 10, 15), (3, 7, 15, 30, 349)):
        for saved in range(capacity+1):
            # Saturation at every possible subsequent N. For each
            # state, check success/failure of each elementary action.
            # C=N-saved since C starts at zero while N starts at saved.
            for live in range(min(capacity, saved+limit)+1):
                counter = live-saved
                quota = counter < limit
                assert quota == (live < limit+saved)
                if quota and live < capacity:
                    assert (live+1)-(counter+1) == saved
                    transitions += 1
                if live:
                    assert (live-1)-(counter-1) == saved
                    transitions += 1
                assert counter >= -saved and live <= capacity
                if live == min(capacity, saved+limit):
                    assert not (quota and live < capacity)
                cases += 1
    # Follow concrete reachable operations through two distinct histories
    # for the same initial occupancy and supplied successful allocations.
    normal, restored = (3, 3), (3, 0)
    def remove(state):
        n, c = state
        assert n > 0
        return n-1, c-1

    def fill(state, limit):
        n, c = state
        made = 0
        while c < limit and n < 349:
            n, c = n+1, c+1
            made += 1
        return (n, c), made

    normal, restored = remove(normal), remove(restored)
    assert normal == (2, 2) and restored == (2, -1)
    normal, a = fill(normal, 4)
    restored, b = fill(restored, 4)
    assert (normal, restored, a, b) == ((4, 4), (7, 4), 2, 5)
    while restored[0]:
        restored = remove(restored)
    assert restored == (0, -3)
    restored, b = fill(restored, 4)
    assert restored == (7, 4) and b == 7
    print(f"{cases} bounded quota states; {transitions} successful elementary transitions")
    print("limit 4, saved 3 incl. 1 pending: after removal N=2/C=-1; "
          "5 creates -> N=7/C=4 (normal path admits 2 -> N=4/C=4)")
    print("after all debris deleted N=0/C=-3; quota still admits 7 new pieces")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, help="separate original pinned source checkout")
    parser.add_argument("--library", type=Path, help="compiled existing C89 object helper")
    args = parser.parse_args()
    if args.source:
        probe(args.source)
    attachment_witness(checker(args.library))
    debris_witness()
    print("PASS: synthetic restored-attachment and quota witnesses; no game run")


if __name__ == "__main__":
    main()
