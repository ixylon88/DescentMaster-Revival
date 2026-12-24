#!/usr/bin/env python3
"""Read-only cross-layer D1 AI snapshot contract regression on synthetic data."""
import argparse
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

from verify_d1_streaming_positions import (
    fixture, U, portal_self_test, boss_self_test, ai_index_self_test,
    morph_state_self_test,
)
from verify_d1_integrated_resources import valid_pig, factory
from verify_d1_reactor_state import locate
from verify_d1_robot_creation import BLOBS
from verify_d1_robot_modes import REV, block, strip

ROOT = Path(__file__).resolve().parents[2]
CORE = 'structure ai object pig resources geometry vertices normal side point position_policy edit_integrity validation effect_timing installation'.split()
FLAGS = ['-std=c89', '-pedantic', '-Wall', '-Wextra', '-Werror',
         '-fsanitize=undefined', '-fno-sanitize-recover=all']


def run(args, **kw):
    subprocess.run([str(x) for x in args], check=True, **kw)


def source_contract(source):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(source), *args], text=True).strip()
    assert git('rev-parse', 'HEAD') == REV
    paths = {p: BLOBS[p] for p in ('MAIN/AI.C', 'MAIN/AISTRUCT.H', 'MAIN/STATE.C',
                                   'MAIN/FUELCEN.C', 'MAIN/GAMESEG.C')}
    paths.update({'MAIN/AIPATH.C': '1ebce952cdc89715a76c9d689d4a3dbf346c93cf',
                  'MAIN/ROBOT.C': 'd26a561ffb0b267f6afe396164fdf1284b27958f'})
    for p, sha in paths.items():
        assert git('rev-parse', 'HEAD:'+p) == git('hash-object', p) == sha
    ai = strip((source/'MAIN/AI.C').read_text(encoding='latin1'))
    saved = re.findall(r'fwrite\(\s*&?(\w+)', block(ai, 'int ai_save_state('))
    restored = re.findall(r'fread\(\s*&?(\w+)', block(ai, 'int ai_restore_state('))
    assert saved == restored == [
        'Ai_initialized', 'Overall_agitation', 'Ai_local_info', 'Point_segs',
        'Ai_cloak_info', 'Boss_cloak_start_time', 'Boss_cloak_end_time',
        'Last_teleport_time', 'Boss_teleport_interval', 'Boss_cloak_interval',
        'Boss_cloak_duration', 'Last_gate_time', 'Gate_interval',
        'Boss_dying_start_time', 'Boss_dying', 'Boss_dying_sound_playing',
        'Boss_hit_this_frame', 'Boss_been_hit']
    print('7 pinned source blobs; identical 18-field AI save/restore order', flush=True)


def build(cc, folder):
    def core(names):
        return ['modern/core/dms_d1_'+name+'.c' for name in names]
    exe = folder/'structure'
    run([cc, *FLAGS, *core(CORE), 'modern/core/dms_level.c', 'modern/core/dms_mission.c',
         'modern/platform/dms_read_scope.c', 'modern/tests/test_read_scope.c',
         '-DDMS_NATIVE_READ_SCOPE', 'modern/tests/test_d1_structure.c', '-o', exe], cwd=ROOT)
    run([exe], cwd=folder)
    run([exe, '--scope-self-test'], cwd=folder)
    for name in ('ai', 'object', 'pig', 'resources', 'position_policy'):
        target = folder/name
        run([cc, *FLAGS, *core([name]), 'modern/tests/test_d1_'+name+'.c',
             '-o', target], cwd=ROOT)
        run([target], cwd=folder)
    for name, sources in (('math', ('normal','pig','resources')), ('object', ('object',)),
                          ('ai', ('ai',))):
        run([cc, *FLAGS, '-shared', '-fPIC', *core(sources), '-o', folder/(name+'.so')], cwd=ROOT)
    return exe


