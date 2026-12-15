#!/usr/bin/env python3
"""Check the first and final D1 PIG sound mapping pairs independently."""
import argparse
from collections import Counter
import ctypes as C
import os
import struct
from pathlib import Path
import tempfile

from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_active_sounds import synthetic, sound_safe
from inspect_d1_normal_profile import code_object, disassemble
from verify_d1_streaming_positions import pig_fixture


def sound_map_offsets(data, first_copy=False):
    directory, = struct.unpack_from('<I', data)
    assert 61754+6640 <= directory <= len(data)-8
    start = 22408 if first_copy else directory-6640+1824
    return start, start+250


def valid(data, first_copy):
    """The mutations change only the sound maps, never other metadata."""
    n, a = sound_map_offsets(data, first_copy)
    normal, alternate = data[n:n+250], data[a:a+250]
    if any(250 <= i < 255 for i in alternate):
        return False
    textures, = struct.unpack_from('<I', data, 4)
    linked = {struct.unpack_from('<i', data, 1608+26*t+22)[0]
              for t in range(textures)} - {-1}
    for e in linked:
        o = 28656+130*e
        sound, = struct.unpack_from('<i', data, o+118)
        if not sound_safe(sound, normal, alternate):
            return False
        dest, v = struct.unpack_from('<ii', data, o+102)
        if dest != -1:
            sound, = struct.unpack_from('<h', data, 22912+82*v+16)
            if not sound_safe(sound, normal, alternate):
                return False
    return True


def verify_exe(path, objdump):
    """Check a caller-selected Registered DOS executable by strict anchors.

    No embedded reference fingerprint, archive path or raw assets.
    This is a version-specific static check, not executable identification.
    """
    data = path.read_bytes()
    _, _, _, code = code_object(data)
    with tempfile.TemporaryDirectory() as folder:
        binary = Path(folder)/'code.bin'
        binary.write_bytes(code)
        anchors = 0
        for lo in (0x11ace, 0x11d4d):
            expected = {lo: '0xd0bde', lo+5: '0x1', lo+10: '0xfa',
                        lo+17: 'call 0x69588', lo+22: '0xd0ae4',
                        lo+27: '0x1', lo+32: '0xfa',
                        lo+39: 'call 0x69588'}
            instructions = {}
            for line in disassemble(binary, objdump, lo, lo+44).splitlines():
                fields = line.split('\t')
                if len(fields) >= 3 and fields[0].strip().endswith(':'):
                    instructions[int(fields[0].strip()[:-1], 16)] = ' '.join(fields[2].split())
            assert all(fragment in instructions.get(at, '') for at, fragment in expected.items())
            anchors += len(expected)
        assert path.read_bytes() == data
    print(f'{anchors} mapping-read anchors verified; executable unchanged')


def read(lib, path):
    m = PigMetadata()
    C.memset(C.byref(m), 255, C.sizeof(m))
    accepted = bool(lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)))
    if not accepted:
        assert bytes(m) == bytes(C.sizeof(m))
    return accepted, bytes(m)


def matrix(old, new, original, slots):
    data = bytearray(original)
    first = sound_map_offsets(data, True)
    final = sound_map_offsets(data)
    stats = Counter()

    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        baseline, expected_summary = read(old, path)
        assert baseline and read(new, path) == (True, expected_summary)

        def trial(label, patches):
            undo = []
            with path.open('r+b') as f:
                for offset, value in patches:
                    undo.append((offset, data[offset]))
                    data[offset] = value
                    f.seek(offset)
                    f.write(bytes([value]))
            try:
                outcomes = []
                for lib, first_copy in ((old, True), (new, False)):
                    expected = valid(data, first_copy)
                    actual, summary = read(lib, path)
                    if actual != expected or (actual and summary != expected_summary):
                        raise AssertionError((label, first_copy, expected, actual))
                    outcomes.append(actual)
                stats[tuple(outcomes)] += 1
            finally:
                with path.open('r+b') as f:
                    for offset, value in reversed(undo):
                        data[offset] = value
                        f.seek(offset)
                        f.write(bytes([value]))

        # Compare all boundary values at independently mutated locations.
        for pair in (first, final):
            for at in pair:
                for i in slots:
                    for value in (0, 249, 250, 254, 255):
                        trial((at, i, value), [(at+i, value)])

        # Both pairs can disagree in either direction, including the
        # indirect normal mapping selected by one low-memory alternate.
        for pair, other in ((first, final), (final, first)):
            n, a = pair
            on, oa = other
            for i in (0, 1, 249):
                j = (i+1) % 250
                trial('opposite alternate', [(a+i, 250), (oa+i, 255)])
                trial('opposite normal', [(n+i, 250), (on+i, 0)])
                trial('opposite indirect', [(a+i, j), (n+j, 250),
                                            (oa+i, j), (on+j, 0)])
        for i in (0, 1, 249):
            trial('both invalid alternate', [(first[1]+i, 250), (final[1]+i, 250)])
            trial('both invalid normal', [(first[0]+i, 250), (final[0]+i, 250)])
        assert path.read_bytes() == original and data == original

    print(f'{sum(stats.values())} trials: '
          f'both accept {stats[True, True]}, both reject {stats[False, False]}, '
          f'old-only accept {stats[True, False]}, new-only accept {stats[False, True]}',
          flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline', type=Path)
    p.add_argument('reader', type=Path)
    p.add_argument('--pig', type=Path, action='append', default=[])
    p.add_argument('--exe', type=Path)
    p.add_argument('--objdump', default='objdump')
    args = p.parse_args()
    old, new = map(load_resource_library, (args.baseline, args.reader))
    fixed = synthetic()
    first, final = sound_map_offsets(fixed, True), sound_map_offsets(fixed)
    fixed[final[0]:final[1]+250] = fixed[first[0]:first[1]+250]
    matrix(old, new, fixed, range(250))
    # A different variable-length model payload moves the late pair.
    moved = pig_fixture((1, 3))
    assert sound_map_offsets(fixed) != sound_map_offsets(moved)
    matrix(old, new, moved, (0, 1, 249))
    for i, path in enumerate(args.pig):
        data = path.read_bytes()
        first, second = sound_map_offsets(data, True), sound_map_offsets(data)
        diffs = sum(a != b for a, b in zip(
            data[first[0]:first[1]+250], data[second[0]:second[1]+250]))
        if diffs:
            raise ValueError('reference has different mappings; select a matching baseline fixture')
        if i == 0:
            matrix(old, new, data, (0, 1, 10, 30, 97, 98, 249))
        assert path.read_bytes() == data
    if args.pig:
        print(f'{len(args.pig)} supplied occurrences, 0 differing mapping bytes; inputs unchanged')
    if args.exe:
        verify_exe(args.exe, args.objdump)


if __name__ == '__main__':
    main()
