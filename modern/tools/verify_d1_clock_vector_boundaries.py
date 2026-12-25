#!/usr/bin/env python3
"""Read-only signed range witnesses; not an engine or save acceptance policy."""
import argparse
from collections import Counter
import ctypes as C
from pathlib import Path
import random
import re
import subprocess
import tempfile

from verify_d1_cloak_belief import random_dir
from verify_d1_homing_direction import ResearchArithmetic, Q, MIN, MAX
from verify_d1_player_weapon_relation import REV

ROOT = Path(__file__).resolve().parents[2]
PINS = {
    'MAIN/GAME.C': 'a8b96b8c0dab275761f8e181b8dd225f85a4e19d',
    'MAIN/GAMESEQ.C': '5084cffcd0a6dea4f9fb9cd0ab578efd24684c1f',
    'MAIN/MGLOBAL.C': '089365e32e5a5e9b930185cdda92597b2120f804',
    'MAIN/STATE.C': '49acde87f394f336ab9167b3970d701ad7494204',
    'MAIN/NEWDEMO.C': 'ecff1f0507afcccff234a7bbd27192a05df81df4',
    'MAIN/TEMPGAME.C': 'f9180aab2c4e82f6eb47f7d23f5a87c7ce4e00d0',
    'MAIN/MAKEFILE': '4712289fa8a1065d2c1c40aa140e01f9f6761ddf',
    'MAIN/AI.C': '85a092e4844ff0f3ff17405438052a91883ce876',
    'BIOS/TIMER.ASM': 'c6a5ec45fa47967dfe92d9dfe567436683ef7540',
    'VECMAT/VECMAT.ASM': '7ed3dec53c4d4954391b3f9eaf030dfcf2ee0bd4',
    'FIX/FIX.INC': '3a3517d114e8f76c163c2bf08857df04e57abf3d',
    'FIX/FIX.H': '3cca4c8960b76939d38432c3f37b9b36dadb03eb',
}
WRITES = {
    ('MAIN/GAME.C', 3995), ('MAIN/TEMPGAME.C', 3323),
    ('MAIN/MGLOBAL.C', 188), ('MAIN/STATE.C', 668), ('MAIN/STATE.C', 872),
    ('MAIN/NEWDEMO.C', 1974),
}
# Direct textual assignments or address arguments; not alias analysis.
CANDIDATE = re.compile(
    r'\bGameTime\s*(?:[+*/%&|^-]=|<<=|>>=|=(?!=)|\+\+|--)'
    r'|(?:\+\+|--)\s*GameTime\b|(?:^|[^&])&\s*GameTime\b')
ZERO = (0, 0, 0)
VEC = C.c_long * 3
PTR = C.POINTER(C.c_long)


def pins(source):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(source), *args]).decode().strip()
    for path, sha in PINS.items():
        assert git('hash-object', path) == sha, path
    print(f'{len(PINS)} source working-file hashes match')


def source_contract(source):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(source), *args])
    assert git('rev-parse', 'HEAD').decode().strip() == REV
    pins(source)
    for path, sha in PINS.items():
        assert git('rev-parse', 'HEAD:'+path).decode().strip() == sha
    paths = [p for p in git('ls-tree', '-r', '--name-only', 'HEAD', 'MAIN').decode().splitlines()
             if p.endswith(('.C', '.H'))]
    found = set()
    for path in paths:
        data = git('show', 'HEAD:'+path).decode('latin1')
        for n, line in enumerate(data.splitlines(), 1):
            if CANDIDATE.search(line):
                found.add((path, n))
    assert len(paths) == 320 and found == WRITES, found
    print(f'{len(paths)} committed MAIN C/H files, {len(found)} lexical candidates')


def valid(x):
    return MIN <= x <= MAX


