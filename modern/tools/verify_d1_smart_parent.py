#!/usr/bin/env python3
"""Compare bounded Smart-source ancestry and child-row predicates with raw records."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import itertools
import os
from pathlib import Path
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_normal_profile import code_object, disassemble
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_life_death import Death, TYPES, oracle as impact_oracle, check_static
from verify_d1_explosion_bitmaps import BitmapMetadata
from verify_d1_streaming_positions import bitmap_fixture

LIMIT = 350
WIDTH = 264
U8 = C.c_ubyte * WIDTH


class Ancestry(C.Structure):
    _fields_ = [('edge', C.c_ushort * LIMIT)]


def bind(lib):
    lib.dms_d1_pig_metadata_with_life_death.argtypes = [C.c_char_p]+[C.POINTER(t) for t in TYPES]+[C.POINTER(Death)]
    lib.dms_d1_pig_metadata_with_life_death.restype = C.c_int
    lib.dms_d1_resource_smart_child_id.argtypes = [C.POINTER(PigMetadata), C.POINTER(Death), C.POINTER(C.c_ubyte)]
    lib.dms_d1_resource_smart_child_id.restype = C.c_uint
    lib.dms_d1_resource_smart_child.argtypes = [C.POINTER(PigMetadata), C.POINTER(BitmapMetadata), C.POINTER(Death), C.POINTER(C.c_ubyte), C.c_uint]
    lib.dms_d1_resource_smart_child.restype = C.c_int
    lib.dms_d1_smart_record.argtypes = [C.POINTER(Ancestry), C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_smart_record.restype = None
    lib.dms_d1_smart_chain.argtypes = [C.POINTER(Ancestry), C.c_uint, C.c_uint]
    lib.dms_d1_smart_chain.restype = C.c_int


def record(typ, parent, flags=0, oid=17, ctrl=9, life=0, owner=4):
    o = bytearray(WIDTH)
    o[4], o[5], o[10], o[13] = typ, oid, ctrl, flags
    struct.pack_into('<i', o, 90, life)
    struct.pack_into('<hh', o, 158, owner, parent)
    return o


def ancestry(lib, records):
    out = Ancestry()
    for i, r in enumerate(records):
        lib.dms_d1_smart_record(C.byref(out), i, U8.from_buffer_copy(r))
    return out


def raw_chain(records, source):
    visited = set()
    while 0 <= source < len(records) and source not in visited:
        visited.add(source)
        r = records[source]
        if r[4] == 255 or r[13] & 2:
            return False
        if r[4] != 5:
            return True
        source, = struct.unpack_from('<h', r, 160)
    return False


def chain_matrix(lib):
    stats = Counter()
    # All combinations of short graphs, each node may be a terminal,
    # recyclable slot or a weapon edge to any node or invalid link.
    options = [record(4, -1), record(255, -1), record(2, -1, 2)]
    options += [record(5, k) for k in (-1, 0, 1, 2, 3, 349, 350)]
    def trial(recs):
        graph = ancestry(lib, recs)
        for source in range(len(recs)):
            expected = raw_chain(recs, source)
            actual = bool(lib.dms_d1_smart_chain(C.byref(graph), len(recs), source))
            assert actual == expected
            stats['chain comparisons'] += 1
            stats['chain rejected'] += not actual
    for recs in itertools.product(options, repeat=3):
        trial(recs)
    rng = random.Random(20261215)
    for size in (1, 2, 10, 30, 350):
        for _ in range(20):
            trial([record(rng.choice((4, 5, 5, 5, 255)), rng.randrange(-1, size+1),
                          rng.choice((0, 0, 0, 2))) for _ in range(size)])
    path = [record(5, k+1) for k in range(LIMIT-1)]+[record(4, -1)]
    trial(path)
    path[-1] = record(5, 0)
    trial(path)
    return stats


def resource_matrix(lib, path, original):
    stats = Counter()
    for count, radius, hit in itertools.product((17, 19, 20, 29, 30), (0, 1, -1), (69, 255)):
        data = bytearray(original)
        struct.pack_into('<I', data, 57828, count)
        row = 57832+115*17
        data[row+7] = hit
        struct.pack_into('<i', data, row+109, radius)
        # Supply a valid chosen clip; leave all other metadata unchanged.
        struct.pack_into('<iiiIh', data, 22912+82*69, 100, 1, 1, 0, -1)
        data[22912+82*69+18:22912+82*69+78] = bytes(60)
        path.write_bytes(data)
        previous = [t() for t in TYPES]
        d = Death()
        if not lib.dms_d1_pig_metadata_with_life_death(os.fsencode(path), *map(C.byref, previous), C.byref(d)):
            stats['PIG rejected'] += 1
            continue
        stats['PIG accepted'] += 1
        m, _, v, _, _, _ = previous
        _, _, _, payload, _ = impact_oracle(data)
        for typ, ctrl, flags, life, oid, owner, parent, diff in itertools.product(
                (5, 11, 255), (0, 2, 9), (0, 2), (-1, 0x3fffffff),
                (17, 18), (4, 2, 260, -1), (-1, 0, 349, 350), (0, 4)):
            r = record(typ, parent, flags, oid, ctrl, life, owner)
            finite = ctrl != 2 and (life != 0x3fffffff or ctrl == 9 and oid < count and data[57832+115*oid+19])
            child = (19 if owner == 4 else 29) if typ != 255 and not flags & 2 and oid == 17 and radius and (typ == 5 or finite) else 0
            want = not child or child < count and payload(17, diff, parent)
            obj = U8.from_buffer_copy(r)
            got = lib.dms_d1_resource_smart_child_id(C.byref(m), C.byref(d), obj)
            actual = bool(lib.dms_d1_resource_smart_child(C.byref(m), C.byref(v), C.byref(d), obj, diff))
            assert got == child and actual == want
            stats['selector/payload comparisons'] += 1
            stats['selector/payload rejected'] += not actual
        assert path.read_bytes() == data
    return stats


def reference(lib, archive):
    # Only aggregate counts. Inputs are never extracted or published.
    before = hashlib.sha256(archive.read_bytes()).digest()
    pigs, saves = {}, {}
    for name, data in archive_entries(archive, lambda n: n.lower().endswith('.pig') or re.search(r'\.sg[0-9]$', n, re.I)):
        digest = hashlib.sha256(data).digest()
        if name.lower().endswith('.pig'):
            pigs[digest] = data
        elif data[:8] == b'DGSS\x07\0\0\0' and len(data) >= 5187 and data[5028:5032] == bytes(4):
            count, = struct.unpack_from('<I', data, 5183)
            if 1 <= count <= LIMIT and len(data) >= 5187 + count*WIDTH:
                saves[digest] = [data[5187+i*WIDTH:5187+(i+1)*WIDTH] for i in range(count)]
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'candidate.pig'
        n = 0
        for data in pigs.values():
            path.write_bytes(data)
            previous = [t() for t in TYPES]
            d = Death()
            if not lib.dms_d1_pig_metadata_with_life_death(os.fsencode(path), *map(C.byref, previous), C.byref(d)):
                continue
            n += 1
            print('Reference mutation matrix:', dict(resource_matrix(lib, path, data)), flush=True)
            m = previous[0]
            stats = Counter({'potential smart sources': 0, 'potential smart chain rejected': 0,
                             'potential smart child row absent': 0})
            print('Reference fixed child rows declared:', sum(i < m.weapons for i in (19,29)), 'of 2')
            for recs in saves.values():
                g = ancestry(lib, recs)
                stats['save tables'] += 1
                for i, r in enumerate(recs):
                    if r[4] != 5:
                        continue
                    expected = raw_chain(recs, i)
                    got = bool(lib.dms_d1_smart_chain(C.byref(g),len(recs),i))
                    assert got == expected
                    stats['weapon ancestry comparisons'] += 1
                    stats['weapon ancestry rejected (diagnostic only)'] += not got
                    cid = lib.dms_d1_resource_smart_child_id(C.byref(m),C.byref(d),U8.from_buffer_copy(r))
                    if cid:
                        stats['potential smart sources'] += 1
                        stats['potential smart chain rejected'] += not got
                        stats['potential smart child row absent'] += cid >= m.weapons
            print('Reference save-table diagnostic:', dict(stats), flush=True)
    assert n and hashlib.sha256(archive.read_bytes()).digest() == before
    print('Distinct compatible PIGs:', n, 'archive unchanged')


def static(archive, objdump, inspect):
    before = hashlib.sha256(archive.read_bytes()).digest()
    seen = set()
    for _, data in archive_entries(archive, lambda n: n.lower().endswith('.exe')):
        digest = hashlib.sha256(data).digest()
        if digest in seen or not check_static(data, objdump):
            continue
        seen.add(digest)
        with tempfile.TemporaryDirectory() as folder:
            p = Path(folder)/'code.bin'
            p.write_bytes(code_object(data)[3])
            if inspect:
                print(disassemble(p,objdump,0xfca0,0xffc4))
                print(disassemble(p,objdump,0xe308,0xe9d0))
            else:
                count = check_anchors(p,objdump)
                print('Verified smart anchors:', count)
    assert seen and hashlib.sha256(archive.read_bytes()).digest() == before
    print('Distinct matching executables:',len(seen),'archive unchanged')


def check_anchors(path,objdump):
    count = 0
    for lo, hi, checks in ANCHORS:
        found = {}
        for line in disassemble(path,objdump,lo,hi).splitlines():
            fields = line.split('\t')
            if len(fields) >= 3 and fields[0].strip().endswith(':'):
                found[int(fields[0].strip()[:-1],16)] = ' '.join(fields[2].split())
        for at, part in checks.items():
            assert part in found.get(at,''),(hex(at),part,found.get(at))
            count += 1
    return count


ANCHORS = (
    (0xe32b,0xe33c,{0xe32b:'0x7064',0xe331:'jl 0xe339',0xe333:'xor edi,edi'}),
    (0xe617,0xe667,{0xe617:'0x5',0xe625:'0x108',0xe62b:'0x5',
     0xe632:'jne 0xe667',0xe634:'0xb4232',0xe63a:'sar eax,0x10',
     0xe63d:'0x108',0xe645:'[ebp+0xa0]',0xe652:'[ebp+0x9e]',
     0xe659:'0xb4194',0xe665:'jmp 0xe625'}),
    (0xfcd8,0xfd8c,{0xfcea:'0xffffffff',0xfd66:'call 0xe308',0xfd6d:'0xffffffff'}),
    (0xfdb8,0xff2b,{0xfdb8:'[ebp+0x9c]',0xfdbe:'sar eax,0x10',
     0xfdcb:'0x11',0xfe11:'[edx+0x4],0x2',0xfe17:'[edx+0xa5],0x0',
     0xfe20:'[edx+0x4],0x4',0xfe2a:'[ebp+0x9e]',0xfe30:'sar eax,0x10',
     0xfe76:'0x108',0xfeb5:'0x960000',0xfec3:'call 0xe9d0',
     0xfef3:'0xf0',0xfefb:'0x1e',0xff25:'jle 0xfe0a'}),
    (0xff2b,0xffc0,{0xff32:'0x1',0xff3b:'0xffffffff',0xff40:'0x4',
     0xff4a:'0x13',0xff51:'0x1d',0xff60:'xor ecx,ecx',0xff62:'0x6',
     0xff88:'imul edx,ebx',0xff8d:'sar edx,0xf',0xff90:'0x13',
     0xff95:'[esp+edx*8]',0xffa9:'sar eax,0xf',0xffbb:'0x6'}),
)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--static-only',action='store_true')
    p.add_argument('--inspect',action='store_true',help='local disassembly diagnostics only')
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    if args.static_only:
        if not args.archive:
            p.error('--static-only requires --archive')
        static(args.archive,args.objdump,args.inspect)
        return
    lib=load_resource_library(args.reader)
    bind(lib)
    print('Synthetic:',dict(chain_matrix(lib)),flush=True)
    with tempfile.TemporaryDirectory() as folder:
        print('Synthetic:',dict(resource_matrix(lib,Path(folder)/'candidate.pig',bitmap_fixture())),flush=True)
    if args.archive:
        reference(lib,args.archive)


if __name__ == '__main__':
    main()
