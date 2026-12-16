#!/usr/bin/env python3
"""Compare player weapon route/availability evidence against signed Python fields."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from itertools import product
import os
from pathlib import Path
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_slot_identity import static
from verify_d1_streaming_positions import bitmap_fixture

PLAYER = 0x13BD
BASE, WIDTH = 57832, 115
BILL = (0, 11, 12, 13, 14, 8, 15, 16, 17, 18, 9, 16)


class Rows(C.Structure):
    _fields_ = [('raw', C.c_ubyte * 300)]


class Evidence(C.Structure):
    _fields_ = [('bill', C.c_ubyte), ('requested', C.c_ubyte),
                ('constructor', C.c_ubyte), ('availability', C.c_ubyte),
                ('flags', C.c_ubyte)]


def bind(path):
    lib = load_resource_library(path)
    reader = lib.dms_d1_pig_metadata_with_player_weapons
    reader.argtypes = [C.c_char_p, C.POINTER(PigMetadata), C.POINTER(Rows)]
    reader.restype = C.c_int
    fn = lib.dms_d1_player_weapon_evidence
    fn.argtypes = [C.POINTER(PigMetadata), C.POINTER(Rows),
                   C.POINTER(C.c_ubyte), C.c_uint, C.c_uint,
                   C.POINTER(Evidence)]
    fn.restype = C.c_int
    return lib, reader, fn


def raw_rows(data):
    return b''.join(data[BASE+i*WIDTH+13:BASE+i*WIDTH+15]
                    + data[BASE+i*WIDTH+23:BASE+i*WIDTH+31]
                    for i in range(30))


def expected(n, rows, p, action, difficulty):
    if n > 30 or action >= 12 or difficulty >= 5:
        return False, (255, 255, 255, 0, 0)
    bill = BILL[action]
    projectile = {0: p[42], 2: 20}.get(action, bill)
    count, used, cost, wait = struct.unpack_from('<bbii', rows, 10*bill)
    energy, = struct.unpack_from('<i', p, 32)
    flags = (bill < n) + 2*(projectile < n) + 4*(projectile < 30)
    avail = 0
    if action < 10 and count > 0:
        flags |= 8
    if action != 10 and wait > 0:
        flags |= 16
    if action == 10:
        first = energy > 0
    else:
        secondary = action >= 5
        slot = 2 if action == 11 else action % 5
        ammo, = struct.unpack_from('<H', p, (58 if secondary else 48)+2*slot)
        owns = bool(p[47 if secondary else 46] & 1 << slot)
        ammo_ok = ammo >= used
        if action < 10:
            avail = owns + 2*(max(0, energy) >= cost) + 4*ammo_ok
            if (avail == 7 if secondary else avail & 5 == 5):
                flags |= 64
        if secondary:
            first = ammo > 0
        else:
            discounted = cost * (difficulty + 2) // 4 if difficulty < 2 else cost
            first = energy >= discounted or action == 1 and ammo_ok
    flags |= 32*first
    return True, (bill, projectile, projectile if projectile < n else 0, avail, flags)


def compare(fn, m, rows, p, action, diff, stats):
    raw = bytes(rows)
    pred, expected_evidence = expected(m.weapons, raw, p, action, diff)
    saved = (C.c_ubyte*116).from_buffer_copy(p)
    out = Evidence()
    C.memset(C.byref(out), 255, C.sizeof(out))
    observed = bool(fn(C.byref(m), C.byref(rows), saved, action, diff, C.byref(out)))
    evidence = tuple(bytes(out))
    assert (observed, evidence) == (pred, expected_evidence), (action, diff, observed, evidence, expected_evidence)
    assert bytes(saved) == p and bytes(rows) == raw
    stats['route comparisons'] += 1
    if not pred:
        stats['invalid inputs'] += 1
        return
    flags = out.flags
    stats['undeclared bill'] += not bool(flags & 1)
    stats['raw projectile outside physical table'] += not bool(flags & 4)
    stats['physical but undeclared projectile'] += bool(flags & 4) and not bool(flags & 2)
    stats['first branch condition'] += bool(flags & 32)
    if action < 10:
        stats['selectable and first tests differ'] += bool(flags & 64) != bool(flags & 32)


def read_table(lib, reader, path, data, stats):
    path.write_bytes(data)
    old, m, rows = PigMetadata(), PigMetadata(), Rows()
    C.memset(C.byref(rows), 255, C.sizeof(rows))
    encoded = os.fsencode(path)
    a = lib.dms_d1_pig_metadata(encoded, C.byref(old))
    b = reader(encoded, C.byref(m), C.byref(rows))
    assert a == b and bytes(old) == bytes(m) and path.read_bytes() == data
    stats['PIG comparisons'] += 1
    if not b:
        assert bytes(rows) == bytes(C.sizeof(rows))
        stats['PIG rejected'] += 1
        return None
    assert bytes(rows) == raw_rows(data)
    stats['physical rows compared'] += 30
    return m, rows


def synthetic(lib, reader, fn):
    stats = Counter()
    rng = random.Random(540180)
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'fixture.pig'
        original = bitmap_fixture()
        for n in (0, 1, 19, 21, 28, 30, 31):
            data = bytearray(original)
            struct.pack_into('<I', data, BASE-4, n)
            for i in range(30):
                struct.pack_into('<bb', data, BASE+i*WIDTH+13, i-10, 10-i)
                struct.pack_into('<ii', data, BASE+i*WIDTH+23, i*65536-600000, 2*i-1)
            result = read_table(lib, reader, path, bytes(data), stats)
            if result is None:
                continue
            m, rows = result
            for level, action, diff in product(range(256), range(12), range(5)):
                p = bytearray(116)
                p[42] = level
                p[46:48] = bytes((rng.randrange(256), rng.randrange(256)))
                struct.pack_into('<i', p, 32, rng.choice((-2**31, -1, 0, 1, 32768, 65536, 2**31-1)))
                struct.pack_into('<10H', p, 48, *(rng.choice((0, 1, 2, 127, 255, 65535)) for _ in range(10)))
                compare(fn, m, rows, bytes(p), action, diff, stats)
        read_table(lib, reader, path, bytes(original[:BASE+14]), stats)
    m, rows = PigMetadata(), Rows()
    m.weapons = 30
    for _ in range(8000):
        p = bytearray(116)
        p[42] = rng.randrange(256)
        p[46:48] = bytes((rng.randrange(256),rng.randrange(256)))
        action, diff = rng.randrange(13), rng.randrange(6)
        i = BILL[action] if action < 12 else 0
        cost = rng.choice((-2**31, -65537, -3, -1, 0, 1, 3, 65537, 2**31-1))
        struct.pack_into('<bbii', rows.raw, i*10, rng.choice((-128,-1,0,1,127)),
                         rng.choice((-128,-1,0,1,127)), cost, rng.choice((-1,0,1)))
        energy = rng.choice((-2**31,-1,0,1,cost,max(-2**31,cost-1),min(2**31-1,cost+1),2**31-1))
        struct.pack_into('<i', p, 32, energy)
        struct.pack_into('<10H', p, 48, *(rng.choice((0,1,127,128,65535)) for _ in range(10)))
        compare(fn, m, rows, bytes(p), action, diff, stats)
    # Exact signed difficulty boundary, including negative rounding.
    for cost, diff in product((-2**31,-65537,-3,-1,0,1,3,65537,2**31-1),range(5)):
        struct.pack_into('<bbii',rows.raw,0,1,0,cost,1)
        threshold = cost*(diff+2)//4 if diff < 2 else cost
        for energy in (max(-2**31,threshold-1),threshold,min(2**31-1,threshold+1)):
            p = bytearray(116)
            p[46] = 1
            struct.pack_into('<i',p,32,energy)
            compare(fn,m,rows,bytes(p),0,diff,stats)
    print('Synthetic:', dict(stats))


def reference(lib, reader, fn, archive):
    pigs, tables, saves, stats = set(), {}, set(), Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'reference.pig'
        for _, data in archive_entries(archive, lambda n: n.lower().endswith('.pig')):
            digest = hashlib.sha256(data).digest()
            if digest in pigs:
                continue
            pigs.add(digest)
            result = read_table(lib, reader, path, data, stats)
            if result is not None:
                m, rows = result
                tables[(m.weapons, bytes(rows))] = result
    assert tables
    print('Distinct compatible player cost tables:', len(tables))
    for _, data in archive_entries(archive, lambda n: bool(re.search(r'\.sg[0-9]$', n, re.I))):
        digest = hashlib.sha256(data).digest()
        if digest in saves:
            continue
        saves.add(digest)
        match = probe(data)
        if len(match) != 1 or match[0] is None:
            continue
        p = data[PLAYER:PLAYER+116]
        primary,secondary,diff = struct.unpack_from('<BBI',data,PLAYER+116)
        stats['exact candidate layouts'] += 1
        stats['selected slot outside range'] += primary >= 5 or secondary >= 5
        stats['laser level outside ordinary range'] += p[42] > 3
        stats['selected laser outside ordinary range'] += primary == 0 and p[42] > 3
        for m, rows in tables.values():
            for action in range(12):
                compare(fn, m, rows, p, action, diff, stats)
            if primary < 5 and secondary < 5 and diff < 5:
                for action in (primary,secondary+5):
                    _,e = expected(m.weapons,bytes(rows),p,action,diff)
                    stats['selected slot comparisons'] += 1
                    stats['selected without ownership'] += not bool(e[3]&1)
                    stats['selected not immediately selectable'] += not bool(e[4]&64)
                    stats['selected first branch condition'] += bool(e[4]&32)
    assert stats['exact candidate layouts']
    print('Reference (compatible tables; not matched runtime pairs):', dict(stats))


ANCHORS = (
    (0xe321,0xe339,{0xe327:'test ecx,ecx',0xe32b:'ds:0x7064',0xe333:'xor edi,edi',0xe335:'[esp+0x30],edi'}),
    (0xf1ad,0xf1be,{0xf1ad:'[esp+0x228],0x73',0xf1b5:'[eax+0x1357bb],0x0'}),
    (0xf24d,0xf2ca,{0xf24d:'ds:0x135bca',0xf294:'test esi,esi',0xf296:'jle 0xf2fb',0xf2b9:'edx,0x9'}),
    (0xf6a7,0xf6f6,{0xf6a7:'[ebx+0x703d]',0xf6bc:'[ebp+0x1357bf]',0xf6c2:'ecx,0x2',0xf6de:'imul edx',0xf6e0:'shrd eax,edx,0x10',0xf6ef:'sar eax,0x18'}),
    (0xf744,0xf774,{0xf744:'[esi+0x20]',0xf747:'jle 0xf774',0xf749:'0x136523,0x1',0xf750:'jne 0xf889',0xf75e:'[esi+eax*2+0x30]',0xf76c:'cmp eax,edx',0xf76e:'jl 0xf889'}),
    (0xf7a4,0xf835,{0xf7ab:'[ebx+0x136e4a]',0xf813:'call 0xf8b4',0xf81c:'imul edx,edi',0xf829:'sar ebx,0x18',0xf831:'idiv ebx'}),
    (0xf913,0xf975,{0xf919:'edx,ebx',0xf921:'call 0xf208',0xf933:'edx,edi',0xf93c:'[esp+0x14],0x1',0xf94b:'ebx,0x2',0xf961:'ebx,0x3'}),
    (0xfa64,0xfabf,{0xfa71:'edx,0x14',0xfa8f:'edx,0x14',0xfaad:'edx,0x14'}),
    (0x10023,0x10067,{0x10023:'[eax+0x136e5a]',0x1002a:'test bx,bx',0x1002d:'jbe 0x10257',0x10033:'[edx+0x7042]',0x10041:'dec ecx',0x1005f:'[edx+0x1357c3]'}),
    (0x100a2,0x10168,{0x100a2:'edx,0x8',0x100e6:'edx,0x10',0x10107:'edx,0xf',0x1013a:'edx,0x11'}),
    (0x2d7c3,0x2d882,{0x2d7cf:'[edx+0x136e40],eax',0x2d802:'[ebx+0x703d]',0x2d811:'[ebp+0x136e4e]',0x2d83c:'[ecx+edx*1+0x136e50]',0x2d84d:'sar edx,0x18',0x2d854:'or al,0x4',0x2d87f:'or al,0x2'}),
    (0x2d892,0x2d908,{0x2d892:'[ebx+0x7042]',0x2d8a1:'[ebp+0x136e4f]',0x2d8c8:'[edx+0x136e5a]',0x2d8df:'or al,0x4',0x2d906:'or al,0x2'}),
    (0x529c,0x52d6,{0x52ab:'ch,0x2',0x52b0:'0x136522,ch',0x52c9:'call 0xffe4',0x52d0:'0x136522,dl'}),
    (0x2db6d,0x2dbd4,{0x2db72:'dec esi',0x2db77:'esi,0x4',0x2db7c:'esi,0x4',0x2db7f:'je 0x2dbc9',0x2db89:'cmp esi,eax',0x2dbcb:'jne 0x2db72'}),
)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--objdump', default='objdump')
    args = p.parse_args()
    lib, reader, fn = bind(args.library)
    synthetic(lib, reader, fn)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        reference(lib, reader, fn, args.archive)
        static(args.archive,args.objdump,False,anchors=ANCHORS)
        assert hashlib.sha256(args.archive.read_bytes()).digest() == before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
