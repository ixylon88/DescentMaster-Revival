#!/usr/bin/env python3
"""Independent signed-field oracle for raw weapon links and conditional visits."""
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
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_slot_identity import buf, record, static

LIMIT, WIDTH, MASK = 350, 264, (1 << 32) - 1
INACTIVE, INVALID, NOT_SAVED, FREE, PENDING, OCCUPIED, _, _, _, NONE = range(10)
PH_INVALID, PH_INACTIVE, OVERFLOW, STRAIGHT, UNKNOWN, RETAIN, COAST, SEARCH = range(8)
H_INVALID, H_INACTIVE, REPEAT, NEW_SLOT = range(4)
REF_NAMES = ('inactive', 'invalid', 'not saved', 'free', 'pending', 'occupied unverified',
             'signature mismatch', 'type changed', 'match', 'no reference')
PH_NAMES = ('invalid', 'inactive', 'overflow', 'straight', 'unresolved', 'retain', 'coast', 'search')
H_NAMES = ('invalid', 'inactive', 'repeat', 'new slot')
UNKNOWN_RESULT, FALSE_RESULT, TRUE_RESULT = range(3)


def bind(path):
    lib = load_resource_library(path)
    ref, phase, contact = (lib.dms_d1_weapon_reference, lib.dms_d1_tracking_phase,
                           lib.dms_d1_persistent_contact)
    u8 = C.POINTER(C.c_ubyte)
    ref.argtypes = [u8, C.c_uint, C.c_int, C.c_int, u8]
    phase.argtypes = [u8, C.c_uint, C.c_uint, C.c_int, C.c_ulong, C.c_ulong,
                      C.c_int, C.c_int]
    contact.argtypes = [u8, C.c_uint, C.c_uint, C.c_uint]
    ref.restype = phase.restype = contact.restype = C.c_int
    return lib, ref, phase, contact


def active(r):
    return r is not None and r[4] == 5 and r[10] == 9 and not r[13] & 2


def raw(r, at):
    return struct.unpack_from('<h', r, at)[0]


def signed(i):
    return i if i < 1 << 31 else i - (1 << 32)


def saved_ref(r, count, homing, which, target):
    if r is None or not 1 <= count <= LIMIT or homing not in (0, 1) or which not in (0, 1):
        return INVALID
    if not active(r) or (not homing if which == 0 else not r[156] & 32):
        return INACTIVE
    index = raw(r, 172 if which == 0 else 170)
    if index == -1:
        return NONE
    if not 0 <= index < LIMIT:
        return INVALID
    if index >= count:
        return NOT_SAVED
    if target is None:
        return INVALID
    if target[4] == 255:
        return FREE
    if target[13] & 2:
        return PENDING
    return OCCUPIED


def visit(r, i, count, homing, game, frame, coop, trackable):
    if (r is None or not 0 <= i < count <= LIMIT or homing not in (0, 1)
            or coop not in (0, 1) or trackable not in (0, 1, 2)
            or not 0 <= game <= MASK or not 0 <= frame <= MASK):
        return PH_INVALID
    if not active(r) or not homing:
        return PH_INACTIVE
    creation, = struct.unpack_from('<i', r, 166)
    threshold = creation + 8192
    if threshold > 2**31-1:
        return OVERFLOW
    if signed(game) <= threshold:
        return STRAIGHT
    goal = raw(r, 172)
    if goal != -1 and not 0 <= goal < LIMIT:
        return PH_INVALID
    if goal == -1 or coop:
        trackable = FALSE_RESULT
    if trackable == UNKNOWN_RESULT:
        return UNKNOWN
    if trackable == TRUE_RESULT:
        return RETAIN
    # XOR divisible by 4 iff the two low residues agree.
    return SEARCH if signed(frame) % 4 == i % 4 else COAST


def hit(r, count, idx, typ):
    if r is None or not 0 <= idx < count <= LIMIT or not 0 <= typ <= 255:
        return H_INVALID
    if not active(r) or not r[156] & 32 or typ not in (2, 4):
        return H_INACTIVE
    return REPEAT if raw(r, 170) == idx else NEW_SLOT


def sample(t=5, c=9, flags=0, persistent=1, last=-1, goal=-1, creation=0):
    r = record(t, 42, c, flags)
    r[11] = 1
    r[156] = 32 if persistent else 0
    struct.pack_into('<ihh', r, 166, creation, last, goal)
    return r


def check_ref(f, r, count, homing, which, target, stats):
    expect = saved_ref(r, count, homing, which, target)
    b = buf(r)
    got = f(b, count, homing, which, buf(target))
    assert got == expect, (got, expect)
    assert b is None or bytes(b) == r
    stats['reference comparisons'] += 1
    stats[('goal: ' if which == 0 else 'last hit: ') + REF_NAMES[got]] += 1


