#!/usr/bin/env python3
"""Independent wide-integer D1 linear snapshot oracle (no game assets)."""
import argparse
import ctypes as C
from pathlib import Path
from itertools import product
import random

Q = 65536
MIN = -(1 << 31)
MAX = (1 << 31) - 1
FRAMES = range(436, 13108)


def checked(value):
    if not MIN <= value <= MAX:
        raise OverflowError(value)
    return value


def frame_axis(v, thrust, mass, drag, uses_thrust, f, pos=0):
    """Evaluate one ordinary frame, before the first intersection query."""
    n, rem = divmod(f, 1024)
    if drag:
        k = rem * 64
        if uses_thrust:
            a = checked(thrust * checked(Q * Q // mass) // Q)
            for _ in range(n):
                v = checked(v + a) * (Q - drag) // Q
            v = checked(v + a * k // Q) * (Q - k * drag // Q) // Q
        else:
            d = Q
            for _ in range(n):
                d = d * (Q - drag) // Q
            d = d * (Q - k * drag // Q) // Q
            v = v * d // Q
    return v, checked(pos + v * f // Q)


def safe(*args, **kwargs):
    try:
        frame_axis(*args, **kwargs)
        return True
    except OverflowError:
        return False


def endpoint_limit(thrust):
    """Find the exact largest/smallest initial velocity safe at F_max."""
    lo, hi = (0, MAX) if thrust > 0 else (MIN, 0)
    while lo < hi:
        mid = (lo + hi + (thrust > 0)) // 2
        ok = safe(mid, thrust, Q, 1, True, 13107)
        if thrust > 0:
            lo, hi = (mid, hi) if ok else (lo, mid - 1)
        else:
            lo, hi = (lo, mid) if ok else (mid + 1, hi)
    return lo


def envelope(v, thrust, mass, drag, uses_thrust):
    """Check the proposed prefix interval using Python exact arithmetic."""
    ends = [0, v]
    if drag and uses_thrust:
        a = checked(thrust * checked(Q * Q // mass) // Q)
        for _ in range(12):
            ends.append(checked(v + a))
            v = ends[-1] * (Q - drag) // Q
        ends.append(checked(v + a * 52416 // Q))
    return min(ends), max(ends)


def capped_velocity(velocity, limit):
    """Integer oracle for reached nonnegative non-homing cap, before drag."""
    assert 0<=limit<=MAX
    x,y,z=sorted(map(abs,velocity),reverse=True)
    q=y//4+z//8
    quick=checked(x+q+q//2)
    if quick<=limit:
        return tuple(velocity)
    factor=limit*Q//quick
    return tuple(checked(v*factor//Q) for v in velocity)


def cadence_witness():
    """Equal elapsed game time, different controller/physics visit counts."""
    total = FRAMES[-1]
    expected = (
        (1, 1745210, 349036),
        (3, 1544317, 308858),
        (12, 1382091, 276414),
        (24, 1353816, 270747),
    )
    for n, expected_v, expected_pos in expected:
        base, remainder = divmod(total, n)
        times = [base + (i < remainder) for i in range(n)]
        assert sum(times) == total and all(f in FRAMES for f in times)
        v, pos = 40 * Q, 0
        for f in times:
            assert v >= 2 * Q
            capped = capped_velocity((v, 0, 0), 20 * Q)[0]
            v, pos = frame_axis(capped, 4 * Q, Q, Q // 8, True, f, pos)
        assert (v, pos) == (expected_v, expected_pos), (n, v, pos)
        print(f'Cadence witness: {n} visits, nominal {5*n} Hz, '
              f'F={base} + {remainder} extra raw units, '
              f'v={v} ({v/Q:.9f}), x={pos} ({pos/Q:.9f})')


def division_oracle(path):
    lib=C.CDLL(str(path.resolve()))
    f=lib.dms_d1_div_fixed32
    f.argtypes=[C.c_long,C.c_long,C.POINTER(C.c_long)]
    f.restype=C.c_int
    rng=random.Random(252)
    count=0
    values=(MIN,MIN+1,-Q,-3,-1,0,1,2,3,Q-1,Q,Q+1,MAX)
    for a,b in list(product(values,repeat=2))+[
            (rng.randint(MIN,MAX),rng.choice(values) if i%2 else rng.randint(MIN,MAX))
            for i in range(20000)]:
        expected=None
        if b:
            q=abs(a*Q)//abs(b)
            q=-q if (a<0)!=(b<0) else q
            if MIN<=q<=MAX:
                expected=q
        out=C.c_long(87)
        ok=f(a,b,C.byref(out))
        assert (ok,out.value)==(int(expected is not None),expected if expected is not None else 87),(a,b,ok,out.value,expected)
        count+=1
    print(f'{count} wide-integer signed fixed division comparisons')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--library',type=Path,help='optional compiled dms_d1_normal library')
    args=parser.parse_args()
    if args.library:
        division_oracle(args.library)
    # Illustration: the controller cap precedes the saved acceleration;
    # the post-physics speed can exceed the configured cap within F_max.
    pre=capped_velocity((40*Q,0,0),20*Q)[0]
    post,delta=frame_axis(pre,4*Q,Q,Q//8,True,13107)
    assert (pre,post,delta)==(1310720,1745210,349036)
    print(f'Cap order witness (raw): {40*Q} -> {pre} -> {post}, displacement {delta}')
    cadence_witness()
    rng = random.Random(244)
    frames = 0
    for thrust in (-100000, 100000):
        edge = endpoint_limit(thrust)
        beyond = edge + (1 if thrust > 0 else -1)
        assert all(safe(edge, thrust, Q, 1, True, f) for f in FRAMES)
        assert all(safe(beyond, thrust, Q, 1, True, f) for f in FRAMES[:-1])
        assert not safe(beyond, thrust, Q, 1, True, FRAMES[-1])
        frames += 2 * len(FRAMES)
        print(f'Last partial overflow: thrust {thrust}, safe {edge}, fails {beyond}')
    inputs = []
    for drag in (0, 1, Q // 2, Q):
        for flag in (False, True):
            for v, t in ((MIN, 0), (MAX, 0), (0, 1), (0, -1), (-Q, 2 * Q), (Q, -2 * Q)):
                inputs.append((v, t, Q, drag, flag))
    for _ in range(48):
        inputs.append((rng.randrange(-Q * 100, Q * 100),
                       rng.randrange(-Q * 100, Q * 100),
                       rng.choice((Q // 2, Q, 2 * Q, MAX)),
                       rng.choice((0, 1, 2000, Q // 2, Q)),
                       rng.choice((True, False))))
    inputs += [(MAX, 1, Q, 1, True), (MIN, -1, Q, 1, True)]
    skipped = 0
    for args in inputs:
        try:
            lo, hi = envelope(*args)
        except OverflowError:
            # F_max really consumes every checked full/partial addition.
            assert not safe(*args, FRAMES[-1])
            skipped += 1
            continue
        dl, dh = lo * FRAMES[-1] // Q, hi * FRAMES[-1] // Q
        for f in FRAMES:
            v, dest = frame_axis(*args, f)
            assert lo <= v <= hi and dl <= dest <= dh, (args, f, v, dest)
            frames += 1
    # Maximal frame is not generally maximal displacement.
    for sign in (-1, 1):
        args = (sign * Q, 0, Q, Q, False)
        dests = [frame_axis(*args, f)[1] for f in FRAMES]
        assert dests[-1] == 0 and max(map(abs, dests)) == 256
        # The global envelope is deliberately conservative, not a proof of wrap.
        pos = MAX - 5000 if sign > 0 else MIN + 5000
        assert all(safe(*args, f, pos) for f in FRAMES)
        frames += 2 * len(FRAMES)
    print(f'{frames} ordinary scalar frame comparisons; {skipped} overflowing prefixes held; '
          'full-drag interior peak and signed rounding passed')


if __name__ == '__main__':
    main()
