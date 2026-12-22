#!/usr/bin/env python3
"""Bounded read-only D1 firing-clock and dispatch witnesses.

Eligibility inputs, visit schedules and launch outcomes are supplied;
no original AI, movement, collision, RNG, or projectile creation runs.
"""
import argparse
from dataclasses import dataclass
from itertools import product
from pathlib import Path
import math
import subprocess

from verify_d1_homing_direction import Q, ResearchArithmetic
from verify_d1_player_weapon_relation import REV

BLOBS = {
    "MAIN/AI.C": "85a092e4844ff0f3ff17405438052a91883ce876",
    "MAIN/AISTRUCT.H": "e21563cfd7e3e5839e3c2672674fed3ff620916b",
    "MAIN/ROBOT.H": "348df42c7122178906a5cd9ca2f56ad3f080a4d8",
    "MAIN/LASER.C": "4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647",
    "MAIN/STATE.C": "49acde87f394f336ab9167b3970d701ad7494204",
    "MAIN/GAME.H": "1007a8648b8c7b3a0b1c7a73af07629632cf2602",
    "MAIN/OBJECT.H": "8eba158be8a009a3813251c8ef04caabeb542788",
    "MAIN/WEAPON.H": "17cb66bd1eab01b16361c766a3af4a3a4a505db7",
    "INCLUDES/TYPES.H": "199eee1cbe8e84537dfed07fa6077fe330fb2611",
    "FIX/FIX.H": "3cca4c8960b76939d38432c3f37b9b36dadb03eb",
}


def probe(path):
    def git(*args):
        return subprocess.check_output(["git", "-C", str(path), *args]).decode().strip()
    assert git("rev-parse", "HEAD") == REV
    for name, blob in BLOBS.items():
        assert git("rev-parse", f"HEAD:{name}") == blob
        assert git("hash-object", name) == blob
    print(f"{len(BLOBS)} pinned source blobs and working files match")


