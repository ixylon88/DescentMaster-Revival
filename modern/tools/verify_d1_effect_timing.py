#!/usr/bin/env python3
"""Compare the C89 D1 timing diagnostic with exact Python arithmetic."""
import argparse
from collections import Counter
import ctypes as C
from pathlib import Path
import random
import struct
import tempfile

from verify_d1_archive_positions import scan, sha

U = 65536
MAX = (1 << 31)-1
MIN = -(1 << 31)
MASK = (1 << 32)-1
NAMES = ('off', 'running', 'boundary', 'expired', 'future')


class Timing(C.Structure):
    _fields_ = [('state', C.c_int), ('risks', C.c_uint), ('magnitude', C.c_ulong)]


class Report(C.Structure):
    _fields_ = [('game_time_bits', C.c_ulong), ('cloak', Timing), ('invulnerable', Timing)]


def model(now, start, active):
    if not active:
        return 0, 0, 0
    elapsed = now-start
    deadline = start+30*U
    state = 4 if elapsed < 0 else 1 if elapsed < 30*U else 2 if elapsed == 30*U else 3
    risks = int(not MIN <= elapsed <= MAX)
    if not MIN <= deadline <= MAX:
        risks |= 2
    elif not MIN <= deadline-now <= MAX:
        risks |= 4
    return state, risks, abs(elapsed)


def triple(t):
    return t.state, t.risks, t.magnitude


def compare(lib, now, start, active):
    t = Timing()
    if not lib.dms_d1_effect_timing(now & MASK, start & MASK, active, C.byref(t)):
        raise ValueError('C89 classification failed')
    expected = model(now, start, active)
    if triple(t) != expected:
        raise ValueError(f'timing mismatch: {now}, {start}, {active}, {triple(t)}, {expected}')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', action='append', type=Path, default=[])
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if not args.archive and not args.self_test:
        p.error('provide --archive or --self-test')
    lib = C.CDLL(str(args.library.resolve()))
    lib.dms_d1_effect_timing.argtypes = [C.c_ulong, C.c_ulong, C.c_int, C.POINTER(Timing)]
    lib.dms_d1_effect_timing.restype = C.c_int
    lib.dms_d1_read_effect_timing.argtypes = [C.c_void_p, C.POINTER(Report)]
    lib.dms_d1_read_effect_timing.restype = C.c_int
    if args.self_test:
        edges = (MIN, MIN+1, MIN+30*U, -30*U, -1, 0, 1, 30*U-1, 30*U, 30*U+1, MAX-30*U, MAX-30*U+1, MAX)
        for now in edges:
            for start in edges:
                for active in (0, 1):
                    compare(lib, now, start, active)
        rng = random.Random(20261212)
        for _ in range(10000):
            compare(lib, rng.randint(MIN, MAX), rng.randint(MIN, MAX), rng.randrange(2))
        print(f'{2*len(edges)**2+10000} exact timing comparisons passed')
    hashes = {path: sha(path.read_bytes()) for path in args.archive}
    crt = C.CDLL(None)
    crt.fopen.argtypes = [C.c_char_p, C.c_char_p]
    crt.fopen.restype = C.c_void_p
    crt.fclose.argtypes = [C.c_void_p]
    crt.fclose.restype = C.c_int
    counts = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp)/'save.sg0'
        for path in args.archive:
            _, saves, _ = scan(path, [])
            for _, data in saves:
                if len(data) < 0x143f or struct.unpack_from('<I', data, 0x13a4)[0]:
                    raise ValueError('unsupported prefix')
                now, = struct.unpack_from('<i', data, 0x13b9)
                flags, = struct.unpack_from('<I', data, 0x13d9)
                cloak, invuln = struct.unpack_from('<ii', data, 0x1411)
                source.write_bytes(data)
                r = Report()
                f = crt.fopen(bytes(source), b'rb')
                if not f:
                    raise OSError('cannot open temporary input')
                try:
                    if not lib.dms_d1_read_effect_timing(f, C.byref(r)):
                        raise ValueError('C89 prefix read failed')
                finally:
                    if crt.fclose(f):
                        raise OSError('close failed')
                if r.game_time_bits != now & MASK or source.read_bytes() != data:
                    raise ValueError('prefix or file changed')
                counts['saves'] += 1
                for label, start, active, t in (('cloak', cloak, bool(flags & 2048), r.cloak),
                                                ('invulnerable', invuln, bool(flags & 1), r.invulnerable)):
                    if triple(t) != model(now, start, active):
                        raise ValueError('private timing mismatch')
                    counts[label+' '+NAMES[t.state]] += 1
                    counts[label+' risk'] += bool(t.risks)
                    if not active and start:
                        counts[label+' inactive nonzero timestamp'] += 1
    if any(sha(path.read_bytes()) != digest for path, digest in hashes.items()):
        raise ValueError('original archive changed')
    if args.archive:
        print('Timing inventory:', dict(counts))
        print('Original hashes unchanged:', *hashes.values())


if __name__ == '__main__':
    main()
