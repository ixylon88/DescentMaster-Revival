#!/usr/bin/env python3
"""Synthetic native Windows offer/confirmation separated by a real I/O gap."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from verify_d1_archive_edits import edit
from verify_d1_bound_recovery import (LEAVES, RECEIPT, api, identity, open_handle,
                                      receipt_bytes, replace_file, rewrite)
from verify_d1_installation import header, hog
from verify_d1_installation_review import MODES
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle, oracle_v3, run
from verify_d1_bound_recovery_v2 import review, sealed_change as sealed_v2
from verify_d1_bound_recovery_v3 import sealed_change as sealed_v3
from verify_d1_streaming_positions import fixture


def fields(line):
    return dict(item.split('=', 1) for item in line.split())


def synthetic(exe, archive=False, execute=False, schema3=False):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    original = bytes(header(raw))
    default_intent, default_stage, default_patches = edit(original, 0)
    sealed_change = sealed_v3 if schema3 else sealed_v2
    resource_hold = 10 if schema3 else 4
    alternate_level = bytes(header(raw, 2))
    stats = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        def trial(result, *, offer=None, state=None, intent=default_intent, staged=default_stage,
                  restore=False, source_given=True, before_offer=None, between=None,
                  choice=None, category=None, lock=None, expect=None, two_missions=False, number=0,
                  lock_share=0, verify_current=False, patches=default_patches,
                  custom=False, prepare_v2=False, confirm_v2=False, shown_expect=None,
                  interrupted=False, returned=False, late=None):
            if state is None:
                state = 0 if archive else 1
            if offer is None:
                offer = 2 if archive and state == 2 else 1
            if choice is None:
                choice = ('stage' if state == 2 else 'original') if archive else 'return'
            expected_state = str({0: 2, 1: 3, 2: 4}[state])
            with tempfile.TemporaryDirectory(dir=root) as dirname:
                case = Path(dirname)
                saves, game, history = (case / name for name in ('saves', 'game', 'history'))
                for d in (saves, game, history):
                    d.mkdir()
                slot, backup, stage = (saves / leaf for leaf in LEAVES)
                receipt = saves / RECEIPT
                source = history / 'selected.bak'
                slot.write_bytes(original)
                probes = ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL']
                if restore and staged == alternate_level:
                    probes.append('LEVEL02.RDL')
                (game / 'DESCENT.PIG').write_bytes(valid_pig())
                (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl) +
                                                  hog('LEVEL02.RDL', rdl)[3:] + hog('UNUSED.BIN', b'fixture')[3:])
                if two_missions:
                    assert restore
                    for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
                        (game / (mission + '.MSN')).write_text(
                            f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n; marker A\n',
                            encoding='ascii')
                        (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:] +
                                                      hog('UNUSED.BIN', b'fixture')[3:])
                    slot.write_bytes(bytes(header(raw, 1, b'FIRST')))
                    staged = bytes(header(raw, 1, b'SECOND'))
                    probes = ['FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG',
                              'ROOMA.RDL', 'ROOMB.RDL', 'DESCENT.HOG', 'DESCENT.PIG']
                if custom:
                    assert schema3 and not restore
                    left = bytes(header(raw, 1, b'CUSTOM'))
                    slot.write_bytes(left)
                    intent, staged, patches = edit(left, 31)
                    (game / 'CUSTOM.MSN').write_text(
                        'name = Fixture\ntype = normal\nnum_levels = 1\nROOM.RDL\nhog = ALT.HOG\n',
                        encoding='ascii')
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOM.RDL', rdl))
                    probes = ['CUSTOM.MSN', 'ALT.HOG', 'ROOM.RDL', 'DESCENT.HOG', 'DESCENT.PIG']
                if restore:
                    source.write_bytes(staged)
                request, locator = (None, source) if restore else (intent, None)
                prepare = commands(exe, saves, game, request, locator)
                if schema3 and not prepare_v2:
                    prepare[1] = '--create-v3-restore' if restore else '--create-v3-save'
                    if not restore:
                        prepare += [str(v) for p in patches for v in
                                    (p.file_offset, p.original_value, p.new_value)]
                else:
                    stage.write_bytes(staged)
                def snapshot():
                    return {str(p.relative_to(case)): (p.read_bytes(), identity(k, p))
                            if p.is_file() else ('directory', identity(k, p)) for p in case.rglob('*')}

                if interrupted:
                    assert schema3 and not prepare_v2 and not before_offer
                    assert not returned or (archive and state == 0)
                    point = 6 if returned else 5 + state
                    old_bytes, old_id = slot.read_bytes(), identity(k, slot)
                    prepare[1] = prepare[1].replace('--create-', '--activate-')
                    p = subprocess.run([prepare[0], '--interrupt-at', str(point), *prepare[1:]],
                                       capture_output=True, text=True, timeout=30)
                    assert p.returncode == 0xe0 + point and not p.stdout and not p.stderr, p
                    o, t = (slot, stage) if point == 5 else (backup, slot if point == 7 else stage)
                    missing = backup if point == 5 else stage if point == 7 else slot
                    assert not missing.exists() and o.read_bytes() == old_bytes and t.read_bytes() == staged
                    assert identity(k, o) == old_id != identity(k, t)
                    if returned:
                        gap = snapshot()
                        cmd = [str(exe), '--execute-v3-return', str(saves), str(game)]
                        if locator is not None:
                            cmd.append(str(locator))
                        done = subprocess.run(cmd, input='return\n', capture_output=True, text=True, timeout=30)
                        assert done.returncode == 3 and not done.stderr, done
                        assert len(done.stdout.splitlines()) == 2, done
                        result_fields = fields(done.stdout.splitlines()[1])
                        assert result_fields['confirmation'] == '3' and result_fields['after_resources'] == '1/1', done
                        gap[str(slot.relative_to(case))] = gap.pop(str(backup.relative_to(case)))
                        assert gap == snapshot(), done
                        o = slot
                    object_leaves = (o.name, t.name)
                else:
                    prepared = run(prepare)
                    assert prepared['status'] == '7', prepared
                    object_leaves = (LEAVES[0], LEAVES[2])
                assert (saves / object_leaves[1]).read_bytes() == staged
                expected_wire = (oracle_v3(k, saves, game, probes, request, locator,
                                           object_leaves=object_leaves)
                                 if schema3 and not prepare_v2 else oracle(k, saves, request, locator))
                assert receipt.read_bytes() == expected_wire
                if before_offer:
                    before_offer(saves, game, history)
                if not interrupted and state >= 1:
                    slot.rename(backup)
                if not interrupted and state == 2:
                    stage.rename(slot)
                cli_v3 = schema3 and not confirm_v2
                cmd = [str(exe), (('--execute-v3-archive' if cli_v3 else '--execute-v2-archive') if archive else
                       '--execute-v3-return' if cli_v3 else '--execute-v2-return') if execute else
                       ('--confirm-v3-archive' if cli_v3 else '--confirm-v2-archive') if archive else
                       '--confirm-v3-recovery' if cli_v3 else
                       '--confirm-v2-recovery', str(saves), str(game)]
                if late:
                    assert cli_v3 and execute and not lock and (state in (0, 2) if archive else state == 1)
                    point, kind = late
                    cmd[1:1] = ['--pause-archive-at' if archive else '--pause-return-at', str(point)]
                if archive:
                    cmd.append(str(number))
                if restore and source_given:
                    cmd.append(str(source))

                before = snapshot()
                child = subprocess.Popen(cmd, text=True, stdin=subprocess.PIPE,
                                         stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                h = None
                injected = None
                try:
                    shown = fields(child.stdout.readline())
                    assert shown['offer'] == str(offer), shown
                    if offer:
                        expected_offer = {'offer': str(offer), 'status': '6', 'state': expected_state,
                                          'scope': '1', 'pending': '3/3'}
                        if cli_v3:
                            expected_offer.update(resources='1/1', count=str(len(probes)))
                        assert shown == expected_offer, shown
                    if shown_expect:
                        assert all(shown[key] == str(value) for key, value in shown_expect.items()), shown
                    assert before == snapshot(), shown
                    if between:
                        between(saves, game, history)
                    before_confirm = snapshot()
                    if verify_current:
                        # An independent fresh review still accepts its
                        # current resources; only the shown content differs.
                        current = review(exe, saves, game, locator, schema3=schema3)
                        assert current['status'] == '6' and current['state'] == expected_state, current
                        assert before_confirm == snapshot(), current
                    if lock:
                        h = open_handle(k, lock(saves, game, history), 0x80000000, lock_share)
                    if late:
                        # At this point all existing files are held; only
                        # the explicit previously absent leaf is inserted.
                        child.stdin.write(choice + '\n')
                        child.stdin.flush()
                        with ThreadPoolExecutor(max_workers=1) as pool:
                            try:
                                line = pool.submit(child.stdout.readline).result(timeout=30)
                                assert line.strip() == f'checkpoint={point}', line
                                try:
                                    with (game / 'DESCENT.PIG').open('r+b'):
                                        raise AssertionError('held PIG unexpectedly writable')
                                except PermissionError:
                                    pass
                                if archive:
                                    # Only the held receipt is exclusive; a held
                                    # terminal slot and resources deny writes.
                                    operand = (saves / f'DMSR{number:04d}.RCV') if point == 13 else receipt
                                    for guarded, mode in ((operand, 'rb'), (slot, 'r+b')):
                                        try:
                                            with guarded.open(mode):
                                                raise AssertionError(f'held {guarded.name} unexpectedly accessible')
                                        except PermissionError:
                                            pass
                                if kind == 'priority':
                                    foreign = game / ('ROOMA.RDL' if two_missions else 'LEVEL01.RDL')
                                    payload = rdl
                                elif kind == 'collision':
                                    if archive:
                                        foreign = receipt if point == 13 else saves / f'DMSR{number:04d}.RCV'
                                    else:
                                        foreign = backup if point == 10 else slot
                                    payload = b'foreign'
                                else:
                                    foreign, payload = game / 'IGNORED.BIN', b'not consulted'
                                with foreign.open('xb') as f:
                                    f.write(payload)
                                injected = (str(foreign.relative_to(case)), (payload, identity(k, foreign)))
                                stdout, stderr = child.communicate('c\n', timeout=30)
                            except BaseException:
                                child.kill()
                                child.wait()
                                raise
                    else:
                        stdout, stderr = child.communicate(choice + '\n', timeout=30)
                    assert not stderr and len(stdout.splitlines()) == 1, (stdout, stderr)
                    fresh = fields(stdout)
                    assert child.returncode == (3 if result == 3 else 0 if result == 0 else 1), fresh
                finally:
                    if h is not None:
                        assert k.CloseHandle(h)
                    if child.poll() is None:
                        child.kill()
                        child.communicate()
                assert fresh['confirmation'] == str(result), (shown, fresh)
                assert fresh['consumed'] == '1' and fresh['repeat'] == '1' and fresh['repeat_opened'] == '0', fresh
                if result == 3:
                    assert fresh['status'] == '6' and fresh['state'] == expected_state, fresh
                    assert fresh['scope'] == '1' and fresh['evidence'] == '1' and fresh['pending'] == '3/3', fresh
                    if cli_v3:
                        assert fresh['resources'] == '1/1' and int(fresh['count']) == len(probes), fresh
                        present = sum((game / leaf).is_file() for leaf in probes)
                        assert int(fresh['opened']) == 3 + int(restore) + present, fresh
                if result in (0, 1):
                    assert fresh['opened'] == '0' and fresh['scope'] == '0', fresh
                    if cli_v3:
                        assert fresh['resources'] == '0/0' and fresh['count'] == '0', fresh
                if expect:
                    assert all(fresh[key] == str(value) for key, value in expect.items()), (fresh, expect)
                if execute:
                    moved = result == 3
                    attempted = moved
                    if late and result == 5:
                        attempted = True
                        moved = not (point in (9, 12) and kind == 'collision')
                    assert fresh['attempted'] == str(int(attempted)), fresh
                    assert fresh['renamed'] == str(int(moved)), fresh
                    assert (int(fresh['error']) != 0) == (attempted and not moved), fresh
                    if not archive or cli_v3:
                        end_state = expected_state if archive else '2'
                        assert fresh['final_state'] == (end_state if result == 3 else '0'), fresh
                    if cli_v3:
                        if result == 3:
                            assert fresh['after_resources'] == '1/1' and int(fresh['after_count']) == len(probes), fresh
                        elif late and moved and kind == 'priority':
                            assert fresh['after_resources'] == '1/0', fresh
                        else:
                            assert fresh['after_resources'] == '0/0' and fresh['after_count'] == '0', fresh
                    if moved:
                        key = str((receipt if archive else backup).relative_to(case))
                        target = str(((saves / f'DMSR{number:04d}.RCV') if archive else slot).relative_to(case))
                        assert target not in before_confirm
                        before_confirm[target] = before_confirm.pop(key)
                if injected:
                    key, value = injected
                    assert key not in before_confirm
                    before_confirm[key] = value
                assert before_confirm == snapshot(), fresh
                if execute and cli_v3 and result == 3:
                    observed = review(exe, saves, game, locator, schema3=True)
                    if archive:
                        assert observed['status'] == '1' and observed['discovery'] == '1', observed
                        assert observed['opened'] == '0' and observed['resources'] == '0/0', observed
                        stats['fresh no active receipt observed'] += 1
                    else:
                        assert observed['state'] == '2' and observed['status'] == '6', observed
                        assert observed['resources'] == '1/1' and int(observed['count']) == len(probes), observed
                        stats['fresh returned original observed'] += 1
                    assert before_confirm == snapshot(), observed
                stats[category or ('cancelled', 'unavailable', 'stale', 'matched')[result]] += 1

        def content_trials(state):
            for leaf in ('DESCENT.PIG', 'DESCENT.HOG'):
                trial(2, state=state, verify_current=not schema3,
                      between=lambda s,g,h: rewrite(k, g / leaf),
                      expect={'status': resource_hold, **({'resources': '1/0'} if schema3 else {})},
                      category='same-metadata resource stale')
            # Both mission descriptors and both consulted (fallback)
            # HOGs must bind even when their payload is not selected.
            for leaf in ('FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG'):
                marker = b'marker A' if leaf.endswith('.MSN') else None
                trial(2, state=state, restore=True, two_missions=True, verify_current=not schema3,
                      between=lambda s,g,h: rewrite(k, g / leaf, marker=marker),
                      expect={'status': resource_hold, **({'resources': '1/0'} if schema3 else {})},
                      category='same-metadata dependency stale')
            # It is a snapshot of observed dependencies, not a directory
            # scan or a history log. Unconsulted and restored bytes match.
            trial(3, state=state, verify_current=True,
                  before_offer=lambda s,g,h: (g / 'IGNORED.BIN').write_bytes(b'unused'),
                  between=lambda s,g,h: rewrite(k, g / 'IGNORED.BIN'),
                  category='unconsulted file matched')
            trial(3, state=state, verify_current=True,
                  between=lambda s,g,h: rewrite(k, g / 'DESCENT.PIG', revert=True),
                  category='restored bytes matched')

        def touch_resource(s, g, h):
            p = g / 'DESCENT.PIG'
            st = p.stat()
            os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns + 10_000_000_000))

        if archive:
            leaf = 'DMSR0000.RCV'
            for state in (0, 2):
                content_trials(state)
                for groups, noop in MODES:
                    request, output, plan = edit(original, groups, noop)
                    trial(3, state=state, intent=request, staged=output, patches=plan, category='Save matched')
                for output in (default_stage, alternate_level, original):
                    trial(3, state=state, restore=True, staged=output, category='Restore matched')
                trial(3, state=state, restore=True, two_missions=True,
                      category='Restore matched maximum scope', expect={'opened': 10})
                trial(3, state=state, number=9999, category='upper namespace matched')
                trial(0, state=state, choice='cancel',
                      between=lambda s,g,h: (s / leaf).write_bytes(b'collision'))
                trial(1, state=state, choice='stage' if state == 0 else 'original')
                trial(1, state=state, choice='unknown')
                trial(1, state=state, offer=0,
                      before_offer=lambda s,g,h: (s / leaf.lower()).write_bytes(b'occupied'))
                trial(1, state=state, offer=0, before_offer=lambda s,g,h: (s / leaf).mkdir())
                trial(1, state=state, offer=0, restore=True, source_given=False)
                trial(1, state=state, offer=0,
                      before_offer=lambda s,g,h: (g / 'DESCENT.PIG').write_bytes(b'bad'))
                trial(2, state=state, between=lambda s,g,h: (s / leaf.lower()).write_bytes(b'collision'), expect={'status': 9})
                trial(2, state=state, between=lambda s,g,h: (s / leaf).mkdir(), expect={'status': 9})
                trial(2, state=state, between=lambda s,g,h: replace_file(s / RECEIPT),
                      expect={'opened': 1})
                trial(2, state=state, between=lambda s,g,h: (s / RECEIPT).write_bytes(
                    sealed_change((s / RECEIPT).read_bytes(), 320, struct.pack('<I', 77))),
                      expect={'opened': 1})
                trial(2, state=state, between=lambda s,g,h: (s / RECEIPT).unlink())
                trial(2, state=state, lock=lambda s,g,h: s / LEAVES[0])
                trial(2, state=state, between=lambda s,g,h: replace_file(s / LEAVES[0]))
                trial(2, state=state, between=lambda s,g,h: replace_file(g / 'DESCENT.PIG'),
                      expect={'status': resource_hold})
                trial(2, state=state, restore=True,
                      between=lambda s,g,h: replace_file(h / 'selected.bak'))
                trial(2, state=state, restore=True, lock=lambda s,g,h: h / 'selected.bak')
            trial(1, offer=0, state=1)
            trial(1, offer=0, state=1, restore=True)
            trial(1, offer=0, number=10000)
            trial(1, offer=0, before_offer=lambda s,g,h: (s / RECEIPT).write_bytes(receipt_bytes(k, s, 1)))
            trial(2, state=0, between=lambda s,g,h: (s / LEAVES[0]).rename(s / LEAVES[1]))
            trial(2, state=2, between=lambda s,g,h: (s / LEAVES[0]).rename(s / LEAVES[2]))
            if schema3:
                for state in (0, 2):
                    trial(1, state=state, offer=0, prepare_v2=True, category='V2 receipt held')
                    trial(1, state=state, offer=0, confirm_v2=True, category='V2 archive held')
                    trial(1, state=state, offer=0,
                          before_offer=lambda s,g,h: rewrite(k, g / 'DESCENT.PIG'),
                          shown_expect={'status': 10, 'resources': '1/0'}, category='manifest stale before offer')
                    trial(3, state=state, custom=True, category='missing alternate HOG matched')
                    for late_leaf in ('ALT.HOG', 'ROOM.RDL'):
                        trial(2, state=state, custom=True,
                              between=lambda s,g,h: (g / late_leaf).write_bytes(
                                  hog('ROOM.RDL', rdl) if late_leaf.endswith('.HOG') else rdl),
                              expect={'status': 10, 'resources': '1/0'}, category='new priority probe stale')
                    trial(1, state=state, offer=0, custom=True,
                          before_offer=lambda s,g,h: (g / 'ALT.HOG').write_bytes(hog('ROOM.RDL', rdl)),
                          shown_expect={'status': 10, 'resources': '1/0'}, category='manifest stale before offer')
                    trial(2, state=state, between=touch_resource, verify_current=True, expect={'status': 4},
                          category='metadata-only stale')
                    def rewrite_terminal(s, g, h):
                        rewrite(k, g / 'DESCENT.PIG')
                        pair = (LEAVES[0], LEAVES[2]) if state == 0 else (LEAVES[1], LEAVES[0])
                        (s / RECEIPT).write_bytes(oracle_v3(k, s, g,
                            ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL'], default_intent, object_leaves=pair))
                    trial(2, state=state, between=rewrite_terminal, verify_current=True,
                          expect={'opened': 1, 'status': 4, 'resources': '0/0'},
                          category='coherently rewritten manifest held')
                    trial(2, state=state, between=lambda s,g,h: (s / RECEIPT).write_bytes(oracle(
                        k, s, default_intent, object_leaves=(LEAVES[0], LEAVES[2]) if state == 0 else (LEAVES[1], LEAVES[0]))),
                          expect={'opened': 1, 'resources': '0/0'}, category='schema changed after offer')
                    for held_leaf in (RECEIPT, LEAVES[0], LEAVES[2] if state == 0 else LEAVES[1]):
                        held_receipt = execute and held_leaf == RECEIPT
                        trial(2 if held_receipt else 3, state=state, lock=lambda s,g,h: s / held_leaf, lock_share=1,
                              category='exclusive receipt held' if held_receipt else 'compatible read-only sharing')
                    trial(3, state=state, interrupted=True, category='actual interrupted terminal matched')
                    trial(3, state=state, restore=True, two_missions=True, interrupted=True,
                          category='actual interrupted terminal matched')
                for restore in (False, True):
                    trial(3, state=0, restore=restore, two_missions=restore, interrupted=True, returned=True,
                          category='actual gap return followed by terminal confirmation')
                for args in (['--confirm-v3-archive'],
                             ['--confirm-v3-archive', 'unused', 'unused', '10001'],
                             ['--confirm-v3-archive', 'unused', 'unused', 'invalid'],
                             ['--execute-v3-archive']):
                    rejected = subprocess.run([str(exe), *args], capture_output=True, text=True, timeout=30)
                    assert rejected.returncode == 2 and not rejected.stdout and not rejected.stderr, rejected
                    stats['CLI rejects'] += 1
            if execute:
                # A shared reader is compatible with read-only confirmation,
                # but not with a newly obtained exclusive DELETE handle.
                for state in (0, 2):
                    if not schema3:
                        trial(2, state=state, lock=lambda s,g,h: s / RECEIPT, lock_share=1)
                    trial(2, state=state, lock=lambda s,g,h: s / RECEIPT)
                if schema3:
                    for state in (0, 2):
                        for restore in (False, True):
                            for point in (11, 12, 13):
                                for kind in ('priority', 'collision', 'unconsulted'):
                                    result = 3 if kind == 'unconsulted' else 2 if point == 11 else 5
                                    trial(result, state=state, restore=restore, two_missions=restore,
                                          late=(point, kind),
                                          category=('late unconsulted matched' if result == 3 else
                                                    'late pre-check held' if result == 2 else
                                                    'late native refused, unverified' if point == 12 and kind == 'collision'
                                                    else 'late native success, unverified'))
                    for point, operation in (('10', '--execute-v3-archive'), ('14', '--execute-v3-archive'),
                                             ('11', '--execute-v2-archive'), ('11', '--confirm-v3-archive')):
                        rejected = subprocess.run([str(exe), '--pause-archive-at', point, operation,
                                                   'unused', 'unused', '0'], capture_output=True,
                                                  text=True, timeout=30)
                        assert rejected.returncode == 2 and not rejected.stdout and not rejected.stderr, rejected
                        stats['CLI rejects'] += 1
            print('Synthetic native schema-' + ('3' if schema3 else '2') + ' archive ' + ('execution:' if execute else 'confirmation:'),
                  dict(stats), 'total:', sum(stats.values()))
            return

        content_trials(1)
        for groups, noop in MODES:
            request, output, plan = edit(original, groups, noop)
            trial(3, intent=request, staged=output, patches=plan, category='Save matched')
        for output in (default_stage, alternate_level, original):
            trial(3, restore=True, staged=output, category='Restore matched')
        trial(3, restore=True, two_missions=True, category='Restore matched maximum scope',
              expect={'opened': 10})
        trial(0, choice='cancel', between=lambda s,g,h: (s / RECEIPT).unlink())
        trial(0, restore=True, choice='cancel',
              between=lambda s,g,h: (h / 'selected.bak').unlink())
        trial(1, choice='unknown')
        for state in (0, 2):
            trial(1, offer=0, state=state)
            trial(1, restore=True, offer=0, state=state)
        trial(1, restore=True, source_given=False, offer=0)
        trial(1, offer=0, before_offer=lambda s,g,h: (s / RECEIPT).unlink())
        trial(1, offer=0, before_offer=lambda s,g,h: (s / RECEIPT).write_bytes(receipt_bytes(k, s, 1)))
        trial(1, offer=0, before_offer=lambda s,g,h: (g / 'DESCENT.PIG').write_bytes(b'bad'))
        trial(1, offer=0, before_offer=lambda s,g,h: (s / RECEIPT).write_bytes(
            sealed_change((s / RECEIPT).read_bytes(), 320, struct.pack('<I', 77))))

        # Receipt bytes/identity, candidate identities, namespace gaps.
        trial(2, between=lambda s,g,h: (s / RECEIPT).unlink())
        trial(2, between=lambda s,g,h: replace_file(s / RECEIPT), expect={'opened': 1})
        trial(2, between=lambda s,g,h: (s / RECEIPT).write_bytes(
            sealed_change((s / RECEIPT).read_bytes(), 320, struct.pack('<I', 77))),
              expect={'opened': 1})
        trial(2, between=lambda s,g,h: (s / RECEIPT).write_bytes(b'bad'))
        trial(2, between=lambda s,g,h: (s / LEAVES[0]).write_bytes(b'foreign'))
        trial(2, between=lambda s,g,h: (s / LEAVES[1]).rename(s / LEAVES[0]))
        trial(2, between=lambda s,g,h: (s / LEAVES[2]).rename(s / LEAVES[0]))
        trial(2, between=lambda s,g,h: replace_file(s / LEAVES[1]))
        trial(2, between=lambda s,g,h: (s / LEAVES[2]).write_bytes(original))
        trial(2, lock=lambda s,g,h: s / LEAVES[1])
        trial(2, between=lambda s,g,h: os.link(s / LEAVES[2], s / 'alias.tmp'))

        # Same current installation context may still be stale relative to the offer.
        trial(2, between=lambda s,g,h: replace_file(g / 'DESCENT.HOG'),
              expect={'status': resource_hold})
        trial(2, between=lambda s,g,h: replace_file(g / 'DESCENT.PIG'),
              expect={'status': resource_hold})
        trial(2, between=touch_resource, verify_current=schema3, expect={'status': 4})
        trial(2, between=lambda s,g,h: (g / 'LEVEL01.RDL').write_bytes(rdl),
              expect={'status': resource_hold})
        trial(2, between=lambda s,g,h: (g / 'DESCENT.PIG').unlink())
        trial(2, between=lambda s,g,h: (g / 'DESCENT.HOG').write_bytes(b'bad'))
        trial(2, lock=lambda s,g,h: g / 'DESCENT.PIG')
        def replace_directory(s, g, h):
            old = g.with_name('old-game')
            g.rename(old)
            shutil.copytree(old, g)
        trial(2, between=replace_directory, expect={'opened': 0, 'status': 4})

        # Even a valid-looking current Restore must be bound to the source shown.
        trial(2, restore=True, between=lambda s,g,h: replace_file(h / 'selected.bak'))
        trial(2, restore=True, between=lambda s,g,h: (h / 'selected.bak').unlink())
        trial(2, restore=True, between=lambda s,g,h: (h / 'selected.bak').write_bytes(original))
        trial(2, restore=True, between=lambda s,g,h: (h / 'selected.bak').rename(h / 'renamed.bak'))
        trial(2, restore=True, lock=lambda s,g,h: h / 'selected.bak')
        trial(2, restore=True, between=lambda s,g,h: os.link(h / 'selected.bak', h / 'link.bak'))
        if schema3:
            # Schema isolation, before-offer resource mismatch and absent
            # alternate HOG (a negative manifest entry).
            trial(1, offer=0, prepare_v2=True, category='V2 receipt held')
            trial(1, offer=0, confirm_v2=True, category='V2 confirmation held')
            trial(1, offer=0, before_offer=lambda s,g,h: rewrite(k, g / 'DESCENT.PIG'),
                  shown_expect={'status': 10, 'resources': '1/0'}, category='manifest stale before offer')
            trial(3, custom=True, category='missing alternate HOG matched')
            trial(3, interrupted=True, category='actual interrupted gap matched')
            trial(3, restore=True, two_missions=True, interrupted=True,
                  category='actual interrupted gap matched')
            trial(2, custom=True, between=lambda s,g,h: (g / 'ALT.HOG').write_bytes(hog('ROOM.RDL', rdl)),
                  expect={'status': 10, 'resources': '1/0'}, category='new alternate HOG stale')
            trial(2, custom=True, between=lambda s,g,h: (g / 'ROOM.RDL').write_bytes(rdl),
                  expect={'status': 10, 'resources': '1/0'}, category='new loose level stale')
            trial(1, offer=0, custom=True,
                  before_offer=lambda s,g,h: (g / 'ALT.HOG').write_bytes(hog('ROOM.RDL', rdl)),
                  shown_expect={'status': 10, 'resources': '1/0'}, category='manifest stale before offer')

            # A freshly consistent V3 receipt is not the receipt shown.
            # Even a correct, CRC-valid manifest rewrite in the same
            # physical receipt must stop before inspecting new names.
            def rewrite_manifest(s, g, h):
                rewrite(k, g / 'DESCENT.PIG')
                (s / RECEIPT).write_bytes(oracle_v3(k, s, g,
                    ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL'], default_intent,
                    object_leaves=(LEAVES[1], LEAVES[2])))
            trial(2, between=rewrite_manifest, verify_current=True,
                  expect={'opened': 1, 'status': 4, 'resources': '0/0'},
                  category='coherently rewritten manifest held')
            trial(2, between=lambda s,g,h: (s / RECEIPT).write_bytes(oracle(
                k, s, default_intent, object_leaves=(LEAVES[1], LEAVES[2]))),
                  expect={'opened': 1, 'resources': '0/0'}, category='schema changed after offer')
            if not execute:
                trial(3, lock=lambda s,g,h: s / LEAVES[1], lock_share=1,
                      category='read-only original sharing')
                trial(3, lock=lambda s,g,h: s / RECEIPT, lock_share=1,
                      category='read-only receipt sharing')
                trial(3, lock=lambda s,g,h: s / LEAVES[2], lock_share=1,
                      category='read-only stage sharing')
        if execute:
            trial(2, lock=lambda s,g,h: s / LEAVES[1], lock_share=1)
            trial(3, lock=lambda s,g,h: s / RECEIPT, lock_share=1, category='read-only receipt sharing')
            trial(3, lock=lambda s,g,h: s / LEAVES[2], lock_share=1, category='read-only stage sharing')
            trial(2, between=lambda s,g,h: (s / LEAVES[0]).mkdir())
        if schema3 and execute:
            for restore in (False, True):
                # Checks after handoff, immediately before native rename,
                # and immediately after native success. The original
                # and every previously opened resource remain held.
                for point in (8, 9, 10):
                    for kind in ('priority', 'collision', 'unconsulted'):
                        result = 3 if kind == 'unconsulted' else 2 if point == 8 else 5
                        trial(result, restore=restore, two_missions=restore, late=(point, kind),
                              category=('late unconsulted matched' if result == 3 else
                                        'late pre-check held' if result == 2 else
                                        'late native refused, unverified' if point == 9 and kind == 'collision'
                                        else 'late native success, unverified'))
        if schema3:
            for args in (['--confirm-v3-recovery'],
                         ['--execute-v3-return'],
                         ['--confirm-v3-archive'],
                         ['--execute-v3-archive']):
                rejected = subprocess.run([str(exe), *args], capture_output=True,
                                          text=True, timeout=30)
                assert rejected.returncode == 2 and not rejected.stdout and not rejected.stderr, rejected
                stats['CLI rejects'] += 1
            if execute:
                for point, operation in (('7', '--execute-v3-return'), ('11', '--execute-v3-return'),
                                         ('8', '--execute-v2-return'), ('8', '--confirm-v3-recovery')):
                    rejected = subprocess.run([str(exe), '--pause-return-at', point, operation,
                                               'unused', 'unused'], capture_output=True,
                                              text=True, timeout=30)
                    assert rejected.returncode == 2 and not rejected.stdout and not rejected.stderr, rejected
                    stats['CLI rejects'] += 1
        print('Synthetic native schema-' + ('3 ' if schema3 else '2 ') +
              ('return execution:' if execute else 'confirmation:'), dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--archive', action='store_true', help='exercise terminal archive offers')
    parser.add_argument('--execute-archive', action='store_true', help='exercise the actual receipt move')
    parser.add_argument('--execute-return', action='store_true', help='exercise the actual backup-to-slot move')
    parser.add_argument('--schema3', action='store_true', help='V3 gap confirmation or explicit return')
    args = parser.parse_args()
    if args.execute_return and (args.archive or args.execute_archive):
        parser.error('select either return or archive')
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve(), args.archive or args.execute_archive,
              args.execute_archive or args.execute_return, args.schema3)
