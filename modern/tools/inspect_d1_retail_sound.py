#!/usr/bin/env python3
"""Read-only, fingerprint-specific investigation of the DOS D1 sound path."""
import argparse
import hashlib
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_normal_profile import code_object, disassemble, REFERENCE as EXE_HASH
from inspect_d1_eclip_sounds import (REFERENCE as PIG_HASH, SOUNDS, ALT, SLOTS,
                                     VCLIPS, VSTRIDE, EFFECTS, ESTRIDE, inspect)


def select(archive):
    exe = pig = None
    matches = [0, 0]
    for name, data in archive_entries(archive, lambda n: n.lower().endswith(('.exe', '.pig'))):
        digest = hashlib.sha256(data).hexdigest()
        if digest == EXE_HASH:
            exe = data
            matches[0] += 1
        elif digest == PIG_HASH:
            pig = data
            matches[1] += 1
    if exe is None or pig is None:
        raise ValueError('matching executable or PIG missing')
    return exe, pig, matches


# Code-object-relative ranges and operand/branch anchors, not file offsets.
# The fingerprint gate is mandatory: these addresses are not generic LE symbols.
ANCHORS = [
    ('mapping reads', 0x11ace, 0x11afa, {
        0x11ace: '0xd0bde', 0x11ad8: '0xfa', 0x11adf: 'call 0x69588',
        0x11ae4: '0xd0ae4', 0x11aee: '0xfa', 0x11af5: 'call 0x69588'}),
    ('standalone translation', 0x212c0, 0x212f7, {
        0x212c2: 'jge 0x212ca', 0x212c4: '0xffffffff',
        0x212c9: 'ret', 0x212d1: 'je 0x212eb',
        0x212d3: '0xd0ae4', 0x212de: '0xff', 0x212e3: 'jne 0x212eb',
        0x212e5: '0xffffffff', 0x212ea: 'ret', 0x212eb: '0xd0bde',
        0x212f1: '0xff', 0x212f6: 'ret'}),
    ('position-linked playback', 0x22c64, 0x22cfe, {
        0x22c78: 'jge 0x22c81', 0x22c88: 'je 0x22ca0',
        0x22c8c: '0xd0ae4', 0x22c92: '0xff', 0x22c97: 'jne 0x22ca0',
        0x22ca0: '0xd0bde', 0x22ca6: '0xff', 0x22cd6: 'jge 0x22ce6',
        0x22ce6: '[eax*8+0x121f68],0x0', 0x22cee: 'jne 0x22cfe',
        0x22cf0: '0xffffffff'}),
    ('positional wrapper', 0x22eb4, 0x22ed8, {0x22ecb: 'call 0x22c64'}),
    ('position-linked stop', 0x22ed8, 0x22f95, {
        0x22ee3: 'jge 0x22eec', 0x22ef3: 'je 0x22f0b',
        0x22ef7: '0xd0ae4', 0x22efd: '0xff', 0x22f02: 'jne 0x22f0b',
        0x22f0b: '0xd0bde', 0x22f47: 'cmp eax,ecx',
        0x22f54: 'cmp eax,edi', 0x22f61: 'cmp eax,esi'}),
    ('sound registration', 0x25503, 0x2550c, {
        0x25503: '[edi*8+0x121f64]', 0x2550a: 'movs', 0x2550b: 'movs'}),
    ('low-memory loading scan', 0x25b40, 0x25b8d, {
        0x25b57: '[eax+0xd0ae4],0xff', 0x25b5e: 'jae 0x25b80',
        0x25b62: '0xd0ae4', 0x25b68: '0xd0bde', 0x25b81: '0xfa',
        0x25b86: 'jl 0x25b57'}),
    ('destruction sound and stop', 0x29f66, 0x29fbd, {
        0x29f68: '0x13414a', 0x29f6f: 'sar eax,0x10',
        0x29f72: '0xffffffff', 0x29f75: 'je 0x29f8b',
        0x29f77: '0x10000', 0x29f80: 'push 0x0',
        0x29f86: 'call 0x22eb4', 0x29f91: 'shl eax,0x6',
        0x29f96: '0xd27ce', 0x29f9d: '0xffffffff',
        0x29fa0: 'je 0x29fbd', 0x29fb8: 'call 0x22ed8'}),
    ('ambient side scan', 0x37e47, 0x37eb6, {
        0x37e4f: 'je 0x37e9c', 0x37e51: '0x3fff', 0x37e56: '0x1a',
        0x37e59: '0xcb276', 0x37e64: '0x82', 0x37e6a: '0xd27ce',
        0x37e73: 'je 0x37e9c', 0x37e80: '0x8000',
        0x37e8e: 'push 0x1', 0x37e97: 'call 0x22eb4',
        0x37ea0: '0x6', 0x37ea3: 'jl 0x37e47'}),
]


