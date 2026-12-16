#!/usr/bin/env python3
"""Synthetic guarded staging: never activate a file or use private data."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from verify_d1_archive_edits import BASE, Patch, edit
from verify_d1_installation import header, hog, contents
from verify_d1_installation_review import MODES
from verify_d1_integrated_resources import valid_pig
from verify_d1_streaming_positions import fixture


def prepare(exe, source, stage, game, intent, patches):
    vals = (intent.groups, intent.lives, intent.energy, intent.shields,
            intent.primary, intent.secondary, intent.inventory, intent.vulcan,
            *intent.secondary_ammo, intent.cloak, intent.invulnerable, intent.laser)
    triples = [v for p in patches for v in (p.file_offset, p.original_value, p.new_value)]
    cmd = [str(exe), '--prepare-guarded-stage', str(source), str(stage), str(game),
           *map(str, (*vals, *triples))]
    p = subprocess.run(cmd, capture_output=True, text=True)
    assert not p.stderr and len(p.stdout.splitlines()) == 1, p
    r = {k: int(v) for k,v in (piece.split('=') for piece in p.stdout.split())}
    assert p.returncode == (3 if r['prepare'] == 5 else 1), r
    assert r['retained'] <= r['created'], r
    return r


def run(exe):
    raw, _, rdl, _, _, _ = fixture()
    data = bytes(header(raw))
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        game = root / 'game'
        game.mkdir()
        source, stage = root/'source.sg0', root/'new.tmp'
        source.write_bytes(data)
        (game/'DESCENT.PIG').write_bytes(valid_pig())
        (game/'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL', rdl))
        initial = contents(game)
        for groups, noop in MODES:
            intent, expected, patches = edit(data, groups, noop)
            r = prepare(exe, source, stage, game, intent, patches)
            assert r == dict(prepare=5, scope=1, opened=4, missing=1,
                             reused=r['reused'], created=1, retained=1, plan_review=1,
                             staged_review=1, source_pending=3, staged_pending=3), r
            assert r['reused'] > 0 and stage.read_bytes() == expected
            assert source.read_bytes() == data and contents(game) == initial
            stage.unlink()

        intent, expected, patches = edit(data, 31)
        for bad in (patches[:-1], [patches[0], *patches],
                    list(reversed(patches)),
                    [Patch(patches[0].file_offset, patches[0].original_value ^ 1,
                           patches[0].new_value), *patches[1:]]):
            r = prepare(exe, source, stage, game, intent, bad)
            assert r['prepare'] == 1 and r['plan_review'] == 4 and not r['created'], r
            assert not stage.exists()

        r = prepare(exe, source, stage, game/'missing', intent, patches)
        assert r['prepare'] != 5 and not r['created'] and not stage.exists(), r
        bad_src = root/'bad.sg0'
        bad_src.write_bytes(b'DGSS')
        r = prepare(exe, bad_src, stage, game, intent, patches)
        assert r['prepare'] != 5 and not r['created'] and not stage.exists(), r
        assert bad_src.read_bytes() == b'DGSS'

        stage.write_bytes(b'untouchable')
        r = prepare(exe, source, stage, game, intent, patches)
        assert r['prepare'] == 2 and not r['created'] and stage.read_bytes() == b'untouchable', r
        stage.unlink()
        os.link(source, stage)
        r = prepare(exe, source, stage, game, intent, patches)
        assert r['prepare'] != 5 and not r['created'] and stage.read_bytes() == data, r
        stage.unlink()
        active = root/'active.sg1'
        r = prepare(exe, source, active, game, intent, patches)
        assert r['prepare'] == 0 and not active.exists(), r
        if os.name == 'nt':
            r = prepare(exe, source, str(source)+':new.tmp', game, intent, patches)
            assert r['prepare'] == 0 and not r['created'], r

        # The requested byte 255 is faithfully staged, but fails the
        # resource-aware semantic review. It remains quarantined.
        intent.laser = 255
        bad = bytearray(expected)
        bad[BASE+42] = 255
        plan = [Patch(i,a,b) for i,(a,b) in enumerate(zip(data,bad)) if a != b]
        r = prepare(exe, source, stage, game, intent, plan)
        assert r['prepare'] == 3 and r['scope'] == 1 and r['created'] == r['retained'] == 1
        assert r['plan_review'] == 1 and r['staged_review'] == 6 and stage.read_bytes() == bad, r
        assert source.read_bytes() == data and contents(game) == initial
    print('Guarded stage: 8 incomplete stages, 4 invalid plans, 2 source/context holds, '
          'existing destination and alias held, active-slot name refused, 1 quarantined semantic hold')
    if os.name == 'nt':
        print('Win32 alternate-data-stream name refused')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    args = parser.parse_args()
    run(args.exe.resolve())
