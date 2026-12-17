#!/usr/bin/env python3
"""Synthetic native Windows offer/confirmation separated by a real I/O gap."""
import argparse
from collections import Counter
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from verify_d1_archive_edits import edit
from verify_d1_bound_recovery import LEAVES, RECEIPT, api, identity, open_handle, receipt_bytes
from verify_d1_installation import header, hog
from verify_d1_installation_review import MODES
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle, run
from verify_d1_bound_recovery_v2 import sealed_change
from verify_d1_streaming_positions import fixture


def fields(line):
    return dict(item.split('=', 1) for item in line.split())


def synthetic(exe):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    original = bytes(header(raw))
    default_intent, default_stage, _ = edit(original, 0)
    alternate_level = bytes(header(raw, 2))
    stats = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        def trial(result, *, offer=1, state=1, intent=default_intent, staged=default_stage,
                  restore=False, source_given=True, before_offer=None, between=None,
                  choice='return', category=None, lock=None, expect=None, two_missions=False):
            with tempfile.TemporaryDirectory(dir=root) as dirname:
                case = Path(dirname)
                saves, game, history = (case / name for name in ('saves', 'game', 'history'))
                for d in (saves, game, history):
                    d.mkdir()
                slot, backup, stage = (saves / leaf for leaf in LEAVES)
                receipt = saves / RECEIPT
                source = history / 'selected.bak'
                slot.write_bytes(original)
                stage.write_bytes(staged)
                (game / 'DESCENT.PIG').write_bytes(valid_pig())
                (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl) +
                                                  hog('LEVEL02.RDL', rdl)[3:])
                if two_missions:
                    assert restore
                    for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
                        (game / (mission + '.MSN')).write_text(
                            f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n',
                            encoding='ascii')
                        (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
                    (game / 'DESCENT.HOG').write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
                    slot.write_bytes(bytes(header(raw, 1, b'FIRST')))
                    staged = bytes(header(raw, 1, b'SECOND'))
                    stage.write_bytes(staged)
                if restore:
                    source.write_bytes(staged)
                request, locator = (None, source) if restore else (intent, None)
                prepared = run(commands(exe, saves, game, request, locator))
                assert prepared['status'] == '7'
                assert receipt.read_bytes() == oracle(k, saves, request, locator)
                if before_offer:
                    before_offer(saves, game, history)
                if state >= 1:
                    slot.rename(backup)
                if state == 2:
                    stage.rename(slot)
                cmd = [str(exe), '--confirm-v2-recovery', str(saves), str(game)]
                if restore and source_given:
                    cmd.append(str(source))

                def snapshot():
                    return {str(p.relative_to(case)): (p.read_bytes(), identity(k, p))
                            for p in case.rglob('*') if p.is_file()}

                before = snapshot()
                child = subprocess.Popen(cmd, text=True, stdin=subprocess.PIPE,
                                         stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                h = None
                try:
                    shown = fields(child.stdout.readline())
                    assert shown['offer'] == str(offer), shown
                    if offer:
                        assert shown == {'offer': '1', 'status': '6', 'state': '3',
                                         'scope': '1', 'pending': '3/3'}, shown
                    assert before == snapshot(), shown
                    if between:
                        between(saves, game, history)
                    before_confirm = snapshot()
                    if lock:
                        h = open_handle(k, lock(saves, game, history), 0x80000000, 0)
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
                    assert fresh['status'] == '6' and fresh['state'] == '3', fresh
                    assert fresh['scope'] == '1' and fresh['evidence'] == '1' and fresh['pending'] == '3/3', fresh
                if result in (0, 1):
                    assert fresh['opened'] == '0' and fresh['scope'] == '0', fresh
                if expect:
                    assert all(fresh[key] == str(value) for key, value in expect.items()), (fresh, expect)
                assert before_confirm == snapshot(), fresh
                stats[category or ('cancelled', 'unavailable', 'stale', 'matched')[result]] += 1

        def replace_file(path):
            # Keep original object alive so an identical copy has a distinct ID.
            old = path.with_name(path.name + '.old')
            path.rename(old)
            shutil.copy2(old, path)

        for groups, noop in MODES:
            request, output, _ = edit(original, groups, noop)
            trial(3, intent=request, staged=output, category='Save matched')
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
              expect={'status': 4})
        trial(2, between=lambda s,g,h: replace_file(g / 'DESCENT.PIG'),
              expect={'status': 4})
        def touch_resource(s, g, h):
            p = g / 'DESCENT.PIG'
            st = p.stat()
            os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns + 10_000_000_000))
        trial(2, between=touch_resource, expect={'status': 4})
        trial(2, between=lambda s,g,h: (g / 'LEVEL01.RDL').write_bytes(rdl),
              expect={'status': 4})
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
        print('Synthetic native schema-2 confirmation:', dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve())
