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
from verify_d1_bound_recovery import LEAVES, RECEIPT, api, file_info, identity, open_handle, receipt_bytes
from verify_d1_installation import header, hog
from verify_d1_installation_review import MODES
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle, run
from verify_d1_bound_recovery_v2 import review, sealed_change
from verify_d1_streaming_positions import fixture


def fields(line):
    return dict(item.split('=', 1) for item in line.split())


def synthetic(exe, archive=False, execute=False):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    original = bytes(header(raw))
    default_intent, default_stage, _ = edit(original, 0)
    alternate_level = bytes(header(raw, 2))
    stats = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)

        def trial(result, *, offer=None, state=None, intent=default_intent, staged=default_stage,
                  restore=False, source_given=True, before_offer=None, between=None,
                  choice=None, category=None, lock=None, expect=None, two_missions=False, number=0,
                  lock_share=0, verify_current=False):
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
                stage.write_bytes(staged)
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
                cmd = [str(exe), ('--execute-v2-archive' if archive else '--execute-v2-return') if execute else
                       '--confirm-v2-archive' if archive else '--confirm-v2-recovery',
                       str(saves), str(game)]
                if archive:
                    cmd.append(str(number))
                if restore and source_given:
                    cmd.append(str(source))

                def snapshot():
                    return {str(p.relative_to(case)): (p.read_bytes(), identity(k, p))
                            if p.is_file() else None for p in case.rglob('*')}

                before = snapshot()
                child = subprocess.Popen(cmd, text=True, stdin=subprocess.PIPE,
                                         stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                h = None
                try:
                    shown = fields(child.stdout.readline())
                    assert shown['offer'] == str(offer), shown
                    if offer:
                        assert shown == {'offer': str(offer), 'status': '6', 'state': expected_state,
                                         'scope': '1', 'pending': '3/3'}, shown
                    assert before == snapshot(), shown
                    if between:
                        between(saves, game, history)
                    before_confirm = snapshot()
                    if verify_current:
                        # An independent fresh review still accepts its
                        # current resources; only the shown content differs.
                        current = review(exe, saves, game, locator)
                        assert current['status'] == '6' and current['state'] == expected_state, current
                        assert before_confirm == snapshot(), current
                    if lock:
                        h = open_handle(k, lock(saves, game, history), 0x80000000, lock_share)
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
                if result in (0, 1):
                    assert fresh['opened'] == '0' and fresh['scope'] == '0', fresh
                if expect:
                    assert all(fresh[key] == str(value) for key, value in expect.items()), (fresh, expect)
                if execute:
                    moved = result == 3
                    assert fresh['attempted'] == fresh['renamed'] == str(int(moved)), fresh
                    assert fresh['error'] == '0', fresh
                    if not archive:
                        assert fresh['final_state'] == ('2' if moved else '0'), fresh
                    if moved:
                        key = str((receipt if archive else backup).relative_to(case))
                        target = str(((saves / f'DMSR{number:04d}.RCV') if archive else slot).relative_to(case))
                        assert target not in before_confirm
                        before_confirm[target] = before_confirm.pop(key)
                assert before_confirm == snapshot(), fresh
                stats[category or ('cancelled', 'unavailable', 'stale', 'matched')[result]] += 1

        def replace_file(path):
            # Keep original object alive so an identical copy has a distinct ID.
            old = path.with_name(path.name + '.old')
            path.rename(old)
            shutil.copy2(old, path)

        def metadata(path):
            info = file_info(k, path)
            # Exactly the native scope metadata, excluding last access.
            return (info.volume, info.index_high, info.index_low,
                    info.size_high, info.size_low,
                    info.creation.dwHighDateTime, info.creation.dwLowDateTime,
                    info.write.dwHighDateTime, info.write.dwLowDateTime,
                    info.links, info.attributes)

        def rewrite(path, *, marker=None, revert=False):
            before = metadata(path)
            times = path.stat()
            data = path.read_bytes()
            offset = (data.index(marker) + len(marker) - 1) if marker else len(data) - 1
            assert offset >= 0
            changed = bytes([data[offset] ^ 1])
            # Preserve the same physical object, length, creation and
            # last-write times; check raw FILETIME values independently.
            with path.open('r+b') as stream:
                stream.seek(offset)
                stream.write(changed)
                stream.flush()
                if revert:
                    stream.seek(offset)
                    stream.write(data[offset:offset+1])
            os.utime(path, ns=(times.st_atime_ns, times.st_mtime_ns))
            assert metadata(path) == before, path
            assert path.read_bytes() == (data if revert else
                   data[:offset] + changed + data[offset+1:]), path

        def content_trials(state):
            for leaf in ('DESCENT.PIG', 'DESCENT.HOG'):
                trial(2, state=state, verify_current=True,
                      between=lambda s,g,h: rewrite(g / leaf),
                      expect={'status': 4}, category='same-metadata resource stale')
            # Both mission descriptors and both consulted (fallback)
            # HOGs must bind even when their payload is not selected.
            for leaf in ('FIRST.MSN', 'SECOND.MSN', 'FIRST.HOG', 'SECOND.HOG'):
                marker = b'marker A' if leaf.endswith('.MSN') else None
                trial(2, state=state, restore=True, two_missions=True, verify_current=True,
                      between=lambda s,g,h: rewrite(g / leaf, marker=marker),
                      expect={'status': 4}, category='same-metadata dependency stale')
            # It is a snapshot of observed dependencies, not a directory
            # scan or a history log. Unconsulted and restored bytes match.
            trial(3, state=state, verify_current=True,
                  before_offer=lambda s,g,h: (g / 'IGNORED.BIN').write_bytes(b'unused'),
                  between=lambda s,g,h: rewrite(g / 'IGNORED.BIN'),
                  category='unconsulted file matched')
            trial(3, state=state, verify_current=True,
                  between=lambda s,g,h: rewrite(g / 'DESCENT.PIG', revert=True),
                  category='restored bytes matched')

        if archive:
            leaf = 'DMSR0000.RCV'
            for state in (0, 2):
                content_trials(state)
                for groups, noop in MODES:
                    request, output, _ = edit(original, groups, noop)
                    trial(3, state=state, intent=request, staged=output, category='Save matched')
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
                      expect={'status': 4})
                trial(2, state=state, restore=True,
                      between=lambda s,g,h: replace_file(h / 'selected.bak'))
                trial(2, state=state, restore=True, lock=lambda s,g,h: h / 'selected.bak')
            trial(1, offer=0, state=1)
            trial(1, offer=0, state=1, restore=True)
            trial(1, offer=0, number=10000)
            trial(1, offer=0, before_offer=lambda s,g,h: (s / RECEIPT).write_bytes(receipt_bytes(k, s, 1)))
            trial(2, state=0, between=lambda s,g,h: (s / LEAVES[0]).rename(s / LEAVES[1]))
            trial(2, state=2, between=lambda s,g,h: (s / LEAVES[0]).rename(s / LEAVES[2]))
            if execute:
                # A shared reader is compatible with read-only confirmation,
                # but not with a newly obtained exclusive DELETE handle.
                for state in (0, 2):
                    trial(2, state=state, lock=lambda s,g,h: s / RECEIPT, lock_share=1)
                    trial(2, state=state, lock=lambda s,g,h: s / RECEIPT)
            print('Synthetic native schema-2 archive ' + ('execution:' if execute else 'confirmation:'),
                  dict(stats), 'total:', sum(stats.values()))
            return

        content_trials(1)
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
        if execute:
            trial(2, lock=lambda s,g,h: s / LEAVES[1], lock_share=1)
            trial(3, lock=lambda s,g,h: s / RECEIPT, lock_share=1, category='read-only receipt sharing')
            trial(3, lock=lambda s,g,h: s / LEAVES[2], lock_share=1, category='read-only stage sharing')
            trial(2, between=lambda s,g,h: (s / LEAVES[0]).mkdir())
        print('Synthetic native schema-2 ' + ('return execution:' if execute else 'confirmation:'), dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--archive', action='store_true', help='exercise terminal archive offers')
    parser.add_argument('--execute-archive', action='store_true', help='exercise the actual receipt move')
    parser.add_argument('--execute-return', action='store_true', help='exercise the actual backup-to-slot move')
    args = parser.parse_args()
    if args.execute_return and (args.archive or args.execute_archive):
        parser.error('select either return or archive')
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve(), args.archive or args.execute_archive, args.execute_archive or args.execute_return)
