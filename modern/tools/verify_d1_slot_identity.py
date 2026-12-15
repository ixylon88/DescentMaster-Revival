#!/usr/bin/env python3
"""Read-only signature/slot snapshot audit; no engine simulation or write gate."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from pathlib import Path
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_normal_profile import code_object, disassemble
from verify_d1_life_death import check_static

LIMIT, WIDTH = 350, 264
U8 = C.c_ubyte * WIDTH
STATES = ('inactive', 'invalid', 'not saved', 'free', 'pending',
          'occupied (identity unknown)', 'signature mismatch', 'type changed',
          'pair matches')


def bind(path):
    lib = C.CDLL(str(path.resolve()))
    lib.dms_d1_parent_identity.argtypes = [C.POINTER(C.c_ubyte), C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_explosion_identity.argtypes = [C.POINTER(C.c_ubyte), C.c_uint, C.c_uint, C.POINTER(C.c_ubyte)]
    lib.dms_d1_parent_identity.restype = lib.dms_d1_explosion_identity.restype = C.c_int
    lib.dms_d1_signature_max.argtypes = [C.c_ulong, C.POINTER(C.c_ubyte)]
    lib.dms_d1_signature_next.argtypes = [C.c_ulong]
    lib.dms_d1_signature_max.restype = lib.dms_d1_signature_next.restype = C.c_ulong
    return lib


def record(typ, signature, ctrl=0, flags=0):
    rec = bytearray(WIDTH)
    struct.pack_into('<i', rec, 0, signature)
    rec[4], rec[10], rec[13] = typ, ctrl, flags
    return rec


def parent(rec, typ, index, signature):
    struct.pack_into('<hhi', rec, 158, typ, index, signature)
    return rec


def explosion(rec, spawn, delete, target):
    struct.pack_into('<iih', rec, 158, spawn, delete, target)
    return rec


def at(records, index):
    return records[index] if 0 <= index < len(records) else None


def raw_slot(records, index):
    if not 0 <= index < LIMIT:
        return 'invalid'
    if index >= len(records):
        return 'not saved'
    target = records[index]
    if target[4] == 255:
        return 'free'
    if target[13] & 2:
        return 'pending'
    return 'occupied (identity unknown)'


def raw_parent(records, source):
    if source[4] == 255 or source[10] != 9 or source[13] & 2:
        return 'inactive'
    typ, index, signature = struct.unpack_from('<hhi', source, 158)
    state = raw_slot(records, index)
    if state != 'occupied (identity unknown)':
        return state
    target = records[index]
    if struct.unpack_from('<i', target)[0] != signature:
        return 'signature mismatch'
    return 'pair matches' if target[4] == typ else 'type changed'


def raw_explosion(records, i):
    source = records[i]
    spawn, delete, index = struct.unpack_from('<iih', source, 158)
    if source[4] == 255 or source[10] != 2 or source[13] & 2 or max(spawn, delete) < 0:
        return 'inactive'
    if not 0 <= index < len(records) or index == i:
        return 'invalid'
    return raw_slot(records, index)


def buf(rec):
    return None if rec is None else U8.from_buffer_copy(rec)


def evaluate(lib, recs, stats):
    values = [struct.unpack_from('<i', r)[0] for r in recs if r[4] != 255]
    maximum = max([0] + values)
    expected_next = maximum + 1 if maximum < 0x7fffffff else 0
    actual = 0
    for r in recs:
        actual = lib.dms_d1_signature_max(actual, buf(r))
    assert actual == maximum and lib.dms_d1_signature_next(actual) == expected_next
    stats['counter comparisons'] += 1
    stats['occupied negative signatures'] += sum(v < 0 for v in values)
    stats['duplicate occupied signatures (excess records)'] += len(values) - len(set(values))
    stats['unrepresentable next counter'] += not expected_next
    stats['saved slots'] += len(recs)
    stats['free slots'] += sum(r[4] == 255 for r in recs)
    first_free = next((i for i in range(LIMIT) if i >= len(recs) or recs[i][4] == 255), None)
    for i, src in enumerate(recs):
        index = struct.unpack_from('<h', src, 160)[0]
        expected = raw_parent(recs, src)
        got = STATES[lib.dms_d1_parent_identity(buf(src), len(recs), buf(at(recs, index)))]
        assert got == expected
        stats['parent comparisons'] += 1
        if expected != 'inactive':
            stats['parent: ' + expected] += 1
            signature = struct.unpack_from('<i', src, 162)[0]
            own_signature = struct.unpack_from('<i', src)[0]
            stats['parent signature >= own signature'] += signature >= own_signature
            if expected not in ('pair matches', 'type changed', 'invalid'):
                stats['stale parent signature >= reconstructed next'] += bool(expected_next and signature >= expected_next)
                stats['first allocation pair coincidence (conditional)'] += bool(expected_next and signature == expected_next and index == first_free)
        index = struct.unpack_from('<h', src, 166)[0]
        expected = raw_explosion(recs, i)
        got = STATES[lib.dms_d1_explosion_identity(buf(src), len(recs), i, buf(at(recs, index)))]
        assert got == expected
        stats['explosion comparisons'] += 1
        if expected != 'inactive':
            stats['explosion: ' + expected] += 1
            spawn, delete = struct.unpack_from('<ii', src, 158)
            stats['scheduled spawn'] += spawn >= 0
            stats['scheduled delete'] += delete >= 0
            if expected == 'occupied (identity unknown)':
                stats['occupied target exploding flag'] += bool(recs[index][13] & 1)
    return expected_next


def synthetic(lib):
    stats = Counter()
    rng = random.Random(20261216)
    sigs = [-2147483648, -1, 0, 1, 2, 41, 42, 43, 2147483646, 2147483647]
    for size in (1, 2, 4, 16, 350):
        for _ in range(80):
            recs = []
            for i in range(size):
                src = record(rng.choice((1, 2, 4, 5, 12, 255)), rng.choice(sigs),
                             rng.choice((0, 2, 9)), rng.choice((0, 0, 1, 2)))
                target = rng.choice((-32768, -1, 0, i, size-1, size, 349, 350, 32767))
                if src[10] == 9:
                    parent(src, rng.choice((-1, 2, 4, 5, 12)), target, rng.choice(sigs))
                elif src[10] == 2:
                    explosion(src, rng.choice((-2, -1, 0, 1, 2147483647)),
                              rng.choice((-2, -1, 0, 1, 2147483647)), target)
                recs.append(src)
            evaluate(lib, recs, stats)
    # Isolated artificial witness: stored parent signature 42, while weapon
    # signature is 41. This violates ordinary monotonic creation order.
    # Restored freelist starts with slot 1; next signature is 42.
    w = parent(record(5, 41, 9), 2, 1, 42)
    before = [record(4, 0), record(255, -1), w]
    assert raw_parent(before, w) == 'free'
    assert evaluate(lib, before, stats) == 42
    assert raw_parent([before[0], record(2, 42), w], w) == 'pair matches'
    evaluate(lib, [before[0], record(2, 42), w], stats)
    # This is an artificial saved pair, not a claim of a reachable game event.
    print('Synthetic (includes artificial restore-pair alias):', dict(stats))


def reference(lib, archive):
    stats, seen = Counter(), set()
    for _, data in archive_entries(archive, lambda n: bool(re.search(r'\.sg[0-9]$', n, re.I))):
        digest = hashlib.sha256(data).digest()
        if digest in seen:
            continue
        seen.add(digest)
        matches = probe(data)
        if len(matches) != 1 or matches[0] is None:
            continue
        cur = Cursor(data, FIXED_END)
        count, start = cur.counted(LIMIT, WIDTH)
        recs = [data[start+i*WIDTH:start+(i+1)*WIDTH] for i in range(count)]
        evaluate(lib, recs, stats)
        stats['exact candidate layouts'] += 1
    assert stats['exact candidate layouts']
    print('Reference (layout candidates only):', dict(stats))


# Code-object relative instruction checks; no executable bytes in repository.
ANCHORS = (
    (0xcac0, 0xcb15, {
        0xcac5: 'edi,0x15e', 0xcada: '[ebx+0xb4198],0xff',
        0xcae3: 'dec edi', 0xcae4: '[edx+0xcaafe],ax',
        0xcaf8: 'sub ebx,0x108', 0xcafe: 'dec eax',
        0xcb03: '0x4e14,edi', 0xcb09: '0x4e18,esi'}),
    (0xcc14, 0xcc9d, {
        0xcc25: 'ds:0x4e14', 0xcc2b: 'ebx,0x15e',
        0xcc31: 'jl 0xcc3a', 0xcc33: 'ebx,0xffffffff',
        0xcc3a: '[ebx*2+0xcaafe]', 0xcc41: '[ebx+0x1]',
        0xcc44: 'sar esi,0x10', 0xcc47: 'ds:0x4e14,eax'}),
    (0xcf28, 0xcf94, {
        0xcf28: 'call 0xcc14', 0xcf33: 'eax,0xffffffff',
        0xcf36: 'je 0xd118', 0xcf44: 'ebx,0x108',
        0xcf53: 'call 0x5a850', 0xcf58: 'eax,ds:0x4e3c',
        0xcf61: '[ebp+0x0],eax', 0xcf83: 'inc eax',
        0xcf8f: 'ds:0x4e3c,eax'}),
    (0xd1b4, 0xd1d9, {
        0xd1ba: '[ecx+0x4],0xff', 0xd1be: 'dec ebp',
        0xd1bf: '[ecx],0xffffffff', 0xd1cb: '[ebp*2+0xcab00],si',
        0xd1d3: '0x4e14,ebp'}),
    (0xe1a0, 0xe29d, {
        0xe1cd: 'sar eax,0x10', 0xe1d0: 'cmp eax,edx',
        0xe1d9: '[ecx+0xb4236]', 0xe1df: '[eax*8+0xb4194]',
        0xe1e6: 'jne 0xe213', 0xe1fd: 'eax,0x20000',
        0xe230: 'cmp eax,ebx', 0xe23f: '[eax*8+0xb4194]',
        0xe277: '[ebx+0xb4236]', 0xe27d: '[eax+0xb4236]'}),
    (0xe5e8, 0xe667, {
        0xe5f8: '[ebp+0x9e],dx', 0xe5ff: '[eax*8+0xb4194]',
        0xe606: '[ebp+0xa2],edx', 0xe610: '[ebp+0xa0],dx',
        0xe645: '[ebp+0xa0],ax', 0xe65f: '[ebp+0xa2],edx'}),
    (0x17e48, 0x17e98, {
        0x17e6b: 'idiv ecx', 0x17e6d: '[ebx+0xa2],0xffffffff',
        0x17e77: '[ebx+0x9e],0x0', 0x17e84: '[ebx+0xa6],ax',
        0x17e92: 'or cl,0x1'}),
    (0x17f63, 0x17fbf, {
        0x17f6e: '[edx+0x9e]', 0x17f7a: '[edx+0xa6],0x0',
        0x17f98: 'sar eax,0x10', 0x17f9b: 'cmp eax,ecx',
        0x17fad: 'ebp,0xb4194', 0x17fba: 'call 0x17cf0'}),
    (0x180eb, 0x18169, {
        0x180f5: 'sar eax,1', 0x180fc: '[eax+0xa2],edx',
        0x18119: '[edx+0xa6],ax', 0x18124: 'call 0x17dc0',
        0x18134: '[edx+0xa2]', 0x1813c: '[edx+0xa4]',
        0x18142: 'sar eax,0x10', 0x18154: 'add eax,edx',
        0x1815a: '[edx+0xa2],0xffffffff', 0x18164: 'call 0x17dc0'}),
    (0x5a152, 0x5a245, {
        0x5a152: 'xor edi,edi', 0x5a15a: '0x4e3c,edi',
        0x5a1a5: 'cmp cl,0xff', 0x5a1a8: 'je 0x5a1fe',
        0x5a1ed: 'edi,DWORD PTR ds:0x4e3c', 0x5a1f3: '[ebx]',
        0x5a1f5: 'cmp eax,edi', 0x5a1f7: 'jle 0x5a1fe',
        0x5a1f9: 'ds:0x4e3c,eax', 0x5a21b: 'call 0xcac0',
        0x5a237: 'inc esi', 0x5a23a: '0x4e3c,esi'}),
)


def static(archive, objdump, inspect, anchors=ANCHORS):
    seen = set()
    for _, data in archive_entries(archive, lambda n: n.lower().endswith('.exe')):
        digest = hashlib.sha256(data).digest()
        if digest in seen or not check_static(data, objdump):
            continue
        seen.add(digest)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.bin'
            path.write_bytes(code_object(data)[3])
            if inspect:
                print(disassemble(path, objdump))
                continue
            count = 0
            for low, high, checks in anchors:
                listing = {}
                for line in disassemble(path, objdump, low, high).splitlines():
                    fields = line.split('\t')
                    if len(fields) >= 3 and fields[0].strip().endswith(':'):
                        listing[int(fields[0].strip()[:-1], 16)] = ' '.join(fields[2].split())
                for addr, expected in checks.items():
                    assert expected in listing.get(addr, ''), (hex(addr), expected, listing.get(addr))
                    count += 1
            print('Verified static anchors:', count)
    assert seen
    print('Distinct matching executable profiles:', len(seen))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--objdump', default='objdump')
    p.add_argument('--inspect', action='store_true', help='local disassembly only; do not publish output')
    args = p.parse_args()
    lib = bind(args.library)
    synthetic(lib)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        reference(lib, args.archive)
        static(args.archive, args.objdump, args.inspect)
        assert hashlib.sha256(args.archive.read_bytes()).digest() == before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
