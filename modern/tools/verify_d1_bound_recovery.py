#!/usr/bin/env python3
"""Independent Win32 receipt assembly and read-only DGSS binding tests."""
import argparse
from collections import Counter
import ctypes
from ctypes import wintypes as w
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import zlib

from verify_d1_archive_edits import BASE, edit
from verify_d1_installation import contents, header, hog
from verify_d1_integrated_resources import valid_pig
from verify_d1_installation_review import MODES, intent_values
from verify_d1_streaming_positions import fixture

LEAVES = ('slot.sg0', 'slot.bak', 'slot.tmp')
RECEIPT = 'DMSRCV.BIN'


class FileInfo(ctypes.Structure):
    _fields_ = [('attributes', w.DWORD), ('creation', w.FILETIME),
                ('access', w.FILETIME), ('write', w.FILETIME),
                ('volume', w.DWORD), ('size_high', w.DWORD),
                ('size_low', w.DWORD), ('links', w.DWORD),
                ('index_high', w.DWORD), ('index_low', w.DWORD)]


def api():
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.CreateFileW.argtypes = (w.LPCWSTR, w.DWORD, w.DWORD, w.LPVOID,
                              w.DWORD, w.DWORD, w.HANDLE)
    k.CreateFileW.restype = w.HANDLE
    k.GetFileInformationByHandle.argtypes = (w.HANDLE, ctypes.POINTER(FileInfo))
    k.GetFileInformationByHandle.restype = w.BOOL
    k.CloseHandle.argtypes = (w.HANDLE,)
    k.CloseHandle.restype = w.BOOL
    return k


def open_handle(k, path, access=0x80, share=7):
    h = k.CreateFileW(str(path), access, share, None, 3, 0x02000000, None)
    if h == ctypes.c_void_p(-1).value:
        raise ctypes.WinError(ctypes.get_last_error())
    return h


def file_info(k, path):
    h = open_handle(k, path)
    try:
        info = FileInfo()
        if not k.GetFileInformationByHandle(h, ctypes.byref(info)):
            raise ctypes.WinError(ctypes.get_last_error())
        return info
    finally:
        assert k.CloseHandle(h)


def identity(k, path):
    info = file_info(k, path)
    return struct.pack('<III', info.volume, info.index_high, info.index_low)


def replace_file(path):
    # Keep original object alive so an identical copy has a distinct ID.
    old = path.with_name(path.name + '.old')
    path.rename(old)
    shutil.copy2(old, path)


def metadata(k, path):
    info = file_info(k, path)
    # Exactly the native scope metadata, excluding last access.
    return (info.volume, info.index_high, info.index_low,
            info.size_high, info.size_low,
            info.creation.dwHighDateTime, info.creation.dwLowDateTime,
            info.write.dwHighDateTime, info.write.dwLowDateTime,
            info.links, info.attributes)


def rewrite(k, path, *, marker=None, revert=False):
    before = metadata(k, path)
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
    assert metadata(k, path) == before, path
    assert path.read_bytes() == (data if revert else
           data[:offset] + changed + data[offset+1:]), path


def receipt_bytes(k, directory, operation, wrong_directory=None,
                  object_leaves=(LEAVES[0], LEAVES[2])):
    wire = b'DMSR' + bytes((1, operation, 0, 0))
    wire += b''.join(n.encode('ascii').ljust(64, b'\0') for n in LEAVES)
    wire += identity(k, wrong_directory or directory)
    for name in object_leaves:
        p = directory / name
        data = p.read_bytes()
        wire += identity(k, p) + struct.pack('<II', len(data) >> 32, len(data) & 0xffffffff)
        wire += hashlib.sha256(data).digest()
    assert len(wire) == 316
    return wire + struct.pack('<I', zlib.crc32(wire))


