#!/usr/bin/env python3
"""Data-free lifecycle witnesses; no original game simulation."""
import argparse
from itertools import product
from pathlib import Path

from verify_d1_wall_response import Q, check, verify_blobs

DOS = {
    "MAIN/FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/RENDER.C": "83d8e3e4c33ca012fd803dc96d1255f62f14b2a7",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/MULTIBOT.C": "bb9ff32f666d6fa76dc0291c140409427b46903d",
    "MAIN/BM.C": "07f0c5dc309cbe5afad84d82c0836b707683d99e",
    "MAIN/ROBOT.H": "348df42c7122178906a5cd9ca2f56ad3f080a4d8"
}
WIN = {
    "src/core/d1_robot_hits.cpp": "39046c4ad5e5929e38bb84aeea78fb0d31c0aefd",
    "src/core/d1_robot_offspring.cpp": "8cb2d6866e6be5f076c98177b1502484270082e3",
    "src/core/d1_drops.cpp": "fb40828c547524247057ba162ab786876cd9fac9",
    "src/core/d1_pickups.cpp": "d2c0790701e88feeb84235c0bd940af786e2b081",
    "src/scene/robot_scene.cpp": "1dd9b6ed7fd52a2f4949e38e5e5fc274fe7a592d",
    "src/core/d1_laser.h": "e06fb8175ff2e7bf3e3e6183107ccb91c53f98f3",
    "docs/robot-item-drops.md": "13c16c18dc14b0ae2ac87dcb47454b2af33164ec",
    "docs/robot-offspring.md": "36d545ff9d2d476e85fe92544521f310264aa4e5",
    "tests/debris_tests.cpp": "4ae8bbbea0275b15b2bf84f756a99cc1e3c903de",
    "tests/robot_offspring_tests.cpp": "f59d141cb37bdeb5a5f3ba45364c870b189d91a1",
    "tools/reference/dos_debris_trace.c": "79816018011e4f2a669de8867c77e302b6e2a3c3",
    "tools/reference/dos_offspring_trace.c": "5e4d4434cd2025026e43a42f8c6b7dcf9eb5979f"
}

