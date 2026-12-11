#!/usr/bin/env python3
"""Research-only DGSS v7 layout probe; never authorizes edits (issue #54)."""

import argparse
from pathlib import Path
import struct


FIXED_END = 0x1443
BETWEEN_OFFSET = 0x13A4
FOOTER_BYTES = 24
# Candidate 32-bit DOS ABI widths; verify against real saves before use in C89.
AI_BYTES = 8 + 350 * 184 + 2500 * 16 + 8 * 16 + 13 * 4
MAP_BYTES = 800
MAX_SEGMENTS = 800
MAX_FILE_BYTES = (FIXED_END + 6 * 4 + 350 * 268 + 175 * 24 +
                  50 * 16 + 100 * 56 + MAX_SEGMENTS * 36 + 8 +
                  20 * 16 + 42 + 50 * 40 + 20 + AI_BYTES +
                  MAP_BYTES + FOOTER_BYTES)


class LayoutMismatch(ValueError):
    pass


class Cursor:
    def __init__(self, data, offset):
        self.data = data
        self.offset = offset

    def take(self, size):
        if size < 0 or size > len(self.data) - self.offset:
            raise LayoutMismatch('truncated section')
        start = self.offset
        self.offset += size
        return start

    def count(self, maximum):
        value = struct.unpack_from('<I', self.data, self.take(4))[0]
        if value > maximum:
            raise LayoutMismatch('count exceeds source limit')
        return value

    def counted(self, maximum, width):
        count = self.count(maximum)
        return count, self.take(count * width)


def probe(data, segments=None):
    """Return matching segment counts, or [None] for a between-level layout."""
    if len(data) < FIXED_END + FOOTER_BYTES or len(data) > MAX_FILE_BYTES:
        return []
    if data[:8] != b'DGSS\x07\x00\x00\x00':
        return []
    between = struct.unpack_from('<I', data, BETWEEN_OFFSET)[0]
    if between == 1:
        return [None] if len(data) == FIXED_END + FOOTER_BYTES else []
    if between != 0:
        return []

    try:
        prefix = Cursor(data, FIXED_END)
        if prefix.counted(350, 268)[0] == 0:
            return []
        prefix.counted(175, 24)
        prefix.counted(50, 16)
        prefix.counted(100, 56)
    except LayoutMismatch:
        return []

    candidates = range(1, MAX_SEGMENTS + 1) if segments is None else [segments]
    matches = []
    for count in candidates:
        if not 1 <= count <= MAX_SEGMENTS:
            continue
        try:
            tail = Cursor(data, prefix.offset)
            tail.take(36 * count)
            tail.take(8)
            tail.counted(20, 16)
            tail.take(42)
            tail.counted(50, 40)
            tail.take(20 + AI_BYTES + MAP_BYTES + FOOTER_BYTES)
            if tail.offset == len(data):
                matches.append(count)
        except LayoutMismatch:
            continue
    return matches


def self_test():
    header = bytearray(FIXED_END)
    header[:8] = b'DGSS\x07\x00\x00\x00'
    body = (struct.pack('<I', 1) + bytes(268) + bytes(12) + bytes(36 * 3) +
            bytes(8 + 4 + 42 + 4 + 20 + AI_BYTES + MAP_BYTES + FOOTER_BYTES))
    save = bytes(header) + body
    assert probe(save, 3) == [3]
    assert 3 in probe(save)
    assert probe(save, 2) == []
    assert probe(save[:-1], 3) == []
    assert probe(save + b'\x00', 3) == []
    assert probe(save[:FIXED_END] + struct.pack('<I', 351) + save[FIXED_END+4:], 3) == []
    assert probe(save[:4] + b'\x06' + save[5:], 3) == []
    assert probe(save[:FIXED_END], 3) == []
    struct.pack_into('<I', header, BETWEEN_OFFSET, 1)
    short = bytes(header) + bytes(FOOTER_BYTES)
    assert probe(short) == [None]
    assert probe(short + b'\x00') == []
    struct.pack_into('<I', header, BETWEEN_OFFSET, 2)
    assert probe(bytes(header) + bytes(FOOTER_BYTES)) == []
    print('11 synthetic layout checks passed (not game-valid saves).')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('save', nargs='*', type=Path)
    parser.add_argument('--segments', type=int, choices=range(1, MAX_SEGMENTS+1), metavar='1..800')
    parser.add_argument('--self-test', action='store_true')
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if not args.save and not args.self_test:
        parser.error('provide at least one save or --self-test')
    failed = False
    for path in args.save:
        try:
            with path.open('rb') as stream:
                data = stream.read(MAX_FILE_BYTES + 1)
            matches = probe(data, args.segments)
            print(f'{path.name}: {len(data)} bytes; candidate layouts: {matches}')
            failed |= not bool(matches)
        except OSError as exc:
            print(f'{path.name}: read failed: {exc}')
            failed = True
    return int(failed)


if __name__ == '__main__':
    raise SystemExit(main())
