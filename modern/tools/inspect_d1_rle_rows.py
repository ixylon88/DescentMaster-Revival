#!/usr/bin/env python3
"""Audit D1 Registered compressed row structure without reconstructing pixels.

Source-derived strict row/table consistency model, not an engine emulator.
Only aggregate statistics and synthetic tests leave the reader.
"""
import argparse
from collections import Counter
import hashlib
from itertools import product
from pathlib import Path
import random
import re
import struct

from audit_d1_assets import archive_entries
from inspect_d1_wall_bitmaps import bitmap_headers, wall_candidates, resolve
from verify_d1_eclip_basics import REFERENCE


class InvalidRow(ValueError):
    pass


def row_tokens(row, width):
    """Return counts (not colors); require exact width and terminal marker."""
    i = produced = 0
    stats = Counter()
    while i < len(row):
        token = row[i]
        i += 1
        if token == 224:
            if i != len(row):
                raise InvalidRow('early terminator / row padding')
            if produced != width:
                raise InvalidRow('short decoded row')
            return stats
        if token < 224:
            count = 1
            stats['literal tokens'] += 1
        else:
            count = token - 224
            if i == len(row):
                raise InvalidRow('missing run value')
            i += 1  # All 256 following byte values are data, including E0.
            stats['run tokens'] += 1
            stats['one-pixel runs'] += count == 1
            stats['31-pixel runs'] += count == 31
        produced += count
        if produced > width:
            raise InvalidRow('long decoded row')
    raise InvalidRow('missing terminator')


def block_rows(block, width, height):
    """Check exact size/table extent; return row lengths and token counts."""
    if len(block) < 4:
        raise InvalidRow('missing size word')
    z, = struct.unpack_from('<i', block)
    if z != len(block):
        raise InvalidRow('size word mismatch')
    if z < 4+height:
        raise InvalidRow('short row table')
    lengths = list(block[4:4+height])
    if any(n == 0 for n in lengths):
        raise InvalidRow('empty encoded row')
    if 4+height+sum(lengths) != z:
        raise InvalidRow('row table / block extent mismatch')
    pos = 4+height
    stats = Counter()
    for n in lengths:
        stats.update(row_tokens(block[pos:pos+n], width))
        pos += n
    return lengths, stats


def make_block(rows):
    header = bytes(map(len, rows))
    body = b''.join(rows)
    return struct.pack('<i', 4+len(header)+len(body))+header+body


def inventory(data):
    records, xlat, basic = bitmap_headers(data)
    if basic['directory invalid span'] or basic['directory invalid offset']:
        raise ValueError('basic bitmap span bounds failed')
    d, = struct.unpack_from('<I', data)
    b, n = struct.unpack_from('<II', data, d)
    p = d+8+17*b+20*n
    source = set.union(*wall_candidates(data))
    low = {resolve(i, xlat, True) for i in source}
    if any(i >= len(records) for i in source | low):
        raise ValueError('wall bitmap bounds failed')
    groups = {'all RLE': set(range(1, b+1)),
              '64x64 RLE': {i for i, (w, h, _) in enumerate(records) if (w,h)==(64,64)},
              'other-size RLE': {i for i, (w, h, _) in enumerate(records) if (w,h)!=(64,64)},
              'normal wall RLE': source, 'low-memory wall RLE': low,
              'wall union RLE': source | low}
    counters = {name: Counter() for name in groups}
    ranges = {name: {} for name in groups}

    def extent(name, key, values):
        if not values:
            return
        lo, hi = min(values), max(values)
        old = ranges[name].get(key)
        ranges[name][key] = (min(old[0], lo), max(old[1], hi)) if old else (lo, hi)

    for i in range(1, b+1):
        w, h, rle = records[i]
        if not rle:
            continue
        o, = struct.unpack_from('<i', data, d+8+17*(i-1)+13)
        start = p+o
        z, = struct.unpack_from('<i', data, start)
        for name, ids in groups.items():
            if i in ids:
                c = counters[name]
                c['records'] += 1
                c['expected rows'] += h
                c['stored bytes'] += z
                c['raw-equivalent bytes'] += w*h
                c['compressed greater than raw'] += z > w*h
                c['zero dimension records'] += not w or not h
                extent(name, 'size word', [z])
                extent(name, 'width', [w])
                extent(name, 'height', [h])
        try:
            lengths, tokens = block_rows(memoryview(data)[start:start+z], w, h)
        except InvalidRow as exc:
            for name, ids in groups.items():
                if i in ids:
                    counters[name]['invalid: '+str(exc)] += 1
            continue
        for name, ids in groups.items():
            if i in ids:
                c = counters[name]
                c['valid records'] += 1
                c['valid rows'] += len(lengths)
                c.update(tokens)
                extent(name, 'row bytes', lengths)
    print(f'Directory: {b} bitmaps, {basic["directory RLE"]} RLE, {b-basic["directory RLE"]} raw')
    for name in groups:
        c = counters[name]
        print(name+':')
        for key in sorted(c):
            print(f'  {key}: {c[key]}')
        for key, (lo, hi) in sorted(ranges[name].items()):
            print(f'  {key} range: {lo}..{hi}')
    if counters['all RLE']['records'] != counters['all RLE']['valid records']:
        raise ValueError('strict row consistency outliers; inspect before implementing a rule')


