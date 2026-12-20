#!/usr/bin/env python3
"""Read-only recovery pair diagnostics on synthetic and optional private DGSS copies."""
import argparse
from collections import Counter
import os
from pathlib import Path
import subprocess
import struct
import tempfile

from verify_d1_archive_edits import BASE, edit
from verify_d1_installation import (archive_groups, check_group, contents, header,
                                    hog, materialize_group, run as single)
from verify_d1_installation_review import file_digest
from verify_d1_integrated_resources import valid_pig
from verify_d1_streaming_positions import fixture


def pair(exe, original, staged, game, operation='save'):
    p = subprocess.run([str(exe), '--guarded-recovery-pair', operation,
                        str(original), str(staged), str(game)],
                       capture_output=True, text=True)
    lines = p.stdout.splitlines()
    assert len(lines) == 4 and not p.stderr, 'invalid pair diagnostic'
    result = dict(item.split('=', 1) for item in ' '.join(lines[:2]).split())
    result.update(line.split('=', 1) for line in lines[2:])
    assert p.returncode == (3 if result['pair'] == '1' else 1)
    assert all(x in ('0', '3') for x in result['pending'].split('/'))
    if result['pair'] == '1':
        assert result['scope'] == '1' and result['pending'] == '3/3'
        assert result['original'] == result['staged'] == '1'
    return result


def compare_candidates(exe, original, staged, game, result):
    """Compare complete component diagnostics against the independent path route."""
    for index, (key, path) in enumerate((('original', original), ('staged', staged))):
        v = single(exe, path, game)
        assert int(result[key]) == v[5], (key, result, v)
        for field, value in (('pending', v[6]), ('resolutions', v[0]),
                             ('checked', v[4]), ('structure', v[7]), ('spatial', v[8])):
            assert int(result[field].split('/')[index]) == value, (field, result, v)
        assert result[key + '_section'] == v[9], (key, result, v)


def synthetic(exe):
    raw, _, rdl, _, _, _ = fixture()
    data = bytes(header(raw))
    other_level = bytes(header(raw, 2))
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        game = root / 'game'
        game.mkdir()
        original, staged = root / 'old.sg0', root / 'new.tmp'
        pig, base, loose = (game / n for n in ('DESCENT.PIG', 'DESCENT.HOG', 'LEVEL01.RDL'))
        archive = hog('LEVEL01.RDL', rdl) + hog('LEVEL02.RDL', rdl)[3:]
        good_pig = valid_pig()
        original.write_bytes(data)
        staged.write_bytes(data)
        pig.write_bytes(good_pig)
        base.write_bytes(archive)
        stats = Counter()

        def trial(status, scope='1', operation='save', expected=None,
                  context=None, counts=None, left=original, right=staged,
                  directory=game, compare=True):
            before = contents(root), contents(game)
            r = pair(exe, left, right, directory, operation)
            assert (r['pair'], r['scope']) == (status, scope), r
            if expected is not None:
                assert (r['original'], r['staged']) == expected, r
            if context is not None:
                assert r['context'] == context, r
            if counts is not None:
                assert (int(r['opened']), int(r['missing'])) == counts, r
            if scope == '1' and compare:
                compare_candidates(exe, left, right, directory, r)
                stats['single-candidate comparisons'] += 2
            assert before == (contents(root), contents(game))
            stats['pair observations'] += 1
            stats['incomplete' if status == '1' else 'held'] += 1
            return r

        # Different physical files, equal bytes. Reuse same HOG/PIG;
        # the absent loose level is also cached for the second candidate.
        trial('1', expected=('1', '1'), context='1', counts=(4, 1))
        trial('1', operation='restore', context='1', counts=(4, 1))
        _, edited, _ = edit(data, 0)
        assert edited != data
        staged.write_bytes(edited)
        trial('1', expected=('1', '1'), context='1')
        # A different valid level is not a Save result, but can be a
        # Restore candidate. No retrospective byte-intent claim for either.
        staged.write_bytes(other_level)
        trial('4', expected=('1', '1'), context='2', counts=(4, 2))
        trial('1', operation='restore', expected=('1', '1'), context='2', counts=(4, 2))

        for bad in (b'DGSS', data[:-1], data + b'\0', bytes(header(raw, 1, between=1))):
            staged.write_bytes(bad)
            trial('3', expected=('1', '2'))
            original.write_bytes(bad)
            staged.write_bytes(data)
            trial('3', expected=('2', '1'), operation='restore')
            original.write_bytes(data)
        bad_laser = bytearray(data)
        bad_laser[BASE + 42] = 255
        staged.write_bytes(bad_laser)
        result = trial('3', expected=('1', '2'), context='1')
        assert result['staged_section'] == 'player weapon physical row'
        staged.write_bytes(data)
        # Both original and independently supplied Restore candidate
        # must pass the same profile check; no pair authorization.
        for offset, value, section in ((-24, 1, 'nonzero session ID'),
                                        (-16, 0x00bada55, 'active robot painting'),
                                        (-4, 0x80000000, 'active Lunacy'),
                                        (-8, 0x00bada55, 'active Ghosty mode'),
                                        (-20, 0x00bada55, 'active rapid fire')):
            bad = bytearray(data)
            struct.pack_into('<I', bad, len(bad)+offset, value)
            staged.write_bytes(bad)
            r = trial('3', operation='restore', expected=('1', '2'))
            assert r['staged_section'] == section and r['pending'] == '3/3', r
            original.write_bytes(bad)
            staged.write_bytes(data)
            r = trial('3', operation='restore', expected=('2', '1'))
            assert r['original_section'] == section and r['pending'] == '3/3', r
            original.write_bytes(data)
            stats['footer pair holds'] += 2

        # Neither plausible headers nor a historical successful candidate
        # override missing or malformed resources on a new observation.
        for filename, good in ((pig, good_pig), (base, archive)):
            filename.unlink()
            trial('3', expected=('2', '2'))
            filename.write_bytes(b'bad')
            trial('3', expected=('2', '2'))
            filename.write_bytes(good)
        loose.write_bytes(b'bad')
        trial('3', expected=('2', '2'))
        loose.write_bytes(rdl)
        trial('1', counts=(4, 0))
        loose.unlink()
        trial('3', expected=('2', '2'), directory=root / 'missing')

        trial('0', '2', right=original, counts=(0, 0), compare=False)
        staged.unlink()
        trial('0', '3', counts=(1, 1), compare=False)
        os.link(original, staged)
        trial('0', '4', counts=(2, 0), compare=False)
        staged.unlink()
        staged.write_bytes(data)
        # A different path spelling is not proof of distinctness.
        trial('0', '4', right=str(root) + os.sep + '.' + os.sep + original.name,
              counts=(2, 0), compare=False)
        # Restore may require two independent named missions. Each
        # descriptor and alternate HOG is different; both resolve via
        # the shared base HOG after a cached loose-file miss. All ten
        # entries (eight streams and two misses) are needed at once.
        original.write_bytes(header(raw, 1, b'FIRST'))
        staged.write_bytes(header(raw, 1, b'SECOND'))
        for mission, level, alternate in (('FIRST', 'ROOMA.RDL', 'FIRST.HOG'),
                                          ('SECOND', 'ROOMB.RDL', 'SECOND.HOG')):
            (game / (mission + '.MSN')).write_text(
                f'name = Fixture\ntype = normal\nnum_levels = 1\n{level}\nhog = {alternate}\n',
                encoding='ascii')
            (game / alternate).write_bytes(hog('OTHER.RDL', rdl))
        base.write_bytes(hog('ROOMA.RDL', rdl) + hog('ROOMB.RDL', rdl)[3:])
        trial('4', expected=('1', '1'), context='2', counts=(8, 2))
        trial('1', operation='restore', expected=('1', '1'), context='2', counts=(8, 2))

        p = subprocess.run([str(exe), '--guarded-recovery-pair', 'unknown',
                            str(original), str(staged), str(game)], capture_output=True)
        assert p.returncode == 2 and not p.stdout and not p.stderr
        stats['unknown operation rejected'] += 1
        print('Synthetic recovery pair:', dict(stats))


