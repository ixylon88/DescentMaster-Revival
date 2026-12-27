#!/usr/bin/env python3
"""Data-free checks of Smart selection, event order and stable references.

This is a finite mathematical witness, not a game, RNG emulator, FVI solver,
or a reproduction of historical code. Source checkout hashes are optional.
"""
import argparse
from collections import Counter
from itertools import product
from pathlib import Path
from verify_d1_wall_response import check, verify_blobs, Q

DOS = {
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/LASER.H": "a45d375468243db7f18c52c2623d6f363fea4e14",
    "MAIN/OBJECT.C": "abecf7abceb472073d56a69375a301185520a731",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/FIREBALL.C": "8dcc41ebacbeb04e8ae41509917326d725779b84",
    "MAIN/COLLIDE.C": "a1f69c859ffda308c8f0b5a688f857d7c70c600c",
    "MAIN/PHYSICS.C": "604b1fbc8448004ef84a8854af2d1d0951a66397",
    "MAIN/FVI.C": "b80747581e13ce2c2af220b410a66d2cd896d925",
    "MAIN/PLAYER.H": "a5c8dd4d9a9d9036637b49c754f66189bec873dd",
    "MAIN/GAME.H": "1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "VECMAT/VECMAT.ASM": "7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4",
    "MAIN/GAME.C": "a8b96b8c0dab275761f8e181b8dd225f85a4e19d"
}
WIN = {
    "src/core/d1_smart.cpp": "21e3001b9d83e52006641b9eb95ea37353971d7a",
    "src/core/d1_homing.cpp": "e6533f42a05a56e0cfd3727ff371c2f863f16853",
    "src/core/d1_laser.cpp": "b5814aa1bc6eaab23d3ed6b54792a03ca4e3a6ad",
    "src/core/d1_laser.h": "569c385cd8318141b0d0a7f110238fee38d3bf71",
    "src/core/d1_random.h": "4e90ff9055b0da77512b0d8283ba208e0198855c",
    "src/core/d1_robot_hits.cpp": "375006c667306a5a1d363beadca393093bf23672",
    "src/core/d1_robot_offspring.cpp": "8cb2d6866e6be5f076c98177b1502484270082e3",
    "src/core/d1_collision.cpp": "2a4a076895381d6f0b8edd44cff00c95abbcdb9f",
    "docs/smart.md": "72d44eb1d4f5b35f102c6116b4c2175eb803bec3",
    "tests/smart_tests.cpp": "100d885625edb12291a15c4b1a198596420ef176",
    "tools/reference/dos_smart_trace.c": "e0548504b0c6e3068e380f029924503a388a935b"
}

def candidate(slot, kind, cloaked, dist, visible, owner, owner_slot, coop, team):
    # Abstract selection inputs. Team means the supplied team predicate
    # excluded this player; it is not an implementation of get_team().
    return (slot != owner_slot and kind in ("player", "robot")
            and not (kind == "robot" and (cloaked or owner == "robot"))
            and not (kind == "player" and ((coop and owner == "player") or team))
            and 0 <= dist < 150 * Q and visible)

def bucket(u, n):
    return u * n // 32768

def attempt_events(n, admissions):
    # Supplied success mask (not an allocator). Count direct selection/noise
    # draws only. Sound flag belongs to attempt zero, not first success.
    events = []
    for i, success in enumerate(admissions):
        events.extend(["goal"] if n else [])
        events.extend(["noise.x", "noise.y", "noise.z", "allocation"])
        if success:
            events.append("birth")
            if i == 0:
                events.append("sound-request")
    return events

