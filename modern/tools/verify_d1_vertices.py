#!/usr/bin/env python3
"""Compare bounded vertex reader with direct RDL bytes; model cache tradeoffs."""
import argparse
import ctypes as C
import hashlib
from pathlib import Path

from inspect_d1_side_textures import mine_sides, u16, u32


class Page(C.Structure):
    _fields_ = [('number', C.c_uint), ('data', C.c_ubyte * 96)]


class Vertices(C.Structure):
    _fields_ = [('file', C.c_void_p), ('start', C.c_long), ('count', C.c_uint),
                ('pages', Page * 8)]


def simulate(count, indices, slots, block):
    cache = [-1] * slots
    misses = size = 0
    for index in indices:
        page = index // block
        slot = page % slots
        if cache[slot] != page:
            cache[slot] = page
            misses += 1
            size += 12 * min(block, count - page * block)
    return misses, size


def verify(lib, libc, path, data, start, end, count, indices):
    reader = Vertices()
    stream = libc.fopen(bytes(path.resolve()), b'rb')
    if not stream:
        raise OSError(f'cannot open {path}')
    try:
        if not lib.dms_d1_vertices_init(C.byref(reader), stream, start, end, count):
            raise ValueError('reader init failed')
        if libc.fseek(stream, end, 0):
            raise OSError('seek failed')
        out = (C.c_ubyte * 12)()
        misses = size = 0
        for i in indices:
            page = i // 8
            if reader.pages[page % 8].number != page:
                misses += 1
                size += 12 * min(8, count - page * 8)
            if not lib.dms_d1_vertices_read(C.byref(reader), i, out):
                raise ValueError(f'{path.name}: read failed at {i}')
            if bytes(out) != data[start + i*12:start + (i+1)*12]:
                raise ValueError(f'{path.name}: wrong coordinate at {i}')
            if libc.ftell(stream) != end:
                raise ValueError('reader changed stream position')
        if (misses, size) != simulate(count, indices, 8, 8):
            raise ValueError('cache trace mismatch')
        return misses, size
    finally:
        libc.fclose(stream)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library', type=Path)
    parser.add_argument('levels', type=Path, help='directory of loose reference RDLs')
    args = parser.parse_args()
    lib = C.CDLL(str(args.library.resolve()))
    libc = C.CDLL(None)
    libc.fopen.argtypes = [C.c_char_p, C.c_char_p]
    libc.fopen.restype = C.c_void_p
    libc.fclose.argtypes = [C.c_void_p]
    libc.fseek.argtypes = [C.c_void_p, C.c_long, C.c_int]
    libc.ftell.argtypes = [C.c_void_p]
    libc.ftell.restype = C.c_long
    lib.dms_d1_vertices_init.argtypes = [C.POINTER(Vertices), C.c_void_p,
                                          C.c_long, C.c_long, C.c_uint]
    lib.dms_d1_vertices_read.argtypes = [C.POINTER(Vertices), C.c_uint,
                                          C.POINTER(C.c_ubyte)]
    configs = [(1, 1), (4, 4), (4, 8), (4, 16), (4, 32),
               (8, 8), (8, 16), (8, 32), (16, 4)]
    totals = {cfg: [0, 0] for cfg in configs}
    requests = dense = checked = 0
    paths = sorted(args.levels.glob('*.rdl'))
    if not paths:
        parser.error('no loose RDL files found')
    for path in paths:
        data = path.read_bytes()
        digest = hashlib.sha256(data).digest()
        ids = []
        mine_sides(data, segment_vertices=ids)
        mine = u32(data, 8)
        count = u16(data, mine + 1)
        start = mine + 5
        end = start + count * 12
        indices = [i for segment in ids for i in segment]
        if any(i >= count for i in indices):
            raise ValueError('out of range vertex')
        verify(lib, libc, path, data, start, end, count, indices)
        checked += len(indices)
        requests += len(indices)
        dense += count * 12
        for cfg in configs:
            misses, size = simulate(count, indices, *cfg)
            totals[cfg][0] += misses
            totals[cfg][1] += size
        if hashlib.sha256(path.read_bytes()).digest() != digest:
            raise ValueError('original changed')
    print(f'{len(paths)} RDL occurrences; {checked} exact C reader comparisons; '
          f'{requests} requests; {dense} dense bytes; host reader {C.sizeof(Vertices)} bytes')
    print('slots block payload_bytes page_loads logical_bytes')
    for (slots, block), (misses, size) in totals.items():
        print(slots, block, slots * block * 12, misses, size)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
