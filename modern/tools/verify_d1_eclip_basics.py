#!/usr/bin/env python3
"""Test the C89 PIG reader against independent Eclip boundary expectations."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

from audit_d1_assets import archive_entries

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
START, STRIDE = 28656, 130


def fixture(wall_bitmaps=False):
    # Minimal full metadata shape: no robots, weapons, or models.
    end = 61754 + 6640
    data = bytearray(end + 8 + 2 * 17)
    struct.pack_into('<II', data, 0, end, 1)
    struct.pack_into('<I', data, end, 2)
    for i in range(800):
        struct.pack_into('<i', data, 1608+26*i+22, -1)
    for i in range(70):
        struct.pack_into('<i', data, 22916 + 82*i, -1)
    for i in range(30):
        struct.pack_into('<h', data, 36464 + 66*i, -1)
    struct.pack_into('<I', data, START-4, 2)
    for i in range(2):
        offset = START + i*STRIDE
        struct.pack_into('<hh', data, offset+90, -1, -1)
    struct.pack_into('<ii', data, START+4, 2, 1)
    struct.pack_into('<2H', data, START+18, 0, 2)
    struct.pack_into('<h', data, START+90, 0)
    if wall_bitmaps:
        for i in range(2):
            data[end+8+17*i+9:end+8+17*i+11] = bytes((64, 64))
        data += bytes(4096)
    return data


def run_cases(exe, data):
    count, = struct.unpack_from('<I', data, START-4)
    end, = struct.unpack_from('<I', data)
    bitmaps, = struct.unpack_from('<I', data, end)
    accepted = rejected = 0
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'copy.pig'
        path.write_bytes(data)

        def trial(label, expected, *patches):
            nonlocal accepted, rejected
            with path.open('r+b') as stream:
                for offset, fmt, value in patches:
                    stream.seek(offset)
                    stream.write(struct.pack(fmt, value))
            try:
                proc = subprocess.run([str(exe), str(path)], capture_output=True)
                if proc.returncode != (0 if expected else 1) or proc.stderr:
                    raise AssertionError((label, expected, proc.returncode, proc.stderr))
                accepted += expected
                rejected += not expected
            finally:
                with path.open('r+b') as stream:
                    for offset, fmt, _ in patches:
                        stream.seek(offset)
                        stream.write(data[offset:offset+struct.calcsize(fmt)])

        trial('original', True)
        for i in range(count):
            o = START + i*STRIDE
            wall, obj = struct.unpack_from('<hh', data, o+90)
            n, = struct.unpack_from('<i', data, o+4)
            if wall == obj == -1:
                trial((i, 'no target'), True, (o+4, '<i', -1),
                      (o+8, '<i', 0), (o+86, '<i', -1),
                      (o+18, '<H', 65535))
                continue
            for field, fmt, valid, invalid in [
                (90, '<h', [799], [-2, 800]),
                (92, '<h', [209], [-2, 210]),
                (4, '<i', [], [-1, 0, 31]),
                (8, '<i', [1, 2147483647], [-1, 0, -2147483648]),
                (86, '<i', [0, n-1], [-1, n]),
                (18, '<H', [0, bitmaps], [bitmaps+1, 65535]),
                (18+2*(n-1), '<H', [bitmaps], [bitmaps+1]),
            ]:
                for v in valid:
                    trial((i, field, v), True, (o+field, fmt, v))
                for v in invalid:
                    trial((i, field, v), False, (o+field, fmt, v))
            if n < 30:
                trial((i, 'unused frame'), True, (o+18+2*n, '<H', 65535))
            trial((i, 'both destinations absent'), True,
                  (o+90, '<h', -1), (o+92, '<h', -1), (o+4, '<i', -1))
        if count < 60:
            o = START + count*STRIDE
            trial('unused slot', True, (o+90, '<h', 800), (o+4, '<i', -1))
        if count == 2:  # Synthetic maximum-length frame list.
            trial('30 frames', True, (START+4, '<i', 30), (START+86, '<i', 29))
            trial('last frame of 30', False, (START+4, '<i', 30),
                  (START+76, '<H', bitmaps+1))
            trial('stopped still reset', False, (START+94, '<i', 4), (START+86, '<i', -1))
            trial('critical still reset', False, (START+94, '<i', 1), (START+86, '<i', -1))
        if path.read_bytes() != data:
            raise AssertionError('temporary copy was not restored')
    print(f'{accepted+rejected} trials: {accepted} accepted, {rejected} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    p.add_argument('--archive', type=Path)
    args = p.parse_args()
    exe = args.exe.resolve()
    print('Synthetic PIG:')
    run_cases(exe, fixture(wall_bitmaps=True))
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Fingerprint-matched PIG:')
                run_cases(exe, data)
        if not matches:
            raise ValueError('no matching reference PIG')
        if hashlib.sha256(args.archive.read_bytes()).digest() != before:
            raise AssertionError('archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