def norm(v):
    a, b, c = sorted(map(abs, v), reverse=True)
    return a + 3*(b//4+c//8)//2


def quotient(x, magnitude):
    return (-1 if x < 0 else 1)*(abs(x)*Q//magnitude)


class Arithmetic(ResearchArithmetic):
    """Also compare rejected individual operations and unchanged outputs."""
    def binary(self, name, a, b, expected):
        self.counts[name] += 1
        result = C.c_long(77)
        ok = valid(a) and valid(b) and valid(expected)
        assert bool(getattr(self.lib, 'dms_d1_'+name)(a, b, C.byref(result))) == ok
        assert result.value == (expected if ok else 77)
        if not ok:
            raise OverflowError(name)
        return expected

    def mag(self, v):
        self.counts['quick'] += 1
        expected = norm(v)
        ok = all(valid(x) and x != MIN for x in v) and valid(expected)
        result = C.c_ulong(77)
        assert bool(self.lib.dms_d1_force_quick(*map(abs, v), C.byref(result))) == ok
        assert result.value == (expected if ok else 77)
        if not ok:
            raise OverflowError('quick')
        return expected


def matrix(ai_path, math_path):
    a = Arithmetic(math_path)
    ai = C.CDLL(str(ai_path.resolve()))
    clock = ai.dms_d1_game_time_step
    clock.argtypes, clock.restype = [C.c_long, C.c_long, PTR], C.c_int
    age = ai.dms_d1_ai_cloak_step
    age.argtypes, age.restype = [C.c_long, C.c_long, PTR, PTR], C.c_int
    relative = ai.dms_d1_ai_relative_vector
    relative.argtypes, relative.restype = [PTR, PTR, PTR], C.c_int
    classifications = Counter()
    ticks = 0

    def clock_case(g, f):
        nonlocal ticks
        r = C.c_long(77)
        expected = valid(g) and 0 <= f <= 13107 and valid(g+f)
        assert bool(clock(g, f, C.byref(r))) == expected
        assert r.value == (g+f if expected else 77)
        ticks += 1

    for f in range(13108):
        for g in (MIN, -1, 0, MAX-f-1, MAX-f, MAX-f+1):
            clock_case(g, f)
    for f in (-1, 13108):
        clock_case(0, f)
    # Exact raw one-second schedules; arithmetic crossing, not wall time.
    for rate in (30, 60, 120):
        b, extra = divmod(Q, rate)
        frames = [b+(i < extra) for i in range(rate)]
        assert sum(frames) == Q
        g = (32768-1)*Q
        for f in frames:
            clock_case(g, f)
            g += f
        assert g == MAX+1
        print(f'{rate} visits/s: first sign boundary at {32768*rate} visits')
    for f in (2184, 1092, 546):
        crossing = (MAX+f)//f
        clock_case((crossing-1)*f, f)
        assert (crossing-1)*f <= MAX < crossing*f

    def oracle(now, last, pos, origin, draws):
        d = now-last
        if not valid(d):
            return 'age', None
        if d > 2*Q:
            if not valid(8*d):
                return 'scale', None
            raw = [r-16384 for r in draws]
            raw[0] += raw[0]%2 == 0
            m = norm(raw)
            assert 1 <= m <= 25598
            u = tuple(quotient(x, m) for x in raw)
            step = tuple(x*8*d//Q for x in u)
            assert all(-8*d <= x <= 8*d for x in step)
            pos = tuple(x+y for x, y in zip(pos, step))
            if not all(map(valid, pos)):
                return 'position', None
        diff = tuple(x-y for x, y in zip(pos, origin))
        if not all(map(valid, diff)):
            return 'difference', None
        m = norm(diff)
        if MIN in diff or not valid(m):
            return 'quick', None
        return 'ok', (pos, tuple(quotient(x, m) for x in diff) if m else diff)

    def reached(now, last, pos, origin, draws):
        d, s = C.c_long(77), C.c_long(77)
        phase = age(now, last, C.byref(d), C.byref(s))
        delta = now-last
        expected = (0 if not valid(delta) else 1 if delta <= 2*Q
                    else 3 if not valid(delta*8) else 2)
        assert phase == expected
        assert d.value == (delta if expected else 77)
        assert s.value == (delta*8 if expected == 2 else 77)
        if phase in (0, 3):
            return ('age' if phase == 0 else 'scale'), None
        if phase == 2:
            u = random_dir(a, draws)
            displacement = tuple(a.mul(x, s.value) for x in u)
            try:
                pos = tuple(a.add(x, y) for x, y in zip(pos, displacement))
            except OverflowError:
                return 'position', None
        v = VEC(77, 77, 77)
        ok = all(valid(x-y) for x, y in zip(pos, origin))
        assert bool(relative(VEC(*pos), VEC(*origin), v)) == ok
        assert tuple(v) == (tuple(x-y for x, y in zip(pos, origin)) if ok else (77,)*3)
        if not ok:
            return 'difference', None
        try:
            direction, _ = a.direction(tuple(v))
        except OverflowError:
            return 'quick', None
        return 'ok', (pos, direction)

    def case(now, last, pos, origin, draws):
        expected = oracle(now, last, pos, origin, draws)
        assert reached(now, last, pos, origin, draws) == expected
        classifications[expected[0]] += 1
        return expected

    # Reach both displacement endpoints for every coordinate and test exact margins.
    for axis in range(3):
        for sign in (-1, 1):
            draws = [16384]*3
            draws[axis] += sign*1024
            unit = random_dir(a, draws)
            assert unit[axis] == sign*Q
            for d in (2*Q+1, MAX//8):
                s = 8*d
                bound = MAX-s if sign > 0 else MIN+s
                pos = [0]*3
                pos[axis] = bound
                assert case(d, 0, tuple(pos), ZERO, draws)[0] in ('ok', 'quick')
                pos[axis] += sign
                assert case(d, 0, tuple(pos), ZERO, draws)[0] == 'position'
    for pos, origin, label in (
        ((MIN,0,0), ZERO, 'quick'), ((MAX,MAX,0), ZERO, 'quick'),
        ((MAX,0,0), (-1,0,0), 'difference'), ((1,2,3), (1,2,3), 'ok')):
        assert case(2*Q, 0, pos, origin, (0,0,0))[0] == label
    assert case(MIN, 1, ZERO, ZERO, (0,0,0))[0] == 'age'
    assert case(MAX//8+1, 0, ZERO, ZERO, (0,0,0))[0] == 'scale'
    # Maximum norm and minimum nonzero random numerator.
    assert norm((16383,16384,16384)) == 25598
    assert norm((1,0,0)) == 1
    rng = random.Random(283)
    edges = [MIN, MIN+1, -8, -1, 0, 1, 7, MAX-1, MAX]
    for _ in range(6000):
        case(rng.choice([MIN, MAX, -1, 0, 2*Q, 2*Q+1, MAX//8, MAX//8+1]),
             rng.choice([MIN, -1, 0, 1, MAX]),
             tuple(rng.choice(edges) for _ in range(3)),
             tuple(rng.choice(edges) for _ in range(3)),
             tuple(rng.randrange(32768) for _ in range(3)))
    assert set(classifications) == {'age', 'scale', 'position', 'difference', 'quick', 'ok'}
    print(f'{ticks} clock checks; {sum(classifications.values())} vector cases: {dict(sorted(classifications.items()))}')
    print(f'checked C89 vector operations: {dict(sorted(a.counts.items()))}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group()
    source.add_argument('--source', type=Path, help='pinned historical Git checkout')
    source.add_argument('--source-files', type=Path, help='12 detached source files, hash check only')
    parser.add_argument('--cc', default='gcc')
    args = parser.parse_args()
    if args.source:
        source_contract(args.source)
    elif args.source_files:
        pins(args.source_files)
    else:
        print('No historical source check requested')
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for name, modules in (('ai', ('ai',)), ('math', ('normal','pig','resources'))):
            subprocess.run([args.cc, '-std=c89', '-pedantic', '-Wall', '-Wextra',
                            '-Werror', '-fsanitize=undefined', '-fno-sanitize-recover=all',
                            '-shared', '-fPIC',
                            *(str(ROOT/'modern/core'/f'dms_d1_{m}.c') for m in modules),
                            '-o', str(folder/(name+'.so'))], check=True)
        matrix(folder/'ai.so', folder/'math.so')


if __name__ == '__main__':
    main()
