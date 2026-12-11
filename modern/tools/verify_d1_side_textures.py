#!/usr/bin/env python3
"""Reproduce private geometry/texture tests with the compiled C89 helper."""
import argparse
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from inspect_d1_side_textures import mine_sides, inspect, u32, take


class Geometry(C.Structure):
    _fields_ = [('segments', C.c_uint), ('boundary', C.c_ubyte * 900),
                ('external', C.c_ubyte * 900)]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path, help='compiled helper shared library')
    p.add_argument('saves', type=Path, help='directory of anonymized save copies')
    p.add_argument('levels', type=Path, help='directory of matching stem.rdl files')
    p.add_argument('--textures', type=int, required=True, choices=range(1, 801), metavar='1..800')
    args = p.parse_args()
    lib = C.CDLL(str(args.library.resolve()))
    libc = C.CDLL(None)
    libc.fopen.argtypes = [C.c_char_p, C.c_char_p]
    libc.fopen.restype = C.c_void_p
    libc.fclose.argtypes = [C.c_void_p]
    libc.fclose.restype = C.c_int
    lib.dms_d1_geometry_read.argtypes = [C.c_void_p, C.c_long, C.c_long,
                                         C.c_uint, C.c_uint, C.POINTER(Geometry)]
    lib.dms_d1_geometry_texture.argtypes = [C.POINTER(Geometry)] + [C.c_uint] * 6
    checked = mutations = ignored = topology_mutations = connections = 0
    files = sorted(f for f in args.saves.iterdir() if f.is_file())
    if not files:
        raise ValueError('no save copies supplied')
    for f in files:
        level = args.levels / (f.stem + '.rdl')
        save, rdl = f.read_bytes(), level.read_bytes()
        child_offsets = []
        sides = mine_sides(rdl, child_offsets)
        connections += len(child_offsets)
        _, differences, outliers = inspect(save, rdl, args.textures)
        if differences:
            raise ValueError(f'{f.name}: wall index differences')
        mine = u32(rdl, 8)
        vertices = struct.unpack_from('<H', rdl, mine + 1)[0]
        g = Geometry()
        stream = libc.fopen(os.fsencode(level), b'rb')
        if not stream:
            raise OSError(f'cannot open {level}')
        try:
            if not lib.dms_d1_geometry_read(stream, mine + 5 + vertices * 12,
                                            u32(rdl, 12), vertices, len(sides)//6, C.byref(g)):
                raise ValueError(f'{f.name}: C89 geometry rejected')
        finally:
            libc.fclose(stream)
        if not child_offsets:
            raise ValueError(f'{f.name}: no internal link to mutate')
        # Replace one internal link by the external sentinel. The serialized
        # record length stays identical, so only topology should reject it.
        damaged = bytearray(rdl)
        struct.pack_into('<H', damaged, child_offsets[0], 65534)
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / 'invalid.rdl'
            bad.write_bytes(damaged)
            stream = libc.fopen(os.fsencode(bad), b'rb')
            if not stream:
                raise OSError('cannot open temporary topology fixture')
            try:
                invalid = Geometry()
                if lib.dms_d1_geometry_read(stream, mine + 5 + vertices * 12,
                        u32(rdl, 12), vertices, len(sides)//6, C.byref(invalid)) or invalid.segments:
                    raise ValueError(f'{f.name}: missing reciprocal link accepted')
            finally:
                libc.fclose(stream)
        topology_mutations += 1
        pos = 5183
        walls = []
        for width in (264, 24, 16, 54):
            count = u32(save, pos)
            pos += 4
            block = take(save, pos, count * width)
            if width == 24:
                walls = [block[i * width + 16] for i in range(count)]
            pos += count * width
        mutated = False
        for i, (child, _, _, _) in enumerate(sides):
            wall, primary, secondary = struct.unpack('<HHH', take(save, pos, 6))
            pos += 6
            wall_type = 255 if wall == 65535 else walls[wall]
            prefix = (C.byref(g), i//6, i%6, wall_type, args.textures)
            if not lib.dms_d1_geometry_texture(*prefix, primary, secondary):
                raise ValueError(f'{f.name}: resource rejected at side {i}')
            checked += 1
            if not mutated and child == 65535:
                if (lib.dms_d1_geometry_texture(*prefix, args.textures, secondary) or
                        lib.dms_d1_geometry_texture(*prefix, primary, 49152 | args.textures)):
                    raise ValueError(f'{f.name}: invalid boundary texture accepted')
                mutations += 2
                mutated = True
        ignored += len(outliers)
        for seg, side, child, wt, original, original2, primary, secondary in outliers:
            if (primary, secondary) != (original, original2):
                raise ValueError(f'{f.name}: outlier differs from original RDL at {seg}/{side}')
        if hashlib.sha256(f.read_bytes()).digest() != hashlib.sha256(save).digest():
            raise ValueError(f'{f.name}: save changed during test')
        if hashlib.sha256(level.read_bytes()).digest() != hashlib.sha256(rdl).digest():
            raise ValueError(f'{level.name}: level changed during test')
        print(f'{f.name}: {len(sides)} sides, {len(outliers)} original outliers')
    print(f'{len(files)} save/level pairs; {checked} sides; {mutations} negative checks; {ignored} outliers')
    print(f'{connections} directed internal links; {topology_mutations} broken return links rejected')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