def reference(exe, archive):
    """Reuse the established directory/save grouping; publish only aggregates."""
    digest_before = file_digest(archive)
    groups, saves = archive_groups(archive)
    stats = Counter()
    accepted = set()
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        original, staged = root / 'old.sg0', root / 'new.tmp'
        for group in groups.values():
            if 'descent.pig' not in group:
                continue
            stats['directories'] += 1
            with tempfile.TemporaryDirectory(dir=root) as folder:
                game = Path(folder)
                materialize_group(game, group)
                first = None
                different_context_checked = False
                for digest, data in saves.items():
                    original.write_bytes(data)
                    staged.write_bytes(data)
                    # An honest negative result is part of the matrix.
                    r = pair(exe, original, staged, game)
                    compare_candidates(exe, original, staged, game, r)
                    assert original.read_bytes() == staged.read_bytes() == data
                    stats['original/no-op pairs'] += 1
                    if r['pair'] != '1':
                        assert r['original'] != '1'
                        assert r['pair'] == '3', r
                        stats['resource or candidate holds'] += 1
                    else:
                        accepted.add(digest)
                        stats['incomplete original/no-op pairs'] += 1
                        # Check one real pair with a different mission or
                        # level per selected directory when available.
                        key = (data[5032:5041].split(b'\0', 1)[0].lower(), data[5041:5045])
                        if first is None:
                            first = key, data
                        elif not different_context_checked and first[0] != key:
                            original.write_bytes(first[1])
                            for operation, expected in (('save', '4'), ('restore', '1')):
                                different = pair(exe, original, staged, game, operation)
                                compare_candidates(exe, original, staged, game, different)
                                assert different['pair'] == expected and different['context'] == '2', different
                                stats['actual different-context ' + operation + ' pairs'] += 1
                                assert original.read_bytes() == first[1] and staged.read_bytes() == data
                            different_context_checked = True
                            original.write_bytes(data)
                        _, modified, _ = edit(data, 0)
                        staged.write_bytes(modified)
                        r = pair(exe, original, staged, game)
                        compare_candidates(exe, original, staged, game, r)
                        assert r['pair'] == '1', r
                        stats['incomplete original/lives-edit pairs'] += 1
                        assert staged.read_bytes() == modified
                        staged.write_bytes(data[:-1])
                        r = pair(exe, original, staged, game, 'restore')
                        compare_candidates(exe, original, staged, game, r)
                        assert r['pair'] == '3' and r['original'] == '1' and r['staged'] == '2', r
                        stats['truncated stage held'] += 1
                        assert staged.read_bytes() == data[:-1]
                    assert original.read_bytes() == data
                check_group(game, group)
    assert file_digest(archive) == digest_before
    stats['unique exact-layout saves'] = len(saves)
    stats['unique saves with incomplete pairs'] = len(accepted)
    print('Private recovery pair aggregate (not provenance):', dict(stats))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('--archive', type=Path)
    args = parser.parse_args()
    synthetic(args.exe.resolve())
    if args.archive:
        reference(args.exe.resolve(), args.archive)
