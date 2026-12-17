#!/usr/bin/env python3
"""Terminate the actual schema-2 or schema-3 activation adapter at seven native boundaries."""
import argparse
from collections import Counter
import os
from pathlib import Path
import subprocess
import tempfile

from verify_d1_archive_edits import edit
from verify_d1_bound_recovery import LEAVES, RECEIPT, api, bound, identity, rewrite
from verify_d1_bound_recovery_v2 import review
from verify_d1_installation import header, hog
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle, oracle_v3, run
from verify_d1_streaming_positions import fixture


def disposition(exe, saves, game, source, *, archive, offer, state=0):
    """Fresh explicit choice; verify the offer and its consumed confirmation."""
    args = [str(exe), '--execute-v2-archive' if archive else '--execute-v2-return',
            str(saves), str(game)]
    if archive:
        args.append('0')
    if source is not None:
        args.append(str(source))
    choice = ('stage' if offer == 2 else 'original') if archive else 'return'
    p = subprocess.run(args, input=choice + '\n', capture_output=True, text=True, timeout=30)
    assert not p.stderr and len(p.stdout.splitlines()) == 2, p
    shown, fresh = (dict(item.split('=', 1) for item in line.split())
                    for line in p.stdout.splitlines())
    assert shown['offer'] == str(offer), (shown, fresh)
    assert fresh['consumed'] == '1' and fresh['repeat'] == '1' and fresh['repeat_opened'] == '0', fresh
    assert fresh['attempted'] == fresh['renamed'] == str(int(bool(offer))), fresh
    assert fresh['error'] == '0', fresh
    if offer:
        assert shown == {'offer': str(offer), 'status': '6', 'state': str(state),
                         'scope': '1', 'pending': '3/3'}, shown
        assert p.returncode == 3 and fresh['confirmation'] == '3', fresh
        assert fresh['status'] == '6' and fresh['scope'] == '1', fresh
        assert fresh['evidence'] == '1' and fresh['pending'] == '3/3', fresh
    else:
        assert p.returncode == 1 and fresh['confirmation'] == '1', fresh
        assert fresh['opened'] == '0' and fresh['scope'] == '0', fresh
    if not archive:
        assert fresh['final_state'] == ('2' if offer else '0'), fresh


def profiles(raw, schema3):
    original = bytes(header(raw))
    changed_intent, changed, changed_plan = edit(original, 31)
    same_intent, same, same_plan = edit(original, 0, True)
    assert changed != original and same == original and not same_plan
    cases = [
        ('Save edited', original, changed_intent, changed, changed_plan, 'base'),
        ('Save unchanged', original, same_intent, same, same_plan, 'base'),
        ('Restore different level', original, None, bytes(header(raw, 2)), (), 'base'),
        ('Restore identical bytes', original, None, original, (), 'base'),
    ]
    if schema3:
        custom = bytes(header(raw, 1, b'CUSTOM'))
        intent, changed_custom, plan = edit(custom, 31)
        cases.extend([
            ('Save missing alternate HOG', custom, intent, changed_custom, plan, 'custom'),
            ('Restore eight dependencies', bytes(header(raw, 1, b'FIRST')), None,
             bytes(header(raw, 1, b'SECOND')), (), 'two-missions'),
        ])
    return cases


def setup_game(game, rdl, layout, output, raw):
    """Explicit oracle set from each synthetic fixture, never from receipt."""
    (game / 'DESCENT.PIG').write_bytes(valid_pig())
    if layout == 'two-missions':
        for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
            (game / (mission + '.MSN')).write_text(
                f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n',
                encoding='ascii')
            (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
        (game / 'DESCENT.HOG').write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
        return ['FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG',
                'ROOMA.RDL', 'ROOMB.RDL', 'DESCENT.HOG', 'DESCENT.PIG'], 'ROOMA.RDL'
    if layout == 'custom':
        (game / 'CUSTOM.MSN').write_text(
            'name = Fixture\ntype = normal\nnum_levels = 1\nROOM.RDL\nhog = ALT.HOG\n',
            encoding='ascii')
        (game / 'DESCENT.HOG').write_bytes(hog('ROOM.RDL', rdl))
        return ['CUSTOM.MSN', 'ROOM.RDL', 'ALT.HOG', 'DESCENT.PIG', 'DESCENT.HOG'], 'ROOM.RDL'
    assert layout == 'base'
    (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl) + hog('LEVEL02.RDL', rdl)[3:])
    probes = ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL']
    if output == bytes(header(raw, 2)):
        probes.append('LEVEL02.RDL')
    return probes, 'LEVEL01.RDL'


