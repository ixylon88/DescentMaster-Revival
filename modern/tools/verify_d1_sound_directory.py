#!/usr/bin/env python3
"""Compare old/new PIG readers with an independent sound-directory oracle."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

from verify_d1_eclip_basics import fixture, REFERENCE

ALT = 22658
NORMAL = 22408
DOS_MAX = (1 << 31) - 1


def oracle(data):
    if len(data) > DOS_MAX:
        return False
    directory, = struct.unpack_from('<I', data)
    if directory < ALT + 250 or directory + 8 > len(data):
        return False
    if any(a in range(250, 255) for a in data[ALT:ALT+250]):
        return False
    b, n = struct.unpack_from('<II', data, directory)
    if b >= 1800 or n > 250:
        return False
    header_start = directory + 8 + b*17
    payload = header_start + n*20
    if payload > len(data):
        return False
    lengths = []
    for i in range(n):
        length, _, offset = struct.unpack_from('<iii', data, header_start+i*20+8)
        if min(length, offset) < 0 or payload + offset + length > len(data):
            return False
        lengths.append(length)
    return sum(lengths) + 16 <= DOS_MAX


def with_sounds(lengths):
    data = fixture(wall_bitmaps=True)
    end, = struct.unpack_from('<I', data)
    bitmaps, = struct.unpack_from('<I', data, end)
    struct.pack_into('<I', data, end+4, len(lengths))
    del data[end+8+17*bitmaps:]
    for length in lengths:
        # Deliberately overlapping payloads: the original sums lengths,
        # not the union of the physical spans.
        data += struct.pack('<8siii', b'', length, length, 0)
    payload_size = max(4096, max(lengths, default=0))
    data += bytes(payload_size)
    assert len(data) == end + 8 + 17*bitmaps + 20*len(lengths) + payload_size
    return data


def run(exe, path):
    p = subprocess.run([str(exe), str(path)], capture_output=True)
    if p.returncode not in (0, 1) or p.stderr or (p.returncode and p.stdout):
        raise AssertionError((exe.name, p.returncode, p.stderr))
    return p.returncode == 0, p.stdout


def check(old, new, path, expected, label, stats):
    accepted, original_output = run(old, path)
    actual, new_output = run(new, path)
    target = accepted and expected
    if actual != target or (actual and new_output != original_output):
        raise AssertionError((label, accepted, expected, actual))
    stats[actual] += 1


def matrix(old, new, original):
    data = bytearray(original)
    directory, = struct.unpack_from('<I', data)
    bitmaps, sounds = struct.unpack_from('<II', data, directory)
    header = directory + 8 + bitmaps*17
    payload = header + sounds*20
    available = len(data) - payload
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert oracle(data) and run(old, path)[0]
        check(old, new, path, True, 'original', stats)

        def trial(label, offset, fmt, value):
            raw = struct.pack(fmt, value)
            previous = data[offset:offset+len(raw)]
            data[offset:offset+len(raw)] = raw
            with path.open('r+b') as f:
                f.seek(offset)
                f.write(raw)
            try:
                check(old, new, path, oracle(data), label, stats)
            finally:
                data[offset:offset+len(raw)] = previous
                with path.open('r+b') as f:
                    f.seek(offset)
                    f.write(previous)

        for i in range(250):
            for value in (0, 249, 250, 254, 255):
                trial(('alternate', i, value), ALT+i, '<B', value)
        for i in (0, 249):
            for value in (0, 249, 250, 255):
                trial(('ordinary map', i, value), NORMAL+i, '<B', value)
        for i in range(sounds):
            o = header + 20*i
            length, data_length, offset = struct.unpack_from('<iii', data, o+8)
            for v in (-1, 0, available-offset, available-offset+1, DOS_MAX):
                trial(('length', i, v), o+8, '<i', v)
            for v in (-1, 0, available-length, available-length+1, DOS_MAX):
                trial(('offset', i, v), o+16, '<i', v)
            for v in (-1, 0, length+1):
                trial(('unused data_length', i, v), o+12, '<i', v)
        for n in (0, 1, 250, 251):
            trial(('count', n), directory+4, '<I', n)
        assert path.read_bytes() == original and data == original
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, {stats[False]} rejected')


def allocation_boundary(old, new):
    q, r = divmod(DOS_MAX-16, 250)
    lengths = [q]*249 + [q+r]
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'overlap.pig'
        data = with_sounds(lengths)
        directory, = struct.unpack_from('<I', data)
        b, = struct.unpack_from('<I', data, directory)
        last_length = directory+8+17*b+20*249+8
        # Change only one length; keep the physical span bounded.
        data += b'\0'
        path.write_bytes(data)
        assert oracle(data) and run(old, path)[0]
        check(old, new, path, True, 'sum + 16 == signed max', stats)
        struct.pack_into('<i', data, last_length, lengths[-1]+1)
        path.write_bytes(data)
        assert not oracle(data) and run(old, path)[0]
        check(old, new, path, False, 'sum + 16 == signed max + 1', stats)
    print(f'{sum(stats.values())} aggregate allocation cases: {stats[True]} accepted, {stats[False]} rejected')


def sparse_size_boundary(old, new):
    # Opt-in: only run where a 2 GiB sparse file is supported and cheap.
    if struct.calcsize('l') < 8:
        raise ValueError('large sparse boundary requires a 64-bit C long host')
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'sparse.pig'
        path.write_bytes(fixture(wall_bitmaps=True))
        stats = Counter()
        for size, expected in ((DOS_MAX, True), (DOS_MAX+1, False)):
            with path.open('r+b') as f:
                f.truncate(size)
            assert run(old, path)[0]
            check(old, new, path, expected, f'file size {size}', stats)
        print(f'{sum(stats.values())} sparse file-size cases: {stats[True]} accepted, {stats[False]} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline', type=Path)
    p.add_argument('reader', type=Path)
    p.add_argument('--pig', type=Path)
    p.add_argument('--large-sparse', action='store_true')
    args = p.parse_args()
    old, new = args.baseline.resolve(), args.reader.resolve()
    print('Synthetic PIG:')
    matrix(old, new, with_sounds([1, 3]))
    allocation_boundary(old, new)
    if args.large_sparse:
        sparse_size_boundary(old, new)
    if args.pig:
        data = args.pig.read_bytes()
        if hashlib.sha256(data).hexdigest() != REFERENCE:
            raise ValueError('not the known Registered reference PIG')
        print('Reference PIG:')
        matrix(old, new, data)
        if hashlib.sha256(args.pig.read_bytes()).hexdigest() != REFERENCE:
            raise ValueError('input changed')
        print('Input SHA-256 unchanged')


if __name__ == '__main__':
    main()
