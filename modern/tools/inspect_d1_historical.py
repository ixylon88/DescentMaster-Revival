#!/usr/bin/env python3
"""Read-only historical D1 section probe; not a validator or write gate."""
import argparse
import struct
from pathlib import Path

# Explicit profile, never infer a game's identity from its save version.
PROFILES = {
    'registered-v6': (b'DGSS', 6, 5183, 264, 105488),
    'saturn-v6': (b'DGSS', 6, 5183, 261, 105488),
    'registered-v7': (b'DGSS', 7, 5183, 264, 105512),
    'shareware-v5': (b'DSSS', 5, 5170, 264, None),
}
MAX_BYTES = 1024 * 1024


def inspect(data, profile, segments):
    magic, version, pos, width, tail = PROFILES[profile]
    if (not 1 <= segments <= 900 or not pos <= len(data) <= MAX_BYTES
            or data[:8] != magic + struct.pack('<I', version)
            or struct.unpack_from('<I', data, 5028)[0] != 0):
        raise ValueError('unsupported header, size, or in-level context')
    counts = []

    def skip(size):
        nonlocal pos
        if size > len(data) - pos:
            raise ValueError('truncated section')
        pos += size

    def counted(maximum, size, minimum=0):
        nonlocal pos
        if len(data) - pos < 4:
            raise ValueError('truncated count')
        count = struct.unpack_from('<I', data, pos)[0]
        if not minimum <= count <= maximum:
            raise ValueError('count outside research bounds')
        skip(4 + count * size)
        counts.append(count)

    counted(350, width, 1)
    counted(175, 24)
    counted(50, 16)
    counted(100, 54)
    skip(36 * segments + 8)
    counted(20, 16)
    skip(42)
    counted(50, 40)
    skip(20)
    remaining = len(data) - pos
    if tail is not None and remaining != tail:
        raise ValueError('unexpected tail size')
    return tuple(counts), pos, remaining, tail is not None


def self_test():
    for profile, (magic, version, prefix, width, tail) in PROFILES.items():
        header = bytearray(prefix)
        header[:8] = magic + struct.pack('<I', version)
        body = struct.pack('<I', 1) + bytes(width + 12 + 36 * 3 + 8 + 4 + 42 + 4 + 20)
        data = bytes(header) + body + bytes(tail if tail is not None else 85988)
        assert inspect(data, profile, 3)[0] == (1, 0, 0, 0, 0, 0)
        assert inspect(data, profile, 3)[3] == (tail is not None)
        bad = bytearray(data)
        struct.pack_into('<I', bad, prefix, 351)
        negatives = [bytes(bad), data[:prefix+3], b'XXXX' + data[4:]]
        if tail is not None:
            negatives += [data[:-1], data + b'\0']
        for invalid in negatives:
            try:
                inspect(invalid, profile, 3)
            except ValueError:
                continue
            raise AssertionError('invalid fixture accepted')
    print('26 synthetic checks passed; shareware tail remains unvalidated.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', choices=PROFILES)
    parser.add_argument('--segments', type=int, help='independently resolved level count')
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('save', nargs='?', type=Path)
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    if args.save is None or args.profile is None or args.segments is None:
        parser.error('save, explicit profile and independent segment count are required')
    try:
        with args.save.open('rb') as stream:
            data = stream.read(MAX_BYTES + 1)
        counts, offset, remaining, complete = inspect(data, args.profile, args.segments)
        print(f'counts={counts}; AI start={offset}; tail={remaining}; '
              f'{"exact section length" if complete else "partial: unknown tail"}')
        return 0 if complete else 2
    except (OSError, ValueError) as exc:
        print(f'probe failed: {exc}')
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
