#!/usr/bin/env python3
"""Native, fresh-process V3 recovery of synthetic interrupted preparations."""
import argparse
from collections import Counter
from pathlib import Path
import os
import shutil
import struct
import tempfile
import zlib

from inspect_d1_layout import FIXED_END
from verify_d1_archive_edits import edit
from verify_d1_bound_recovery import (LEAVES, RECEIPT, api, bound, identity,
                                      open_handle, receipt_bytes, replace_file, rewrite)
from verify_d1_bound_recovery_v2 import review
from verify_d1_installation import countdown_fixture, ordinary_rotation_fixture, ordinary_linear_fixture, ordinary_contact_fixture, special_contact_fixture, sphere_contact_fixture, weapon_contact_fixture, weapon_drift_fixture, header, hog
from verify_d1_installation_review import MODES
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle, oracle_v3, run
from verify_d1_streaming_positions import fixture


def sealed_change(wire, offset, data):
    wire = bytearray(wire[:944])
    wire[offset:offset + len(data)] = data
    return bytes(wire) + struct.pack('<I', zlib.crc32(wire))


def synthetic(exe):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    original, other = bytes(header(raw)), bytes(header(raw, 2))
    _, edited, _ = edit(original, 31)
    stats = Counter()

    with tempfile.TemporaryDirectory() as tmp:
        def trial(status, *, state=0, groups=31, noop=False, restore=False,
                  right=edited, profile=None, change=None, wire_change=None,
                  select_source=None, select_game=None, select_saves=None,
                  lock=None, expected=None, category='held', same_dir=False):
            with tempfile.TemporaryDirectory(dir=tmp) as case_name:
                case = Path(case_name)
                saves, game, history, alternate = (case / n for n in
                                                     ('saves', 'game', 'history', 'alternate'))
                if same_dir:
                    game = saves
                for d in (saves, game, history, alternate):
                    d.mkdir(exist_ok=True)
                slot, backup, stage = (saves / leaf for leaf in LEAVES)
                receipt, source = saves / RECEIPT, history / 'selected.bak'
                left = original
                (game / 'DESCENT.PIG').write_bytes(valid_pig())
                (game / 'DESCENT.HOG').write_bytes(
                    hog('LEVEL01.RDL', rdl) + hog('LEVEL02.RDL', rdl)[3:] +
                    hog('UNUSED.BIN', b'fixture')[3:])
                (game / 'IGNORED.BIN').write_bytes(b'unused')
                probes = ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL']
                if restore and right == other:
                    probes.append('LEVEL02.RDL')
                if profile == 'two-missions':
                    assert restore
                    for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
                        (game / (mission + '.MSN')).write_text(
                            f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\n'
                            f'hog = {mission}.HOG\n; marker A\n', encoding='ascii')
                        (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
                    (game / 'DESCENT.HOG').write_bytes(
                        hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
                    left, right = bytes(header(raw, 1, b'FIRST')), bytes(header(raw, 1, b'SECOND'))
                    probes = ['FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG',
                              'ROOMA.RDL', 'ROOMB.RDL', 'DESCENT.HOG', 'DESCENT.PIG']
                elif profile == 'custom':
                    assert not restore
                    left = bytes(header(raw, 1, b'CUSTOM'))
                    (game / 'CUSTOM.MSN').write_text(
                        'name = Fixture\ntype = normal\nnum_levels = 1\nROOM.RDL\n'
                        'hog = ALT.HOG\n; marker A\n', encoding='ascii')
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOM.RDL', rdl))
                    probes = ['CUSTOM.MSN', 'ROOM.RDL', 'ALT.HOG', 'DESCENT.PIG', 'DESCENT.HOG']
                elif profile == 'countdown':
                    # Prepare the otherwise eligible non-turbo snapshot
                    # in its matching level, before rebinding the receipt.
                    left, reactor_rdl = countdown_fixture(0, 1)
                    _, right, _ = edit(left, groups, noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', reactor_rdl))
                elif profile == 'ordinary-rotation':
                    left, _ = ordinary_rotation_fixture()
                    _, right, _ = edit(left, groups, noop)
                elif profile == 'ordinary-linear':
                    left, _ = ordinary_linear_fixture()
                    _, right, _ = edit(left, groups, noop)
                elif profile == 'player-fvi':
                    left, _ = ordinary_linear_fixture(velocity=(4*65536,0,0),drag=0)
                    _, right, _ = edit(left, groups, noop)
                elif profile == 'ordinary-contact':
                    left, wide_level = ordinary_contact_fixture(velocity_y=0)
                    _, right, _ = edit(left, groups, noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',wide_level))
                elif profile == 'special-contact':
                    left, special_level = special_contact_fixture(velocity_y=65536)
                    _, right, _ = edit(left, groups, noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',special_level))
                elif profile == 'object-sphere':
                    left, sphere_level = sphere_contact_fixture(target_size=65536)
                    _, right, _ = edit(left, groups, noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',sphere_level))
                elif profile == 'weapon-relation':
                    left, weapon_level = weapon_contact_fixture(target_size=65536)
                    _, right, _ = edit(left, groups, noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',weapon_level))
                elif profile == 'weapon-drift':
                    left, drift_level = weapon_drift_fixture(mover_control=0,target_kind=5,
                        target_parent=True,target_id=16,target_size=65536)
                    _, right, _ = edit(left, groups, noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',drift_level))
                elif profile == 'weapon-linear':
                    left, motion_level=weapon_drift_fixture(mover_control=0,target_kind=7,
                        target_size=65536,mover_drag=1,mover_flags=64)
                    _, right, _=edit(left,groups,noop)
                    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',motion_level))
                slot.write_bytes(left)
                if restore:
                    source.write_bytes(right)
                    request, locator = None, source
                else:
                    request, right, patches = edit(left, groups, noop)
                    locator = None
                cmd = commands(exe, saves, game, request, locator)
                cmd[1] = '--create-v3-restore' if restore else '--create-v3-save'
                if not restore:
                    cmd += [str(v) for p in patches for v in
                            (p.file_offset, p.original_value, p.new_value)]
                prepared = run(cmd)
                assert prepared['status'] == '7', prepared
                assert stage.read_bytes() == right
                wire = receipt.read_bytes()
                assert wire == oracle_v3(k, saves, game, probes, request, locator)
                # Every observation starts in a new process with no live preparation scope.
                if wire_change:
                    receipt.write_bytes(wire_change(wire, saves, game, request, locator))
                if state >= 1:
                    slot.rename(backup)
                if state == 2:
                    stage.rename(slot)
                if change:
                    change(saves, game, history, alternate, source)
                chosen_source = select_source(saves, history, alternate, source) if select_source else locator
                chosen_game = select_game(game, alternate) if select_game else game
                chosen_saves = select_saves(saves, alternate) if select_saves else saves

                def snapshot():
                    return {str(p.relative_to(case)): (p.read_bytes(), identity(k, p))
                            if p.is_file() else ('directory', identity(k, p))
                            for p in case.rglob('*')}

                before = snapshot()
                h = open_handle(k, lock(saves, game), 0x80000000, 0) if lock else None
                try:
                    r = review(exe, chosen_saves, chosen_game, chosen_source, schema3=True)
                finally:
                    if h is not None:
                        assert k.CloseHandle(h)
                assert r['status'] == str(status), (category, state, r)
                if expected:
                    assert all(r[key] == str(value) for key, value in expected.items()), (category, r, expected)
                if status == 6:
                    assert r['resources'] == '1/1' and int(r['count']) == len(probes), r
                    assert r['state'] == str(state + 2), r
                    assert r['original_index'] == str(0 if state == 0 else 1), r
                    assert r['staged_index'] == str(0 if state == 2 else 2), r
                    present = sum((chosen_game / name).is_file() for name in probes)
                    assert int(r['opened']) == 3 + int(restore) + present, r
                    assert int(r['missing']) == 1 + len(probes) - present, r
                assert before == snapshot(), r
                if status == 6:
                    assert bound(exe, chosen_saves, chosen_game)['status'] == '1', r
                    assert review(exe, chosen_saves, chosen_game, chosen_source)['status'] == '1', r
                    assert before == snapshot()
                    stats['older readers held'] += 2
                stats[category] += 1

        for groups, noop in MODES:
            for state in range(3):
                trial(6, state=state, groups=groups, noop=noop, category='Save incomplete')
        mismatch = dict(pair=1, evidence=1, scope=1, resources='1/0', pending='3/3')
        for state in range(3):
            trial(6, state=state, restore=True, category='Restore incomplete')
            trial(6, state=state, restore=True, right=other, category='Restore incomplete',
                  expected={'context': 2})
            trial(6, state=state, restore=True, profile='two-missions', category='eight dependencies')
            trial(6, state=state, same_dir=True, category='shared directory')
            trial(6, state=state, profile='custom', category='absent alternate HOG')
            for leaf in ('DESCENT.PIG', 'DESCENT.HOG'):
                trial(10, state=state, expected=mismatch, category='same-metadata bytes changed',
                      change=lambda s,g,h,a,p: rewrite(k, g / leaf))
            for leaf in ('FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG'):
                trial(10, state=state, restore=True, profile='two-missions',
                      expected=mismatch, category='same-metadata dependency changed',
                      change=lambda s,g,h,a,p: rewrite(k, g / leaf,
                              marker=b'marker A' if leaf.endswith('.MSN') else None))
            trial(10, state=state, expected=mismatch, category='changed resource identity',
                  change=lambda s,g,h,a,p: replace_file(g / 'DESCENT.PIG'))
            trial(10, state=state, expected=mismatch, category='new loose level',
                  change=lambda s,g,h,a,p: (g / 'LEVEL01.RDL').write_bytes(rdl))
            trial(10, state=state, profile='custom', expected=mismatch, category='new alternate HOG',
                  change=lambda s,g,h,a,p: (g / 'ALT.HOG').write_bytes(hog('OTHER.RDL', rdl)))
            trial(10, state=state, restore=True, profile='two-missions',
                  expected=mismatch, category='consulted alternate removed',
                  change=lambda s,g,h,a,p: (g / 'FIRST.HOG').unlink())
            trial(6, state=state, category='unconsulted file changed',
                  change=lambda s,g,h,a,p: rewrite(k, g / 'IGNORED.BIN'))
            trial(6, state=state, category='same object restored bytes',
                  change=lambda s,g,h,a,p: rewrite(k, g / 'DESCENT.PIG', revert=True))
        trial(6, restore=True, category='source renamed within parent',
              change=lambda s,g,h,a,p: p.rename(h / 'moved.bak'),
              select_source=lambda s,h,a,p: h / 'moved.bak')
        trial(8, restore=True, expected={'record': 0}, change=lambda s,g,h,a,p: replace_file(p))
        trial(8, restore=True, expected={'record': 0}, change=lambda s,g,h,a,p: p.rename(a / p.name),
              select_source=lambda s,h,a,p: a / p.name)
        trial(8, restore=True, expected={'record': 0}, change=lambda s,g,h,a,p: p.unlink())
        trial(8, restore=True, expected={'record': 0}, select_source=lambda *args: None)
        trial(0, select_source=lambda s,h,a,p: p)
        trial(10, expected={'resources': '0/0', 'pair': 0}, category='other installation directory',
              select_game=lambda g,a: shutil.copytree(g, a / 'game'))
        trial(1, expected={'discovery': 4},
              select_saves=lambda s,a: shutil.copytree(s, a / 'saves'))
        trial(3, lock=lambda s,g: g / 'DESCENT.PIG')
        trial(5, change=lambda s,g,h,a,p: (g / 'DESCENT.PIG').unlink(),
              expected={'resources': '0/0'})
        # Canonically shaped wrong manifest: the independent resolver must
        # not use recorded resource names to choose what to open.
        trial(10, expected={**mismatch, 'count': 3, 'opened': 5, 'missing': 2},
              category='CRC-valid wrong probe',
              wire_change=lambda w,*args: sealed_change(w, 400 + 2*68, b'LEVEL99.RDL\0\0'))
        trial(10, expected=mismatch, category='CRC-valid wrong fingerprint',
              wire_change=lambda w,*args: sealed_change(w, 440, bytes([w[440] ^ 1])))
        trial(7, expected={'evidence': 1, 'resources': '0/0'},
              wire_change=lambda w,*args: sealed_change(w, 320, struct.pack('<I', 77)))
        # Construct a coherent older/foreign receipt whose exact object
        # IDs, full hashes and resource manifest match the unsupported
        # snapshot. The receipt is NOT a substitute for the current
        # candidate profile, in any of the three rotation layouts.
        def unsupported_word(saves, game, request, source, offset, value):
            paths = [saves / LEAVES[2], source if source else saves / LEAVES[0]]
            for path in paths:
                data = bytearray(path.read_bytes())
                struct.pack_into('<I', data, len(data)+offset if offset < 0 else offset, value)
                path.write_bytes(data)
            return oracle_v3(k, saves, game, ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL'],
                             request, source)

        for offset, value in ((-24, 1), (-16, 0x00bada55), (-4, 0x80000000),
                              (-8, 0x00bada55), (-20, 0x00bada55)):
            for state in range(3):
                for restore in (False, True):
                    trial(5, state=state, restore=restore,
                          wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,offset,value),
                          expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                    'resources': '0/0'},
                          category='coherent receipt unsupported footer held')
        for state in range(3):
            for restore in (False, True):
                trial(5, state=state, restore=restore, profile='countdown',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,0x143b,0x80000000),
                      expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                'resources': '0/0'},
                      category='coherent receipt turbo countdown held')
        # One-segment countdown fixture: after three objects, side
        # records, countdown words, links, and station count.
        station_timer = FIXED_END+4+3*264+12+36+8+4+42+4+20
        for state in range(3):
            for restore in (False, True):
                trial(5, state=state, restore=restore, profile='countdown',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,station_timer,0x7fffffff),
                      expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                'resources': '0/0'},
                      category='coherent receipt station timer held')
        rotation_x = FIXED_END+4+130  # first object, movement union +36
        for state in range(3):
            for restore in (False, True):
                trial(5, state=state, restore=restore, profile='countdown',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,rotation_x,0x7fffffff),
                      expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                'resources': '0/0'},
                      category='coherent receipt rotation held')
        rotation_mass = FIXED_END+4+118
        for state in range(3):
            for restore in (False, True):
                trial(5, state=state, restore=restore, profile='ordinary-rotation',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,rotation_mass,0),
                      expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                'resources': '0/0'},
                      category='coherent receipt ordinary rotation held')
        rotation_orientation = FIXED_END+4+30
        for state in range(3):
            for restore in (False, True):
                trial(5, state=state, restore=restore, profile='ordinary-rotation',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,rotation_orientation,0x7fffffff),
                      expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                'resources': '0/0'},
                      category='coherent receipt orientation profile held')
        forward_z = FIXED_END+4+62
        for state in range(3):
            for restore in (False, True):
                trial(5, state=state, restore=restore, profile='ordinary-rotation',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,forward_z,0),
                      expected={'evidence': 1, 'pair': 3, 'pending': '3/3',
                                'resources': '0/0'},
                      category='coherent receipt orientation normalization held')
        for offset,value,category in (
                (118,0,'coherent receipt linear reciprocal held'),
                (122,65537,'coherent receipt linear damping held')):
            for state in range(3):
                for restore in (False, True):
                    trial(5,state=state,restore=restore,profile='ordinary-linear',
                          wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+offset,value),
                          expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                          category=category)
        for value,category in ((0xffffffff,'coherent receipt FVI radius held'),
                               (0x7fffffff,'coherent receipt FVI mask held')):
            for state in range(3):
                for restore in (False,True):
                    trial(5,state=state,restore=restore,profile='player-fvi',
                          wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+66,value),
                          expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                          category=category)
        for state in range(3):
            for restore in (False,True):
                trial(5,state=state,restore=restore,profile='ordinary-contact',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+98,16000*65536),
                      expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                      category='coherent receipt FVI ordinary contact held')
        for state in range(3):
            for restore in (False,True):
                trial(5,state=state,restore=restore,profile='special-contact',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+98,0),
                      expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                      category='coherent receipt FVI special contact held')
        for state in range(3):
            for restore in (False,True):
                trial(5,state=state,restore=restore,profile='object-sphere',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+264+66,200*65536),
                      expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                      category='coherent receipt FVI object sphere held')
        for state in range(3):
            for restore in (False,True):
                trial(5,state=state,restore=restore,profile='weapon-relation',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+264+166,(1<<31)-1),
                      expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                      category='coherent receipt FVI weapon relation held')
        for state in range(3):
            for restore in (False,True):
                trial(5,state=state,restore=restore,profile='weapon-drift',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+2*264+166,(1<<31)-1),
                      expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                      category='coherent receipt FVI moving weapon held')
        for state in range(3):
            for restore in (False,True):
                trial(5,state=state,restore=restore,profile='weapon-linear',
                      wire_change=lambda w,s,g,i,b: unsupported_word(s,g,i,b,FIXED_END+4+264+118,2),
                      expected={'evidence':1,'pair':3,'pending':'3/3','resources':'0/0'},
                      category='coherent receipt FVI weapon linear held')
        for transform in (lambda w,*args: w[:-1], lambda w,*args: w + b'x',
                          lambda w,*args: w[:850] + bytes([w[850] ^ 1]) + w[851:],
                          lambda w,s,g,i,b: oracle(k, s, i, b),
                          lambda w,s,g,i,b: receipt_bytes(k, s, 1)):
            trial(1, expected={'discovery': 3}, wire_change=transform)
    print('Synthetic native schema-3 read-only recovery:', dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve())
