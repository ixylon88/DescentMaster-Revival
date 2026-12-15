#!/usr/bin/env python3
"""Differential D1 model replacement table checks against PR #156.

Private reference assets are read only. Only aggregate counts are emitted.
"""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_object_bitmaps import read_layout
from inspect_d1_polygon_commands import EOF
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_eclip_basics import REFERENCE
from verify_d1_polygon_commands import build


def tables(pig):
    models, _, _, _, _, tail = read_layout(pig)
    return len(models), tail, [struct.unpack_from('<85i', pig, tail+160+340*i)
                               for i in range(2)]


def oracle(pig):
    n, _, links = tables(pig)
    valid = {-1, *range(n)}
    return all(set(table[:n]) <= valid for table in links)


def matrix(old, new, original, exhaustive):
    n, tail, links = tables(original)
    data = bytearray(original)
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'

        def trial():
            expected = oracle(data)
            path.write_bytes(data)
            result = []
            # This historical matrix compares the PR #157 metadata prefix.
            prefix = PigMetadata.model_dying.offset
            for lib in (old, new):
                m = PigMetadata()
                C.memset(C.byref(m), 255, C.sizeof(m))
                ok = bool(lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)))
                assert ok or not any(bytes(m)[:prefix])
                result.append((ok, bytes(m)[:prefix]))
            assert path.read_bytes() == data
            (previous, before), (actual, after) = result
            assert previous, 'baseline rejected a replacement-only mutation'
            assert actual == expected
            assert not actual or before == after
            stats['accepted' if actual else 'rejected'] += 1

        trial()
        for k, table in enumerate(links):
            offset = tail+160+340*k
            for i, original_value in enumerate(table):
                values = [-1, n, -2, 85, -2147483648, 2147483647, 0, n-1]
                if not exhaustive:
                    values = [n, -1]
                for value in dict.fromkeys(values):
                    struct.pack_into('<i', data, offset+4*i, value)
                    trial()
                struct.pack_into('<i', data, offset+4*i, original_value)
            for mode in (lambda i: -1, lambda i: i, lambda i: (i+1) % max(n, 1)):
                for i in range(n):
                    struct.pack_into('<i', data, offset+4*i, mode(i))
                trial()
            struct.pack_into('<85i', data, offset, *table)
        assert data == original
    return stats


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('reader', type=Path)
    parser.add_argument('--archive', type=Path)
    args = parser.parse_args()
    old, new = (load_resource_library(q) for q in (args.baseline, args.reader))
    synthetic = Counter()
    # Cover both paths through the following object texture tables.
    for n, textures in ((0, 0), (1, 0), (3, 1), (85, 0)):
        pig = build([(EOF, (0,), textures)]*n)
        synthetic.update(matrix(old, new, pig, True))
    print('Synthetic comparisons:', dict(synthetic), flush=True)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        reference = None
        installations = 0
        for _, raw in archive_entries(args.archive, lambda name: name.lower().endswith('.pig')):
            if hashlib.sha256(raw).hexdigest() != REFERENCE:
                continue
            assert reference is None or reference == raw
            reference = raw
            installations += 1
        if reference is None:
            raise ValueError('no matching reference PIG')
        n, _, links = tables(reference)
        print('Reference inventory:', {'matching installations': installations,
              'declared sources': n,
              'dying links': sum(i != -1 for i in links[0][:n]),
              'dead links': sum(i != -1 for i in links[1][:n])}, flush=True)
        print('Reference comparisons:', dict(matrix(old, new, reference, False)), flush=True)
        assert hashlib.sha256(args.archive.read_bytes()).digest() == before
        print('Reference archive unchanged', flush=True)


if __name__ == '__main__':
    main()
