#!/usr/bin/env python3
"""Read-only bounded D1 awareness witnesses; no original game simulation."""
import argparse
from collections import deque
import ctypes as C
from itertools import combinations, product
from pathlib import Path
import struct
import subprocess

from verify_d1_player_weapon_relation import REV

Q = 65536
BLOBS = {
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AI.H": "30a83719971fb9d778b126e0336b6e14640c4825",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAMESEQ.C": "5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f",
    "MAIN/LASER.H": "a45d375468243db7f18c52c2623d6f363fea4e14",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
}


def probe(path):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(path), *args]).decode().strip()
    assert git("rev-parse", "HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse", f"HEAD:{name}") == blob
        assert git("hash-object", name) == blob
    # Search all tracked source files, case-independent extensions included.
    # No external reset/serialization of these globals in this revision.
    refs = git("grep", "-l", "-E",
               r"Num_awareness_events|Awareness_events|New_awareness", "HEAD", "--", "MAIN")
    assert refs == "HEAD:MAIN/AI.C", refs
    print(f"{len(BLOBS)} pinned source blobs and working files match; "
          "all MAIN event-queue references in AI.C")


def graph(n, edges):
    g = [[] for _ in range(n)]
    for a, b in edges:
        g[a].append(b)
        g[b].append(a)
    assert all(len(sides) <= 6 for sides in g)
    return g


def propagate(g, events):
    # Recursion expressed independently on compact synthetic side lists.
    field = [0]*len(g)
    visits = 0

    def walk(s, t, remaining):
        nonlocal visits
        visits += 1
        field[s] = max(field[s], t)
        if remaining:
            for child in g[s]:
                if child >= 0:
                    walk(child, min(t, 3), remaining-1)

    for s, t in events:
        walk(s, t, 4)
    return field, visits


def by_distance(g, events):
    # Independent shortest-hop oracle; not an original-engine algorithm.
    field = [0]*len(g)
    for s, t in events:
        dist = {s: 0}
        queue = deque([s])
        while queue:
            u = queue.popleft()
            if dist[u] == 4:
                continue
            for v in g[u]:
                if v >= 0 and v not in dist:
                    dist[v] = dist[u]+1
                    queue.append(v)
        for u, d in dist.items():
            field[u] = max(field[u], t if d == 0 else min(t, 3))
    return field


def graph_witness():
    cases = pairs = 0
    edges = list(combinations(range(5), 2))
    events = list(product(range(5), range(1, 5)))
    for mask in range(1 << len(edges)):
        g = graph(5, [edge for i, edge in enumerate(edges) if mask & (1 << i)])
        for event in events:
            assert propagate(g, [event])[0] == by_distance(g, [event])
            cases += 1
        # All event pairs on every graph, including duplicates.
        for a, b in product(events, repeat=2):
            expected = by_distance(g, [a, b])
            assert propagate(g, [a, b])[0] == expected
            assert propagate(g, [b, a])[0] == expected
            pairs += 1
    chain = graph(6, [(i, i+1) for i in range(5)])
    # Explicit solid/exterior sentinel slots are not traversed.
    chain[0] += [-1, -2]
    for t in range(1, 5):
        assert propagate(chain, [(0, t)])[0] == [t]+[min(t, 3)]*4+[0]
    # Closed door label does not remove a child; topology is identical.
    assert propagate(chain, [(0, 4)])[0] == [4, 3, 3, 3, 3, 0]
    # Dense reciprocal six-way links: every branch including backtracking.
    dense = graph(7, list(combinations(range(7), 2)))
    values, visits = propagate(dense, [(0, 4)])
    assert values == [4]+[3]*6 and visits == sum(6**i for i in range(5))
    assert propagate(dense, [(0, 4)]*64)[1] == 64*visits == 99520
    print(f"{cases} single-event graph cases; {pairs} ordered event pairs "
          "(both orders checked); 4-hop cutoff; 99,520 worst-degree visits/64 events")


def agitation(r, t):
    return ((r*(t+4)) >> 15) > 4


def add_event(queue, event, obj_id, r_gate, r_agitate, overall):
    """Normal-continuation model; full-queue Assert is not simulated.
    Return accepted, cloak refresh, whether gate/agitation draws occurred, A.
    """
    s, t = event
    cloak = t in (2, 3, 4)
    gate = len(queue) < 64 and t in (2, 4) and obj_id == 11
    if gate and r_gate > 3276:
        return False, cloak, True, False, overall
    if len(queue) < 64:
        queue.append(event)
    return True, cloak, gate, True, min(100, overall+agitation(r_agitate, t))