def check_phase(f, r, i, n, h, g, frame, coop, t, stats):
    expect = visit(r, i, n, h, g, frame, coop, t)
    b = buf(r)
    got = f(b, i, n, h, g, frame, coop, t)
    assert got == expect, (got, expect)
    assert b is None or bytes(b) == r
    stats['phase comparisons'] += 1
    stats['phase: ' + PH_NAMES[got]] += 1


def check_hit(f, r, n, i, t, stats):
    expect = hit(r, n, i, t)
    b = buf(r)
    got = f(b, n, i, t)
    assert got == expect, (got, expect)
    assert b is None or bytes(b) == r
    stats['contact comparisons'] += 1
    stats['contact: ' + H_NAMES[got]] += 1


def synthetic(ref, phase, contact):
    stats = Counter()
    indices = (-32768, -2, -1, 0, 1, 2, 349, 350, 32767)
    targets = (None, record(2, 11), record(4, 12), record(255, -1), record(2, 13, flags=2))
    for typ, ctrl, flags, persistent, h, index, target, which in product(
            (5, 2, 255), (9, 2), (0, 2), (0, 1), (0, 1),
            indices, targets, (0, 1)):
        r = sample(typ, ctrl, flags, persistent, index, index)
        check_ref(ref, r, 3, h, which, target, stats)
    for goal, creation, game, i, frame, coop, t in product(
            (-2, -1, 1, 349, 350), (-8192, -1, 0, 2**31-8193, 2**31-8192, 2**31-1),
            (-8193, -1, 0, 8191, 8192, 8193, 2**31-1), (0, 2, 349),
            (0, 1, 2, 3, 0xffffffff), (0, 1), (0, 1, 2)):
        r = sample(goal=goal, creation=creation)
        check_phase(phase, r, i, 350, 1, game & MASK, frame, coop, t, stats)
    for typ, ctrl, flags, persistent, last, idx, target_type in product(
            (5, 2, 255), (9, 2), (0, 2), (0, 1), indices, (0, 1, 349, 350),
            (2, 4, 5, 9, 255, 256)):
        check_hit(contact, sample(typ, ctrl, flags, persistent, last), 350, idx, target_type, stats)
    rng = random.Random(180)
    for _ in range(5000):
        r = sample(rng.choice((5, 5, 2, 255)), rng.choice((9, 9, 2)),
                   rng.choice((0, 0, 2)), rng.choice((0, 1)),
                   rng.choice(indices), rng.choice(indices),
                   rng.randint(-2**31, 2**31-1))
        n = rng.choice((0, 1, 3, 350, 351))
        idx = rng.choice((0, 1, 349, 350))
        h = rng.choice((0, 1, 2))
        check_ref(ref, r, n, h, rng.choice((0, 1, 2)), rng.choice(targets), stats)
        check_phase(phase, r, idx, n, h, rng.getrandbits(32),
                    rng.getrandbits(32), rng.choice((0, 1, 2)), rng.choice((0, 1, 2, 3)), stats)
        check_hit(contact, r, n, idx, rng.choice((2, 4, 5, 255, 256)), stats)
    # Explicit hypothetical A,A,B,A: compare after supplying new saved slot.
    r = sample(last=-1)
    for idx, expected in ((1, NEW_SLOT), (1, REPEAT), (2, NEW_SLOT), (1, NEW_SLOT)):
        assert hit(r, 3, idx, 2) == expected
        check_hit(contact, r, 3, idx, 2, stats)
        if expected == NEW_SLOT:
            struct.pack_into('<h', r, 170, idx)
    print('Synthetic:', dict(stats))


def profiles(lib, archive):
    seen, tables = set(), set()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'candidate.pig'
        for _, data in archive_entries(archive, lambda n: n.lower().endswith('.pig')):
            digest = hashlib.sha256(data).digest()
            if digest in seen:
                continue
            seen.add(digest)
            path.write_bytes(data)
            meta = PigMetadata()
            if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(meta)):
                continue
            n, = struct.unpack_from('<I', data, 57828)
            flags = tuple(int(data[57832+115*i+19] != 0) for i in range(n))
            assert n == meta.weapons and flags == tuple(meta.homing[:n])
            tables.add(flags)
    assert tables
    print('Distinct compatible homing tables:', len(tables))
    return tables


def reference(lib, ref, phase, archive):
    tables = profiles(lib, archive)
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
        n, start = cur.counted(LIMIT, WIDTH)
        recs = [data[start+i*WIDTH:start+(i+1)*WIDTH] for i in range(n)]
        game, = struct.unpack_from('<I', data, 5032+17)
        stats['exact candidate layouts'] += 1
        stats['saved slots'] += n
        for table in tables:
            for i, r in enumerate(recs):
                if active(r) and r[5] >= len(table):
                    stats['active resource unresolved'] += 1
                    continue
                h = table[r[5]] if active(r) else 0
                if active(r):
                    stats['active weapon visits'] += 1
                    stats['homing weapons'] += h
                    stats['persistent weapons'] += bool(r[156] & 32)
                for which, offset in ((0, 172), (1, 170)):
                    idx = raw(r, offset)
                    check_ref(ref, r, n, h, which, recs[idx] if 0 <= idx < n else None, stats)
                for frame in range(4):
                    check_phase(phase, r, i, n, h, game, frame, 0, UNKNOWN_RESULT, stats)
    assert stats['exact candidate layouts']
    print('Reference (compatible resource tables, hypothetical frame residues):', dict(stats))


