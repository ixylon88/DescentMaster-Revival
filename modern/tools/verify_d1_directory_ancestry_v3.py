#!/usr/bin/env python3
"""Root-first ancestry in the actual experimental V3 transaction paths."""
import argparse
from collections import Counter
from contextlib import contextmanager
from pathlib import Path
import os
import subprocess
import tempfile

from verify_d1_archive_edits import edit
from verify_d1_bound_recovery import LEAVES, RECEIPT, api, identity, open_handle
from verify_d1_bound_recovery_v2 import review
from verify_d1_confirm_recovery_v2 import fields
from verify_d1_installation import header, hog
from verify_d1_integrated_resources import valid_pig
from verify_d1_prepare_receipt_v2 import commands, oracle_v3, result, run
from verify_d1_streaming_positions import fixture

DELETE, SHARE_ALL = 0x10000, 7
PROBES = ['DESCENT.HOG', 'DESCENT.PIG', 'LEVEL01.RDL']


@contextmanager
def child_process(cmd):
    with subprocess.Popen(cmd, text=True, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE) as child:
        try:
            yield child
        finally:
            if child.poll() is None:
                child.kill()
                child.communicate()


def finish(child, choice):
    stdout, stderr = child.communicate(choice + '\n', timeout=30)
    assert not stderr and len(stdout.splitlines()) == 1, (stdout, stderr)
    r = fields(stdout)
    assert child.returncode == (3 if r['confirmation'] == '3' else 1), r
    assert r['consumed'] == '1' and r['repeat_opened'] == '0', r
    return r