def verify_exe(exe, objdump):
    if hashlib.sha256(exe).hexdigest() != EXE_HASH:
        raise ValueError('unexpected EXE fingerprint')
    _, _, start, code = code_object(exe)
    print(f'Code object: file offset {start:#x}, size {len(code):#x}')
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/'code.bin'
        path.write_bytes(code)
        for label, lo, hi, expected in ANCHORS:
            instructions = {}
            for line in disassemble(path, objdump, lo, hi).splitlines():
                fields = line.split('\t')
                if len(fields) >= 3 and fields[0].strip().endswith(':'):
                    addr = int(fields[0].strip()[:-1], 16)
                    instructions[addr] = ' '.join(fields[2].split())
            for addr, fragment in expected.items():
                if fragment not in instructions.get(addr, ''):
                    raise ValueError(f'{label}: unexpected instruction at {addr:#x}')
            print(f'PASS {label}: [{lo:#x}, {hi:#x}), {len(expected)} anchors')
    print(f'{sum(len(a[3]) for a in ANCHORS)} static anchors verified')


def classify(s, sounds, alt, count, low):
    if s == -1:
        return 'caller sentinel', None
    if s < 0:
        return 'negative translation', None
    if s >= SLOTS:
        return 'logical index out of bounds', None
    if low:
        s = alt[s]
        if s == 255:
            return 'omitted', None
        if s >= SLOTS:
            return 'alternate index out of bounds', None
    p = sounds[s]
    if p >= SLOTS:
        return 'physical index out of bounds', p
    if p >= count:
        return 'unregistered physical slot', p
    return 'registered', p


def rows(data):
    # Reuse the existing structural/consistency inventory.
    _, findings = inspect(data)
    if findings:
        raise ValueError('unexpected reference inventory findings')
    directory, textures = struct.unpack_from('<II', data)
    _, count = struct.unpack_from('<II', data, directory)
    linked = {struct.unpack_from('<i', data, 1608+26*t+22)[0]
              for t in range(textures)} - {-1}
    result = []
    for e in sorted(linked):
        o = EFFECTS+e*ESTRIDE
        s, = struct.unpack_from('<i', data, o+118)
        final, v = struct.unpack_from('<ii', data, o+102)
        result.append(('ambient', e, s))
        if final != -1:
            result.append(('stop', e, s))
            result.append(('explosion', v,
                           struct.unpack_from('<h', data, VCLIPS+v*VSTRIDE+16)[0]))
    return count, result


def inventory(data):
    if hashlib.sha256(data).hexdigest() != PIG_HASH:
        raise ValueError('unexpected PIG fingerprint')
    count, result = rows(data)
    sounds, alt = data[SOUNDS:SOUNDS+SLOTS], data[ALT:ALT+SLOTS]
    print(f'Registered physical sounds: {count}')
    for role in ('ambient', 'stop', 'explosion'):
        sources = [(i, s) for r, i, s in result if r == role]
        active = sorted(set((i, s) for i, s in sources if s != -1))
        print(f'{role}: {len(sources)} potential calls, '
              f'{sum(s != -1 for _, s in sources)} non-sentinel, '
              f'{len(active)} distinct non-sentinel clip fields')
        for i, s in active:
            print(f'  clip {i}: logical {s}; '
                  f'normal {classify(s, sounds, alt, count, False)}; '
                  f'alternate {alt[s] if 0 <= s < SLOTS else None}; '
                  f'low-memory {classify(s, sounds, alt, count, True)}')


def self_test():
    sounds = bytearray([255]*SLOTS)
    alt = bytearray([255]*SLOTS)
    sounds[:5] = bytes([0, 97, 98, 249, 250])
    sounds[249] = 1
    alt[:5] = bytes([249, 255, 250, 254, 2])
    cases = [
        (-1, False, 'caller sentinel', None),
        (-2, True, 'negative translation', None),
        (250, False, 'logical index out of bounds', None),
        (250, True, 'logical index out of bounds', None),
        (0, False, 'registered', 0), (1, False, 'registered', 97),
        (2, False, 'unregistered physical slot', 98),
        (3, False, 'unregistered physical slot', 249),
        (4, False, 'physical index out of bounds', 250),
        (5, False, 'physical index out of bounds', 255),
        (249, False, 'registered', 1), (0, True, 'registered', 1),
        (1, True, 'omitted', None), (2, True, 'alternate index out of bounds', None),
        (3, True, 'alternate index out of bounds', None),
        (4, True, 'unregistered physical slot', 98),
        (249, True, 'omitted', None),
    ]
    for s, low, status, p in cases:
        assert classify(s, sounds, alt, 98, low) == (status, p)
    print(f'PASS: {len(cases)} synthetic classification cases')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive', nargs='?', type=Path)
    p.add_argument('--objdump', default='objdump')
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).hexdigest()
        exe, pig, matches = select(args.archive)
        print(f'Matching EXE/PIG occurrences: {matches}')
        verify_exe(exe, args.objdump)
        inventory(pig)
        if hashlib.sha256(args.archive.read_bytes()).hexdigest() != before:
            raise ValueError('archive changed')
        print('Archive SHA-256 unchanged')
    elif not args.self_test:
        p.error('provide reference archive or --self-test')


if __name__ == '__main__':
    main()
