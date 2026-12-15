#!/usr/bin/env python3
"""One-visit explosion clock/branch oracle; no scheduler or resource simulation."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
from itertools import product
from pathlib import Path
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_normal_profile import code_object, disassemble
from verify_d1_life_death import check_static

LIMIT, WIDTH, IMMORTAL = 350, 264, 0x3fffffff
I32_MIN, I32_MAX = -(1 << 31), (1 << 31) - 1
INVALID, INACTIVE, UNDERFLOW, UNRESOLVED, COMPLETE = range(5)
EXPIRE, RANGE_RETURN, ALIAS, ATTEMPT, SECONDARY, FALLBACK, DELETE = range(1, 8)
U8 = C.c_ubyte * WIDTH


class Report(C.Structure):
    _fields_ = [('remaining', C.c_ulong), ('due', C.c_uint),
                ('target', C.c_uint), ('event_count', C.c_uint),
                ('events', C.c_ubyte * 4)]


def bind(path):
    lib = C.CDLL(str(path.resolve()))
    f = lib.dms_d1_explosion_schedule
    f.argtypes = [C.POINTER(C.c_ubyte), C.c_ulong, C.c_uint, C.c_uint,
                  C.c_int, C.POINTER(Report)]
    f.restype = C.c_int
    return f


def record(life, spawn, delete, target, typ=1, control=2, flags=0):
    r = bytearray(WIDTH)
    r[4], r[10], r[13] = typ, control, flags
    struct.pack_into('<i', r, 90, life)
    struct.pack_into('<iih', r, 158, spawn, delete, target)
    return r


def oracle(r, dt, count, index, allocation):
    # Direct signed Python arithmetic: no bit-bias subtraction.
    cleared = (0, 0, 0, ())
    if (not 0 <= dt <= I32_MAX or not 0 <= index < count <= LIMIT
            or allocation not in (0, 1, 2)):
        return (INVALID,) + cleared
    if r[4] == 255 or r[10] != 2 or r[13] & 2:
        return (INACTIVE,) + cleared
    life, = struct.unpack_from('<i', r, 90)
    if life != IMMORTAL:
        life -= dt
    if not I32_MIN <= life <= I32_MAX:
        return (UNDERFLOW,) + cleared
    spawn, delete, target = struct.unpack_from('<iih', r, 158)
    events = [EXPIRE] if life <= 0 else []
    remaining = max(0, life)
    due = int(remaining <= spawn) + 2 * int(remaining <= delete)
    target_raw = target & 0xffff if due else 0
    status = COMPLETE
    # Model the observable ordering with separate early return and
    # uncertain alias/allocation outcomes. Never look up target bytes.
    if due & 1:
        if not 0 <= target < count:
            events.append(RANGE_RETURN)
            return status, remaining, due, target_raw, tuple(events)
        if target == index:
            return UNRESOLVED, remaining, due, target_raw, tuple(events + [ALIAS])
        events.append(ATTEMPT)
        if not allocation:
            return UNRESOLVED, remaining, due, target_raw, tuple(events)
        events.append(SECONDARY if allocation == 1 else FALLBACK)
    if due & 2:
        events.append(DELETE)
    return status, remaining, due, target_raw, tuple(events)


def trial(f, r, dt, count, index, allocation, stats):
    raw = U8.from_buffer_copy(r)
    out = Report()
    C.memset(C.byref(out), 255, C.sizeof(out))
    status = f(raw, dt, count, index, allocation, C.byref(out))
    assert out.event_count <= 4
    got = status, out.remaining, out.due, out.target, tuple(out.events[:out.event_count])
    want = oracle(r, dt, count, index, allocation)
    assert got == want, (got, want)
    assert not any(out.events[out.event_count:]) and bytes(raw) == bytes(r)
    stats['comparisons'] += 1
    stats['status ' + ('invalid', 'inactive', 'underflow', 'unresolved', 'complete')[status]] += 1
    stats['both thresholds due'] += out.due == 3
    for event in got[-1]:
        stats['event ' + ('expire', 'range return', 'alias unresolved',
                          'spawn attempt', 'secondary timer', 'fallback',
                          'delete attempt')[event-1]] += 1
    stats['fallback followed by delete'] += FALLBACK in got[-1] and DELETE in got[-1]
    stats['delete without in-prefix target'] += DELETE in got[-1] and out.target >= count
    return got


def synthetic(f):
    stats = Counter()
    lives = (I32_MIN, I32_MIN+1, -2, -1, 0, 1, 2, 9, 10, IMMORTAL, I32_MAX)
    frames = (0, 1, 2, 6, 10, 65536, I32_MAX)
    timers = (I32_MIN, -1, 0, 1, 5, IMMORTAL, I32_MAX)
    targets = (-32768, -1, 0, 1, 2, 349, 350, 32767)
    for l, dt, s, d, target, alloc in product(lives, frames, timers, timers, targets, range(3)):
        trial(f, record(l, s, d, target), dt, 2, 1, alloc, stats)
    rng = random.Random(20261216)
    for _ in range(5000):
        count = rng.choice((0, 1, 2, 3, 349, 350, 351))
        r = record(rng.choice(lives), rng.choice(timers), rng.choice(timers),
                   rng.choice(targets), rng.choice((1, 1, 1, 2, 255)),
                   rng.choice((0, 2, 2, 2, 9)), rng.choice((0, 0, 1, 2)))
        dt = rng.choice(frames + (0x80000000,))
        trial(f, r, dt, count, rng.randrange(0, count+1), rng.randrange(4), stats)
    print('Synthetic clock/branch comparisons:', dict(stats))
    return stats


def overlap_witnesses(f):
    stats = Counter()
    # Conditional illustration: A and B each target slot 3, both due,
    # one free slot at frame entry, no other allocations or frees.
    # The first succeeds, second fails; supply outcomes, do not allocate.
    a = record(6, 0, -1, 3)
    b = record(6, 0, -1, 3)
    assert trial(f, a, 6, 350, 12, 1, stats)[-1] == (EXPIRE, ATTEMPT, SECONDARY)
    assert trial(f, b, 6, 350, 18, 2, stats)[-1] == (EXPIRE, ATTEMPT, FALLBACK)
    # For P=10, D=floor(P/2)=5 and dt=6, the secondary is already
    # due at its first visit. A newly allocated higher index can receive
    # that visit this frame; a lower index cannot be revisited in the
    # ordinary ascending pass. These are two separate placements.
    child = record(10, -1, 5, 3)
    for child_slot in (8, 24):
        same_frame_eligible = child_slot > 12
        assert same_frame_eligible == (child_slot == 24)
        # Apply the supplied time only at its first eligible visit:
        # current frame for 24, a hypothetical equally long later frame
        # for 8. No physical target identity or other events assumed.
        result = trial(f, child, 6, 350, child_slot, 0, stats)
        assert result == (COMPLETE, 4, 2, 3, (DELETE,))
    # Old source has both timers due and allocation fails; both target
    # dispatches are possible, not two actual removals or idempotency.
    assert trial(f, record(4, 0, 0, 3), 6, 350, 12, 2, stats)[-1] == (
        EXPIRE, ATTEMPT, FALLBACK, DELETE)
    # Deliberately artificial combined timers: the delete threshold is
    # earlier on the mathematical clock but the spawn branch wins order.
    assert trial(f, record(10, 2, 4, 3), 8, 350, 12, 1, stats)[-1] == (
        ATTEMPT, SECONDARY, DELETE)
    print('Conditional overlap/placement witnesses:', dict(stats))


def reference(f, archive):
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
        stats['exact candidate layouts'] += 1
        for i in range(count):
            r = data[start+i*WIDTH:start+(i+1)*WIDTH]
            stats['saved slots'] += 1
            if r[4] != 255 and r[10] == 2 and not r[13] & 2:
                stats['active explosion controls'] += 1
                stats['active scheduled sources'] += max(struct.unpack_from('<ii', r, 158)) >= 0
            for dt in (0, 1, 1092, 65536):
                trial(f, r, dt, count, i, 0, stats)
    assert stats['exact candidate layouts']
    print('Reference (hypothetical frame lengths; no original runtime):', dict(stats))


# Code-object-relative checks (including certain earlier anchors in a
# new scheduling context), no original executable bytes stored here.
ANCHORS = (
    (0xdccc, 0xdd44, {
        0xdcd7: 'cmp eax,edx', 0xdcdd: 'call 0xcce4',
        0xdce2: 'call 0xd940', 0xdd16: 'xor ebx,ebx',
        0xdd1c: '[edx+0x4],0xff', 0xdd22: '[edx+0xd],0x2',
        0xdd26: 'jne 0xdd2f', 0xdd2a: 'call 0xdaa4',
        0xdd2f: 'ds:0x4e18', 0xdd35: 'inc ebx',
        0xdd36: 'edx,0x108', 0xdd3c: 'cmp ebx,esi', 0xdd3e: 'jle 0xdd1c'}),
    (0xdb27, 0xdb99, {
        0xdb27: '[ebx+0x5a]', 0xdb2a: 'edi,0x3fffffff',
        0xdb30: 'je 0xdb3e', 0xdb32: 'ds:0x4d04',
        0xdb39: 'sub edx,eax', 0xdb3b: '[ebx+0x5a],edx',
        0xdb3e: '[ebx+0xa]', 0xdb92: 'call 0x17f40'}),
    (0xdbdf, 0xdc15, {
        0xdbdf: '[ebx+0x5a],0x0', 0xdbe3: 'jge 0xdc01',
        0xdc01: '[ebx+0x4],0xff', 0xdc0b: '[ebx+0xd],0x2',
        0xdc0f: 'jne 0xdcc1'}),
    (0xcc14, 0xcc4c, {
        0xcc25: 'ds:0x4e14', 0xcc2b: 'ebx,0x15e',
        0xcc31: 'jl 0xcc3a', 0xcc33: 'ebx,0xffffffff',
        0xcc3a: '[ebx*2+0xcaafe]', 0xcc47: 'ds:0x4e14,eax'}),
    (0x16b68, 0x16bd5, {
        0x16b68: 'call 0xcec4', 0x16b6f: 'jge 0x16b78',
        0x16b71: 'xor eax,eax', 0x16b73: 'jmp 0x16f03',
        0x16baa: '[edx+0x9e],0xffffffff', 0x16bb4: '[edx+0xa6],0xffff',
        0x16bbd: '[edx+0xa2],0xffffffff', 0x16bc7: '[edx+0x5a],eax'}),
    (0x17dc0, 0x17df7, {
        0x17dd1: 'ebx,0xffffffff', 0x17dd6: '[eax+0xbc],ebx',
        0x17ddc: '[eax+0xd],0x4', 0x17de3: '[eax+0x4],0x4',
        0x17de9: '[eax+0xc],0x0', 0x17df0: '[eax+0xd],0x2'}),
    (0x17f40, 0x17fbf, {
        0x17f4d: '[eax+0x5a],0x0', 0x17f51: 'jg 0x17f63',
        0x17f56: '[eax+0x5a],0x0', 0x17f5d: 'or dl,0x2',
        0x17f6e: '[edx+0x9e]', 0x17f74: 'jg 0x18129',
        0x17f7a: '[edx+0xa6],0x0', 0x17f82: 'jl 0x18169',
        0x17f98: 'sar eax,0x10', 0x17f9b: 'cmp eax,ecx',
        0x17f9d: 'jg 0x18169', 0x17fba: 'call 0x17cf0'}),
    (0x17fe8, 0x180ce, {
        0x17fe8: 'call 0x16b40', 0x17ff0: '[esp],eax',
        0x17fed: '[ebp+0x58]', 0x18078: 'call 0x17cb4',
        0x18091: 'eax,0xffffffff', 0x180a7: 'call 0x22eb4',
        0x180b0: '[eax+0x9e],0xffffffff', 0x180c2: 'call 0x17d5c',
        0x180ca: 'test esi,esi', 0x180cc: 'je 0x18122'}),
    (0x180eb, 0x18169, {
        0x180eb: '[edx+0x5a]', 0x180f3: 'sub eax,edx',
        0x180f5: 'sar eax,1', 0x180fc: '[eax+0xa2],edx',
        0x18119: '[edx+0xa6],ax', 0x18120: 'jmp 0x18129',
        0x18124: 'call 0x17dc0', 0x18134: '[edx+0xa2]',
        0x1813a: 'jg 0x18169', 0x1813c: '[edx+0xa4]',
        0x18142: 'sar eax,0x10', 0x18154: 'add eax,edx',
        0x1815a: '[edx+0xa2],0xffffffff', 0x18164: 'call 0x17dc0'}),
)


def static(archive, objdump):
    seen = set()
    for _, data in archive_entries(archive, lambda n: n.lower().endswith('.exe')):
        digest = hashlib.sha256(data).digest()
        if digest in seen or not check_static(data, objdump):
            continue
        seen.add(digest)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.bin'
            path.write_bytes(code_object(data)[3])
            num = 0
            for lo, hi, checks in ANCHORS:
                listing = {}
                for line in disassemble(path, objdump, lo, hi).splitlines():
                    f = line.split('\t')
                    if len(f) >= 3 and f[0].strip().endswith(':'):
                        listing[int(f[0].strip()[:-1], 16)] = ' '.join(f[2].split())
                for at, expected in checks.items():
                    assert expected in listing.get(at, ''), (hex(at), expected, listing.get(at))
                    num += 1
            print('Static scheduling anchors:', num)
    assert seen
    print('Distinct matching executable profiles:', len(seen))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--objdump', default='objdump')
    args = p.parse_args()
    f = bind(args.library)
    synthetic(f)
    overlap_witnesses(f)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        reference(f, args.archive)
        static(args.archive, args.objdump)
        assert hashlib.sha256(args.archive.read_bytes()).digest() == before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
