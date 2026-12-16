#!/usr/bin/env python3
"""Compare five explicitly ordered private original-game return saves.

Report aggregate observations only; never copy private bytes to the repo,
never modify a return save or activate a slot. No game executable is run.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import subprocess
import tempfile
from zipfile import ZipFile

from inspect_d1_layout import Cursor, FIXED_END
from prepare_d1_load_tests import (BASE, SLOT_NAMES, U, archive_inputs, digest,
                                  eligible, expected_ui, file_digest, player,
                                  require, resources_for, variants)


def player_comparison(before, after):
    require(eligible(before) and eligible(after), 'unsupported in-level save')
    a, b = player(before), player(after)
    elapsed = b.pop('game_time') - a.pop('game_time')
    mismatches = [k for k in a if a[k] != b[k]]
    score = tuple(struct.unpack_from('<i', s, BASE+72)[0] for s in (before, after))
    return mismatches, score[0] == score[1], elapsed


def counts(data):
    c = Cursor(data, FIXED_END)
    return [c.counted(mx, width)[0] for mx, width in
            ((350, 264), (175, 24), (50, 16), (100, 54))]


def parse_kv(line):
    return dict(piece.split('=', 1) for piece in line.split())


def inspect(exe, path, game, resources, loose):
    p = subprocess.run([str(exe), '--validate-installation', str(path), str(game)],
                       capture_output=True, text=True)
    require(not p.stderr and len(p.stdout.splitlines()) == 1, 'invalid installation diagnostic')
    line = p.stdout.strip().split(' section=', 1)
    require(len(line) == 2, 'missing diagnostic section')
    r = parse_kv(line[0])
    require(p.returncode == (3 if r['candidate'] == '1' else 1), 'candidate exit disagreement')
    require(r['pending'] == '3', 'unexpected authorization')
    if r['structure'] != '0' or r['checked'] != '1':
        return r, {}
    route = ([str(game/loose)] if loose in resources else
             [str(game/'DESCENT.HOG'), loose])
    args = [str(path), str(game/'DESCENT.PIG'), *route]
    p = subprocess.run([str(exe), '--locate-integrated-positions', *args],
                       capture_output=True, text=True)
    lines = p.stdout.splitlines()
    require(not p.stderr and p.returncode == 0 and len(lines) == 3
            and lines[0].startswith('0: end of file'), 'invalid location diagnostic')
    pos = {**parse_kv(lines[1]), **parse_kv(lines[2])}
    p = subprocess.run([str(exe), '--assess-positions', *args],
                       capture_output=True, text=True)
    lines = p.stdout.splitlines()
    require(not p.stderr and len(lines) == 4
            and lines[0].startswith('0: end of file'), 'invalid position policy diagnostic')
    require({**parse_kv(lines[1]), **parse_kv(lines[2])} == pos,
            'integrated and position policy observations differ')
    decision = parse_kv(lines[3])['position_decision']
    require(decision == r['spatial'] and p.returncode == (0 if decision == '1' else 3),
            'position policy disagreement')
    return r, pos


def run(exe, kit, archive, returns):
    require(len(set(p.resolve() for p in returns)) == 5, 'five distinct returned paths required')
    inputs = [kit, archive, *returns]
    initial = [file_digest(p) for p in inputs]
    stats = Counter()
    times = []
    with ZipFile(kit) as z:
        require(z.testzip() is None, 'kit CRC failure')
        m = json.loads(z.read('MANIFEST.json'))
        rows = m['cases']
        require(m['protocol'] == 1 and len(rows) == 5, 'wrong kit protocol')
        require([r['case'] for r in rows] == list(SLOT_NAMES), 'wrong case ordering')
        originals = []
        for i, row in enumerate(rows):
            require(row['slot'] == i+1 and row['file'] == f'DMTEST.SG{i}', 'wrong slot mapping')
            data = z.read(row['file'])
            require(digest(data) == row['sha256'] and player(data) == row['raw']
                    and expected_ui(player(data)) == row['expected_ui'], 'kit manifest mismatch')
            originals.append(data)
        require(digest(originals[0]) == m['source_sha256'], 'wrong control')
        files, saves, executable = archive_inputs(archive)
        resources, loose = resources_for(originals[0], files)
        require(executable == m['executable_sha256'] and originals[0] in saves
                and {k:digest(v) for k,v in resources.items()} == m['resources_sha256']
                and (None if loose in resources else loose) == m['loose_level_required_absent'],
                'reference archive does not match the kit')
        with tempfile.TemporaryDirectory() as temp:
            game = Path(temp)
            for name, data in resources.items():
                (game/name).write_bytes(data)
            for original, ret in zip(originals, returns):
                after = ret.read_bytes()
                mismatches, score_equal, elapsed = player_comparison(original, after)
                times.append(elapsed/U)
                stats['returns'] += 1
                stats['matching player records (compared fields)'] += not mismatches
                stats['unchanged scores'] += score_equal
                stats['advancing game time'] += elapsed > 0
                r, pos = inspect(exe, ret, game, resources, loose)
                stats['structure and resources pass'] += r['structure'] == '0' and r['checked'] == '1'
                stats['incomplete candidates'] += r['candidate'] == '1'
                stats['spatial holds'] += r['candidate'] == '3'
                if pos:
                    for k in ('object_alternative', 'object_unmatched', 'ai_alternative', 'ai_unmatched', 'ai_portal_witness'):
                        stats[k] += int(pos[k])
                    delta = [b-a for a,b in zip(counts(original), counts(after))]
                    stats['one fewer active door record; length minus 16'] += (
                        delta == [0,0,-1,0] and len(after) == len(original)-16)
            require(all((game/k).read_bytes() == v for k,v in resources.items()),
                    'resource copy changed')
    require([file_digest(p) for p in inputs] == initial, 'private input changed')
    print('Aggregate round-trip observations:', json.dumps(stats, sort_keys=True))
    print('Game time advanced range, seconds (rounded):', round(min(times),2), round(max(times),2))
    print('All private inputs unchanged. No game execution or reload inferred by this tool.')


def self_test():
    from verify_d1_installation import header
    from verify_d1_streaming_positions import fixture
    raw, *_ = fixture()
    raw = bytearray(header(raw))
    raw[BASE+40], raw[BASE+42] = 3, 0
    struct.pack_into('<I', raw, BASE+28, 0)
    struct.pack_into('<i', raw, BASE-4, 1*U)
    for name, _, before, _ in variants(bytes(raw)):
        after = bytearray(before)
        struct.pack_into('<i', after, BASE-4, 2*U)
        assert player_comparison(before, after) == ([], True, U)
        after[BASE+40] ^= 1
        assert player_comparison(before, after)[0] == ['lives_raw']
        after[BASE+72] ^= 1
        assert not player_comparison(before, after)[1]
    print('Synthetic round-trip comparison: 5 time advances, 5 changed lives, 5 changed scores detected')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--diagnostic', type=Path)
    p.add_argument('--kit', type=Path)
    p.add_argument('--archive', type=Path)
    p.add_argument('--returns', nargs=5, type=Path, metavar='SAVE')
    a = p.parse_args()
    if not __debug__:
        p.error('run Python without -O')
    if a.self_test:
        self_test()
    else:
        if not all((a.diagnostic, a.kit, a.archive, a.returns)):
            p.error('provide diagnostic, kit, archive and five ordered returned saves')
        run(a.diagnostic.resolve(strict=True), a.kit, a.archive, a.returns)