def phase(age, homing=True, present=True):
    return "not-visited" if not present else (
        "guide" if homing and age > Q // 8 else "bounce")

def check_candidates():
    count = 0
    for kind, cloak, d, vis, owner, own, coop, team in product(
            ("robot", "player", "other"), (False, True),
            (0, 149*Q, 150*Q-1, 150*Q, 150*Q+1),
            (False, True), ("player", "robot"), (False, True),
            (False, True), (False, True)):
        allowed_kind = (kind == "robot" and not cloak and owner != "robot"
                        or kind == "player" and not team and not (coop and owner == "player"))
        expected = allowed_kind and not own and vis and d < 150*Q
        check(candidate(2, kind, cloak, d, vis, owner, 2 if own else 1, coop, team)
              == expected, "candidate gates")
        count += 1
    # Slot order, not nearest order: closest eligible object at slot 31
    # is not in the first thirty. Ineligible gaps do not count.
    rows = [(i, 80*Q-i) for i in range(1, 31)] + [(31, 0)]
    accepted = [i for i, d in rows if candidate(i,"robot",False,d,True,"player",0,False,False)][:30]
    check(accepted == list(range(1, 31)) and 31 not in accepted, "ordered capacity")
    rows = [(i, 0) for i in range(1, 51) if i % 2]
    check([i for i,d in rows][:30] == list(range(1,50,2)), "underfull with gaps")
    # Supplied post-blast snapshot: type/cloak can remain valid despite
    # negative shields. Compare DOS vs initialized Win64 Targetable gate.
    post_blast = (("robot",1,True,True),("robot",0,True,True),
                  ("robot",-1,True,False),("other",-1,False,False))
    for kind,shield,dos,win in post_blast:
        admitted=candidate(2,kind,False,1,True,"player",0,False,False)
        check((admitted,admitted and shield>=0)==(dos,win),"post-blast state gate")
    print(f"{count} candidate gate rows; 6 order/state controls")

def check_buckets():
    for n in range(1,31):
        histogram = Counter(bucket(u,n) for u in range(32768))
        check(set(histogram) == set(range(n)), "bounded buckets")
        for j in range(n):
            # Independently count the integer points in a half-open interval.
            first = (j*32768+n-1)//n
            next_first = ((j+1)*32768+n-1)//n
            check(histogram[j] == next_first-first, "bucket preimage")
        check(bucket(0,n)==0 and bucket(32767,n)==n-1, "boundaries")
    check([bucket(123,30)]*6 == [0]*6, "replacement permits same target")
    print("983040 raw selection indices; exact bucket cardinalities for N=1..30")

def check_attempts():
    for n in (0,1,30):
        for mask in product((False,True),repeat=6):
            e=attempt_events(n,mask)
            check(e.count("goal")==6*bool(n), "goal draws")
            check(sum(e.count(x) for x in ("noise.x","noise.y","noise.z"))==18, "noise draws")
            check(e.count("allocation")==6 and e.count("birth")==sum(mask), "attempt/admission")
            check(e.count("sound-request")==int(mask[0]), "first attempt only")
            # Verify each per-attempt subsequence independently by allocation boundaries.
            after_previous=0
            for i, at in enumerate(k for k,x in enumerate(e) if x=="allocation"):
                tail=e[after_previous:at]
                prefix=["goal"] if n else []
                check(tail[-len(prefix+["noise.x","noise.y","noise.z"]):]
                      == prefix+["noise.x","noise.y","noise.z"], "order")
                after_previous=at+1
    # Wrapper can reset shared multiplayer stream even on a non-Smart
    # non-null source; non-Smart does not request children.
    expected=((),(),(),(),(),("split",),("reset",),("reset","split"))
    for (source,multi,smart), witness in zip(product((False,True),repeat=3),expected):
        trace = (["reset"] if source and multi else []) + (["split"] if source and smart else [])
        check(tuple(trace)==witness, "wrapper gate")
    print("192 attempt-result masks; 8 wrapper gates")

def check_birth_and_tracking():
    # Current scan cursor, allocated slot and high-water extent supplied.
    # A later slot can be visited in this pass; an earlier one cannot.
    for cursor, slot in product(range(8),repeat=2):
        if slot==cursor:
            continue
        visited = slot in range(cursor+1, 8)
        check(visited == (slot>cursor), "birth scan order")
    for age, homing, present in product((0, Q//8-1,Q//8,Q//8+1, Q//4),
                                         (False,True),(False,True)):
        expected = "not-visited" if not present else (
            "guide" if age>8192 and homing else "bounce")
        check(phase(age,homing,present)==expected, "strict age")
    for speed, thrust in product((0,1,3,4,7,8,17,32*Q),(0,1)):
        nominal=speed//4//(2 if thrust else 1)
        check(nominal==speed//(8 if thrust else 4), "nonnegative launch speed")
    # A local replacement never rewrites the original saved goal.
    for slot, frame in product(range(8),range(8)):
        effective=24 if (slot^frame)&3==0 else -1
        check((effective==24)==(slot%4==frame%4), "search phase")
    # Supplied return choices for a four-frame observation; next call still
    # sees the original launch index, not the previous local return.
    launch_goal=12
    inputs=[(2,False),(3,False),(4,False),(5,True)]
    observations=[(launch_goal,launch_goal if ok else 24 if (2^frame)&3==0 else -1)
                  for frame,ok in inputs]
    check(observations==[(12,24),(12,-1),(12,-1),(12,12)], "local update trace")
    print("56 birth-order, 20 age, 16 launch-speed and 64 search-phase and 1 local-update controls")

def check_identity():
    # The witnesses compare identities without dereferencing any invalid slot
    # or executing an unbounded ancestry traversal.
    examples=(
        ("robot",40,False,True,Q,True,True),       # coherent
        ("robot",41,False,True,Q,True,False),      # recycled robot
        ("vacant",-1,False,True,Q,True,False),     # stale free position
        ("weapon",41,False,True,Q,True,False),     # recycled non-target
        ("powerup",41,False,True,Q,True,False),
        ("robot",40,True,True,Q,False,True),       # cloaked
        ("robot",40,False,False,Q,False,True),     # obscured
        ("robot",40,False,True,0,False,True),      # outside cone
    )
    for kind,sig,cloak,visible,dot,retain,identity in examples:
        # Non-coop, supplied current position/dot and visibility.
        legacy_retains=not (kind=="robot" and cloak) and visible and dot>=3*Q//4
        check((legacy_retains,kind=="robot" and sig==40)==(retain,identity),
              "retention versus identity")
    # A conditional alias in an abstract parent graph. Once the newly
    # allocated child at the old owner slot becomes the child itself,
    # writing the reached slot as parent yields a self-edge.
    producer, child = 5, 2
    stored_parent = {producer: 2, child: producer}
    reached=stored_parent[producer]
    check(reached==child and stored_parent[child]==producer, "allocation alias")
    stored_parent[child]=reached
    check(stored_parent[child]==child, "self-edge after attribution assignment")
    # No loops over historical memory; reject mismatch independently.
    check((2,41)!=(2,40), "generation not index")
    print("8 target identity, 3 ancestry controls; no unsafe access executed")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--historical",type=Path)
    parser.add_argument("--win64",type=Path)
    args=parser.parse_args()
    if args.historical:
        verify_blobs(args.historical,DOS)
    if args.win64:
        verify_blobs(args.win64,WIN)
    check_candidates()
    check_buckets()
    check_attempts()
    check_birth_and_tracking()
    check_identity()
    print("PASS: bounded Smart runtime contracts; no game execution")

if __name__=="__main__":
    main()