# Matching executable code-object-relative instruction anchors.
ANCHORS = (
    (0xd09d, 0xd0e4, {0xd09d: '[ebp+0x4],0x5', 0xd0ab: '[ebp+0x9c]',
                      0xd0ba: '[ebp+0xaa],0xffff', 0xd0c3: 'eax,0x5',
                      0xd0d7: '[ebp+0x9c],dx', 0xd0de: '[ebp+0xa6],eax'}),
    (0xea67, 0xeafb, {0xea67: 'eax,0xffffffff', 0xea6a: 'je 0xeafb',
                      0xea70: 'ds:0x4a18,0x10', 0xea77: 'jne 0xeafb',
                      0xea86: 'edx,0xb4194', 0xeaa7: '[eax+0x136e30]',
                      0xeaaf: '[eax+0x136e3d],0x8', 0xeab8: '[edx+0x4],0x2',
                      0xeabe: '[edx+0xa5],0x0', 0xeae5: 'ds:0x4ea4',
                      0xeaeb: 'jl 0xeafb', 0xeaf4: 'call 0xe9d0'}),
    (0xee98, 0xeede, {0xee9f: 'call 0xea5c', 0xeea6: 'je 0xeeae',
                      0xeea8: 'eax,ecx', 0xeeb0: 'edx,0xb4194',
                      0xeec2: 'ds:0x4d0c', 0xeec8: 'xor edx,eax',
                      0xeeca: 'esi,0x4', 0xeed4: 'idiv esi',
                      0xeed8: 'jne 0xef92'}),
    (0xef2e, 0xef9b, {0xef2e: '[ebx+0xaa]', 0xef34: 'sar edx,0x10',
                      0xef40: '[eax*8+0xb4198]', 0xef67: '[ebx+0xaa]',
                      0xef6d: 'sar ecx,0x10', 0xef79: '[edx*8+0xb4198]',
                      0xef89: 'call 0xed04', 0xef92: 'eax,0xffffffff'}),
    (0xf1c5, 0xf200, {0xf1e0: 'call 0xeb08', 0xf1e5: 'ds:0x15d9b4,ax',
                      0xf1ed: 'ds:0x15d9b4', 0xf1f3: '[ebx+0xb4240],ax'}),
    (0xf40f, 0xf45b, {0xf40f: '[eax+0x1357bb],0x0', 0xf41c: '[ebp+0xa6]',
                      0xf428: 'eax,0x2000', 0xf42f: 'jge 0xf603',
                      0xf435: '[ebp+0xaa]', 0xf43e: 'sar edx,0x10',
                      0xf44b: '[ebp+0x9c],0xfb', 0xf456: 'call 0xee98'}),
    (0xf45b, 0xf501, {0xf461: 'ebx,eax', 0xf463: 'edx,eax',
                      0xf47a: 'cmp ebx,edi', 0xf4de: 'edx,0xffffffff',
                      0xf4e1: 'je 0xf603', 0xf4e7: 'eax,edx',
                      0xf4ee: 'esi,0xb4194', 0xf500: 'call 0x66fa3'}),
    (0xfd66, 0xfd85, {0xfd66: 'call 0xe308', 0xfd6d: 'eax,0xffffffff',
                      0xfd7b: '[eax*8+0xb4240],bx'}),
    (0x2aaa9, 0x2aae7, {0x2aaa9: '[edi+0x9c],0x20', 0x2aab0: 'je 0x2aade',
                         0x2aac6: '[edi+0xa8]', 0x2aacc: 'sar edx,0x10',
                         0x2aacf: 'cmp edx,eax', 0x2aad1: 'je 0x2ac68',
                         0x2aad7: '[edi+0xaa],ax', 0x2aade: '[edi+0xa2]',
                         0x2aae6: 'je 0x2ac68'}),
    (0x2b33d, 0x2b372, {0x2b33d: '[esi+0x9c],0x20', 0x2b344: 'je 0x2b372',
                         0x2b35a: '[esi+0xa8]', 0x2b360: 'sar edx,0x10',
                         0x2b363: 'cmp edx,eax', 0x2b365: 'je 0x2b48a',
                         0x2b36b: '[esi+0xaa],ax'}),
)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--objdump', default='objdump')
    a = p.parse_args()
    lib, ref, phase, contact = bind(a.library)
    synthetic(ref, phase, contact)
    if a.archive:
        before = hashlib.sha256(a.archive.read_bytes()).digest()
        reference(lib, ref, phase, a.archive)
        static(a.archive, a.objdump, False, anchors=ANCHORS)
        assert hashlib.sha256(a.archive.read_bytes()).digest() == before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