def reset(count, limit, wait):
    # Signed bytes, bounded to exclude counter overflow and malformed rows.
    assert 0 <= count <= 126 and 0 <= limit <= 127 and 0 <= wait <= 128*Q
    return (count+1, min(Q//8, wait//2)) if count+1 < limit else (0, wait)


def tick(a, timer, frame, skip=False):
    assert 436 <= frame <= 13107
    return a.add(timer, -frame) if not skip and timer > -8*Q else timer


def interval_witness(a):
    count = 0
    waits = (0,1,2,Q//4-1,Q//4,Q//4+1,Q//2,Q,128*Q)
    for c,r,w in product(range(127),range(128),waits):
        v = reset(c,r,w)
        expected = (0,w)
        if c < r-1:
            expected = (c+1,w//2 if w < Q//4 else Q//8)
        assert v == expected
        count += 1
    print(f"{count} bounded timer resets")
    for r,w in product(range(9),waits):
        c = 0
        result = []
        for _ in range(max(r,1)):
            c,t = reset(c,r,w)
            result.append(t)
        assert c == 0
        assert result == [min(Q//8,w//2)]*(max(r,1)-1)+[w]
    for f,t,skip in product((436,1092,13107),(-8*Q-1,-8*Q,-8*Q+1,-1,0,1,Q),(True,False)):
        assert tick(a,t,f,skip) == (t if skip or t <= -8*Q else t-f)
    assert tick(a,-8*Q+1,1092) == -8*Q-1091
    assert tick(a,1000,1092,True) == 1000
    print("81 burst cycles; 42 timer ticks; floor is a pre-test, not a clamp; SKIP holds timer")


def cadence(a):
    # One reached eligible opportunity at each visit after expiration.
    # No extra delay from animation, visibility or other AI state.
    expected = {30:(4,4,16),60:(8,8,31),120:(16,16,61)}
    for hz, counts in expected.items():
        f = Q//hz
        c, gaps, times = 0, [], []
        for _ in range(3):
            c,t = reset(c,3,Q//2)
            n = 0
            while t > 0:
                t = tick(a,t,f)
                n += 1
            gaps.append(n)
            times.append(n*f)
        assert tuple(gaps) == counts
        assert sum(times) == sum(math.ceil(w/f)*f for w in (Q//8,Q//8,Q//2))
        print(f"{hz} nominal Hz, raw frame {f}: visits {gaps}, raw cycle {sum(times)}, "
              f"seconds {sum(times)/Q:.6f}")


@dataclass(frozen=True)
class Decision:
    call: bool = False
    recoil: bool = False
    advance: int = 0


def decide(vis, homing, animates, achieved, timer, dot, hit_dist, gun_present, permitted):
    """Single reached non-melee dispatch with valid current gun index."""
    if vis == 2:
        if (animates and timer > 0) or dot < 7*Q//8:
            return Decision()
        if not gun_present:
            return Decision(False, True, 1)
        if permitted:
            return Decision(True, True, 1)
        return Decision()
    if not homing:
        return Decision()
    if (animates and not achieved) or timer > 0 or hit_dist <= 40*Q:
        return Decision(False, False, 1)
    return Decision(True, True, 1) if permitted else Decision()


def decision_witness():
    count = 0
    for args in product((0,1,2),(False,True),(False,True),(False,True),
                        (-1,0,1),(7*Q//8-1,7*Q//8,7*Q//8+1),
                        (40*Q-1,40*Q,40*Q+1),(False,True),(False,True)):
        v,h,a,s,t,d,dist,g,p = args
        # Independently express the three possible event conditions.
        direct = v == 2 and (not a or t <= 0) and d >= 7*Q//8
        alternate = v != 2 and h
        eligible = alternate and (not a or s) and t <= 0 and dist > 40*Q
        called = (direct and g and p) or (eligible and p)
        recoil = called or (direct and not g)
        moved = recoil or (alternate and not eligible)
        assert decide(*args) == Decision(called,recoil,int(moved)), args
        count += 1
    print(f"{count} dispatch input combinations")


def consequences(a, outcome, boss, count, limit, wait, timer, last, interval):
    """Already-called ranged firing routine; abstract gate/launch result."""
    assert outcome in ("early-return","cloak-veto","blocked","created")
    reached_launch = outcome in ("blocked","created")
    if outcome != "early-return":
        count,timer = reset(count,limit,wait)
    if reached_launch and boss:
        last = a.add(last,-(interval//2))  # bounded nonnegative interval
    return count,timer,last,reached_launch,outcome == "created"


def outcome_witness(a):
    for boss,outcome in product((False,True),("early-return","cloak-veto","blocked","created")):
        result = consequences(a,outcome,boss,1,3,Q//2,-1,10*Q,8*Q)
        assert result[:2] == ((1,-1) if outcome=="early-return" else (2,Q//8))
        assert result[2] == (6*Q if boss and outcome in ("blocked","created") else 10*Q)
        assert result[3:] == (outcome in ("blocked","created"),outcome=="created")
        print(f"boss={int(boss)} {outcome}: count,timer,last,awareness-call,created = {result}")
    # Nominal boss clock only; all other teleport predicates supplied true.
    # At age exactly interval the strict test still fails.
    now,last,interval = 14*Q,10*Q,8*Q
    last = consequences(a,"blocked",True,1,3,Q//2,-1,last,interval)[2]
    assert now-last == interval
    assert not now-last > interval and now+1-last > interval
    # Another source branch advances the clock by a quarter when hit;
    # neither adjustment asserts an actual teleport.
    assert a.add(last,-interval//4) == 4*Q


def gun_witness():
    count = 0
    # Dispatcher and end-of-AI tail are distinct. One reached call plus tail.
    for n,g,v,homing,ready in ((n,g,v,h,r) for n in range(1,9) for g in range(n)
                              for v,h,r in product((0,1,2),(False,True),(False,True))):
        decision = decide(v,homing,True,ready,0 if ready else 1,Q,41*Q,True,True)
        after = (g+decision.advance+int(v==0)) % n
        step = 2 if v==0 and homing else (1 if v==0 or (v==1 and homing) or (v==2 and ready) else 0)
        assert after == (g+step)%n
        count += 1
    print(f"{count} single-dispatch + reached-tail cases")
    for n in range(1,9):
        trace = [(2*i)%n for i in range(n)]
        assert len(set(trace)) == n//math.gcd(n,2)
        print(f"n={n} repeated invisible homing dispatch+tail: {trace}")


def classification_witness():
    # Earlier #266 source classification, separate latent signed comparison.
    values = (-2*Q,-Q,-Q+1,0,Q-1,Q,2*Q)
    mismatches = [x for x in values if abs(int(x<Q)) != int(abs(x)<Q)]
    assert mismatches == [-2*Q,-Q]
    assert abs(int(0<Q)) == int(abs(0)<Q) == 1
    print("7 signed component witnesses: self-subtraction masks 2 negative-boundary discrepancies")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True)
    parser.add_argument("--library",type=Path)
    args = parser.parse_args()
    probe(args.source)
    a = ResearchArithmetic(args.library)
    classification_witness()
    interval_witness(a)
    cadence(a)
    decision_witness()
    outcome_witness(a)
    gun_witness()
    print("arithmetic",dict(a.counts),"total",sum(a.counts.values()),
          "(C89 compared)" if a.lib else "(Python-only)")
    print("PASS: bounded D1 robot firing-clock and dispatch witnesses")


if __name__ == "__main__":
    main()