def synthetic(exe):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    original = bytes(header(raw))
    intent, edited, patches = edit(original, 31)
    stats = Counter()

    @contextmanager
    def locked(path):
        h = open_handle(k, path, DELETE, SHARE_ALL)
        try:
            yield
        finally:
            assert k.CloseHandle(h)

    def share_checks(parents):
        for parent in parents:
            try:
                h = open_handle(k, parent, DELETE, SHARE_ALL)
            except OSError as e:
                assert e.winerror == 32, (parent, e)
            else:
                assert k.CloseHandle(h)
                raise AssertionError(f'ancestor not held: {parent}')
            h = open_handle(k, parent, 1, SHARE_ALL)
            assert k.CloseHandle(h)
            stats['competing DELETE denied'] += 1
            stats['compatible directory reader'] += 1

    @contextmanager
    def case():
        with tempfile.TemporaryDirectory(prefix='dms-v3-ancestry-') as temp:
            root = Path(temp).absolute()
            parents = tuple(root / n for n in ('save-parent', 'game-parent', 'history-parent'))
            saves, game, history = tuple(p / n for p, n in zip(parents, ('saves', 'game', 'history')))
            for d in (saves, game, history):
                d.mkdir(parents=True)
            source = history / 'selected.bak'
            source.write_bytes(edited)
            (saves / LEAVES[0]).write_bytes(original)
            (game / 'DESCENT.PIG').write_bytes(valid_pig())
            (game / 'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl))
            yield root, parents, saves, game, source

    def snapshot(roots):
        return {p: (p.read_bytes(), identity(k, p)) if p.is_file()
                else ('directory', identity(k, p))
                for d in roots for p in (d, *d.rglob('*'))}

    def prepare(saves, game, source, activate=False, pause=None):
        cmd = commands(exe, saves, game, None if source is not None else intent, source)
        cmd[1] = ('--activate-v3-' if activate else '--create-v3-') + ('restore' if source is not None else 'save')
        if source is None:
            cmd += [str(v) for p in patches for v in (p.file_offset, p.original_value, p.new_value)]
        if pause is not None:
            cmd[1:1] = ['--pause-at', str(pause)]
        return cmd

    def move(saves, game, source, archive=False, pause=None):
        cmd = [str(exe), '--execute-v3-archive' if archive else '--execute-v3-return', str(saves), str(game)]
        if archive:
            cmd.append('0')
        cmd.append(str(source))
        if pause is not None:
            cmd[1:1] = ['--pause-archive-at' if archive else '--pause-return-at', str(pause)]
        return cmd

    def no_prepare_mutation(cmd, expected, parents):
        before = snapshot(parents)
        r = run(cmd)
        assert r['status'] == str(expected) and r['stage'] == r['receipt'] == r['moves'] == '0/0', r
        assert r['opened'] == '0' and before == snapshot(parents), r
        stats['preparation or activation held'] += 1

    def unavailable(saves, game, source, archive, parents):
        before = snapshot(parents)
        with child_process(move(saves, game, source, archive)) as child:
            offer = fields(child.stdout.readline())
            assert offer['offer'] == '0' and offer['status'] == '3', offer
            r = finish(child, 'original' if archive else 'return')
        assert r['confirmation'] == '1' and r['attempted'] == r['renamed'] == '0', r
        assert before == snapshot(parents), r
        stats['unsafe recovery move unavailable'] += 1

    # Each junction is an intermediate component, not the selected leaf.
    # Its target leaf is physically identical to the canonical selection.
    for role in range(3):
        with case() as (root, parents, saves, game, source):
            selected = [saves, game, source]
            subprocess.run(['cmd.exe', '/d', '/c', 'mklink /J alias ' + parents[role].name],
                           cwd=root, check=True, capture_output=True, timeout=30)
            alias = root / 'alias'
            try:
                selected[role] = alias / selected[role].relative_to(parents[role])
                assert identity(k, selected[role]) == identity(k, (saves, game, source)[role])
                for activate in (False, True):
                    no_prepare_mutation(prepare(*selected, activate=activate), 1, parents)
                if role < 2:
                    no_prepare_mutation(prepare(*selected[:2], None), 1, parents)
                r = run(prepare(saves, game, source))
                assert r['status'] == '7', r
                assert (saves / RECEIPT).read_bytes() == oracle_v3(k, saves, game, PROBES, source=source)
                before = snapshot(parents)
                observed = review(exe, *selected, schema3=True)
                assert observed['status'] == '3' and before == snapshot(parents), observed
                stats['junction recovery held'] += 1
                unavailable(*selected, True, parents)
                (saves / LEAVES[0]).rename(saves / LEAVES[1])
                unavailable(*selected, False, parents)
            finally:
                os.rmdir(alias)

    # Raw dot component must not be normalized before inspecting the chain.
    with case() as (_, parents, saves, game, source):
        ambiguous = str(parents[0]) + '\\.\\' + saves.name
        no_prepare_mutation(prepare(ambiguous, game, source), 0, parents)

    # Existing DELETE access on any role prevents entering the transaction.
    with case() as (_, parents, saves, game, source):
        for parent in parents:
            with locked(parent):
                no_prepare_mutation(prepare(saves, game, source), 1, parents)
        assert run(prepare(saves, game, source))['status'] == '7'
        for parent in parents:
            before = snapshot(parents)
            with locked(parent):
                r = review(exe, saves, game, source, schema3=True)
                assert r['status'] == '3', r
            assert before == snapshot(parents)
            stats['preexisting ancestor DELETE held recovery'] += 1

        # A displayed offer is NOT a lease. A freshly competing DELETE
        # access must make confirmation stale, without attempting a move.
        for archive in (True, False):
            if not archive:
                (saves / LEAVES[0]).rename(saves / LEAVES[1])
            for parent in parents:
                before = snapshot(parents)
                with child_process(move(saves, game, source, archive)) as child:
                    offer = fields(child.stdout.readline())
                    assert offer['offer'] == '1' and offer['pending'] == '3/3', offer
                    with locked(parent):
                        r = finish(child, 'original' if archive else 'return')
                assert r['confirmation'] == '2' and r['attempted'] == r['renamed'] == '0', r
                assert before == snapshot(parents)
                stats['new ancestor DELETE makes offer stale'] += 1

        # Fresh return and archive can proceed; at a native checkpoint
        # all three parent objects must still deny DELETE, but allow readers.
        for archive, point in ((False, 8), (True, 11)):
            before = snapshot(parents)
            for parent in parents:
                with locked(parent):
                    pass
            with child_process(move(saves, game, source, archive, point)) as child:
                offer = fields(child.stdout.readline())
                assert offer['offer'] == '1' and offer['pending'] == '3/3', offer
                child.stdin.write(('original' if archive else 'return') + '\n')
                child.stdin.flush()
                assert child.stdout.readline().strip() == f'checkpoint={point}'
                share_checks(parents)
                r = finish(child, 'c')
            assert r['confirmation'] == '3' and r['attempted'] == r['renamed'] == '1', r
            previous = saves / (RECEIPT if archive else LEAVES[1])
            target = saves / ('DMSR0000.RCV' if archive else LEAVES[0])
            before[target] = before.pop(previous)
            assert before == snapshot(parents), r
            for parent in parents:
                with locked(parent):
                    pass
            stats['completed held recovery move'] += 1

    # Forward activation: independently verified receipt, unchanged source,
    # preserved original ID and full directory chain at the native handoff.
    with case() as (_, parents, saves, game, source):
        slot, backup, stage = (saves / n for n in LEAVES)
        before = snapshot(parents)
        for parent in parents:
            with locked(parent):
                pass
        cmd = prepare(saves, game, source, activate=True, pause=5)
        with child_process(cmd) as child:
            assert child.stdout.readline().strip() == 'checkpoint=5'
            share_checks(parents)
            stdout, stderr = child.communicate('c\n', timeout=30)
            r = result(subprocess.CompletedProcess(cmd, child.returncode, stdout, stderr))
        assert r['status'] == '11' and r['moves'] == '2/2', r
        receipt = saves / RECEIPT
        assert receipt.read_bytes() == oracle_v3(k, saves, game, PROBES, source=source,
                                                object_leaves=(backup.name, slot.name))
        assert slot.read_bytes() == edited and not stage.exists()
        after = snapshot(parents)
        assert after.pop(backup) == before.pop(slot)
        after.pop(slot)
        after.pop(receipt)
        assert after == before
        for parent in parents:
            with locked(parent):
                pass
        stats['completed held activation'] += 1

    print('Synthetic native V3 transaction ancestry:', dict(stats), 'total:', sum(stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve())
