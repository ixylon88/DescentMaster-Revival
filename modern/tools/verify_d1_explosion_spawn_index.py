#!/usr/bin/env python3
"""Differential tests of the scheduled spawn physical Robot_info index.

The reference model enumerates the physical slots independently of
the declared robot count. Private archive inputs are read only and
identified locally; print only aggregate counts.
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
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_eclip_basics import REFERENCE
from verify_d1_override import SAVE, root
from verify_d1_streaming_positions import pig_fixture


def bind(old, new):
    for lib in (old, new):
        f = lib.dms_d1_resource_explosion_target
        f.argtypes = [C.POINTER(PigMetadata), C.POINTER(C.c_ubyte), C.c_int, C.c_int]
        f.restype = C.c_int
    f = new.dms_d1_resource_explosion_spawn_index
    f.argtypes = [C.POINTER(C.c_ubyte), C.c_int]
    f.restype = C.c_int


def metadata(old, new, pig):
    a, b = PigMetadata(), PigMetadata()
    with tempfile.TemporaryDirectory() as folder:
        p = Path(folder) / 'copy.pig'
        p.write_bytes(pig)
        for lib, m in ((old, a), (new, b)):
            assert lib.dms_d1_pig_metadata(os.fsencode(p), C.byref(m))
        assert p.read_bytes() == pig
    assert bytes(a) == bytes(b)
    return a, b


def trial(old, new, data, p, spawn, deletion, stats):
    a, b = data
    buf = (C.c_ubyte * 264).from_buffer_copy(p)
    previous = bool(old.dms_d1_resource_object(C.byref(a), buf))
    assert previous == bool(new.dms_d1_resource_object(C.byref(b), buf))
    transition = bool(old.dms_d1_resource_explosion_target(C.byref(a), buf, spawn, deletion))
    assert transition == bool(new.dms_d1_resource_explosion_target(C.byref(b), buf, spawn, deletion))
    active = bool(spawn and p[4] != 255 and not p[13] & 2)
    expected = not active or p[5] in range(30)
    actual = bool(new.dms_d1_resource_explosion_spawn_index(buf, spawn))
    assert bytes(buf) == p
    assert actual == expected
    combined = transition and actual
    stats['index accepted' if actual else 'index rejected'] += 1
    stats['combined accepted' if combined else 'combined rejected'] += 1
    stats['previously accepted current and model/union, new index rejected'] += previous and transition and not actual
    return combined


def synthetic(old, new):
    counts = Counter()
    pig = pig_fixture()
    tail = struct.unpack_from('<I', pig)[0] - 6640
    struct.pack_into('<170i', pig, tail + 160, *([-1] * 170))
    struct.pack_into('<ii', pig, 22916, 1, 1)
    for declared in (0, 24, 30):
        struct.pack_into('<I', pig, 38440, declared)
        data = metadata(old, new, pig)
        for typ in (*range(15), 255):
            for render in (0, 1, 2, 3, 4, 5, 7):
                for oid in range(256):
                    p = bytearray(264)
                    p[4], p[5], p[12] = typ, oid, render
                    struct.pack_into('<i', p, 256, -1)
                    for flags in (0, 2, 16):
                        p[13] = flags
                        # Nonzero bitset masks need not equal one.
                        for spawn, deletion in ((0, 0), (1, 0), (0, 1), (128, 1)):
                            trial(old, new, data, p, spawn, deletion, counts)
    print('Synthetic spawn index comparisons:', dict(counts), flush=True)


def reference(old, new, path):
    before = hashlib.sha256(path.read_bytes()).digest()
    pigs, saves = {}, []
    for name, raw in archive_entries(path, lambda n: n.lower().endswith('.pig') or SAVE.search(n)):
        if name.lower().endswith('.pig'):
            if hashlib.sha256(raw).hexdigest() == REFERENCE:
                key = root(name)
                assert key not in pigs or pigs[key] == raw
                pigs[key] = raw
        elif raw[:8] == b'DGSS\x07\0\0\0':
            saves.append((root(name), raw))
    if not pigs:
        raise ValueError('no matching reference PIG')
    pig = next(iter(pigs.values()))
    assert all(raw == pig for raw in pigs.values())
    data = metadata(old, new, pig)
    inventory = Counter({'scheduled sources': 0, 'scheduled active targets': 0,
                         'active records': 0, 'physical ID fit': 0})
    actual, hypothetical, unique = Counter(), Counter(), set()
    for folder, save in saves:
        if folder not in pigs:
            continue
        matches = probe(save)
        if len(matches) != 1 or matches == [None]:
            continue
        fingerprint = hashlib.sha256(save).digest()
        if fingerprint in unique:
            continue
        unique.add(fingerprint)
        cur = Cursor(save, FIXED_END)
        count, start = cur.counted(350, 264)
        records = [save[start + 264*i:start + 264*(i+1)] for i in range(count)]
        targets = {}
        for i, p in enumerate(records):
            if p[4] == 255 or p[10] != 2 or p[13] & 2:
                continue
            a, b, t = struct.unpack_from('<iiH', p, 158)
            if a < 0 and b < 0:
                continue
            assert 0 <= t < count and t != i
            inventory['scheduled sources'] += 1
            flags = targets.setdefault(t, [False, False])
            flags[0] |= a >= 0
            flags[1] |= b >= 0
        for t, (spawn, deletion) in targets.items():
            p = records[t]
            if p[4] == 255 or p[13] & 2 or p[12] == 6:
                continue
            inventory['scheduled active targets'] += 1
            trial(old, new, data, p, spawn, deletion, actual)
        for p in records:
            if p[4] == 255 or p[13] & 2 or p[12] == 6:
                continue
            inventory['active records'] += 1
            inventory['physical ID fit'] += p[5] < 30
            for oid in (p[5], 0, 29, 30, 255):
                edited = bytearray(p)
                edited[5] = oid
                for spawn, deletion in ((0, 0), (1, 0), (0, 1), (1, 1)):
                    trial(old, new, data, edited, spawn, deletion, hypothetical)
    if not unique:
        raise ValueError('no paired reference saves')
    inventory['distinct paired saves'] = len(unique)
    inventory['matching installations'] = len(pigs)
    print('Reference inventory:', dict(sorted(inventory.items())), flush=True)
    print('Actual scheduled comparisons:', dict(actual), flush=True)
    print('Hypothetical reference comparisons:', dict(hypothetical), flush=True)
    assert hashlib.sha256(path.read_bytes()).digest() == before
    print('Reference archive unchanged', flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline', type=Path)
    parser.add_argument('reader', type=Path)
    parser.add_argument('--archive', type=Path)
    args = parser.parse_args()
    old, new = (load_resource_library(q) for q in (args.baseline, args.reader))
    bind(old, new)
    synthetic(old, new)
    if args.archive:
        reference(old, new, args.archive)


if __name__ == '__main__':
    main()
