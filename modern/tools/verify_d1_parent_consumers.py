#!/usr/bin/env python3
"""Compare raw ownership-evidence predicates; never simulate gameplay."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from itertools import combinations, product
from pathlib import Path
import random
import struct
import re

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from verify_d1_slot_identity import buf, record, parent, static

LIMIT, WIDTH = 350, 264
ACTIVE, STORED_PLAYER, LOCAL_INDEX, LOCAL_SIGNATURE, SLOT_SAVED, CURRENT_PLAYER, CURRENT_ID_LOCAL, CURRENT_SIGNATURE, CURRENT_TYPE, CURRENT_FREE, CURRENT_PENDING, CURRENT_ROBOT = (1 << i for i in range(12))
PAIR_ACTIVE, SAME_WEAPON, SAME_INDEX, SAME_SIGNATURE = (1 << i for i in range(4))


def bind(path):
    lib = C.CDLL(str(path.resolve()))
    evidence = lib.dms_d1_parent_consumer_evidence
    evidence.argtypes = [C.POINTER(C.c_ubyte), C.c_uint, C.POINTER(C.c_ubyte),
                         C.c_uint, C.c_uint, C.c_ulong]
    evidence.restype = C.c_uint
    pair = lib.dms_d1_weapon_pair_evidence
    pair.argtypes = [C.POINTER(C.c_ubyte), C.POINTER(C.c_ubyte)]
    pair.restype = C.c_uint
    return evidence, pair


def weapon(r):
    return r is not None and r[4] == 5 and r[10] == 9 and not r[13] & 2


def ownership(r):
    return struct.unpack_from('<hhi', r, 158)


def oracle(r, n, t, local, pid, sig):
    if not weapon(r) or not 0 <= local < n <= LIMIT or not 0 <= pid <= 255 or not 0 <= sig <= 0xffffffff:
        return 0
    typ, idx, rawsig = ownership(r)
    signed_sig = C.c_int32(sig).value
    tests = {ACTIVE: True, STORED_PLAYER: typ == 4,
             LOCAL_INDEX: idx == local, LOCAL_SIGNATURE: rawsig == signed_sig}
    if 0 <= idx < n and t is not None:
        tests.update({SLOT_SAVED: True, CURRENT_PLAYER: t[4] == 4,
                      CURRENT_ID_LOCAL: t[5] == pid,
                      CURRENT_SIGNATURE: struct.unpack_from('<i', t)[0] == rawsig,
                      CURRENT_TYPE: t[4] == typ, CURRENT_FREE: t[4] == 255,
                      CURRENT_PENDING: bool(t[13] & 2), CURRENT_ROBOT: t[4] == 2})
    return sum(bit for bit, result in tests.items() if result)


def pair_oracle(a, b):
    if not weapon(a) or not weapon(b):
        return 0
    _, ai, asig = ownership(a)
    _, bi, bsig = ownership(b)
    return 1 + 2 * (a[5] == b[5]) + 4 * (ai == bi) + 8 * (asig == bsig)


def check(f, r, n, t, local, pid, sig, stats):
    expected = oracle(r, n, t, local, pid, sig)
    got = f(buf(r), n, buf(t), local, pid, sig)
    assert got == expected, (expected, got)
    stats['consumer comparisons'] += 1
    if got & ACTIVE:
        stats['active source visits'] += 1
        stats['stored player vs local index differ'] += bool(got & STORED_PLAYER) != bool(got & LOCAL_INDEX)
        stats['local index vs local signature differ'] += bool(got & LOCAL_INDEX) != bool(got & LOCAL_SIGNATURE)
        if got & SLOT_SAVED:
            stats['available slot'] += 1
            stats['stored vs current player differ'] += bool(got & STORED_PLAYER) != bool(got & CURRENT_PLAYER)
            stats['current id local without player type'] += bool(got & CURRENT_ID_LOCAL and not got & CURRENT_PLAYER)
            stats['current signature differs'] += not bool(got & CURRENT_SIGNATURE)
            stats['raw free slot'] += bool(got & CURRENT_FREE)
            stats['raw pending slot'] += bool(got & CURRENT_PENDING)
        else:
            stats['no current slot evidence'] += 1


def check_pair(f, a, b, stats):
    got = f(buf(a), buf(b))
    assert got == pair_oracle(a, b)
    stats['pair comparisons'] += 1
    if got & PAIR_ACTIVE:
        stats['active pair visits'] += 1
        shortcut = got & (SAME_WEAPON | SAME_INDEX) == SAME_WEAPON | SAME_INDEX
        same_signature = bool(got & SAME_SIGNATURE)
        stats['same id/index but different parent signature'] += shortcut and not same_signature
        stats['same signature but not same id/index'] += same_signature and not shortcut


def with_id(r, num):
    r[5] = num
    return r


def synthetic(f, pair):
    stats = Counter()
    targets = [None, with_id(record(4, 42), 0), with_id(record(4, 43), 1),
               with_id(record(2, 43), 0), with_id(record(12, 42), 0),
               with_id(record(255, -1), 0), with_id(record(4, 42, flags=2), 0)]
    for typ, ctrl, flags, pt, idx, sig, t, local in product(
            (5, 2, 255), (9, 2), (0, 2), (-1, 2, 4, 5, 12, 255),
            (-1, 0, 1, 2, 3, 349, 350), (-1, 0, 42, 43), targets, (0, 1)):
        r = parent(record(typ, 101, ctrl, flags), pt, idx, sig)
        check(f, r, 3, t, local, 0, 42, stats)
    variants = [with_id(parent(record(t, 50, ctrl, flags), pt, index, sig), wid)
                for t, ctrl, flags, pt, index, sig, wid in product(
                    (5, 2), (9, 2), (0, 2), (2, 4),
                    (-1, 0, 349), (-1, 42), (7, 8))]
    for a, b in product(variants, repeat=2):
        check_pair(pair, a, b, stats)
    rng = random.Random(179)
    for _ in range(5000):
        n = rng.choice((0, 1, 2, 350, 351))
        local = rng.choice((0, 1, 349, 350))
        pid = rng.choice((0, 1, 255, 256))
        sig = rng.choice((0, 42, 43, 0x7fffffff, 0x80000000, 0xffffffff))
        r = parent(record(rng.choice((5, 5, 2, 255)), 101,
                          rng.choice((9, 9, 2)), rng.choice((0, 0, 2))),
                   rng.choice((-1, 2, 4, 12)), rng.choice((-32768, -1, 0, 1, 349, 350, 32767)),
                   rng.choice((-2147483648, -1, 0, 42, 43, 2147483647)))
        check(f, r, n, rng.choice(targets), local, pid, sig, stats)
    print('Synthetic (including deliberately inconsistent states):', dict(stats))


def reference(f, pair, archive):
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
        # Normal single-player restore; player.objnum is at prefix+37.
        local, = struct.unpack_from('<i', data, 5032+37)
        if not 0 <= local < count or recs[local][4:6] != bytes((4, 0)):
            stats['unresolved local player layout'] += 1
            continue
        sig, = struct.unpack_from('<I', recs[local])
        active = []
        for r in recs:
            _, index, _ = ownership(r)
            check(f, r, count, recs[index] if 0 <= index < count else None,
                  local, 0, sig, stats)
            if weapon(r):
                active.append(r)
        for a, b in combinations(active, 2):
            check_pair(pair, a, b, stats)
        stats['exact candidate layouts'] += 1
        stats['saved slots'] += count
    assert stats['exact candidate layouts']
    print('Reference (candidate layouts, raw ownership only):', dict(stats))


# Code-object-relative checks. No executable bytes leave the workspace.
ANCHORS = (
    (0xebe5, 0xec06, {0xebe5: '[edx+0x9e]', 0xebeb: '[eax+0x136e30]',
                    0xebf1: 'sar edx,0x10', 0xebf4: 'cmp edx,ecx'}),
    (0xed85, 0xee12, {0xed89: '[ecx+0x9e]', 0xed93: 'sar ecx,0x10',
                      0xed96: 'cmp ecx,esi', 0xed98: 'je 0xee6f',
                      0xedc2: 'ecx,ecx,0x108', 0xedc8: '[ecx+0xb4198],0x4',
                      0xede5: 'eax,eax,0x108', 0xedeb: '[eax+0xb4199]'}),
    (0xeede, 0xeefd, {0xeede: '[ebx+0x9e]', 0xeee4: 'sar edx,0x10',
                      0xeeee: 'shl edx,0x3', 0xeef4: '[edx+0xb4198],0x4',
                      0xeefb: 'jne 0xef55'}),
    (0x290f2, 0x29122, {0x290f6: '[eax+0x10],0x1', 0x29103: 'call 0x28414',
                        0x2910d: 'jmp 0x2930d', 0x29116: 'ds:0x7668',
                        0x2911c: 'jne 0x2930b'}),
    (0x2a0fd, 0x2a146, {0x2a0fd: '[esi+0x9e]', 0x2a103: 'sar edx,0x10',
                        0x2a114: '[eax+0xb4198],0x4', 0x2a11f: '[eax+0xb4199]',
                        0x2a127: 'ecx,0xffffffff', 0x2a141: 'call 0x29080'}),
    (0x2a504, 0x2a541, {0x2a50c: 'test bx,bx', 0x2a50f: 'jl 0x2a6ce',
                        0x2a515: 'ds:0x4e18', 0x2a520: 'jg 0x2a6ce',
                        0x2a532: '[ecx+0xb4198]', 0x2a538: 'eax,0x4',
                        0x2a53b: 'jne 0x2a6ce'}),
    (0x2a7a1, 0x2a7e5, {0x2a7a1: '[eax+0x9e],0x4', 0x2a7a9: 'jne 0x2a883',
                        0x2a7b8: 'sar edx,0x10', 0x2a7c5: '[eax*8+0xb4199]',
                        0x2a7d7: 'cmp eax,edx'}),
    (0x2a860, 0x2a872, {0x2a860: '[edi+0x9e]', 0x2a868: 'sar ebx,0x10',
                        0x2a86d: 'call 0x2a504'}),
    (0x2aade, 0x2ab1c, {0x2aade: '[edi+0xa2]', 0x2aae4: '[esi]',
                        0x2aae6: 'je 0x2ac68', 0x2ab04: '[edi+0x9e],0x4'}),
    (0x2ac37, 0x2ac5f, {0x2ac3d: '[edi+0xa2]', 0x2ac43: '[edx]',
                        0x2ac45: 'cmp eax,ebp', 0x2ac47: 'jne 0x2ac5f',
                        0x2ac5a: 'call 0x8a04'}),
    (0x2b44f, 0x2b485, {0x2b44f: '[esi+0x9e]', 0x2b455: 'sar edx,0x10',
                        0x2b458: 'edx,0xffffffff', 0x2b45b: 'jle 0x2b471',
                        0x2b464: 'edx,0xb4194', 0x2b480: 'call 0x2b168'}),
    (0x2ba13, 0x2ba2b, {0x2ba16: '[esi+0x5]', 0x2ba19: 'jne 0x2ba2b',
                        0x2ba1b: '[ecx+0xa0]', 0x2ba22: '[esi+0xa0]',
                        0x2ba29: 'je 0x2ba7d'}),
)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--objdump', default='objdump')
    args = p.parse_args()
    f, pair = bind(args.library)
    synthetic(f, pair)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        reference(f, pair, args.archive)
        static(args.archive, args.objdump, False, anchors=ANCHORS)
        assert hashlib.sha256(args.archive.read_bytes()).digest() == before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