# Independent regular grammar, followed by token-weight sum. Neither
# this nor the bounded parser writes decoded pixels.
ROW_GRAMMAR = re.compile(rb'(?:[\x00-\xdf]|[\xe1-\xff][\x00-\xff])*\xe0')
TOKEN_GRAMMAR = re.compile(rb'[\x00-\xdf]|[\xe1-\xff][\x00-\xff]')


def grammatical_width(row):
    if not ROW_GRAMMAR.fullmatch(row):
        return None
    return sum(1 if len(t) == 1 else t[0] - 224
               for t in TOKEN_GRAMMAR.findall(row[:-1]))


def accepts_row(row, w):
    try:
        row_tokens(row, w)
    except InvalidRow:
        return False
    return True


def self_test():
    grammar_cases = 0
    for n in range(6):
        for values in product((0, 42, 223, 224, 225, 226, 254, 255), repeat=n):
            row = bytes(values)
            w = grammatical_width(row)
            widths = (0, 64) if w is None else sorted({w, max(0,w-1), w+1})
            for width in widths:
                assert accepts_row(row, width) == (w == width)
                grammar_cases += 1

    literal_cases = 0
    for color in range(256):
        assert accepts_row(bytes((color,224)), 1) == (color < 224)
        literal_cases += 1
    run_cases = 0
    for n in range(1,32):
        for value in range(256):
            assert accepts_row(bytes((224+n,value,224)), n)
            run_cases += 1

    rng = random.Random(20261215)
    for _ in range(1024):
        row = bytearray()
        width = 0
        for _ in range(rng.randrange(1,100)):
            if rng.randrange(2):
                row.append(rng.randrange(224))
                width += 1
            else:
                n = rng.randrange(1,32)
                row.extend((224+n,rng.randrange(256)))
                width += n
        row.append(224)
        assert grammatical_width(bytes(row)) == width
        assert accepts_row(row, width)
        assert not accepts_row(row, width+1)

    # Synthetic block boundaries; no original artwork or pixels.
    row = bytes((255,7,255,224,226,0,224))  # 31+31+2=64
    valid = make_block([row]*64)
    assert block_rows(valid,64,64)[0] == [7]*64
    # Noncanonical repeat of adjacent literals and single low-valued run:
    # valid token stream, not a mandate to reproduce the producer's choices.
    assert block_rows(make_block([bytes((4,4,225,4,224))]),3,1)
    assert block_rows(make_block([bytes((224,))]),0,1)
    assert block_rows(make_block([]),0,0)
    assert block_rows(make_block([bytes([0]*254+[224])]),254,1)
    wide = bytes((255,0))*16+bytes((239,224,224))
    assert block_rows(make_block([wide]),511,1)
    # The diagram uses exactly these two synthetic scanlines.
    illustrated = bytes.fromhex("0F 00 00 00 06 03 07 E6 2A E1 E0 E0 E8 FF E0")
    assert block_rows(illustrated,8,2)[0] == [6,3]
    # Maximum possible block extent from the one-byte row table.
    maximum = make_block([bytes([0]*254+[224])]*255)
    assert len(maximum) == 65284 and block_rows(maximum,254,255)[0] == [255]*255
    invalid = [
        (b'',64,64), (valid[:-1],64,64),
        (struct.pack('<i',-1)+valid[4:],64,64),
        (struct.pack('<i',4)+b'',64,64),
        (valid[:4]+bytes(1)+valid[5:],64,64),
        (valid[:4]+bytes((8,))+valid[5:],64,64),
        (valid[:4]+bytes((6,))+valid[5:],64,64),
        (struct.pack('<i',len(valid)+1)+valid[4:]+b'\0',64,64),
        (make_block([bytes((224,0))]),0,1),
        (make_block([bytes((225,))]),1,1),
        (make_block([bytes((225,224))]),1,1),
        (make_block([bytes((1,224))]),2,1),
        (make_block([bytes((1,1,224))]),1,1),
        (make_block([bytes((1,))]),1,1),
        # Preserve total size; make first row's table entry point into
        # the second row and vice versa. The size word remains valid.
        (valid[:4]+bytes((8,6))+valid[6:],64,64),
    ]
    for block,w,h in invalid:
        try:
            block_rows(block,w,h)
        except InvalidRow:
            continue
        raise AssertionError('invalid synthetic block accepted')
    print(f'PASS: {grammar_cases} small grammar/width comparisons, '
          f'{literal_cases} literal cases, {run_cases} run cases, '
          f'1024 generated rows (three comparisons each), '
          f'8 positive and {len(invalid)} negative block cases')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--self-test', action='store_true')
    inputs = parser.add_mutually_exclusive_group()
    inputs.add_argument('--archive', type=Path)
    inputs.add_argument('--pig', type=Path)
    args = parser.parse_args()
    if not (args.self_test or args.archive or args.pig):
        parser.error('provide --self-test and/or reference input')
    if args.self_test:
        self_test()
    if args.pig:
        data = args.pig.read_bytes()
        if hashlib.sha256(data).hexdigest() != REFERENCE:
            raise ValueError('not the known Registered reference PIG')
        inventory(data)
        assert hashlib.sha256(args.pig.read_bytes()).hexdigest() == REFERENCE
        print('Input SHA-256 unchanged')
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() == REFERENCE:
                matches += 1
                if matches == 1:
                    inventory(data)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest() != before:
            raise ValueError('reference missing or archive changed')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
