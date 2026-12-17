#!/usr/bin/env python3
"""Read-only recovery of persisted schema-2 intent, on native Windows."""
import argparse
from collections import Counter
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

from verify_d1_archive_edits import edit
from verify_d1_bound_recovery import LEAVES, RECEIPT, api, bound, identity, open_handle, receipt_bytes
from verify_d1_installation import contents, header, hog
from verify_d1_installation_review import MODES
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle, run
from verify_d1_streaming_positions import fixture


def review(exe, saves, game, source=None, *, schema3=False):
    cmd = [str(exe), '--bound-v3-recovery' if schema3 else '--bound-v2-recovery',
           str(saves), str(game)]
    if source is not None:
        cmd.append(str(source))
    p = subprocess.run(cmd, capture_output=True, text=True)
    assert not p.stderr and len(p.stdout.splitlines()) == 1, (p.stdout, p.stderr)
    r = dict(item.split('=', 1) for item in p.stdout.split())
    assert p.returncode == (3 if r['status'] == '6' else 1), (r, p.returncode)
    if r['status'] == '6':
        assert r['discovery'] == '5' and r['scope'] == '1', r
        assert r['evidence'] == '1' and r['pair'] == '1', r
        assert r['pending'] == '3/3' and r['candidates'] == '1/1', r
        if r['operation'] == '1':
            assert r['edit'] == '1/1/0' and r['restore'] == '0/0/0/0' and r['record'] == '0', r
        else:
            assert r['operation'] == '2' and r['edit'] == '0/0/0', r
            assert r['restore'] == '1/1/0/1' and r['record'] == '1', r
    return r


def sealed_change(wire, offset, data):
    wire = bytearray(wire[:380])
    wire[offset:offset + len(data)] = data
    return bytes(wire) + struct.pack('<I', zlib.crc32(wire))