def threshold(life, limit, dt):
    """First update at or below limit, counting updates (not game frames)."""
    return max(1, (life - limit + dt - 1) // dt)


def phase_trace(delay_admitted, secondary_admitted, contents_admitted, fragment_admitted):
    """Event ordering only: independent allocation decisions, no allocator."""
    if not delay_admitted:
        return ["retire"]
    events = ["inert", "delay", "attempt_secondary", "attempt_contents"]
    if contents_admitted:
        events.append("contents")
    events.append("attempt_fragment")
    if fragment_admitted:
        events.append("fragment")
    events.append("parent_mask")
    if secondary_admitted:
        events.append("half_clip")
    events.append("retire")
    return events


def reclaim(candidates, deficit, historical):
    marked = set()
    for kind in ("debris", "effect", "flare", "weapon"):
        i = 0
        while deficit and i < (deficit if historical else len(candidates)):
            if candidates[i] == kind:
                marked.add(i)
                deficit -= 1
            i += 1
    return marked


def walk(graph, items, start, depth, historical):
    """Stop before a negative indexing attempt; never perform it."""
    if not depth:
        return False
    if start < 0:
        return "invalid-segment"
    if start in items:
        return True
    for target in graph[start]:
        follow = target != -1 if historical else target >= 0
        if follow:
            result = walk(graph, items, target, depth - 1, historical)
            if result:
                return result
    return False


def unlink(chain, child):
    """Independent expected valid chain, no parent-transform semantics."""
    return [slot for slot in chain if slot != child]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path)
    parser.add_argument("--win64", type=Path)
    args = parser.parse_args()
    if args.historical:
        verify_blobs(args.historical, DOS)
    if args.win64:
        verify_blobs(args.win64, WIN)

    timing = 0
    for life, dt in product((1, Q // 4, Q, Q + 1), (1, 17, 1092, Q // 4, Q)):
        for limit in (0, life // 2):
            steps = threshold(life, limit, dt)
            check(life - steps * dt <= limit, "threshold reached")
            check(steps == 1 or life - (steps - 1) * dt > limit, "first crossing")
            timing += 1
    for flags in product((False, True), repeat=4):
        trace = phase_trace(*flags)
        if not flags[0]:
            check(trace == ["retire"], "placeholder failure skips secondary")
        else:
            check(trace.index("attempt_secondary") < trace.index("attempt_contents")
                  < trace.index("attempt_fragment") < trace.index("retire"), "ordering")
            check(("half_clip" in trace) == flags[1], "secondary determines retire threshold")
            check(("contents" in trace) == flags[2], "contents admission")
            check(("fragment" in trace) == flags[3], "fragment admission")
            check("parent_mask" in trace, "mask even on failed fragment")

    check(reclaim(["debris", "debris"], 2, True) == {0}, "OBJ-01 shrinking prefix")
    check(reclaim(["debris", "debris"], 2, False) == {0, 1}, "full scan")
    check(reclaim(["protected", "debris"], 1, True) == set(), "late candidate missed")
    check(reclaim(["protected", "debris"], 1, False) == {1}, "protected retained")
    cases = 0
    for candidates in product(("debris", "effect", "flare", "weapon", "protected"), repeat=4):
        for deficit in range(5):
            fixed = reclaim(candidates, deficit, False)
            eligible = [i for i, c in enumerate(candidates) if c != "protected"]
            ordered = sorted(eligible, key=lambda i: ("debris", "effect", "flare", "weapon").index(candidates[i]))
            check(fixed == set(ordered[:deficit]), "priority and exact feasible deficit")
            cases += 1

    for restored in range(1, 16):
        # C is reset to zero, N remains restored. Every later birth/deletion
        # changes both by the same amount, until another reset.
        for deleted in range(restored + 1):
            c, n = -deleted, restored - deleted
            check(n - c == restored, "OBJ-02 constant offset")
            check(n + (15 - c) == 15 + restored, "quota offset")
    check(walk([[-2, 1], []], set(), 0, 3, True) == "invalid-segment", "DROP-03")
    check(walk([[-2, 1], []], {1}, 0, 3, False) is True, "exit skipped, real link followed")
    check(walk([[-2, 1], []], {1}, 0, 1, False) is False, "depth one only current")
    check(walk([[1], [2], [3], []], {2}, 0, 3, False) is True, "two links")
    check(walk([[1], [2], [3], []], {3}, 0, 3, False) is False, "three links excluded")

    # Exact first-draw distribution. The second draw is independent.
    buckets = [0] * 16
    for draw in range(32768):
        buckets[(draw * 16) >> 15] += 1
    check(buckets == [2048] * 16, "16 probability buckets")
    for maximum in range(1, 128):
        counts = [(draw * maximum >> 15) + 1 for draw in (0, 32767)]
        check(counts == [1, maximum], "positive random count endpoints")
    check(sum(draw > 16384 for draw in range(32768)) == 16383, "replacement strict threshold")
    # Abstract unequal model radii; no original resource values implied.
    radii = [10, 20]
    fixed_type = 0
    check([(radii[fixed_type], radii[child_type]) for child_type in range(2)]
          == [(10, 10), (10, 20)], "DROP-01 conditional mismatch")
    for child, expected in ((5, [3, 7]), (3, [5, 7]), (7, [5, 3])):
        check(unlink([5, 3, 7], child) == expected, "head/middle/tail order")
    previous_link, expected_link = 3, 5
    check(previous_link != expected_link and bool(expected_link),
          "ATT-01 assignment result succeeds despite mismatched link")
    # The absent assignment is represented as None, not read from C memory.
    for count, admissions, expected in ((0, [], None), (2, [9, 10], 10), (2, [9, -1], -1)):
        last = None
        for index in admissions[:count]:
            last = index
            if index < 0:
                break
        check(last == expected, "DROP-02 absent outcome vs successful or failed admission")
    # The sound ID is valid in a robot table only when the target's ID
    # actually belongs to the robot domain, independently of numeric range.
    for domain, index, allowed in (("robot", 1, True), ("clutter", 1, False), ("clutter", 99, False)):
        check((domain == "robot" and 0 <= index < 3) == allowed, "EXP-07 typed sound lookup")
    print(f"PASS: {timing} timing crossings, 16 allocation combinations, {cases} reclamation cases,")
    print("restore quota, exit sentinel, 32768 RNG buckets, radius and attachment witnesses")

if __name__ == "__main__":
    main()
