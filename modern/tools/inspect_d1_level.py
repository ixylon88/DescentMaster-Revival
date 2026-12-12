#!/usr/bin/env python3
"""Read the compiled mine counts of a D1 RDL in a HOG (research only)."""

import argparse
from io import BytesIO
from pathlib import Path
import struct


def exact(stream, size):
    data = stream.read(size)
    if len(data) != size:
        raise ValueError('truncated data')
    return data


def mine_counts(stream, level):
    """Inspect an explicitly selected RDL; not a mission resolver or validator."""
    name = level.encode('ascii').lower()
    if not name.endswith(b'.rdl') or len(name) > 12:
        raise ValueError('expected an explicit DOS RDL filename')
    stream.seek(0, 2)
    end = stream.tell()
    stream.seek(0)
    if exact(stream, 3) != b'DHF':
        raise ValueError('not a HOG archive')
    result = None
    while stream.tell() < end:
        entry = exact(stream, 17)
        entry_name = entry[:13].split(b'\x00', 1)[0].lower()
        size = struct.unpack_from('<I', entry, 13)[0]
        start = stream.tell()
        if size > end - start:
            raise ValueError('HOG entry extends past EOF')
        if entry_name == name:
            if result is not None:
                raise ValueError('ambiguous duplicate level entry')
            if size < 25:
                raise ValueError('truncated level header')
            magic, version, mine, game, _ = struct.unpack('<4sIIII', exact(stream, 20))
            if magic != b'LVLP' or version != 1 or not 20 <= mine <= game - 5 or game > size:
                raise ValueError('unsupported or malformed LVLP header')
            stream.seek(start + mine)
            compiled, vertices, segments = struct.unpack('<BHH', exact(stream, 5))
            if compiled != 0 or not 1 <= vertices <= 3600 or not 1 <= segments <= 900:
                raise ValueError('unsupported compiled mine header')
            result = vertices, segments
        stream.seek(start + size)
    if result is None:
        raise ValueError('level missing from HOG')
    return result


def self_test():
    rdl = struct.pack('<4sIIII BHH', b'LVLP', 1, 20, 25, 0, 0, 100, 30)
    entry = b'LEVEL02.RDL\x00\x00' + struct.pack('<I', len(rdl)) + rdl
    hog = b'DHF' + entry
    assert mine_counts(BytesIO(hog), 'level02.rdl') == (100, 30)
    invalid = [b'BAD' + entry, hog[:-1], hog + entry, hog + b'x',
               b'DHF', hog[:3] + entry[:13] + b'\xff' * 4 + rdl,
               hog[:20] + b'BAD!' + rdl[4:]]
    for data in invalid:
        try:
            mine_counts(BytesIO(data), 'level02.rdl')
        except ValueError:
            continue
        raise AssertionError('invalid archive accepted')
    print('8 synthetic HOG/header checks passed (not a full level validator).')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('hog', nargs='?', type=Path)
    parser.add_argument('level', nargs='*')
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if args.hog is None and args.self_test:
        return 0
    if args.hog is None or not args.level:
        parser.error('provide a HOG and explicit RDL filename(s)')
    try:
        with args.hog.open('rb') as stream:
            for level in args.level:
                vertices, segments = mine_counts(stream, level)
                print(f'{level}: {vertices} vertices, {segments} segments')
    except (OSError, ValueError) as exc:
        parser.exit(1, f'{exc}\n')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