def rng_witness():
    for t, expected in enumerate((0, 5461, 9362, 12288), 1):
        count = sum(agitation(r, t) for r in range(32768))
        assert count == expected == 32768 - min(32768, (5*Q//2+t+3)//(t+4))
        print(f"type {t}: {count}/32768 agitation increment draws")
    assert sum(r <= 3276 for r in range(32768)) == 3277
    # Exact queue, gate and cap boundaries, including false acceptance on overflow.
    cases = 0
    for n, t, obj_id, gate, rnd, a in product(
            (0, 63, 64), range(1, 5), (0, 11),
            (0, 3276, 3277, 32767), (0, 20479, 20480, 32767), (0, 99, 100)):
        queue = [(0, 1)]*n
        accepted, cloak, gd, ad, new_a = add_event(queue, (1, t), obj_id, gate, rnd, a)
        filtered = n < 64 and t in (2, 4) and obj_id == 11 and gate > 3276
        assert accepted == ad == (not filtered)
        assert gd == (n < 64 and t in (2, 4) and obj_id == 11)
        assert cloak == (t >= 2)
        assert len(queue) == n + (n < 64 and not filtered)
        assert new_a == (min(100, a+(rnd*(t+4) >= 5*32768)) if ad else a)
        cases += 1
    queue = [(0, 1)]*64
    assert add_event(queue, (1, 4), 11, 32767, 32767, 99) == (True, True, False, True, 100)
    assert len(queue) == 64 and queue[-1] == (0, 1)
    print(f"{cases} gate/queue/agitation cases; 3277/32768 Vulcan gate draws; "
          "full queue can refresh cloak and increase A without appending")


def deliver(local, incoming):
    t, timer = local
    return (incoming, 3*Q) if incoming > t else (t, timer)


def decay(local, dt):
    t, timer = local
    if not t:
        return local
    return (t-1, 2*Q) if timer <= dt else (t, timer-dt)


def timer_witness():
    cases = 0
    for t, timer, incoming, dt in product(range(5),
            (-1, 0, 1, Q-1, Q, Q+1, 2*Q, 3*Q), range(5), (1, Q//4, Q, 4*Q)):
        local = (t, timer)
        promoted = deliver(local, incoming)
        assert promoted == (max(t, incoming), 3*Q if incoming > t else timer)
        got = decay(local, dt)
        expected = local if not t else (
            (t, timer-dt) if timer > dt else (t-1, 2*Q))
        assert got == expected
        cases += 1
    assert deliver((3, 1), 3) == (3, 1)  # equal event cannot refresh
    assert decay(deliver((3, 1), 3), 1) == (2, 2*Q)
    assert deliver((2, 2*Q), 3) == (3, 3*Q)
    assert decay((4, 1), 4*Q) == (3, 2*Q)  # one decrement, overshoot discarded
    # Type 4 reaching the transition-table branch is consumed to level 3.
    transition = lambda local: (3, 3*Q) if local[0] == 4 else local
    assert transition((4, 1)) == (3, 3*Q)
    assert transition((3, 1)) == (3, 1)
    print(f"{cases} local delivery/decay cases; equality, expiry, overshoot, type-4 consumption")


def record_witness(lib_path):
    # Packed AI-block prefix only: two i32 values + one local record.
    # Not a complete DGSS. The same bytes admit distinct volatile histories.
    prefix = struct.pack("<ii", 1, 30)
    local = bytearray(184)
    local[0] = 1
    struct.pack_into("<i", local, 24, Q)
    saved = prefix + local
    g = graph(6, [(i, i+1) for i in range(5)])
    histories = [[], [(0, 4)], [(5, 2)]]
    results = []
    for pending in histories:
        # Restore prefix/local, but not pending (supplied process state).
        a = struct.unpack_from("<i", saved, 4)[0]
        before = (saved[8], struct.unpack_from("<i", saved, 8+24)[0])
        after = deliver(before, propagate(g, pending)[0][0])
        assert a == 30
        results.append(after)
    assert results == [(1, Q), (4, 3*Q), (1, Q)]
    # Same numeric segment in a different graph is interpreted in new topology.
    old, new = graph(3, [(0, 1)]), graph(3, [(0, 2)])
    assert propagate(old, [(0, 4)])[0] == [4, 3, 0]
    assert propagate(new, [(0, 4)])[0] == [4, 0, 3]
    print("identical saved AI prefix: fresh (1,65536), pending type 4 (4,196608); "
          "same segment ID can refer to different neighborhoods")
    if lib_path is None:
        print("C89 local-record checks skipped (no --ai-library)")
        return

    class Refs(C.Structure):
        _fields_ = [("objects", C.c_ubyte*44), ("points", C.c_ubyte*313),
                    ("steps", C.c_ubyte*313)]

    lib = C.CDLL(str(lib_path.resolve()))
    lib.dms_d1_ai_object.argtypes = [C.POINTER(Refs), C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_ai_object.restype = C.c_int
    lib.dms_d1_ai_local.argtypes = [C.POINTER(Refs), C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_ai_local.restype = C.c_int
    refs = Refs()
    obj = (C.c_ubyte*264)()
    obj[4], obj[10], obj[158] = 2, 1, 0x80
    assert lib.dms_d1_ai_object(C.byref(refs), 0, obj)
    count = 0
    for t, timer, active in product((0, 1, 2, 3, 4, 5, 255),
            (-2147483648, -1, 0, 1, Q, 3*Q, 2147483647), (0, 1)):
        local[0] = t
        struct.pack_into("<i", local, 24, timer)
        before = bytes(local)
        rec = (C.c_ubyte*184).from_buffer(local)
        assert bool(lib.dms_d1_ai_local(C.byref(refs), 0 if active else 1, rec)) == (
            not active or t <= 4)
        assert bytes(local) == before
        count += 1
    print(f"{count} existing C89 local-record checks; timer not independently range-checked")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path)
    parser.add_argument("--ai-library", type=Path)
    args = parser.parse_args()
    probe(args.source)
    graph_witness()
    rng_witness()
    timer_witness()
    record_witness(args.ai_library)
    print("PASS: bounded D1 awareness and restore-history witnesses")


if __name__ == "__main__":
    main()