def synthetic(exe, schema3=False):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    version = 3 if schema3 else 2
    stats = Counter()
    with tempfile.TemporaryDirectory(prefix=f'dms-v{version}-interrupt-') as tmp:
        root = Path(tmp)

        def trial(profile, original, request, output, patches, layout, point):
            with tempfile.TemporaryDirectory(dir=root) as name:
                case = Path(name)
                saves, game, history = (case / n for n in ('saves', 'game', 'history'))
                for directory in (saves, game, history):
                    directory.mkdir()
                slot, backup, stage = (saves / leaf for leaf in LEAVES)
                receipt = saves / RECEIPT
                archived = saves / 'DMSR0000.RCV'
                slot.write_bytes(original)
                probes, loose_leaf = setup_game(game, rdl, layout, output, raw)
                present = sum((game / probe).is_file() for probe in probes)
                source = None if request is not None else history / 'selected.bak'
                if source is not None:
                    source.write_bytes(output)
                cmd = commands(exe, saves, game, request, source)
                cmd[1] = f'--activate-v{version}-' + ('save' if request is not None else 'restore')
                cmd += [str(v) for p in patches for v in
                        (p.file_offset, p.original_value, p.new_value)]

                def snapshot():
                    return {p.relative_to(case): (p.read_bytes(), identity(k, p)) if p.is_file()
                            else ('directory', identity(k, p)) for p in case.rglob('*')}

                before = snapshot()
                old_id = identity(k, slot)
                interrupted = subprocess.run([cmd[0], '--interrupt-at', str(point), *cmd[1:]],
                                             capture_output=True, text=True, timeout=30)
                assert interrupted.returncode == 0xe0 + point, (profile, point, interrupted)
                assert not interrupted.stdout and not interrupted.stderr, interrupted
                stats[profile + ' interrupted'] += 1

                # Independently predict exactly which physical objects and
                # bytes can exist. No inferred success from the exit code.
                expected = before.copy()
                slot_key, backup_key, stage_key, receipt_key = (
                    p.relative_to(case) for p in (slot, backup, stage, receipt))
                if point >= 6:
                    expected[backup_key] = expected.pop(slot_key)
                    assert identity(k, backup) == old_id
                else:
                    assert identity(k, slot) == old_id
                if point >= 2:
                    actual_stage = slot if point == 7 else stage
                    stage_id = identity(k, actual_stage)
                    assert stage_id != old_id and (source is None or stage_id != identity(k, source))
                    expected[slot_key if point == 7 else stage_key] = (
                        b'' if point == 2 else output, stage_id)
                if point >= 4:
                    objects = ((LEAVES[1], LEAVES[0]) if point == 7 else
                               (LEAVES[1], LEAVES[2]) if point == 6 else
                               (LEAVES[0], LEAVES[2]))
                    if point == 4:
                        wire = b''
                    elif schema3:
                        wire = oracle_v3(k, saves, game, probes, request, source, object_leaves=objects)
                    else:
                        wire = oracle(k, saves, request, source, object_leaves=objects)
                    receipt_id = identity(k, receipt)
                    assert receipt_id not in (old_id, stage_id)
                    expected[receipt_key] = (wire, receipt_id)
                assert expected == snapshot(), (profile, point, 'unexpected persisted layout')

                def fresh():
                    return review(exe, saves, game, source, schema3=schema3)

                def check_complete(r):
                    assert r['status'] == '6' and r['state'] == str(point - 3), r
                    assert r['original_index'] == ('0' if point == 5 else '1'), r
                    assert r['staged_index'] == ('0' if point == 7 else '2'), r
                    if schema3:
                        assert r['resources'] == '1/1' and int(r['count']) == len(probes), r
                        assert int(r['opened']) == 3 + int(source is not None) + present, r
                        assert int(r['missing']) == 1 + len(probes) - present, r

                recovered = fresh()
                if point <= 4:
                    assert recovered['status'] == '1' and recovered['state'] == '0', recovered
                    assert recovered['discovery'] == ('3' if point == 4 else '1'), recovered
                    if schema3:
                        assert recovered['resources'] == '0/0' and recovered['count'] == '0', recovered
                    stats['unverifiable receipt held'] += 1
                else:
                    check_complete(recovered)
                    stats['receipt-bound incomplete observed'] += 1
                assert expected == snapshot(), recovered

                if point >= 2:
                    repeated = run(cmd)
                    assert repeated['status'] == '2' and repeated['stage'] == repeated['receipt'] == '0/0', repeated
                    assert repeated['handoff'] == '0' and repeated['moves'] == '0/0', repeated
                    assert expected == snapshot(), repeated
                    stats['repeat activation held'] += 1
                    if schema3:
                        assert repeated['resources'] == repeated['resource_rechecks'] == '0', repeated
                        old_cmd = cmd.copy()
                        old_cmd[1] = old_cmd[1].replace('-v3-', '-v2-')
                        older_retry = run(old_cmd)
                        assert older_retry['status'] == '2', older_retry
                        assert older_retry['stage'] == older_retry['receipt'] == '0/0', older_retry
                        assert older_retry['handoff'] == '0' and older_retry['moves'] == '0/0', older_retry
                        assert expected == snapshot(), older_retry
                        stats['older activation held'] += 1

                if schema3:
                    # No schema-3 mutation adapter exists yet. V1/V2 readers
                    # and both explicit V2 mutation paths must refuse every
                    # interrupted layout, including a fully verified gap.
                    for older in (lambda: bound(exe, saves, game),
                                  lambda: review(exe, saves, game, source)):
                        observed = older()
                        assert observed['status'] == '1', observed
                        assert observed['discovery'] == ('1' if point < 4 else '3'), observed
                        assert expected == snapshot(), observed
                        stats['older reader held'] += 1
                    for archive in (False, True):
                        disposition(exe, saves, game, source, archive=archive, offer=0)
                        assert expected == snapshot()
                        stats['older disposition unavailable'] += 1
                    if point >= 5:
                        # Deliberately alter only disposable test data AFTER
                        # the child has terminated; prove that the persisted
                        # manifest, not a surviving lease, guards recovery.
                        pig = game / 'DESCENT.PIG'
                        rewrite(k, pig)
                        changed = expected.copy()
                        changed[pig.relative_to(case)] = (pig.read_bytes(), identity(k, pig))
                        assert changed != expected and changed == snapshot()
                        stale = fresh()
                        assert stale['status'] == '10' and stale['resources'] == '1/0', stale
                        assert stale['pair'] == '1' and stale['evidence'] == '1' and stale['scope'] == '1', stale
                        assert stale['pending'] == '3/3' and stale['state'] == str(point - 3), stale
                        assert changed == snapshot(), stale
                        stats['post-exit same-metadata resource held'] += 1
                        rewrite(k, pig)
                        assert expected == snapshot()

                        loose = game / loose_leaf
                        with loose.open('xb') as f:
                            f.write(rdl)
                        changed = expected.copy()
                        changed[loose.relative_to(case)] = (rdl, identity(k, loose))
                        assert changed == snapshot()
                        stale = fresh()
                        assert stale['status'] == '10' and stale['resources'] == '1/0', stale
                        assert stale['pair'] == '1' and stale['evidence'] == '1' and stale['scope'] == '1', stale
                        assert stale['pending'] == '3/3' and stale['state'] == str(point - 3), stale
                        assert changed == snapshot(), stale
                        stats['post-exit new priority probe held'] += 1
                        loose.unlink()
                        assert expected == snapshot()
                        check_complete(fresh())
                        assert expected == snapshot()
                        stats['restored resources matched'] += 1
                    return

                # Offer availability follows the freshly verified layout.
                # In the gap the receipt must not be archived; return the
                # original only via the separate confirmed adapter.
                archive_offer = {5: 1, 7: 2}.get(point, 0)
                return_offer = int(point == 6)
                if return_offer:
                    disposition(exe, saves, game, source, archive=True, offer=0)
                    assert expected == snapshot()
                    stats['archive unavailable'] += 1
                    disposition(exe, saves, game, source, archive=False, offer=1, state=3)
                    expected[slot_key] = expected.pop(backup_key)
                    assert expected == snapshot()
                    stats['explicit gap return'] += 1
                    returned = review(exe, saves, game, source)
                    assert returned['status'] == '6' and returned['state'] == '2', returned
                    assert expected == snapshot()
                    stats['returned original observed'] += 1
                else:
                    disposition(exe, saves, game, source, archive=False, offer=0)
                    assert expected == snapshot()
                    stats['return unavailable'] += 1
                    disposition(exe, saves, game, source, archive=True, offer=archive_offer,
                                state=point - 3)
                    if archive_offer:
                        expected[archived.relative_to(case)] = expected.pop(receipt_key)
                        stats['explicit terminal archive'] += 1
                    else:
                        stats['archive unavailable'] += 1
                    assert expected == snapshot()

        for profile in profiles(raw, schema3):
            for point in range(1, 8):
                trial(*profile, point)

        # Syntax errors must never enter the activation path.
        for args in (['--interrupt-at'], ['--interrupt-at', '0', f'--activate-v{version}-save'],
                     ['--interrupt-at', '8', f'--activate-v{version}-restore'],
                     ['--interrupt-at', '1', f'--bound-v{version}-recovery'],
                     ['--interrupt-at', '1', f'--activate-v{version}-save']):
            p = subprocess.run([str(exe), *args], capture_output=True, text=True, timeout=30)
            assert p.returncode == 2 and not p.stdout and not p.stderr, p
            stats['CLI rejects'] += 1
        assert not list(root.iterdir()), 'disposable case directories must be removed'
    print(f'Synthetic native schema-{version} process interruption:', dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--schema3', action='store_true', help='exercise schema-3 activation and read-only recovery')
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve(), schema3=args.schema3)
