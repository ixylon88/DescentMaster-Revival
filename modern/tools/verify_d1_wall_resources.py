#!/usr/bin/env python3
"""Compare physical Wclip resources and potential wall actions, without game simulation."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_eclip_basics import fixture
from verify_d1_explosion_bitmaps import BitmapMetadata, oracle as bitmap_oracle
from verify_d1_explosion_payload import clip_safe
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_slot_identity import static

BASE, WIDTH = 36460, 66
VC = 22912 + 82*2
MAX = 2**31-1


class WallRow(C.Structure):
    _fields_ = [(k, C.c_ubyte) for k in
                ('paging_ok', 'frame_write_ok', 'open_sound_ok', 'close_sound_ok', 'explodes')]


class Walls(C.Structure):
    _fields_ = [('row', WallRow*30), ('explosion_sound_ok', C.c_ubyte),
                ('badass_sound_ok', C.c_ubyte)]


def bind(old, new):
    old.dms_d1_pig_metadata_with_explosion_bitmaps.argtypes = [
        C.c_char_p, C.POINTER(PigMetadata), C.c_void_p, C.POINTER(BitmapMetadata)]
    old.dms_d1_pig_metadata_with_explosion_bitmaps.restype = C.c_int
    new.dms_d1_pig_metadata_with_walls.argtypes = [
        C.c_char_p, C.POINTER(PigMetadata), C.POINTER(BitmapMetadata), C.POINTER(Walls)]
    new.dms_d1_pig_metadata_with_walls.restype = C.c_int
    for lib in (old, new):
        lib.dms_d1_resource_wall.argtypes = [C.POINTER(PigMetadata), C.POINTER(C.c_ubyte)]
        lib.dms_d1_resource_wall.restype = C.c_int
    new.dms_d1_resource_wall_paging.argtypes = [C.POINTER(Walls), C.POINTER(C.c_ubyte)]
    new.dms_d1_resource_wall_paging.restype = C.c_int
    new.dms_d1_resource_wall_action.argtypes = [
        C.POINTER(PigMetadata), C.POINTER(Walls), C.POINTER(BitmapMetadata),
        C.POINTER(C.c_ubyte), C.c_uint]
    new.dms_d1_resource_wall_action.restype = C.c_char_p


def oracle(data):
    textures, = struct.unpack_from('<I', data, 4)
    normal, alt = sound_map_offsets(data)

    def sound(s):
        if s < 0:
            return True
        return s < 250 and data[normal+s] < 250 and (
            data[alt+s] == 255 or data[alt+s] < 250 and data[normal+data[alt+s]] < 250)

    rows, times, counts = [], [], []
    for i in range(30):
        o = BASE + WIDTH*i
        play, n = struct.unpack_from('<ih', data, o)
        frames = struct.unpack_from('<20h', data, o+6)[:max(0, n)]
        op, cl, flag = struct.unpack_from('<hhH', data, o+46)
        pages = all(0 <= t < textures for t in frames)
        write = n > 0 and pages and (bool(flag & 4) or all(t != 0 for t in frames))
        rows.append(bytes((pages, write, n > 0 and sound(op), n > 0 and sound(cl),
                           n > 0 and bool(flag & 1))))
        times.append(play)
        counts.append(n)
    _, _, draw = bitmap_oracle(data)
    return rows, times, counts, sound(31), sound(11), clip_safe(data, 2), (
        struct.unpack_from('<i', data, VC)[0] <= 0 or draw[2])


def read(old, new, path, data, stats):
    path.write_bytes(data)
    a, b = PigMetadata(), PigMetadata()
    v0, v1, w = BitmapMetadata(), BitmapMetadata(), Walls()
    C.memset(C.byref(w), 255, C.sizeof(w))
    x = bool(old.dms_d1_pig_metadata_with_explosion_bitmaps(
        os.fsencode(path), C.byref(a), None, C.byref(v0)))
    y = bool(new.dms_d1_pig_metadata_with_walls(
        os.fsencode(path), C.byref(b), C.byref(v1), C.byref(w)))
    assert (x, bytes(a), bytes(v0)) == (y, bytes(b), bytes(v1))
    assert path.read_bytes() == data
    stats['PIG comparisons'] += 1
    if not y:
        assert bytes(w) == bytes(C.sizeof(w))
        stats['PIG rejected'] += 1
        return None
    rows, times, counts, boom, badass, clip, draw = oracle(data)
    assert [bytes(r) for r in w.row] == rows
    assert (w.explosion_sound_ok, w.badass_sound_ok) == (boom, badass)
    stats['physical Wclip comparisons'] += len(rows)
    stats['defined Wclip observations'] += sum(n > 0 for n in counts)
    return a, b, v1, w, rows, times, counts, boom, badass, clip, draw


def compare(old, new, table, p, actions, stats):
    a, b, v, w, rows, times, counts, boom, badass, clip, draw = table
    kind, index = p[16], p[20]
    actual = (C.c_ubyte*24).from_buffer_copy(p)
    pages = index >= 128 or index < 30 and rows[index][0]
    assert bool(new.dms_d1_resource_wall_paging(C.byref(w), actual)) == bool(pages)
    stats['paging comparisons'] += 1
    stats['paging rejected'] += not pages
    animated = kind in (1, 2)
    original = not animated or index < 30 and counts[index] > 0 and (
        kind == 1 or times[index] >= counts[index])
    assert bool(old.dms_d1_resource_wall(C.byref(a), actual)) == bool(original)
    assert bool(new.dms_d1_resource_wall(C.byref(b), actual)) == bool(original)
    stats['previous wall comparisons'] += 1
    for action in actions:
        err = None
        if action not in (0, 1, 2) or kind != (1 if action == 2 else 2):
            err = 'wall action input'
        elif not original:
            err = 'wall animation'
        else:
            pg, write, op, cl, ex = rows[index]
            if not pg:
                err = 'wall frame texture'
            elif not write:
                err = 'wall secondary texture'
            elif action == 0 and not op:
                err = 'wall open sound'
            elif action == 1 and not cl:
                err = 'wall close sound'
            elif action == 2 and ex:
                if not (boom and badass):
                    err = 'wall explosion sound'
                elif not clip:
                    err = 'wall explosion clip'
                elif not draw:
                    err = 'wall explosion bitmap'
        got = new.dms_d1_resource_wall_action(C.byref(b), C.byref(w), C.byref(v), actual, action)
        assert (got.decode() if got else None) == err, (kind, index, action, got, err)
        stats['action comparisons'] += 1
        stats[err or 'action accepted'] += 1
    assert bytes(actual) == bytes(p)
    return bool(pages)


def synthetic(old, new):
    stats = Counter()
    base = fixture(wall_bitmaps=True)
    struct.pack_into('<I', base, 4, 3)
    struct.pack_into('<ii', base, VC, 65536, 2)
    for i, n in ((0, 1), (25, 7), (29, 20)):
        o = BASE+i*WIDTH
        struct.pack_into('<ih', base, o, 65536, n)
        struct.pack_into('<20h', base, o+6, *([1]*20))
        struct.pack_into('<hhH', base, o+46, 13, 14, 1)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'candidate.pig'

        def trial(data, full=False, ids=(0, 25, 29, 30, 128, 255)):
            table = read(old, new, path, data, stats)
            if table is None:
                return
            for kind in (0, 1, 2, 3, 4, 5, 255) if full else (0, 1, 2):
                for index in range(256) if full else ids:
                    p = bytearray(24)
                    p[16], p[20] = kind, index
                    compare(old, new, table, p, range(4) if full else (0, 1, 2), stats)

        trial(base, True)
        for i in (0, 25, 29):
            o = BASE+i*WIDTH
            for n in (-32768, -2, -1, 0, 1, 7, 20, 21, 32767):
                data = bytearray(base)
                struct.pack_into('<h', data, o+4, n)
                trial(data, ids=(i,))
            for n in (1, 7, 20):
                for where in sorted({0, n-1, min(n, 19)}):
                    for texture in (-32768, -1, 0, 1, 2, 3, 799, 32767):
                        for flags in (0, 4, 1, 5):
                            data = bytearray(base)
                            struct.pack_into('<h', data, o+4, n)
                            struct.pack_into('<h', data, o+6+where*2, texture)
                            struct.pack_into('<H', data, o+50, flags)
                            trial(data, ids=(i,))
            for offset in (46, 48):
                for sound in (-32768, -1, 0, 13, 249, 250, 32767):
                    data = bytearray(base)
                    struct.pack_into('<h', data, o+offset, sound)
                    trial(data, ids=(i,))
            for play in (-2**31, -1, 0, 1, 7, 20, 65536, MAX):
                data = bytearray(base)
                struct.pack_into('<i', data, o, play)
                trial(data, ids=(i,))
        n, alt = sound_map_offsets(base)
        for s in (11, 13, 14, 31):
            for physical in (0, 249, 250, 255):
                data = bytearray(base)
                data[n+s] = physical
                trial(data)
                data = bytearray(base)
                data[alt+s] = 249
                data[n+249] = physical
                trial(data)
            data = bytearray(base)
            data[alt+s] = 255
            trial(data)
        for play in (-2**31, -2**31+65536//5, -1, 0, 1, 65536, MAX):
            for n in (-1, 1, 2, 30):
                data = bytearray(base)
                struct.pack_into('<ii', data, VC, play, n)
                trial(data)
        for bmp in (0, 1, 2, 3, 1799, 65535):
            data = bytearray(base)
            struct.pack_into('<H', data, VC+18, bmp)
            trial(data)
        trial(base[:BASE+WIDTH*29+1])
    print('Synthetic:', dict(stats))


def reference(old, new, archive):
    stats, seen, tables, saves = Counter(), set(), [], set()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'reference.pig'
        for _, data in archive_entries(archive, lambda n: n.lower().endswith('.pig')):
            digest = hashlib.sha256(data).digest()
            if digest in seen:
                continue
            seen.add(digest)
            table = read(old, new, path, data, stats)
            if table is not None:
                tables.append(table)
    assert tables
    print('Compatible PIG profiles:', len(tables))
    for _, data in archive_entries(archive, lambda n: bool(re.search(r'\.sg[0-9]$', n, re.I))):
        digest = hashlib.sha256(data).digest()
        if digest in saves:
            continue
        saves.add(digest)
        matches = probe(data)
        if len(matches) != 1 or matches[0] is None:
            continue
        cursor = Cursor(data, FIXED_END)
        cursor.counted(350, 264)
        count, start = cursor.counted(175, 24)
        stats['exact candidate layouts'] += 1
        for i in range(count):
            p = data[start+24*i:start+24*(i+1)]
            stats['wall observations'] += 1
            if p[20] < 128:
                stats['nonnegative paging selectors'] += 1
            if p[16] == 2:
                stats['door observations'] += 1
            if p[16] == 1:
                stats['blastable observations'] += 1
            for table in tables:
                if p[16] == 1 and p[20] < 30 and table[4][p[20]][4]:
                    stats['exploding blastable candidates'] += 1
                compare(old, new, table, p, (0, 1) if p[16] == 2 else (2,) if p[16] == 1 else (), stats)
    assert stats['exact candidate layouts']
    print('Reference (candidate layouts cross-applied; hypothetical actions):', dict(stats))


# Verified code-object-relative instruction anchors, not executable bytes.
ANCHORS = (
    (0x56024, 0x5608f, {
        0x56027:'[eax+0x123bb5]', 0x5602d:'sar eax,0x18', 0x56033:'jle',
        0x56035:'eax,eax,0x42', 0x56048:'sar eax,0x10',
        0x5604f:'[eax+0x1725c]', 0x56059:'[esi+0x1192cd],0x10',
        0x56069:'call 0x25c88', 0x56072:'[edi+0x2]', 0x56075:'sar eax,0x10',
        0x5607a:'jl', 0x56085:'ebx,0x18'}),
    (0x2816c, 0x281a0, {0x28172:'eax,0x5', 0x2817c:'add eax,eax',
                        0x2818e:'[eax+0x4]', 0x28194:'sar ebx,0x10'}),
    (0x28219, 0x2825d, {
        0x28219:'[edx+0x32],0x4', 0x2821f:'[edi+0x4],bx',
        0x28223:'[ebp+0x4],bx', 0x2824f:'[edi+0x6],bx', 0x28259:'[ebp+0x6],bx'}),
    (0x28833, 0x28883, {
        0x28836:'sar edx,0x18', 0x28840:'[eax*2+0x124c3c]',
        0x28847:'sar ebx,0x10', 0x2884d:'jle', 0x2887e:'call 0x22eb4'}),
    (0x28de6, 0x28e49, {
        0x28dec:'eax,eax,0x42', 0x28def:'[eax+0x124c3e]',
        0x28df5:'sar eax,0x10', 0x28dfb:'jle', 0x28e44:'call 0x22eb4'}),
    (0x2831c, 0x28339, {0x28323:'dl,0x1', 0x28326:'jne',
                        0x2832b:'dec eax', 0x28334:'call 0x2815c'}),
    (0x283a4, 0x283c9, {0x283a4:'[eax*2+0x124c42],0x1',
                        0x283c4:'call 0x181b8'}),
    (0x18214, 0x18229, {0x18214:'eax,0x1f', 0x18224:'call 0x22eb4'}),
    (0x182b0, 0x1832d, {0x182b0:'[eax+0xed1dc],0xc000',
                        0x182e3:'eax,ebp,0x42', 0x182ec:'sar eax,0x10',
                        0x1831b:'dec eax', 0x18328:'call 0x2815c'}),
)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('previous', type=Path)
    p.add_argument('reader', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--objdump', default='objdump')
    p.add_argument('--inspect', action='store_true', help='local disassembly only')
    args = p.parse_args()
    if args.inspect:
        if not args.archive:
            p.error('--inspect requires --archive')
        static(args.archive, args.objdump, True, anchors=ANCHORS)
        return
    old, new = map(load_resource_library, (args.previous, args.reader))
    bind(old, new)
    synthetic(old, new)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        reference(old, new, args.archive)
        static(args.archive, args.objdump, False, anchors=ANCHORS)
        assert hashlib.sha256(args.archive.read_bytes()).digest() == before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