def synthetic(exe):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    data = bytes(header(raw))
    other = bytes(header(raw, 2))
    default_intent, edited, _ = edit(data, 0)
    stats = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        game = root / 'game'
        game.mkdir()
        pig = game / 'DESCENT.PIG'
        pig.write_bytes(valid_pig())
        (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl) + hog('LEVEL02.RDL', rdl)[3:])

        def trial(status, *, state=0, intent=default_intent, right=edited, restore=False,
                  alter=None, select=None, modify_wire=None, prepare=True, expected=None,
                  lock=None, category='held'):
            with tempfile.TemporaryDirectory(dir=root) as case:
                work = Path(case)
                saves, history, alternate = (work / n for n in ('saves', 'history', 'alternate'))
                for d in (saves, history, alternate):
                    d.mkdir()
                slot, backup, stage = (saves / n for n in LEAVES)
                receipt, source = saves / RECEIPT, history / 'source.bak'
                slot.write_bytes(data)
                stage.write_bytes(right)
                if restore:
                    source.write_bytes(right)
                request = None if restore else intent
                locator = source if restore else None
                wire = oracle(k, saves, request, locator)
                if prepare:
                    result = run(commands(exe, saves, game, request, locator))
                    assert result['status'] == '7' and receipt.read_bytes() == wire, result
                else:
                    receipt.write_bytes(wire)
                if modify_wire:
                    receipt.write_bytes(modify_wire(receipt.read_bytes(), saves, source))
                if state >= 1:
                    slot.rename(backup)
                if state == 2:
                    stage.rename(slot)
                if alter:
                    alter(saves, history, alternate, source)
                chosen = select(saves, history, alternate, source) if select else locator
                dirs = (saves, history, alternate, game)
                before = tuple(contents(d) for d in dirs)
                tracked = tuple(p for d in dirs for p in d.iterdir() if p.is_file())
                before_ids = tuple(identity(k, p) for p in tracked)
                h = open_handle(k, lock(saves, source), 0x80000000, 0) if lock else None
                try:
                    r = review(exe, saves, game, chosen)
                finally:
                    if h is not None:
                        assert k.CloseHandle(h)
                assert r['status'] in tuple(map(str, status if isinstance(status, tuple) else (status,))), r
                if expected:
                    assert all(r[key] == str(value) for key, value in expected.items()), (r, expected)
                assert before == tuple(contents(d) for d in dirs), r
                assert before_ids == tuple(identity(k, p) for p in tracked), r
                if r['status'] == '6':
                    assert r['state'] == str(state + 2), r
                    assert r['original_index'] == str(0 if state == 0 else 1), r
                    assert r['staged_index'] == str(0 if state == 2 else 2), r
                    assert bound(exe, saves, game)['status'] == '1', r
                    assert before == tuple(contents(d) for d in dirs)
                    assert before_ids == tuple(identity(k, p) for p in tracked)
                    stats['legacy V2 held'] += 1
                stats[category] += 1

        for groups, noop in MODES:
            request, output, _ = edit(data, groups, noop)
            for state in range(3):
                trial(6, state=state, intent=request, right=output, category='Save incomplete')
        for state in range(3):
            trial(6, state=state, restore=True, category='Restore incomplete')
            trial(6, state=state, restore=True, right=other, category='Restore incomplete',
                  expected={'context': 2})
        trial(6, restore=True, category='Restore renamed in same parent',
              alter=lambda s,h,a,p: p.rename(h / 'renamed.bak'),
              select=lambda s,h,a,p: h / 'renamed.bak')
        trial(8, restore=True, alter=lambda s,h,a,p: p.rename(a / p.name),
              select=lambda s,h,a,p: a / p.name, expected={'record': 0})
        def replacement(s, h, a, p):
            p.rename(h / 'original.bak')
            p.write_bytes((h / 'original.bak').read_bytes())
        trial(8, restore=True, alter=replacement, expected={'record': 0})
        trial(8, restore=True, alter=lambda s,h,a,p: p.write_bytes(data),
              expected={'record': 0})
        trial(8, restore=True, alter=lambda s,h,a,p: p.write_bytes(edited[:-1]),
              expected={'record': 0})
        trial(8, restore=True, alter=lambda s,h,a,p: p.unlink(), expected={'record': 0})
        trial(8, restore=True, select=lambda *args: None, expected={'record': 0})
        trial(8, restore=True, select=lambda s,h,a,p: s / LEAVES[2], expected={'record': 0})
        trial(8, restore=True, select=lambda s,h,a,p: s / RECEIPT, expected={'record': 0})
        trial(3, restore=True, lock=lambda s,p: p, expected={'record': 0})
        trial(3, restore=True, alter=lambda s,h,a,p: os.link(p, a / 'hardlink.bak'),
              expected={'record': 0})
        trial(3, restore=True, select=lambda s,h,a,p: h / 'missing' / p.name)
        trial(8, restore=True, select=lambda s,h,a,p: str(p) + ':stream')
        trial(0, select=lambda s,h,a,p: p)

        # Correct CRC but different recorded request. O/S fingerprints
        # still match, yet independent edit integrity must reject Stage.
        trial(7, modify_wire=lambda w,s,p: sealed_change(w, 320, struct.pack('<I', 77)),
              expected={'edit': '1/1/6', 'evidence': 1})
        trial(7, right=data, prepare=False, expected={'edit': '1/1/6'})
        trial(1, modify_wire=lambda w,s,p: w[:-1], expected={'discovery': 3})
        trial(1, modify_wire=lambda w,s,p: w + b'\0', expected={'discovery': 3})
        trial(1, modify_wire=lambda w,s,p: w[:350] + bytes([w[350] ^ 1]) + w[351:],
              expected={'discovery': 3})
        trial(1, modify_wire=lambda w,s,p: sealed_change(w, 4, b'\x03'),
              expected={'discovery': 3})
        trial(1, modify_wire=lambda w,s,p: receipt_bytes(k, s, 1), expected={'discovery': 3})
        trial(1, modify_wire=lambda w,s,p: sealed_change(w, 200, identity(k, game)),
              expected={'discovery': 4})
        trial(1, alter=lambda s,h,a,p: (s / RECEIPT).unlink(), expected={'discovery': 1})
        trial(2, alter=lambda s,h,a,p: (s / LEAVES[1]).write_bytes(b'existing'))
        trial(2, alter=lambda s,h,a,p: (s / LEAVES[2]).write_bytes(data))
        trial(3, lock=lambda s,p: s / RECEIPT)
        pig_bytes = pig.read_bytes()
        pig.unlink()
        trial(5, prepare=False, expected={'pair': 3})
        pig.write_bytes(b'bad')
        trial(5, prepare=False, expected={'pair': 3})
        pig.write_bytes(pig_bytes)
    print('Synthetic native schema-2 recovery:', dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve())
