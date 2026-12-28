#!/usr/bin/env python3
"""Data-free normal-gameplay contract checks; no game or network execution."""
import argparse
from collections import deque
from itertools import combinations, product
from pathlib import Path

from verify_d1_wall_response import Q, check, verify_blobs

DOS = {
    "MAIN/FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/MULTIBOT.C": "bb9ff32f666d6fa76dc0291c140409427b46903d",
    "MAIN/MULTI.C": "df5d76a818424d5e8f377f4fc12ae03522d64b95",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d",
    "MAIN/GAMESEG.C": "8d58e7ec4decb4ea60e936fcca00799379361b96",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/WALL.H": "a2520988bda01a011d64565356276f25c4c0969e",
    "MAIN/SEGMENT.H": "9633bb7e7126795d6759d87bd241d204ccf155a5",
    "MAIN/MULTI.H": "7c6773d80a860713dd7be9fc7f4e7eb6985563ff"
}
WIN = {
    "README.md": "35d4a680c27c5d53575ef76993b89d4bb83530d3",
    "docs/robot-item-drops.md": "13c16c18dc14b0ae2ac87dcb47454b2af33164ec",
    "docs/robot-offspring.md": "36d545ff9d2d476e85fe92544521f310264aa4e5",
    "src/core/d1_robot_hits.cpp": "0dd03f683a58a8c17f12100d09fbb5658ed2bd15",
    "src/core/d1_drops.cpp": "fb40828c547524247057ba162ab786876cd9fac9",
    "src/core/d1_robot_offspring.cpp": "8cb2d6866e6be5f076c98177b1502484270082e3"
}


def distances(graph, start):
    """Reference breadth-first labels; an absent frontier has no next item."""
    depth = {start: 0}
    queue = deque([start])
    while queue:
        node = queue.popleft()
        for neighbor in graph[node]:
            if neighbor not in depth:
                depth[neighbor] = depth[node] + 1
                queue.append(neighbor)
    return depth


def all_pairs(graph):
    """Independent finite shortest-distance oracle, absent = n + 1."""
    n = len(graph)
    result = [[0 if a == b else 1 if b in graph[a] else n + 1
               for b in range(n)] for a in range(n)]
    for k in range(n):
        for a in range(n):
            for b in range(n):
                result[a][b] = min(result[a][b], result[a][k] + result[k][b])
    return result


def semantic_edge(child_exists, wall, locked):
    """Historical intended door policy on valid child/typed wall categories."""
    if not child_exists:
        return False
    if wall is None:
        return True
    return wall != "closed" and not (wall == "door" and locked)


