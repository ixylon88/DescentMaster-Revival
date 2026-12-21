#!/usr/bin/env python3
"""Conditional D1 steering research: raw integer math, no game state/assets."""
import argparse
from collections import Counter
import ctypes as C
import math
from pathlib import Path
import random

from verify_d1_linear_integration import Q, MIN, MAX, checked
from verify_d1_player_weapon_relation import source_probe

ZERO = (0, 0, 0)


class ResearchArithmetic:
    """Wide-integer oracle; optionally compare each reached operation to C89."""
    def __init__(self, library):
        self.counts = Counter()
        self.lib = None if library is None else C.CDLL(str(library.resolve()))
        if self.lib:
            for name in ("add32", "mul_fixed32", "div_fixed32"):
                f = getattr(self.lib, "dms_d1_" + name)
                f.argtypes = [C.c_long, C.c_long, C.POINTER(C.c_long)]
                f.restype = C.c_int
            self.lib.dms_d1_force_quick.argtypes = [
                C.c_ulong, C.c_ulong, C.c_ulong, C.POINTER(C.c_ulong)]
            self.lib.dms_d1_force_quick.restype = C.c_int
            self.lib.dms_d1_plane_distance.argtypes = [
                C.POINTER(C.c_long)] * 4
            self.lib.dms_d1_plane_distance.restype = C.c_int

    def binary(self, name, a, b, expected):
        checked(a)
        checked(b)
        checked(expected)
        self.counts[name] += 1
        if self.lib:
            result = C.c_long(77)
            assert getattr(self.lib, "dms_d1_" + name)(a, b, C.byref(result))
            assert result.value == expected, (name, a, b, result.value, expected)
        return expected

    def add(self, a, b):
        return self.binary("add32", a, b, a+b)

    def mul(self, a, b):
        return self.binary("mul_fixed32", a, b, a*b//Q)

    def div(self, a, b):
        assert b > 0
        q = abs(a)*Q//b
        return self.binary("div_fixed32", a, b, -q if a < 0 else q)

    def mag(self, v):
        magnitudes = tuple(abs(checked(t)) for t in v)
        x, y, z = sorted(magnitudes, reverse=True)
        assert x <= MAX
        tail = y//4+z//8
        m = checked(x+tail+tail//2)
        self.counts["quick"] += 1
        if self.lib:
            result = C.c_ulong(77)
            assert self.lib.dms_d1_force_quick(*magnitudes, C.byref(result))
            assert result.value == m
        return m

    def direction(self, v):
        speed = self.mag(v)
        return tuple(self.div(x, speed) if speed else x for x in v), speed

    def dot(self, a, b):
        assert all(-Q <= t <= Q for t in a+b)
        value = sum(x*y for x,y in zip(a,b))//Q
        self.counts["dot"] += 1
        if self.lib:
            vec = C.c_long*3
            result = C.c_long(77)
            assert self.lib.dms_d1_plane_distance(vec(*a), vec(*ZERO),
                                                  vec(*b), C.byref(result))
            assert result.value == value
        return value


def loss(a, dot, f):
    """Just additional turn-related lifetime deduction, not normal aging."""
    mismatch = abs(Q-dot)
    return 0 if mismatch <= Q//8 else a.mul(16*min(mismatch,Q//4), f)


def visit(a, velocity, target_offset, weight, f, max_speed):
    """Already-selected target; conditional steering before cap/physics."""
    assert weight in (1, 2) and 436 <= f <= 13107 and 0 <= max_speed <= MAX
    target, _ = a.direction(target_offset)
    direction, speed = a.direction(velocity)
    gain_allowed = a.add(speed,Q) < max_speed
    if gain_allowed:
        speed = min(max_speed, a.add(speed,a.mul(max_speed,f//2)))
    dot = a.dot(direction,target)
    total = direction
    for _ in range(weight):
        total = tuple(a.add(x,y) for x,y in zip(total,target))
    normalized, _ = a.direction(total)
    v = tuple(a.mul(x,speed) for x in normalized)
    return v, dot, loss(a,dot,f)


def cadence(a):
    """Equal raw elapsed time; fixed target direction, no position updates."""
    total = 4369
    outcomes = {}
    for weight in (1,2):
        for visits in (1,2,4,8,10):
            base, rem = divmod(total,visits)
            times = [base+(i<rem) for i in range(visits)]
            assert sum(times) == total and all(436<=f<=13107 for f in times)
            v, deducted = (0,8*Q,0), 0
            for f in times:
                assert a.mag(v) + Q >= 8*Q  # gain branch remains inactive here
                v, _, delta = visit(a,v,(Q,0,0),weight,f,8*Q)
                deducted += delta
            angle = math.degrees(math.atan2(v[1],v[0]))
            outcomes[weight,visits] = (v[0],v[1],deducted)
            print(f"weight={weight} visits={visits:2} nominal={15*visits:3} Hz "
                  f"velocity={v} angle={angle:.6f} deg extra_life={deducted}")
    return outcomes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", type=Path, help="compiled normal/resources/PIG shared library")
    parser.add_argument("--source", type=Path, help="pinned original source checkout")
    args = parser.parse_args()
    if args.source:
        source_probe(args.source)
    a = ResearchArithmetic(args.library)
    results = cadence(a)
    assert results == {
        (1,1): (381296,381296,17476), (1,2): (452786,190645,17476),
        (1,4): (506404,47654,11122), (1,8): (523142,2967,5563),
        (1,10): (523966,735,4449),
        (2,1): (441504,220752,17476), (2,2): (496686,73583,14257),
        (2,4): (521202,8167,7130), (2,8): (524199,95,3567),
        (2,10): (524224,0,2852),
    }
    print("10 exact raw cadence outcomes matched")
    # Strict lifetime threshold, then four-times-F cap (not the stale 2/s comment).
    for f in (436,1092,13107):
        for d in (Q-Q//8,Q+Q//8):
            assert loss(a,d,f) == 0
        assert loss(a,Q-Q//8-1,f) == (Q//8+1)*16*f//Q
        assert loss(a,Q+Q//8+1,f) == (Q//8+1)*16*f//Q
        for d in (Q-Q//4,0,-Q,Q+Q//4):
            assert loss(a,d,f) == 4*f
    # Conditional algebraic degeneracies, not evidence that target selection
    # reaches these states: opposite direction cancels once, but not twice.
    for f in (436,13107):
        v,d,_ = visit(a,(-8*Q,0,0),(Q,0,0),1,f,8*Q)
        assert v == ZERO and d == -Q
        v,d,_ = visit(a,(-8*Q,0,0),(Q,0,0),2,f,8*Q)
        assert v == (8*Q,0,0) and d == -Q
        for w in (1,2):
            assert visit(a,(8*Q,0,0),(Q,0,0),w,f,8*Q) == ((8*Q,0,0),Q,0)
    # Exact speed-gain control on an axis: at the strict speed+1 boundary
    # there is no gain, while one raw unit below it does enter the branch.
    for f in (436,1092,13107):
        assert visit(a,(7*Q,0,0),(Q,0,0),1,f,8*Q)[0] == (7*Q,0,0)
        assert visit(a,(7*Q-1,0,0),(Q,0,0),1,f,8*Q)[0] == (
            7*Q-1+8*(f//2),0,0)
    print("24 lifetime boundaries, 8 alignment/opposition cases, 6 gain boundaries passed")
    rng = random.Random(255)
    for _ in range(5000):
        v=tuple(rng.randint(-16*Q,16*Q) for _ in range(3))
        t=tuple(rng.randint(-16*Q,16*Q) for _ in range(3))
        f=rng.randint(436,13107)
        visit(a,v,t,rng.choice((1,2)),f,rng.randint(0,32*Q))
    print("5000 bounded signed-vector visits; arithmetic operations:", dict(a.counts),
          "total:", sum(a.counts.values()),
          "(compared with C89 primitives)" if a.lib else "(integer oracle only)")


if __name__ == "__main__":
    main()
