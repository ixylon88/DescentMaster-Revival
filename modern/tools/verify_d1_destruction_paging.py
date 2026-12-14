#!/usr/bin/env python3
"""Independent paging-only boundary matrix against the D1 PIG reader."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
E, V = 28656, 22912


class Metadata(C.Structure):
    _fields_ = [('counts', C.c_uint * 5), ('vclip_frames', C.c_ubyte * 70),
                ('wall_frames', C.c_ubyte * 30), ('homing', C.c_ubyte * 30),
                ('boss_flags', C.c_ubyte * 30), ('robot_joint_min', C.c_ubyte * 30),
                ('model_submodels', C.c_ubyte * 85), ('positive', C.c_ubyte * 70),
                ('vclip_play_time', C.c_ubyte * 280), ('weapon_vclip', C.c_ubyte * 30),
                ('wall_play_time', C.c_ubyte * 120)]


def fixture():
    end = 61754 + 6640
    data = bytearray(end + 8 + 34)
    struct.pack_into('<II', data, 0, end, 3)
    struct.pack_into('<I', data, end, 2)
    for i in range(800):
        struct.pack_into('<i', data, 1608+26*i+22, -1)
    for i in range(70):
        struct.pack_into('<i', data, V+82*i+4, -1)
    for i in range(30):
        struct.pack_into('<h', data, 36464+66*i, -1)
    struct.pack_into('<i', data, V+4, 2)
    struct.pack_into('<2H', data, V+18, 1, 2)
    struct.pack_into('<I', data, E-4, 2)
    for i in range(2):
        o = E+130*i
        struct.pack_into('<ii', data, o+4, 1, 1)
        struct.pack_into('<hh', data, o+90, -1, -1)
        struct.pack_into('<4i', data, o+98, -1, -1, -1, -1)
    struct.pack_into('<h', data, E+90, 0)
    return data


def oracle(data):
    end, textures = struct.unpack_from('<II', data)
    count, = struct.unpack_from('<I', data, E-4)
    limit, = struct.unpack_from('<I', data, end)
    def frames(offset):
        n, = struct.unpack_from('<i', data, offset+4)
        return n <= 30 and all(x <= limit for x in struct.unpack_from('<30H', data, offset+18)[:max(n, 0)])
    for i in range(count):
        o = E+130*i
        wall, = struct.unpack_from('<h', data, o+90)
        if wall == -1:
            continue
        t, v, e = struct.unpack_from('<iii', data, o+102)
        if t >= 0 and (t >= textures or struct.unpack_from('<H', data, 8+2*t)[0] > limit):
            return False
        if v >= 0 and (v >= 70 or not frames(V+82*v)):
            return False
        if e >= 0 and (e >= count or not frames(E+130*e)):
            return False
    return True


def run(check, data, synthetic=False):
    end, textures = struct.unpack_from('<II', data)
    count, = struct.unpack_from('<I', data, E-4)
    limit, = struct.unpack_from('<I', data, end)
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'copy.pig'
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
                expected = oracle(copy)
                out = Metadata()
                C.memset(C.byref(out), 0xff, C.sizeof(out))
                actual = bool(check(os.fsencode(path), C.byref(out)))
                if actual != expected or (not actual and any(bytes(out))):
                    raise AssertionError((label, expected, actual))
                stats[actual] += 1
            finally:
                with path.open('r+b') as stream:
                    for offset, fmt, _ in patches:
                        stream.seek(offset)
                        stream.write(data[offset:offset+struct.calcsize(fmt)])
        assert oracle(data)
        trial('original')
        for i in range(count):
            o = E+130*i
            wall, = struct.unpack_from('<h', data, o+90)
            if wall == -1:
                trial((i, 'no wall'), (o+102, '<i', 800), (o+106, '<i', 70), (o+110, '<i', 60))
                continue
            for field, upper in [(102, textures), (106, 70), (110, count)]:
                for value in [-2147483648, -2, -1, 0, upper-1, upper, 2147483647]:
                    trial((i, field, value), (o+field, '<i', value))
            for value in [0, limit, limit+1, 65535]:
                trial((i, 'texture bitmap', value), (o+102, '<i', 0), (8, '<H', value))
            defined = next(j for j in range(70) if struct.unpack_from('<i', data, V+82*j+4)[0] > 0)
            for value in [0, limit, limit+1, 65535]:
                trial((i, 'Vclip bitmap', value), (o+106, '<i', defined), (V+82*defined+18, '<H', value))
        if synthetic:
            for n in [-1, 0, 1, 30, 31]:
                trial(('static Eclip paging count', n), (E+110, '<i', 1), (E+130+4, '<i', n))
            trial('static Eclip bad frame', (E+110, '<i', 1), (E+130+18, '<H', limit+1))
            trial('undefined Vclip unused image', (E+106, '<i', 1), (V+82+18, '<H', 65535))
            trial('Vclip unused image', (E+106, '<i', 0), (V+22, '<H', 65535))
        assert path.read_bytes() == data
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, {stats[False]} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', type=Path)
    args = p.parse_args()
    lib = C.CDLL(str(args.library.resolve()))
    check = lib.dms_d1_pig_metadata
    check.argtypes = [C.c_char_p, C.POINTER(Metadata)]
    check.restype = C.c_int
    print('Synthetic PIG:')
    run(check, fixture(), True)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Reference PIG:')
                run(check, data)
        assert matches and hashlib.sha256(args.archive.read_bytes()).digest() == before
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