def matrix(exe, folder):
    save, _, rdl, _, _, _ = fixture(3)
    pig = valid_pig()
    s, p, l = (folder/n for n in ('audit.sg0', 'audit.pig', 'audit.rdl'))
    _, objects, _, _, _, _, boss = locate(save, 3)
    robot = objects+264
    ai = boss-8*16-2500*16-350*184-8
    local = ai+8+184
    points = ai+8+350*184
    cloak = points+2500*16
    assert boss-ai+52 == 104588
    cases = []

    def change(name, edits, section='end of file', refs=None, assets=None):
        data = bytearray(save)
        for offset, fmt, values in edits:
            struct.pack_into('<'+fmt, data, offset, *values)
        cases.append((name, data, pig if assets is None else assets,
                      section, section if refs is None else refs))

    change('baseline', [])
    change('active behavior', [(robot+158,'B',(0x86,))], 'objects')
    change('active gun', [(robot+159,'B',(10,))], 'objects')
    change('active goal state', [(robot+161,'B',(7,))], 'objects')
    change('active local awareness', [(local,'B',(5,))], 'AI local state')
    change('active local mode', [(local+3,'B',(8,))], 'AI local state')
    change('active cursor', [(robot+176,'H',(2,))], 'objects')
    change('active direction', [(robot+162,'B',(0,))], 'objects')
    change('pathless sentinel', [(robot+172,'h',(-1,)), (robot+162,'B',(0,)),
                                 (robot+176,'H',(10,))])
    # These are observations of today's incomplete candidate decision,
    # not assertions that an arbitrary continuation in the engine is safe.
    change('pathless station following mode', [(robot+158,'B',(0x85,)),
                                               (robot+172,'h',(-1,)), (local+3,'B',(2,))])
    change('stale non-door side', [(robot+164,'B',(255,))])
    change('cached danger sentinel', [(robot+186,'h',(-1,))])
    change('cached danger physical slot beyond saved prefix', [(robot+186,'h',(349,))])
    change('zero length', [(robot+174,'H',(0,)), (robot+162,'B',(0,))])
    change('stale unused contents', [(robot+264+159,'B',(255,)), (local+184,'B',(255,)),
                                      (points+4*16,'i',(-1,))])
    change('physical gun slot independent of resource count', [(robot+159,'B',(9,))])
    change('adjacent path', [(points+6*16,'iiii',(1,3*U//2,U//2,U//2))])
    change('nonadjacent path', [(points+6*16,'iiii',(2,5*U//2,U//2,U//2))],
           'AI path adjacency', refs='end of file')
    change('shared clock values', [(ai,'ii',(1,75)), (local+8,'i',(-U,)),
                                  (local+20,'i',(-U//2,)), (cloak,'iiii',(3*U,U//2,U//2,U//2))])
    change('stale boss clocks with no resource boss', [(boss+32,'ii',(7*U,1))])
    overlap = bytearray(save)
    overlap[robot+264:robot+528] = overlap[robot:robot+264]
    cases.append(('overlapping referenced pool spans', overlap, pig, 'end of file', 'end of file'))

    def call(mode, *args):
        q = subprocess.run([str(exe), mode, str(s), *map(str,args)],
                           capture_output=True, text=True)
        assert not q.stderr, (mode,q.stderr)
        return q.returncode,q.stdout.splitlines()[0]

    def expect(mode, section, *args):
        code,line = call(mode,*args)
        assert code == (0 if section == 'end of file' else 1), (mode,section,code,line)
        assert line.split(': ',1)[1].rsplit(' at ',1)[0] == section, (mode,section,line)

    for name, data, assets, section, refs in cases:
        s.write_bytes(data); p.write_bytes(assets); l.write_bytes(rdl)
        expect('--check', refs, 3)
        expect('--locate-integrated-positions', section, p, l)
        code, line = call('--validate-integrated-candidate',p,l)
        if section == 'end of file':
            assert (code,line) == (3,'candidate=1 pending=3 structure=0 spatial=1'), (name,code,line)
        else:
            assert (code,line) == (1,'candidate=2 pending=3 structure=7 spatial=0'), (name,code,line)
        assert s.read_bytes() == data and p.read_bytes() == assets and l.read_bytes() == rdl
        print(name, ':', section, ';', line, flush=True)

    # Factory resource-only boundary: level binding is a separate contract.
    save1 = fixture(1)[0]
    p.write_bytes(pig)
    for mask, good in ((0, True), (1, True), (1 << 29, False)):
        data = factory(save1, mask)
        s.write_bytes(data)
        code,line = call('--check-integrated-resources',1,p)
        assert (code == 0) == good, (mask,line)
        assert s.read_bytes() == data and p.read_bytes() == pig
        print('factory mask', mask, ':', line, flush=True)
    print(len(cases), 'three-layer snapshot cases + 3 factory resource cases', flush=True)


def replay(source, folder, cc):
    for name, opts in (
        ('save_observation_boundary', ('--library','object.so')),
        ('restore_temporal_state', ('--library','math.so')),
        ('restored_object_order', ('--library','math.so')),
        ('restored_attachments', ('--library','object.so')),
        ('render_caches', ('--library','math.so','--object-library','object.so')),
        ('awareness_history', ('--ai-library','ai.so')),
        ('cloak_belief', ('--library','math.so')),
        ('robot_aim', ('--library','math.so')),
        ('robot_fire', ('--library','math.so')),
        ('robot_animation', ('--library','math.so')),
        ('robot_transitions', ('--ai-library','ai.so')),
        ('robot_modes', ('--ai-library','ai.so','--cc',cc)),
        *((n, ('--cc',cc)) for n in ('path_cursor_lifecycle','robot_movement',
                                     'robot_far_jumps','path_construction',
                                     'special_ai','robot_creation')),
    ):
        args = [folder/o if o.endswith('.so') else o for o in opts]
        print('Replay:',name,flush=True)
        run([sys.executable, ROOT/'modern/tools'/('verify_d1_'+name+'.py'),
             '--source', source, *args], cwd=ROOT)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', required=True, type=Path)
    parser.add_argument('--cc', default='gcc')
    parser.add_argument('--replay', action='store_true', help='also replay 18 earlier source probes')
    args = parser.parse_args()
    source = args.source.resolve()
    source_contract(source)
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        exe = build(args.cc, folder)
        matrix(exe, folder)
        for test in (portal_self_test,boss_self_test,ai_index_self_test,morph_state_self_test):
            test(exe)
        if args.replay:
            replay(source,folder,args.cc)
    print('AI snapshot audit passed; no production write authorization')


if __name__ == '__main__':
    main()
