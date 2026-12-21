#!/usr/bin/env python3
"""Synthetic Windows-only exclusive v2 receipt preparation, independent byte oracle."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

from verify_d1_archive_edits import BASE, Patch, edit
from verify_d1_bound_recovery import LEAVES, RECEIPT, api, bound, identity, open_handle, receipt_bytes
from verify_d1_installation import contents, countdown_fixture, ordinary_rotation_fixture, ordinary_linear_fixture, ordinary_contact_fixture, special_contact_fixture, sphere_contact_fixture, weapon_contact_fixture, weapon_drift_fixture, header, hog
from verify_d1_installation_review import MODES, intent_values
from verify_d1_integrated_resources import valid_pig
from verify_d1_streaming_positions import fixture


def commands(exe, saves, game, intent=None, source=None, leaves=LEAVES):
    assert (intent is None) != (source is None)
    cmd = [str(exe), '--prepare-v2-save' if intent is not None else '--prepare-v2-restore',
           str(saves), str(game), *leaves]
    cmd += list(map(str, intent_values(intent))) if intent is not None else [str(source)]
    return cmd


def result(p):
    assert not p.stderr and len(p.stdout.splitlines()) == 1, (p.stdout, p.stderr)
    r = dict(item.split('=', 1) for item in p.stdout.split())
    assert p.returncode == (3 if r['status'] in ('7', '11') else 1), (r, p.returncode)
    if r['status'] in ('7', '11'):
        assert r['receipt'] == '1/1' and r['intent'] == '1/0', r
        assert r['scope'] == '1' and r['evidence'] == '1' and r['pair'] == '1', r
        assert r['pending'] == '3/3', r
    return r


def run(cmd):
    return result(subprocess.run(cmd, text=True, capture_output=True))


def oracle(k, saves, intent=None, source=None, object_leaves=(LEAVES[0], LEAVES[2])):
    """Canonical wire independent of native serializer and hash implementation."""
    prefix = bytearray(receipt_bytes(k, saves, 1 if intent is not None else 2,
                                     object_leaves=object_leaves)[:316])
    prefix[4] = 2
    if intent is not None:
        words = list(intent_values(intent))
        # Mask off unused fields; wire always uses sixteen LE 32-bit words.
        for mask, indices in ((1, (2, 3)), (2, (4,)), (4, tuple(range(5, 13))),
                              (8, (13, 14)), (16, (15,))):
            if not intent.groups & mask:
                for i in indices:
                    words[i] = 0
        payload = struct.pack('<16I', *(n & 0xffffffff for n in words))
    else:
        source = Path(source)
        data = source.read_bytes()
        payload = (identity(k, source.parent) + identity(k, source) +
                   struct.pack('<II', len(data) >> 32, len(data) & 0xffffffff) +
                   hashlib.sha256(data).digest())
    wire = prefix + payload
    assert len(wire) == 380
    return wire + struct.pack('<I', zlib.crc32(wire))


def synthetic(exe):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    data = bytes(header(raw))
    other = bytes(header(raw, 2))
    intended, edited, _ = edit(data, 0)
    assert edited != data
    wanted = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        game, history = root / 'game', root / 'history'
        game.mkdir()
        history.mkdir()
        pig = game / 'DESCENT.PIG'
        base = game / 'DESCENT.HOG'
        pig.write_bytes(valid_pig())
        base.write_bytes(hog('LEVEL01.RDL', rdl) + hog('LEVEL02.RDL', rdl)[3:])

        def trial(status, *, left=data, right=edited, intent=intended, restore=False,
                  source_data=None, select=None, source_same_dir=False, setup=None,
                  leaves=LEAVES, directory=game, lock=None, expected=None, race=False):
            with tempfile.TemporaryDirectory(dir=root) as name:
                saves = Path(name)
                slot, backup, stage = (saves / leaf for leaf in LEAVES)
                receipt = saves / RECEIPT
                slot.write_bytes(left)
                stage.write_bytes(right)
                # A distinct disposable history per case prevents leftover links.
                with tempfile.TemporaryDirectory(dir=history) as hist:
                    historical = (saves if source_same_dir else Path(hist)) / 'selected.bak'
                    if source_data is not None:
                        historical.write_bytes(source_data)
                    if setup:
                        setup(saves, slot, backup, stage, receipt, historical)
                    chosen = select(saves, slot, backup, stage, receipt, historical) if select else historical
                    request = None if restore else intent
                    source = chosen if restore else None
                    before = contents(saves), contents(game), contents(Path(hist))
                    existing_id = identity(k, receipt) if receipt.is_file() else None
                    tracked = tuple(p for p in (slot, stage, backup, historical) if p.is_file())
                    before_ids = tuple(identity(k, p) for p in tracked)
                    cmd = commands(exe, saves, directory, request, source, leaves)
                    h = open_handle(k, lock(slot, stage, historical, receipt), 0x80000000, 0) if lock else None
                    try:
                        if race:
                            children = [subprocess.Popen(cmd, text=True, stdout=subprocess.PIPE,
                                                         stderr=subprocess.PIPE) for _ in range(2)]
                            results = []
                            for child in children:
                                stdout, stderr = child.communicate(timeout=30)
                                results.append(result(subprocess.CompletedProcess(cmd, child.returncode,
                                                                                  stdout, stderr)))
                            assert sum(r['status'] == '7' for r in results) == 1, results
                            loser = next(r for r in results if r['status'] != '7')
                            assert loser['status'] in ('2', '6') and loser['receipt'] == '0/0', results
                            r = next(r for r in results if r['status'] == '7')
                            wanted['race loser held'] += 1
                        else:
                            r = run(cmd)
                    finally:
                        if h is not None:
                            assert k.CloseHandle(h)
                    assert r['status'] in tuple(map(str, status if isinstance(status, tuple) else (status,))), r
                    if expected:
                        assert all(r[key] == str(value) for key, value in expected.items()), (r, expected)
                    after = contents(saves), contents(game), contents(Path(hist))
                    assert tuple(identity(k, p) for p in tracked) == before_ids, r
                    if r['status'] == '7':
                        assert receipt.read_bytes() == oracle(k, saves, request, source), r
                        # Exactly one new file; no rename of O/S, no change to B or resources.
                        after[0].pop(RECEIPT)
                        assert after == before and not backup.exists(), (r, after[0].keys())
                        new_id = identity(k, receipt)
                        wire = receipt.read_bytes()
                        repeat = run(cmd)
                        assert repeat['status'] == '2' and repeat['receipt'] == '0/0', repeat
                        assert identity(k, receipt) == new_id and receipt.read_bytes() == wire
                        # V1 recovery must not accept or rewrite a V2 receipt.
                        legacy = bound(exe, saves, game)
                        assert legacy['status'] != '6' and receipt.read_bytes() == wire, legacy
                        assert identity(k, receipt) == new_id
                        wanted['incomplete'] += 1
                        wanted['existing V2 held'] += 1
                        wanted['legacy V2 held'] += 1
                    else:
                        assert r['receipt'] == '0/0' and after == before, (r, after, before)
                        if existing_id is not None:
                            assert identity(k, receipt) == existing_id
                        wanted['held'] += 1

        for groups, noop in MODES:
            request, output, _ = edit(data, groups, noop)
            trial(7, intent=request, right=output, expected={'opened': 4, 'missing': 2})
        trial(7, race=True)
        trial(4, right=data, expected={'intent': '1/6'})
        extra = bytearray(edited)
        extra[100] ^= 1
        trial(4, right=bytes(extra), expected={'intent': '1/6'})
        invalid, output, _ = edit(data, 0)
        invalid.lives = 256
        trial(4, intent=invalid, right=output, expected={'intent': '1/4'})
        invalid.lives = output[BASE + 40]
        invalid.groups = 2
        trial(4, intent=invalid, right=output, expected={'intent': '1/4'})
        trial(3, right=other, expected={'pair': 4})
        trial(3, right=edited[:-1], expected={'pair': 3})
        trial(3, left=b'DGSS', expected={'pair': 3})
        pig_data = pig.read_bytes()
        pig.unlink()
        trial(3, expected={'pair': 3})
        pig.write_bytes(b'bad')
        trial(3, expected={'pair': 3})
        pig.write_bytes(pig_data)

        trial(7, restore=True, source_data=edited, expected={'opened': 5, 'missing': 2})
        trial(7, restore=True, source_data=other, right=other, expected={'context': 2})
        trial(7, restore=True, source_data=data, right=data, source_same_dir=True)
        for wrong in (data, bytes(extra), edited[:-1], edited + b'\0', b''):
            trial(4, restore=True, source_data=wrong, expected={'intent': '1/6'})
        trial(4, restore=True, expected={'intent': '0/0'})
        for which in (1, 3):  # slot and stage, not independent sources
            trial(4, restore=True, select=lambda *args: args[which])
        trial(1, restore=True, select=lambda s,o,b,t,r,h: t.with_name(t.name.upper()),
              expected={'scope': 4})
        trial(1, restore=True, source_data=edited, lock=lambda o,t,h,r: h)
        trial(1, restore=True, source_data=edited,
              setup=lambda s,o,b,t,r,h: os.link(h, h.with_name('alias.bak')))
        trial(1, restore=True, source_data=edited, select=lambda s,o,b,t,r,h: h.parent)
        trial(1, restore=True, select=lambda s,o,b,t,r,h: h.parent / 'missing' / 'source.bak')

        def junction_source(saves, slot, backup, stage, receipt, historical):
            junction = saves / 'history-junction'
            p = subprocess.run(['cmd.exe', '/D', '/C', 'mklink', '/J',
                                str(junction), str(historical.parent)],
                               capture_output=True, text=True)
            assert p.returncode == 0, (p.stdout, p.stderr)
            return junction / historical.name

        trial(1, restore=True, source_data=edited, select=junction_source)
        trial(0, restore=True, select=lambda s,o,b,t,r,h: str(h) + ':stream')
        trial(0, restore=True, select=lambda *args: '')
        trial(1, directory=root / 'missing-game')
        trial(2, setup=lambda s,o,b,t,r,h: b.write_bytes(b'existing backup'))
        trial(2, setup=lambda s,o,b,t,r,h: r.write_bytes(b'existing receipt'))
        trial(2, setup=lambda s,o,b,t,r,h: r.write_bytes(receipt_bytes(k, s, 1)))
        trial(2, setup=lambda s,o,b,t,r,h: r.mkdir())
        trial(2, setup=lambda s,o,b,t,r,h: o.unlink())
        trial(2, setup=lambda s,o,b,t,r,h: t.unlink())
        trial(1, lock=lambda o,t,h,r: o)
        trial(1, lock=lambda o,t,h,r: t)
        trial(1, setup=lambda s,o,b,t,r,h: os.link(o, s / 'original-link'))
        for leaves in (('DMSRCV.BIN', *LEAVES[1:]), ('dmsrcv.bin', *LEAVES[1:]),
                       ('..', *LEAVES[1:]), ('a/b', *LEAVES[1:]),
                       ('NUL.txt', *LEAVES[1:]), (LEAVES[0], 'SLOT.SG0', LEAVES[2]),
                       (LEAVES[0], LEAVES[1], 'x' * 64)):
            trial(0, leaves=leaves)

        # Two independently named mission contexts reach the largest read set.
        for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
            (game / (mission + '.MSN')).write_text(
                f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n',
                encoding='ascii')
            (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
        base.write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
        selected = bytes(header(raw, 1, b'SECOND'))
        trial(7, restore=True, left=bytes(header(raw, 1, b'FIRST')),
              right=selected, source_data=selected,
              expected={'opened': 9, 'missing': 3, 'context': 2})

        for args in (['--prepare-v2-save', str(root), str(game), *LEAVES],
                     ['--prepare-v2-restore', str(root), str(game), *LEAVES]):
            p = subprocess.run([str(exe), *args], text=True, capture_output=True)
            assert p.returncode == 2 and not p.stdout and not p.stderr, p
            wanted['CLI argument rejects'] += 1
    print('Synthetic native schema-2 receipt preparation:', dict(wanted),
          'total:', sum(wanted.values()))


def oracle_v3(k, saves, game, probes, intent=None, source=None,
              object_leaves=(LEAVES[0], LEAVES[2]), absent=()):
    """Independent full V3 wire. Probes are specified by each fixture,
    not inferred from the receipt or a directory scan."""
    wire = bytearray(oracle(k, saves, intent, source, object_leaves=object_leaves)[:380])
    wire[4] = 3
    wire += identity(k, game) + struct.pack('<II', len(probes), 0)
    assert len(probes) == len(set(name.upper() for name in probes)) <= 8
    for name in sorted(probes, key=str.upper):
        path = game / name
        exists = name not in absent and path.is_file()
        wire += name.upper().encode('ascii').ljust(13, b'\0')
        wire += bytes((int(exists), 0, 0))
        if exists:
            data = path.read_bytes()
            wire += identity(k, path) + struct.pack('<II', len(data) >> 32, len(data) & 0xffffffff)
            wire += hashlib.sha256(data).digest()
        else:
            assert name in absent or not path.exists(), path
            wire += bytes(52)
    wire += bytes((8 - len(probes)) * 68)
    assert len(wire) == 944
    return wire + struct.pack('<I', zlib.crc32(wire))


def continuous(exe, activate=False, schema3=False):
    """No existing Stage. Check both created objects and every old binding/rotation."""
    prefix = ('--activate-v' if activate else '--create-v') + ('3-' if schema3 else '2-')
    success = '11' if activate else '7'
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    data, other = bytes(header(raw)), bytes(header(raw, 2))
    default_intent, default_output, default_plan = edit(data, 31)
    stats = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        def trial(status, *, left=data, intent=default_intent, output=default_output,
                  patches=default_plan, restore=False, source_data=default_output,
                  source_same_dir=False, setup=None, select=None, lock=None,
                  leaves=LEAVES, expected=None, quarantine=False, race=False,
                  two_missions=False, lock_share=0, profile=None, game_same_dir=False,
                  source_game_dir=False, source_name='selected.bak',
                  hold_category='held before creation'):
            with tempfile.TemporaryDirectory(dir=root) as case_name:
                case = Path(case_name)
                saves, game, history = (case / n for n in ('saves', 'game', 'history'))
                if game_same_dir:
                    game = saves
                for folder in (saves, game, history):
                    folder.mkdir(exist_ok=True)
                slot, backup, stage = (saves / leaf for leaf in LEAVES)
                receipt = saves / RECEIPT
                slot.write_bytes(left)
                (game / 'DESCENT.PIG').write_bytes(valid_pig())
                (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl) +
                                                  hog('LEVEL02.RDL', rdl)[3:])
                historical = (game if source_game_dir else saves if source_same_dir else history) / source_name
                probes = ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL']
                if restore and source_data == other:
                    probes.append('LEVEL02.RDL')
                if two_missions:
                    assert restore
                    for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
                        (game / (mission + '.MSN')).write_text(
                            f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n',
                            encoding='ascii')
                        (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
                    slot.write_bytes(bytes(header(raw, 1, b'FIRST')))
                    source_data = output = bytes(header(raw, 1, b'SECOND'))
                    probes = ['FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG',
                              'ROOMA.RDL', 'ROOMB.RDL', 'DESCENT.HOG', 'DESCENT.PIG']
                if profile in ('loose', 'alternate', 'missing-alternate'):
                    assert not restore
                    # Mixed-case names exercise canonicalization. The
                    # otherwise valid base HOG is unconsulted in the first
                    # two profiles, and the loose level bypasses the HOG.
                    (game / 'custom.msn').write_text(
                        'name = Fixture\ntype = normal\nnum_levels = 1\nroom.RdL\nhog = alT.HoG\n',
                        encoding='ascii')
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOM.RDL', rdl))
                    if profile != 'missing-alternate':
                        (game / 'alT.HoG').write_bytes(hog('ROOM.RDL', rdl))
                    if profile == 'loose':
                        (game / 'room.RdL').write_bytes(rdl)
                    (game / 'unused.RDL').write_bytes(rdl)
                    slot.write_bytes(bytes(header(raw, 1, b'custom')))
                    output = bytes(header(output, 1, b'custom'))
                    probes = ['custom.msn', 'room.RdL', 'DESCENT.PIG']
                    if profile != 'loose':
                        probes.append('alT.HoG')
                    if profile == 'missing-alternate':
                        probes.append('DESCENT.HOG')
                if profile == 'duplicate-missing':
                    assert restore
                    for mission, level in (('FIRST', 'ROOM.RDL'), ('SECOND', 'room.rdl')):
                        (game / (mission + '.MSN')).write_text(
                            f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n',
                            encoding='ascii')
                        (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOM.RDL', rdl))
                    slot.write_bytes(bytes(header(raw, 1, b'FIRST')))
                    source_data = output = bytes(header(raw, 1, b'SECOND'))
                if restore and source_data is not None:
                    historical.write_bytes(source_data)
                if setup:
                    setup(saves, game, historical)
                source = (select(saves, game, historical) if select else historical) if restore else None
                request = None if restore else intent
                cmd = commands(exe, saves, game, request, source, leaves)
                cmd[1] = prefix + ('restore' if restore else 'save')
                if not restore:
                    cmd += [str(v) for p in patches for v in
                            (p.file_offset, p.original_value, p.new_value)]

                def snapshot():
                    return {str(p.relative_to(case)): (p.read_bytes(), identity(k, p))
                            if p.is_file() else ('directory', identity(k, p))
                            for p in case.rglob('*')}

                before = snapshot()
                h = open_handle(k, lock(saves, game, historical), 0x80000000, lock_share) if lock else None
                try:
                    if race:
                        children = [subprocess.Popen(cmd, text=True, stdout=subprocess.PIPE,
                                                     stderr=subprocess.PIPE) for _ in range(2)]
                        results = []
                        for child in children:
                            stdout, stderr = child.communicate(timeout=30)
                            results.append(result(subprocess.CompletedProcess(cmd, child.returncode,
                                                                              stdout, stderr)))
                        assert sum(r['status'] == success for r in results) == 1, results
                        loser = next(r for r in results if r['status'] != success)
                        assert loser['stage'] == loser['receipt'] == '0/0', results
                        r = next(r for r in results if r['status'] == success)
                        stats['concurrent loser held'] += 1
                    else:
                        r = run(cmd)
                finally:
                    if h is not None:
                        assert k.CloseHandle(h)
                expected_status = int(success) if status == 7 else status
                assert r['status'] == str(expected_status), r
                if activate:
                    if r['status'] == success:
                        assert r['handoff'] == '1' and r['rotation'] == '2' and r['moves'] == '2/2', r
                        assert r['final_state'] == '4' and r['error'] == '0', r
                    else:
                        assert r['handoff'] == '0' and r['moves'] == '0/0' and r['final_state'] == '0', r
                if schema3:
                    if not activate:
                        assert r['handoff'] == '0' and r['moves'] == '0/0', r
                    else:
                        assert r['resource_rechecks'] == ('3' if r['status'] == success else '0'), r
                    if r['status'] == success:
                        assert r['resources'] == str(len(probes)), r
                        present = sum((game / name).is_file() for name in probes)
                        assert int(r['opened']) == 2 + int(restore) + present, r
                        assert int(r['missing']) == 1 + len(probes) - present, r
                    else:
                        assert r['resources'] == '0', r
                if expected:
                    assert all(r[key] == str(value) for key, value in expected.items()), (r, expected)
                after = snapshot()
                if r['status'] == success:
                    assert r['stage'] == '1/1' and r['preflight'] == ('0/1' if restore else '1/0'), r
                    assert (slot if activate else stage).read_bytes() == output, r
                    objects = (LEAVES[1], LEAVES[0]) if activate else (LEAVES[0], LEAVES[2])
                    expected_wire = (oracle_v3(k, saves, game, probes, request, source, object_leaves=objects) if schema3 else
                                     oracle(k, saves, request, source, object_leaves=objects))
                    assert receipt.read_bytes() == expected_wire, r
                    complete = after.copy()
                    if activate:
                        assert not stage.exists()
                        slot_key, backup_key = str(slot.relative_to(case)), str(backup.relative_to(case))
                        assert after[slot_key][1] != before[slot_key][1], r
                        assert after[backup_key] == before[slot_key], r
                        after[slot_key] = after.pop(backup_key)
                    else:
                        assert not backup.exists()
                        after.pop(str(stage.relative_to(case)))
                    after.pop(str(receipt.relative_to(case)))
                    assert after == before, r
                    repeat = run(cmd)
                    assert repeat['status'] == '2' and repeat['stage'] == repeat['receipt'] == '0/0', repeat
                    args = [str(exe), '--bound-v2-recovery', str(saves), str(game)]
                    if restore:
                        args.append(str(source))
                    recovered = subprocess.run(args, capture_output=True, text=True)
                    fields = dict(item.split('=', 1) for item in recovered.stdout.split())
                    if schema3:
                        assert recovered.returncode == 1 and not recovered.stderr, recovered
                        assert fields['status'] == '1' and fields['discovery'] == '3' and fields['opened'] == '1', fields
                        legacy = subprocess.run([str(exe), '--bound-recovery', str(saves), str(game)],
                                                capture_output=True, text=True)
                        fields = dict(item.split('=', 1) for item in legacy.stdout.split())
                        assert legacy.returncode == 1 and not legacy.stderr, legacy
                        assert fields['status'] == '1' and fields['discovery'] == '3' and fields['opened'] == '1', fields
                        # Existing V2 activation cannot overwrite or
                        # interpret the outstanding V3 receipt either.
                        old_cmd = cmd.copy()
                        old_cmd[1] = '--activate-v2-' + ('restore' if restore else 'save')
                        blocked = run(old_cmd)
                        assert blocked['status'] == '2' and blocked['receipt'] == blocked['stage'] == '0/0', blocked
                        assert blocked['moves'] == '0/0' and blocked['handoff'] == '0', blocked
                        stats['old readers held'] += 2
                        stats['old activation held'] += 1
                        if activate:
                            fresh = args.copy()
                            fresh[1] = '--bound-v3-recovery'
                            observed = subprocess.run(fresh, capture_output=True, text=True)
                            current = dict(item.split('=', 1) for item in observed.stdout.split())
                            assert observed.returncode == 3 and not observed.stderr, observed
                            assert current['status'] == '6' and current['state'] == '4' and current['scope'] == '1', current
                            assert current['resources'] == '1/1' and current['count'] == str(len(probes)), current
                            assert current['pending'] == '3/3', current
                            stats['fresh V3 recovery observed'] += 1
                    else:
                        assert recovered.returncode == 3 and not recovered.stderr, recovered
                        assert fields['status'] == '6' and fields['state'] == ('4' if activate else '2') and fields['scope'] == '1', fields
                        stats['fresh V2 recovery observed'] += 1
                    assert complete == snapshot(), fields
                    stats[('Restore' if restore else 'Save') + (' activated' if activate else ' prepared')] += 1
                    stats['repeat held'] += 1
                elif quarantine:
                    assert r['stage'] == '1/1' and r['receipt'] == '0/0', r
                    assert stage.read_bytes() == output
                    after.pop(str(stage.relative_to(case)))
                    assert after == before
                    stats['quarantined Stage'] += 1
                else:
                    assert r['stage'] == r['receipt'] == '0/0' and after == before, r
                    stats[hold_category] += 1

        for groups, noop in MODES:
            intent, output, patches = edit(data, groups, noop)
            trial(7, intent=intent, output=output, patches=patches,
                  expected={'opened': 4, 'missing': 2})
        trial(7, race=True)
        for bad in (default_plan[:-1], [default_plan[0], *default_plan],
                    list(reversed(default_plan)), [Patch(default_plan[0].file_offset,
                    default_plan[0].original_value ^ 1, default_plan[0].new_value), *default_plan[1:]]):
            trial(8, patches=bad, expected={'preflight': '4/0'})
        invalid, _, plan = edit(data, 0)
        invalid.lives = 256
        trial(8, intent=invalid, patches=plan, expected={'preflight': '4/0'})
        invalid, edited, _ = edit(data, 31)
        invalid.laser = 255
        bad = bytearray(edited)
        bad[BASE+42] = 255
        patches = [Patch(i, a, b) for i, (a, b) in enumerate(zip(data, bad)) if a != b]
        trial(3, intent=invalid, output=bytes(bad), patches=patches, quarantine=True,
              expected={'preflight': '1/0', 'pair': 3})
        trial(8, left=b'DGSS', expected={'preflight': '3/0'})
        # Full valid-shaped input, unsupported footer profile. Never
        # create Stage or Receipt, even with matching resources.
        for offset, value in ((-24, 1), (-16, 0x00bada55), (-4, 0x80000000),
                              (-8, 0x00bada55), (-20, 0x00bada55)):
            bad = bytearray(data)
            struct.pack_into('<I', bad, len(bad)+offset, value)
            trial(8, left=bytes(bad), expected={'preflight': '3/0'},
                  hold_category='footer preflight holds')
            trial(8, restore=True, left=bytes(bad), expected={'preflight': '0/3'},
                  hold_category='footer preflight holds')
            trial(8, restore=True, source_data=bytes(bad), expected={'preflight': '0/3'},
                  hold_category='footer preflight holds')
        # Use matching type-3 level metadata for both candidates; the
        # hold must be the turbo countdown, not a mismatched level.
        quiet, reactor_rdl = countdown_fixture(0, 1)
        turbo, _ = countdown_fixture(0x80000000, 1)
        def reactor_context(s, g, h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', reactor_rdl))
        trial(8, left=turbo, setup=reactor_context, expected={'preflight': '3/0'},
              hold_category='turbo countdown preflight holds')
        trial(8, restore=True, left=turbo, source_data=quiet, setup=reactor_context,
              expected={'preflight': '0/3'}, hold_category='turbo countdown preflight holds')
        trial(8, restore=True, left=quiet, source_data=turbo, setup=reactor_context,
              expected={'preflight': '0/3'}, hold_category='turbo countdown preflight holds')
        bad_clock, _ = countdown_fixture(0, 1, elapsed=(1 << 31)-1)
        trial(8, left=bad_clock, setup=reactor_context, expected={'preflight': '3/0'},
              hold_category='station timer preflight holds')
        trial(8, restore=True, left=bad_clock, source_data=quiet, setup=reactor_context,
              expected={'preflight': '0/3'}, hold_category='station timer preflight holds')
        trial(8, restore=True, left=quiet, source_data=bad_clock, setup=reactor_context,
              expected={'preflight': '0/3'}, hold_category='station timer preflight holds')
        bad_rotation, _ = countdown_fixture(0, 1, rotation=((1 << 31)-1,0,0))
        trial(8, left=bad_rotation, setup=reactor_context, expected={'preflight': '3/0'},
              hold_category='rotation preflight holds')
        trial(8, restore=True, left=bad_rotation, source_data=quiet, setup=reactor_context,
              expected={'preflight': '0/3'}, hold_category='rotation preflight holds')
        trial(8, restore=True, left=quiet, source_data=bad_rotation, setup=reactor_context,
              expected={'preflight': '0/3'}, hold_category='rotation preflight holds')
        ordinary, _ = ordinary_rotation_fixture()
        bad_mass, _ = ordinary_rotation_fixture(mass=0)
        trial(8, left=bad_mass, expected={'preflight': '3/0'},
              hold_category='ordinary rotation preflight holds')
        trial(8, restore=True, left=bad_mass, source_data=ordinary,
              expected={'preflight': '0/3'}, hold_category='ordinary rotation preflight holds')
        trial(8, restore=True, left=ordinary, source_data=bad_mass,
              expected={'preflight': '0/3'}, hold_category='ordinary rotation preflight holds')
        bad_orientation, _ = ordinary_rotation_fixture(orientation=(0x7fffffff,)+(0,)*8)
        trial(8, left=bad_orientation, expected={'preflight': '3/0'},
              hold_category='orientation profile preflight holds')
        trial(8, restore=True, left=bad_orientation, source_data=ordinary,
              expected={'preflight': '0/3'}, hold_category='orientation profile preflight holds')
        trial(8, restore=True, left=ordinary, source_data=bad_orientation,
              expected={'preflight': '0/3'}, hold_category='orientation profile preflight holds')
        zero_forward, _ = ordinary_rotation_fixture(orientation=(65536,0,0,0,65536,0,0,0,0))
        trial(8, left=zero_forward, expected={'preflight': '3/0'},
              hold_category='orientation normalization preflight holds')
        trial(8, restore=True, left=zero_forward, source_data=ordinary,
              expected={'preflight': '0/3'}, hold_category='orientation normalization preflight holds')
        trial(8, restore=True, left=ordinary, source_data=zero_forward,
              expected={'preflight': '0/3'}, hold_category='orientation normalization preflight holds')
        linear, _ = ordinary_linear_fixture()
        for kwargs, category in (({'mass':0},'linear reciprocal preflight holds'),
                                 ({'drag':65537},'linear damping preflight holds')):
            bad_linear, _ = ordinary_linear_fixture(**kwargs)
            trial(8, left=bad_linear, expected={'preflight':'3/0'}, hold_category=category)
            trial(8, restore=True, left=bad_linear, source_data=linear,
                  expected={'preflight':'0/3'}, hold_category=category)
            trial(8, restore=True, left=linear, source_data=bad_linear,
                  expected={'preflight':'0/3'}, hold_category=category)
        moving, _ = ordinary_linear_fixture(velocity=(4*65536,0,0),drag=0)
        for size,category in ((-1,'FVI radius preflight holds'),
                              (0x7fffffff,'FVI mask preflight holds')):
            bad_fvi, _ = ordinary_linear_fixture(velocity=(4*65536,0,0),drag=0,radius=size)
            trial(8,left=bad_fvi,expected={'preflight':'3/0'},hold_category=category)
            trial(8,restore=True,left=bad_fvi,source_data=moving,
                  expected={'preflight':'0/3'},hold_category=category)
            trial(8,restore=True,left=moving,source_data=bad_fvi,
                  expected={'preflight':'0/3'},hold_category=category)
        bad_contact, wide_level = ordinary_contact_fixture()
        good_contact, _ = ordinary_contact_fixture(velocity_y=0)
        def wide_game(s,g,h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',wide_level))
        category='FVI ordinary contact preflight holds'
        trial(8,left=bad_contact,setup=wide_game,expected={'preflight':'3/0'},hold_category=category)
        trial(8,restore=True,left=bad_contact,source_data=good_contact,setup=wide_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8,restore=True,left=good_contact,source_data=bad_contact,setup=wide_game,
              expected={'preflight':'0/3'},hold_category=category)
        bad_special, special_level = special_contact_fixture()
        good_special, _ = special_contact_fixture(velocity_y=65536)
        def special_game(s,g,h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',special_level))
        category='FVI special contact preflight holds'
        trial(8,left=bad_special,setup=special_game,expected={'preflight':'3/0'},hold_category=category)
        trial(8,restore=True,left=bad_special,source_data=good_special,setup=special_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8,restore=True,left=good_special,source_data=bad_special,setup=special_game,
              expected={'preflight':'0/3'},hold_category=category)
        bad_sphere, sphere_level = sphere_contact_fixture()
        good_sphere, _ = sphere_contact_fixture(target_size=65536)
        def sphere_game(s,g,h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',sphere_level))
        category='FVI object sphere preflight holds'
        trial(8,left=bad_sphere,setup=sphere_game,expected={'preflight':'3/0'},hold_category=category)
        trial(8,restore=True,left=bad_sphere,source_data=good_sphere,setup=sphere_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8,restore=True,left=good_sphere,source_data=bad_sphere,setup=sphere_game,
              expected={'preflight':'0/3'},hold_category=category)
        bad_weapon, weapon_level = weapon_contact_fixture(creation=(1<<31)-1,target_size=65536)
        good_weapon, _ = weapon_contact_fixture(target_size=65536)
        def weapon_game(s,g,h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',weapon_level))
        category='FVI weapon relation preflight holds'
        trial(8,left=bad_weapon,setup=weapon_game,expected={'preflight':'3/0'},hold_category=category)
        trial(8,restore=True,left=bad_weapon,source_data=good_weapon,setup=weapon_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8,restore=True,left=good_weapon,source_data=bad_weapon,setup=weapon_game,
              expected={'preflight':'0/3'},hold_category=category)
        drift_args=dict(mover_control=0,target_kind=5,target_parent=True,target_id=16,target_size=65536)
        bad_drift, drift_level=weapon_drift_fixture(creation=(1<<31)-1,**drift_args)
        good_drift, _=weapon_drift_fixture(**drift_args)
        def drift_game(s,g,h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',drift_level))
        category='FVI moving weapon preflight holds'
        trial(8,left=bad_drift,setup=drift_game,expected={'preflight':'3/0'},hold_category=category)
        trial(8,restore=True,left=bad_drift,source_data=good_drift,setup=drift_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8,restore=True,left=good_drift,source_data=bad_drift,setup=drift_game,
              expected={'preflight':'0/3'},hold_category=category)
        motion_args=dict(mover_control=0,target_kind=7,target_size=65536,
                         mover_drag=1,mover_flags=64)
        bad_motion, motion_level=weapon_drift_fixture(mover_mass=2,**motion_args)
        good_motion, _=weapon_drift_fixture(**motion_args)
        def motion_game(s,g,h):
            (g / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',motion_level))
        category='FVI weapon linear preflight holds'
        trial(8,left=bad_motion,setup=motion_game,expected={'preflight':'3/0'},hold_category=category)
        trial(8,restore=True,left=bad_motion,source_data=good_motion,setup=motion_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8,restore=True,left=good_motion,source_data=bad_motion,setup=motion_game,
              expected={'preflight':'0/3'},hold_category=category)
        trial(8, setup=lambda s,g,h: (g / 'DESCENT.PIG').unlink())
        trial(8, setup=lambda s,g,h: (g / 'DESCENT.PIG').write_bytes(b'bad'))
        trial(2, setup=lambda s,g,h: (s / LEAVES[1]).write_bytes(b'historical'))
        trial(2, setup=lambda s,g,h: (s / LEAVES[2]).write_bytes(b'occupied'))
        trial(2, setup=lambda s,g,h: (s / LEAVES[2]).mkdir())
        trial(2, setup=lambda s,g,h: os.link(s / LEAVES[0], s / LEAVES[2]))
        trial(2, setup=lambda s,g,h: (s / RECEIPT).write_bytes(b'active'))
        trial(2, setup=lambda s,g,h: (s / RECEIPT).mkdir())
        trial(1 if activate else 2, setup=lambda s,g,h: (s / LEAVES[0]).unlink())
        trial(1, lock=lambda s,g,h: s / LEAVES[0])
        if activate:
            trial(1, lock=lambda s,g,h: s / LEAVES[0], lock_share=1)
            trial(7, restore=True, lock=lambda s,g,h: h, lock_share=1,
                  expected={'opened': 5, 'missing': 2})
        trial(1, setup=lambda s,g,h: os.link(s / LEAVES[0], s / 'alias.sav'))
        for leaves in ((LEAVES[0], LEAVES[1], 'active.sg1'), (LEAVES[0], LEAVES[1], RECEIPT),
                       (LEAVES[0], 'SLOT.SG0', LEAVES[2]), (LEAVES[0], LEAVES[1], 'bad:stage.tmp')):
            trial(0, leaves=leaves)

        trial(7, restore=True, expected={'opened': 5, 'missing': 2})
        trial(7, restore=True, source_data=other, output=other, expected={'context': 2})
        trial(7, restore=True, source_data=data, output=data, source_same_dir=True)
        trial(7, restore=True, two_missions=True, expected={'opened': 9, 'missing': 3, 'context': 2})
        for malformed in (b'', b'DGSS', default_output[:-1], default_output + b'\0'):
            trial(8, restore=True, source_data=malformed, expected={'preflight': '0/3'})
        trial(4, restore=True, source_data=None)
        trial(4, restore=True, select=lambda s,g,h: s / LEAVES[0])
        trial(4, restore=True, select=lambda s,g,h: s / LEAVES[2])
        trial(1, restore=True, lock=lambda s,g,h: h)
        trial(1, restore=True, setup=lambda s,g,h: os.link(h, h.with_name('alias.bak')))
        trial(0, restore=True, select=lambda s,g,h: str(h) + ':stream')

        if schema3:
            for profile in ('loose', 'alternate', 'missing-alternate'):
                trial(7, profile=profile)
            trial(7, game_same_dir=True)
            trial(7, restore=True, game_same_dir=True, source_game_dir=True)
            trial(2, game_same_dir=True, leaves=(LEAVES[0], 'level01.rdl', LEAVES[2]))
            trial(2, restore=True, source_game_dir=True, source_name='unused.RDL')
            trial(5, restore=True, profile='duplicate-missing', quarantine=True)
            trial(1, lock=lambda s,g,h: g / 'DESCENT.PIG')
            # A genuine missing higher-priority probe must not be confused
            # with an occupied directory or an inaccessible resource.
            trial(1, setup=lambda s,g,h: (g / 'LEVEL01.RDL').mkdir())
        for args in ([prefix + 'save', str(root), str(root), *LEAVES],
                     [prefix + 'restore', str(root), str(root), *LEAVES]):
            p = subprocess.run([str(exe), *args], capture_output=True, text=True)
            assert p.returncode == 2 and not p.stdout and not p.stderr, p
            stats['CLI argument rejects'] += 1
    print('Synthetic native schema-' + ('3 ' if schema3 else '2 ') + ('activation:' if activate else 'continuous preparation:'), dict(stats), 'total:', sum(stats.values()))


def late_activation(exe):
    """Synchronize with the *actual* held V3 adapter, not a post-hoc layout."""
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    data = bytes(header(raw))
    intent, output, patches = edit(data, 31)
    stats = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        for restore in (False, True):
            for point in (5, 6, 7):
                for kind in ('resource', 'collision', 'unconsulted'):
                    with tempfile.TemporaryDirectory(dir=tmp) as case:
                        saves, game, history = (Path(case) / x for x in ('saves', 'game', 'history'))
                        for folder in (saves, game, history):
                            folder.mkdir()
                        slot, backup, stage = (saves / name for name in LEAVES)
                        receipt = saves / RECEIPT
                        slot.write_bytes(data)
                        old_id = identity(k, slot)
                        pig = game / 'DESCENT.PIG'
                        hog_path = game / 'DESCENT.HOG'
                        pig.write_bytes(valid_pig())
                        hog_path.write_bytes(hog('LEVEL01.RDL', rdl))
                        source = history / 'source.bak' if restore else None
                        if source:
                            source.write_bytes(output)
                        request = None if restore else intent
                        cmd = commands(exe, saves, game, request, source)
                        cmd[1] = '--activate-v3-restore' if restore else '--activate-v3-save'
                        if not restore:
                            cmd += [str(v) for patch in patches for v in
                                    (patch.file_offset, patch.original_value, patch.new_value)]
                        cmd[1:1] = ['--pause-at', str(point)]
                        if kind == 'resource':
                            foreign, foreign_bytes = game / 'LEVEL01.RDL', rdl
                        elif kind == 'collision':
                            foreign, foreign_bytes = (backup, slot, stage)[point-5], b'foreign'
                        else:
                            foreign, foreign_bytes = game / 'IGNORED.BIN', b'unconsulted'
                        before = {p: (p.read_bytes(), identity(k, p))
                                  for p in (pig, hog_path, source) if p is not None}
                        with subprocess.Popen(cmd, text=True, stdin=subprocess.PIPE,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE) as child:
                            with ThreadPoolExecutor(max_workers=1) as pool:
                                try:
                                    line = pool.submit(child.stdout.readline).result(timeout=30)
                                    assert line.strip() == f'checkpoint={point}', line
                                    # The dependency remains a read-only held object.
                                    try:
                                        with pig.open('r+b'):
                                            raise AssertionError('held PIG unexpectedly writable')
                                    except PermissionError:
                                        pass
                                    with foreign.open('xb') as f:
                                        f.write(foreign_bytes)
                                    foreign_id = identity(k, foreign)
                                    stdout, stderr = child.communicate('c\n', timeout=30)
                                except BaseException:
                                    child.kill()
                                    child.wait()
                                    raise
                        r = result(subprocess.CompletedProcess(cmd, child.returncode, stdout, stderr))
                        benign = kind == 'unconsulted'
                        assert r['status'] == ('11' if benign else '1'), r
                        assert r['resources'] == '3' and r['receipt'] == r['stage'] == '1/1', r
                        assert r['handoff'] == ('1' if benign or point > 5 else '0'), r
                        moves = 2 if benign else point-5
                        assert r['moves'] == f'{moves}/{moves}', r
                        assert int(r['resource_rechecks']) == (3 if benign else moves), r
                        assert r['final_state'] == ('4' if benign else '0'), r
                        original_path = backup if moves else slot
                        staged_path = slot if moves == 2 else stage
                        assert original_path.read_bytes() == data and identity(k, original_path) == old_id
                        assert staged_path.read_bytes() == output and identity(k, staged_path) != old_id
                        assert foreign.read_bytes() == foreign_bytes and identity(k, foreign) == foreign_id
                        assert {p: (p.read_bytes(), identity(k, p)) for p in before} == before
                        assert set(saves.iterdir()) == {original_path, staged_path, receipt} | (
                            {foreign} if kind == 'collision' else set())
                        expected = oracle_v3(k, saves, game,
                            ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL'], request, source,
                            object_leaves=(original_path.name, staged_path.name),
                            absent=('LEVEL01.RDL',) if kind == 'resource' else ())
                        assert receipt.read_bytes() == expected, r
                        # Fresh recovery observes the actual outcome without moving.
                        args = [str(exe), '--bound-v3-recovery', str(saves), str(game)]
                        if source:
                            args.append(str(source))
                        recovered = subprocess.run(args, text=True, capture_output=True)
                        fields = dict(item.split('=', 1) for item in recovered.stdout.split())
                        assert not recovered.stderr and recovered.returncode == (3 if benign else 1), recovered
                        assert fields['status'] == {'resource': '10', 'collision': '2', 'unconsulted': '6'}[kind], fields
                        assert original_path.read_bytes() == data and staged_path.read_bytes() == output
                        assert foreign.read_bytes() == foreign_bytes and receipt.read_bytes() == expected
                        stats[kind + (' Restore' if restore else ' Save')] += 1
    print('Synthetic V3 activation late checkpoints:', dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--create', action='store_true', help='create Stage and receipt continuously')
    parser.add_argument('--schema3', action='store_true', help='use schema 3 for preparation or explicit activation')
    parser.add_argument('--activate', action='store_true', help='exercise forward activation; disposable inputs only')
    args = parser.parse_args()
    if args.create and (args.activate or args.schema3):
        parser.error('choose --create or --schema3, optionally --activate with --schema3')
    if os.name != 'nt':
        parser.error('requires native Windows')
    if args.create or args.activate or args.schema3:
        continuous(args.exe.resolve(), activate=args.activate, schema3=args.schema3)
        if args.activate and args.schema3:
            late_activation(args.exe.resolve())
    else:
        synthetic(args.exe.resolve())