def bound(exe, saves, game, intent=None, restore_source=None):
    assert intent is None or restore_source is None
    mode = ('--bound-restore-recovery' if restore_source is not None else
            '--bound-save-recovery' if intent is not None else '--bound-recovery')
    args = [str(exe), mode, str(saves), str(game)]
    if intent is not None:
        args.extend(map(str, intent_values(intent)))
    if restore_source is not None:
        args.append(str(restore_source))
    p = subprocess.run(args, text=True, capture_output=True)
    assert not p.stderr and len(p.stdout.splitlines()) == 1, (p.stdout, p.stderr)
    result = dict(item.split('=', 1) for item in p.stdout.split())
    assert p.returncode == (3 if result['status'] == '6' else 1), result
    assert result['edit'].split('/')[0] == ('0' if intent is None else '1'), result
    if intent is None:
        assert result['edit'] == '0/0/0', result
    assert result['restore'].split('/')[0] == ('0' if restore_source is None else '1'), result
    if restore_source is None:
        assert result['restore'] == '0/0/0/0', result
    if result['status'] == '6':
        assert result['discovery'] == '5' and result['scope'] == '1', result
        assert result['evidence'] == '1' and result['pair'] == '1', result
        assert result['pending'] == '3/3' and result['candidates'] == '1/1', result
        if intent is not None:
            assert result['edit'] == '1/1/0', result
        if restore_source is not None:
            assert result['restore'] == '1/1/0/1', result
    return result


