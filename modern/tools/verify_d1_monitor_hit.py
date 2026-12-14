#!/usr/bin/env python3
"""Compare the new monitor-hit prerequisites with an independent oracle and old reader."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from verify_d1_destruction_paging import E, V, REFERENCE, Metadata, fixture


def i32(data, offset):
    return struct.unpack_from('<i', data, offset)[0]


def mapping(data, t):
    return struct.unpack_from('<H', data, 8+2*t)[0]


def oracle(data):
    end, textures = struct.unpack_from('<II', data)
    count = i32(data, E-4)
    limit = i32(data, end)
    for t in range(textures):
        e = i32(data, 1608+26*t+22)
        if e == -1:
            continue
        if not 0 <= e < count:
            return False
        o = E+130*e
        db, v, dest = struct.unpack_from('<iii', data, o+102)
        if db == -1:
            continue
        if not 0 < db < textures or max(mapping(data, t), mapping(data, db)) > limit:
            return False
        if not 0 <= v < 70:
            return False
        vo = V+82*v
        n = i32(data, vo+4)
        if i32(data, vo) <= 0 or not 1 <= n <= 30:
            return False
        if any(x > limit for x in struct.unpack_from(f'<{n}H', data, vo+18)):
            return False
        if dest != -1:
            if not 0 <= dest < count:
                return False
            wall, = struct.unpack_from('<h', data, E+130*dest+90)
            if not 0 < wall < textures:
                return False
    return True


def synthetic():
    data = fixture()
    for t in range(3):
        struct.pack_into('<i', data, 1608+26*t+22, -1)
    struct.pack_into('<i', data, 1608+26+22, 0)
    struct.pack_into('<iii', data, E+102, 2, 0, 1)
    struct.pack_into('<h', data, E+130+90, 2)
    struct.pack_into('<i', data, V, 1)
    return data


def load(path):
    lib = C.CDLL(str(path.resolve()))
    check = lib.dms_d1_pig_metadata
    check.argtypes = [C.c_char_p, C.POINTER(Metadata)]
    check.restype = C.c_int
    return check


def run(old, new, data):
    end, textures = struct.unpack_from('<II', data)
    count, limit = i32(data, E-4), i32(data, end)
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)

        def trial(label, *patches):
            copy = bytearray(data)
            with path.open('r+b') as stream:
                for offset, fmt, value in patches:
                    raw = struct.pack(fmt, value)
                    copy[offset:offset+len(raw)] = raw
                    stream.seek(offset)
                    stream.write(raw)
            try:
                expected = bool(old(os.fsencode(path), C.byref(Metadata()))) and oracle(copy)
                out = Metadata()
                C.memset(C.byref(out), 255, C.sizeof(out))
                actual = bool(new(os.fsencode(path), C.byref(out)))
                if actual != expected or (not actual and any(bytes(out))):
                    raise AssertionError((label, expected, actual))
                stats[actual] += 1
            finally:
                with path.open('r+b') as stream:
                    for offset, fmt, _ in patches:
                        stream.seek(offset)
                        stream.write(data[offset:offset+struct.calcsize(fmt)])

        assert oracle(data) and old(os.fsencode(path), C.byref(Metadata()))
        trial('original')
        sources = set()
        for t in range(textures):
            off = 1608+26*t+22
            e = i32(data, off)
            for value in (-2, -1, 0, count-1, count, 60):
                trial((t, 'link', value), (off, '<i', value))
            if e >= 0 and i32(data, E+130*e+102) != -1:
                sources.add(e)
                for value in (0, limit, limit+1, 65535):
                    trial((t, 'source bitmap', value), (8+2*t, '<H', value))
        for e in sorted(sources):
            o = E+130*e
            db, v, dest = struct.unpack_from('<iii', data, o+102)
            for field, upper in ((102, textures), (106, 70), (110, count)):
                for value in (-2, -1, 0, upper-1, upper, 2147483647):
                    trial((e, field, value), (o+field, '<i', value))
            for value in (-1, 0, 1, 2147483647):
                trial((e, 'play time', value), (V+82*v, '<i', value))
            for value in (0, limit, limit+1, 65535):
                trial((e, 'explosion bitmap', value), (V+82*v+18, '<H', value))
                trial((e, 'destroyed bitmap', value), (8+2*db, '<H', value))
            for value in (-1, 0, 1, textures-1, textures):
                if dest >= 0:
                    trial((e, 'target wall', value), (E+130*dest+90, '<h', value))
            trial((e, 'no direct destination'), (o+90, '<h', -1), (o+92, '<h', -1))
            trial((e, 'initial one-shot flag'), (o+94, '<i', 2), (o+106, '<i', -1))
        assert path.read_bytes() == data
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, {stats[False]} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline', type=Path)
    p.add_argument('reader', type=Path)
    p.add_argument('--archive', type=Path)
    args = p.parse_args()
    old, new = load(args.baseline), load(args.reader)
    print('Synthetic PIG:')
    run(old, new, synthetic())
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Reference PIG:')
                run(old, new, data)
        assert matches and hashlib.sha256(args.archive.read_bytes()).digest() == before
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