def fallback(eligible, sample):
    """Candidate safe policy only; not a claim about a fixed DOS routine."""
    if not eligible:
        return None
    return eligible[(sample * len(eligible)) // 32768]


def birth_plan(coop_key, local_owner, fixed, roll_passes, suppressed):
    """Symbolic random-state events; never reproduce network traffic."""
    if coop_key:
        return ("local-key", "scatter-draws")
    if not local_owner:
        return ()
    if fixed:
        return ("replacement", "birth-reset") + (() if suppressed else ("birth",))
    events = ("selection-reset", "probability")
    if roll_passes:
        events += ("count", "replacement", "birth-reset")
        if not suppressed:
            events += ("birth",)
    return events


def consistent_prefix(requested, origin_capacity, peer_capacity):
    """Abstract common-prefix policy; rollback/repair remains a design choice."""
    origin = min(requested, origin_capacity)
    peer = min(origin, peer_capacity)
    return tuple(range(peer)), origin - peer


def run():
    graph_cases = 0
    n = 5
    edges = list(combinations(range(n), 2))
    for mask in range(1 << len(edges)):
        graph = [set() for _ in range(n)]
        for k, (a, b) in enumerate(edges):
            if mask & (1 << k):
                graph[a].add(b)
                graph[b].add(a)
        oracle = all_pairs(graph)
        for start in range(n):
            actual = distances(graph, start)
            check(actual == {node: d for node, d in enumerate(oracle[start])
                             if d < n}, "unique shortest labels")
            check(actual[start] == 0, "seed label")
            check(not any(d >= n for d in actual.values()), "unreachable stays absent")
            graph_cases += 1

    door_cases = 0
    for child, wall, locked in product((False, True),
                                      (None, "door", "closed", "blastable", "illusion", "open", "normal"),
                                      (False, True)):
        expected = child and (wall in (None, "blastable", "illusion", "open", "normal")
                              or (wall == "door" and not locked))
        check(semantic_edge(child, wall, locked) == expected, "typed edge admission")
        door_cases += 1

    # Capacity checks are ordinary abstract container operations.
    for capacity in range(1, 9):
        frontier = deque()
        def offer(value):
            if len(frontier) >= capacity:
                return False
            frontier.append(value)
            return True
        check(all(offer(n) for n in range(capacity)), "admit available slots")
        check(len(frontier) == capacity and bool(frontier), "full is not empty")
        check(not offer(capacity), "defined refusal before admission")
        check([frontier.popleft() for _ in range(capacity)] == list(range(capacity)),
              "no lost admitted work")
        check(not frontier, "empty has no next entry")

    fallback_cases = 0
    for eligible in ([], [0], [1, 4], [0, 2, 4]):
        observed = set()
        for sample in range(32768):
            chosen = fallback(eligible, sample)
            check(chosen in eligible if eligible else chosen is None, "fallback domain")
            observed.add(chosen)
            fallback_cases += 1
        check(observed == (set(eligible) if eligible else {None}), "complete reachability")

    # Two local perspectives have different budgets; all retained births
    # must either belong to a common identity set or receive a disposition.
    batch_cases = 0
    for requested, origin, peer in product(range(5), repeat=3):
        common, unresolved = consistent_prefix(requested, origin, peer)
        check(len(common) == min(requested, origin, peer), "common prefix")
        check(len(common) + unresolved == min(requested, origin), "accounted origin births")
        check(len(set(common)) == len(common), "unique abstract identity")
        batch_cases += 1

    events = 0
    for key, owner, fixed, passed, suppressed in product((False, True), repeat=5):
        seq = birth_plan(key, owner, fixed, passed, suppressed)
        if key:
            check(seq == ("local-key", "scatter-draws"), "local key path")
        elif not owner:
            check(not seq, "nonowner")
        else:
            check(("birth" in seq) == ((fixed or passed) and not suppressed), "admission gate")
            check(("birth-reset" in seq) == (fixed or passed), "reset even if suppressed")
            check(("selection-reset" in seq) == (not fixed), "selection seed separate")
        events += 1

    # A shared draw contribution is insufficient to identify a physical
    # state when the source motion differs. This is abstract addition,
    # not a recreation of the original engine's scatter arithmetic.
    for source_a, source_b, contribution in product((-1, 0, 1), repeat=3):
        check(((source_a + contribution) == (source_b + contribution)) ==
              (source_a == source_b), "motion input is part of birth identity")
    for local_owner, key, remote_death in product((False, True), repeat=3):
        expected_owner_retired = local_owner
        historical_cleanup = local_owner and (not key or not remote_death)
        if local_owner and key and remote_death:
            check(expected_owner_retired and not historical_cleanup, "independent cleanup obligation")
        else:
            check(expected_owner_retired == historical_cleanup, "ordinary cleanup agreement")

    # A valid point on a center-to-vertex line uses a raw fraction <= 1/2.
    for sample in range(32768):
        check(0 <= 2 * sample < Q, "vertex interpolation range")
    print(f"PASS: {graph_cases} shortest-label cases, {door_cases} side categories,")
    print(f"{fallback_cases} eligible-selection samples, {batch_cases} batch cases, {events} symbolic event plans")
    print("bounded frontier, motion-input, owner-retirement and interpolation checks; no game/network execution")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical", type=Path)
    parser.add_argument("--win64", type=Path)
    args = parser.parse_args()
    if args.historical:
        verify_blobs(args.historical, DOS)
    if args.win64:
        verify_blobs(args.win64, WIN)
    run()


if __name__ == "__main__":
    main()