def synthetic(exe):
    k = api()
    raw, _, rdl, _, _, _ = fixture()
    data = bytes(header(raw))
    _, edited, _ = edit(data, 0)
    assert edited != data
    archive = hog('LEVEL01.RDL', rdl) + hog('LEVEL02.RDL', rdl)[3:]
    stats, edit_stats, restore_stats = Counter(), Counter(), Counter()
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        game = root / 'game'
        game.mkdir()
        history = root / 'history'
        history.mkdir()
        pig = game / 'DESCENT.PIG'
        base = game / 'DESCENT.HOG'
        pig.write_bytes(valid_pig())
        base.write_bytes(archive)

        def trial(status, operation=1, state=0, left=data, right=data,
                  modify=None, expected=None, wrong_directory=False, directory=game,
                  blocked=False, intent=None, baseline=False, restore=False,
                  source_data=None, select_source=None, source_same_dir=False,
                  source_blocked=False, source_link=False, restore_baseline=False):
            with tempfile.TemporaryDirectory(dir=root) as tmp:
                saves = Path(tmp)
                slot, backup, stage = (saves / name for name in LEAVES)
                receipt = saves / RECEIPT
                slot.write_bytes(left)
                stage.write_bytes(right)
                receipt.write_bytes(receipt_bytes(k, saves, operation,
                                                  game if wrong_directory else None))
                if state >= 1:
                    slot.rename(backup)
                if state == 2:
                    stage.rename(slot)
                if modify:
                    modify(slot, backup, stage, receipt)
                chosen = None
                if restore:
                    historical = (saves if source_same_dir else history) / 'selected.bak'
                    if historical.exists():
                        historical.unlink()
                    linked = history / 'source-link.bak'
                    if linked.exists():
                        linked.unlink()
                    if source_data is not None:
                        historical.write_bytes(source_data)
                    if source_link:
                        os.link(historical, linked)
                    chosen = (select_source(slot, backup, stage, receipt, historical)
                              if select_source else historical)
                before = contents(saves), contents(game), contents(history)
                h = (open_handle(k, stage if blocked else chosen, 0x80000000, 0)
                     if blocked or source_blocked else None)
                try:
                    r = bound(exe, saves, directory, intent, chosen)
                    if baseline:
                        # The same receipt and files pass identity and ordinary
                        # pair review; only the independent edit contract holds.
                        prior = bound(exe, saves, directory)
                        assert prior['status'] == '6', (prior, r)
                        for key in ('opened', 'missing', 'pair', 'scope', 'evidence',
                                    'candidates', 'pending', 'operation', 'state'):
                            assert r[key] == prior[key], (key, prior, r)
                        assert int(r['reused']) == int(prior['reused']) + (
                            2 if r['edit'].split('/')[1] == '1' else 0), (prior, r)
                    if restore_baseline:
                        prior = bound(exe, saves, directory)
                        assert prior['status'] == '6', prior
                        for key in ('missing', 'pair', 'scope', 'evidence',
                                    'candidates', 'pending', 'operation', 'state'):
                            assert r[key] == prior[key], (key, prior, r)
                        assert int(r['opened']) == int(prior['opened']) + 1, (prior, r)
                        assert int(r['reused']) == int(prior['reused']) + 3, (prior, r)
                finally:
                    if h is not None:
                        assert k.CloseHandle(h)
                assert before == (contents(saves), contents(game), contents(history)), r
                assert r['status'] == str(status), r
                if status == 6:
                    o, s = ((0, 2), (1, 2), (1, 0))[state]
                    assert r['state'] == str(state + 2), r
                    assert r['operation'] == str(operation), r
                    assert r['original_index'] == str(o) and r['staged_index'] == str(s), r
                if expected:
                    for key, value in expected.items():
                        assert r[key] == str(value), r
                bucket = restore_stats if restore else edit_stats if intent is not None else stats
                bucket['incomplete' if status == 6 else 'held'] += 1
                return r

        for op in (1, 2):
            for state in range(3):
                trial(6, operation=op, state=state, right=edited,
                      expected={'opened': 5, 'missing': 2, 'context': 1})
        trial(6)  # same bytes, different physical objects
        # Hold changed bytes with unchanged identity/length.
        def mutate(slot, backup, stage, receipt):
            with stage.open('r+b') as f:
                f.write(b'X')
        trial(2, modify=mutate, expected={'state': 1, 'pair': 0, 'evidence': 0})

        def substitute(slot, backup, stage, receipt):
            stage.rename(stage.with_suffix('.old'))
            stage.write_bytes(data)
        trial(2, modify=substitute, expected={'state': 6, 'pair': 0})
        trial(2, state=1, modify=lambda s, b, t, r: s.write_bytes(b'foreign'),
              expected={'state': 5, 'pair': 0})
        trial(1, modify=lambda s, b, t, r: r.unlink(), expected={'discovery': 1})
        for size in (0, 1, 319, 321):
            trial(1, modify=lambda s, b, t, r: r.write_bytes(b'X' * size),
                  expected={'discovery': 3, 'pair': 0, 'opened': 1})
        trial(1, modify=lambda s, b, t, r: r.write_bytes(r.read_bytes()[:-1] + bytes(
            (r.read_bytes()[-1] ^ 1,))), expected={'discovery': 3, 'pair': 0})
        trial(1, wrong_directory=True, expected={'discovery': 4, 'pair': 0})
        for bad in (b'', b'DGSS', data[:-1], data + b'\0', bytes(header(raw, 1, between=1))):
            trial(5, right=bad, expected={'pair': 3, 'evidence': 1})
            trial(5, left=bad, operation=2, expected={'pair': 3, 'evidence': 1})
        # Hashes spanning the block boundary, independently generated.
        # These files aren't DGSS; successful evidence must not override that.
        for size in (1, 4095, 4096, 4097, 10000):
            trial(5, right=bytes(i % 251 for i in range(size)),
                  expected={'pair': 3, 'evidence': 1})
        other = bytes(header(raw, 2))
        trial(5, right=other, expected={'pair': 4, 'evidence': 1, 'context': 2})
        trial(6, operation=2, right=other, expected={'context': 2})
        good_pig = pig.read_bytes()
        pig.unlink()
        trial(5, expected={'pair': 3, 'evidence': 1})
        pig.write_bytes(b'bad')
        trial(5, expected={'pair': 3, 'evidence': 1})
        pig.write_bytes(good_pig)
        trial(3, blocked=True, expected={'pair': 0, 'evidence': 0})
        trial(3, modify=lambda s, b, t, r: os.link(t, t.with_suffix('.lnk')),
              expected={'pair': 0, 'evidence': 0})
        trial(3, directory=root / 'missing', expected={'pair': 0, 'evidence': 0})
        # Independent intent is supplied before generating a matching receipt.
        # All existing edit groups, including a no-op, across all three states.
        for groups, noop in MODES:
            intended, modified, _ = edit(data, groups, noop)
            for state in range(3):
                trial(6, state=state, right=modified, intent=intended, baseline=True,
                      expected={'edit': '1/1/0', 'opened': 5, 'missing': 2})

        intended, modified, _ = edit(data, 0)
        # Valid DGSS and correct recorded hash, but different requested lives.
        for state in range(3):
            trial(7, state=state, right=data, intent=intended, baseline=True,
                  expected={'edit': '1/1/6'})
        # Receipt records the real modified bytes, including unwanted changes.
        # Thumbnail bytes are structurally opaque; integrated validation passes.
        extra = bytearray(modified)
        extra[100] ^= 1
        trial(7, right=bytes(extra), intent=intended, baseline=True,
              expected={'edit': '1/1/6'})
        # Unrequested but valid shield/energy changes and a different lives byte.
        _, stats_edit, _ = edit(data, 1)
        trial(7, right=stats_edit, intent=intended, baseline=True,
              expected={'edit': '1/1/6'})
        different = bytearray(modified)
        different[BASE + 40] ^= 2
        trial(7, right=bytes(different), intent=intended, baseline=True,
              expected={'edit': '1/1/6'})
        intended.lives = 256
        trial(7, right=modified, intent=intended, baseline=True,
              expected={'edit': '1/1/4'})
        intended.lives = modified[BASE + 40]
        intended.groups = 2  # illegal group dependency
        trial(7, right=modified, intent=intended, baseline=True,
              expected={'edit': '1/1/4'})
        intended.groups = 0
        for state in range(3):
            trial(7, operation=2, state=state, right=modified, intent=intended,
                  baseline=True, expected={'edit': '1/0/1'})
        # Earlier holds must never be superseded by a plausible supplied intent.
        trial(2, right=modified, intent=intended, modify=mutate,
              expected={'edit': '1/0/0', 'evidence': 0})
        trial(3, right=modified, intent=intended, blocked=True,
              expected={'edit': '1/0/0', 'evidence': 0})
        trial(5, right=modified[:-1], intent=intended,
              expected={'edit': '1/0/0', 'pair': 3})
        trial(5, right=other, intent=intended, expected={'edit': '1/0/0', 'pair': 4})
        pig.unlink()
        trial(5, right=modified, intent=intended, expected={'edit': '1/0/0', 'pair': 3})
        pig.write_bytes(good_pig)

        # Unknown/missing intent is not a zero-filled intent or a fallback.
        for args in ([], ['0'] * 15, ['0'] * 15 + ['not-a-number']):
            p = subprocess.run([str(exe), '--bound-save-recovery', str(root),
                                str(game), *args], capture_output=True)
            assert p.returncode == 2 and not p.stdout and not p.stderr, p
            edit_stats['CLI argument rejects'] += 1

        # Independently chosen historical source is physically distinct
        # from the pre-transaction slot, its rotation backup and the Stage.
        for state in range(3):
            trial(6, operation=2, state=state, right=edited, restore=True,
                  source_data=edited, restore_baseline=True,
                  expected={'opened': 6, 'missing': 2, 'context': 1})
            trial(6, operation=2, state=state, right=other, restore=True,
                  source_data=other, restore_baseline=True,
                  expected={'opened': 6, 'missing': 3, 'context': 2})
        trial(6, operation=2, restore=True, source_data=data, source_same_dir=True,
              restore_baseline=True)  # all three distinct objects, equal bytes

        # Stage is a valid, receipt-matching save, yet not the selected copy.
        for state in range(3):
            trial(8, operation=2, state=state, right=edited, restore=True,
                  source_data=data, restore_baseline=True, expected={'restore': '1/1/6/1'})
        altered = bytearray(edited)
        altered[100] ^= 1
        for wrong in (bytes(altered), edited[:-1], edited + b'\0', b'', other):
            trial(8, operation=2, right=edited, restore=True, source_data=wrong,
                  restore_baseline=True, expected={'restore': '1/1/6/1'})

        # The very object being validated may not stand in for historical selection.
        for selector in (lambda s, b, t, r, h: s,
                         lambda s, b, t, r, h: t,
                         lambda s, b, t, r, h: r):
            trial(8, operation=2, restore=True, select_source=selector,
                  expected={'restore': '1/0/1/0', 'opened': 5, 'evidence': 1})
        trial(8, operation=2, state=2, restore=True,
              select_source=lambda s,b,t,r,h: b, expected={'restore': '1/0/1/0'})
        trial(3, operation=2, restore=True,
              select_source=lambda s,b,t,r,h: t.with_name(t.name.upper()),
              expected={'restore': '1/0/3/0', 'scope': 4, 'evidence': 0})
        trial(3, operation=2, restore=True, source_data=data, source_link=True,
              expected={'restore': '1/0/3/0', 'evidence': 0})
        trial(8, operation=2, restore=True,
              expected={'restore': '1/0/3/0', 'opened': 5, 'missing': 3})
        trial(3, operation=2, restore=True, source_data=data, source_blocked=True,
              expected={'restore': '1/0/3/0', 'evidence': 0})
        trial(3, operation=2, restore=True,
              select_source=lambda s,b,t,r,h: h.parent / 'absent' / 'source.bak',
              expected={'restore': '1/0/0/0', 'evidence': 0})
        trial(3, operation=2, restore=True, source_data=data,
              select_source=lambda s,b,t,r,h: h.parent,
              expected={'restore': '1/0/3/0', 'evidence': 0})

        def junction_source(slot, backup, stage, receipt, historical):
            # A real, disposable directory reparse leaf; no symlink
            # privilege needed for a junction on the Windows test volume.
            alias = slot.parent / 'history-junction'
            p = subprocess.run(['cmd.exe', '/D', '/C', 'mklink', '/J',
                                str(alias), str(historical.parent)],
                               capture_output=True, text=True)
            assert p.returncode == 0, (p.stdout, p.stderr)
            return alias / historical.name

        trial(3, operation=2, restore=True, source_data=data,
              select_source=junction_source,
              expected={'restore': '1/0/0/0', 'evidence': 0})
        trial(8, operation=1, restore=True, source_data=data,
              expected={'restore': '1/0/1/0', 'opened': 5})
        trial(2, operation=2, right=edited, restore=True, source_data=edited,
              modify=mutate, expected={'restore': '1/0/0/0', 'evidence': 0})
        trial(5, operation=2, right=edited[:-1], restore=True, source_data=edited,
              expected={'restore': '1/0/0/0', 'pair': 3})
        pig.unlink()
        trial(5, operation=2, restore=True, source_data=data,
              expected={'restore': '1/0/0/0', 'pair': 3})
        pig.write_bytes(good_pig)
        # Missing selection (and an alternate data stream) are arguments,
        # not a fallback to the pair-only or Save-intent review.
        for path in ('', str(history / 'selected.bak') + ':stream'):
            result = bound(exe, root, game, restore_source=path)
            assert result['status'] == '0' and result['restore'] == '1/0/1/0', result
            assert result['opened'] == '0', result
            restore_stats['argument held'] += 1
        p = subprocess.run([str(exe), '--bound-restore-recovery', str(root), str(game)],
                           capture_output=True)
        assert p.returncode == 2 and not p.stdout and not p.stderr, p
        restore_stats['CLI argument rejects'] += 1

        # Maximum 12 bindings (receipt, three names, two named missions).
        for mission, level in (('FIRST', 'ROOMA.RDL'), ('SECOND', 'ROOMB.RDL')):
            (game / (mission + '.MSN')).write_text(
                f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {mission}.HOG\n',
                encoding='ascii')
            (game / (mission + '.HOG')).write_bytes(hog('OTHER.RDL', rdl))
        base.write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
        trial(6, operation=2, left=bytes(header(raw, 1, b'FIRST')),
              right=bytes(header(raw, 1, b'SECOND')),
              expected={'opened': 9, 'missing': 3, 'context': 2})
        source_data = bytes(header(raw, 1, b'SECOND'))
        trial(6, operation=2, left=bytes(header(raw, 1, b'FIRST')),
              right=source_data, restore=True, source_data=source_data,
              restore_baseline=True, expected={'opened': 10, 'missing': 3, 'context': 2})
    print('Synthetic receipt-bound recovery:', dict(stats), 'total:', sum(stats.values()))
    print('Synthetic receipt-bound Save intent:', dict(edit_stats), 'total:', sum(edit_stats.values()))
    print('Synthetic receipt-bound Restore source:', dict(restore_stats), 'total:', sum(restore_stats.values()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('requires native Windows')
    synthetic(args.exe.resolve())
