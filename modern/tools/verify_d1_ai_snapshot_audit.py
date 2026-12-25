#!/usr/bin/env python3
"""Read-only cross-layer D1 AI snapshot contract regression on synthetic data."""
import argparse
import ctypes as C
from pathlib import Path
from itertools import product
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
    paths.update({p: BLOBS[p] for p in ('MAIN/OBJECT.C', 'MAIN/OBJECT.H', 'MAIN/GAMESAVE.C', 'MAIN/SEGMENT.H')})
    paths['MAIN/LASER.C'] = '4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647'
    paths.update({'MAIN/GAME.C': 'a8b96b8c0dab275761f8e181b8dd225f85a4e19d',
                  'MAIN/PLAYER.H': 'a5c8dd4d9a9d9036637b49c754f66189bec873dd'})
    paths.update({p: BLOBS[p] for p in ('MAIN/AI.H', 'MAIN/GAME.H', 'INCLUDES/TYPES.H')})
    paths['MAIN/ROBOT.H'] = '348df42c7122178906a5cd9ca2f56ad3f080a4d8'
    paths.update({'FIX/FIX.H': '3cca4c8960b76939d38432c3f37b9b36dadb03eb',
                  'FIX/FIX.ASM': 'b7d5498fdd115669902d87ad84b7833f72abf0ac',
                  'MAIN/MULTIBOT.C': 'bb9ff32f666d6fa76dc0291c140409427b46903d',
                  'MAIN/COLLIDE.C': 'a1f69c859ffda308c8f0b5a688f857d7c70c600c',
                  'MAIN/NEWDEMO.C': 'ecff1f0507afcccff234a7bbd27192a05df81df4'})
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
    def compact(path):
        return re.sub(r'\s+', '', strip((source/path).read_text(encoding='latin1')))
    ac = compact('MAIN/AI.C')
    path = compact('MAIN/AIPATH.C')
    oc = compact('MAIN/OBJECT.C')
    gs = compact('MAIN/GAMESAVE.C')
    assert '#defineMAX_OBJECTS350' in compact('MAIN/OBJECT.H')
    assert '#defineMAX_POINT_SEGS2500' in compact('MAIN/AISTRUCT.H')
    assert '#defineMAX_SIDES_PER_SEGMENT6' in compact('MAIN/SEGMENT.H')
    danger = ac.index('dobjp=&Objects[objp->ctype.ai_info.danger_laser_num];')
    assert ac.rindex('if(objp->ctype.ai_info.danger_laser_num!=-1)', 0, danger) < danger
    assert danger < ac.index('dobjp->type==OBJ_WEAPON', danger)
    assert 'objp->ctype.ai_info.danger_laser_num=-1;' in ac
    assert 'objp->ctype.ai_info.danger_laser_num=Player_fired_laser_this_frame;' in oc
    assert 'Player_fired_laser_this_frame=objnum;' in compact('MAIN/LASER.C')
    assert 'memset(obj,0,sizeof(object));' in oc
    rdl = block(gs, 'read_object(object*obj,CFILE*f,intversion)')
    init = block(ac, 'voidinit_ai_object(')
    assert 'danger_laser_num' not in rdl and 'danger_laser_num' not in init
    assert 'memset(' not in rdl and 'memset(' not in init
    assert 'ailp->mode=AIM_OPEN_DOOR;aip->GOALSIDE=r;' in ac
    brain = ac[ac.index('switch(obj->id){caseROBOT_BRAIN:'):ac.index('switch(ailp->mode){caseAIM_CHASE_OBJECT:{')]
    same = block(brain, 'if(ConsoleObject->segnum==obj->segnum)')
    assert 'GOALSIDE' not in same and 'ailp->mode=' not in same
    assert 'r=openable_doors_in_segment(obj);if(r!=-1)' in brain
    assert 'create_n_segment_path_to_door(obj,8+Difficulty_level,-1);' in brain
    doors = block(ac, 'intopenable_doors_in_segment(')
    assert 'for(i=0;i<MAX_SIDES_PER_SEGMENT;i++)' in doors and 'returni;' in doors and 'return-1;' in doors
    assert 'ailp->mode=AIM_FOLLOW_PATH;' in block(path, 'voidcreate_n_segment_path(')
    side = ac.index('compute_center_point_on_side(&center_point,&Segments[obj->segnum],aip->GOALSIDE);')
    assert ac.rindex('if(!ai_multiplayer_awareness(obj,62))return;',0,side) < side
    assert 'Side_to_verts[side][v]' in compact('MAIN/GAMESEG.C')
    station = ac.index('Point_segs[aip->hide_index+aip->path_length-1].segnum==aip->hide_segment')
    assert ac.rindex('if(aip->behavior==AIB_STATION)',0,station) < station
    assert station < ac.index('ai_follow_path(obj,player_visibility);',station)
    reset = block(path, 'voidai_reset_all_paths(')
    assert 'hide_index=-1;' in reset and 'path_length=0;' in reset and 'mode=' not in reset
    assert 'create_path_to_station(objp,15);if(aip->hide_segment!=Point_segs[aip->hide_index+aip->path_length-1].segnum)' in path
    game = compact('MAIN/GAME.C')
    assert 'if(Game_turbo_mode)FrameTime*=2;' in game
    assert 'if(FrameTime<F1_0/150)FrameTime=F1_0/150;' in game
    assert 'if(FrameTime>F1_0/5)FrameTime=F1_0/5;' in game
    assert game.index('FrameTime*=2;') < game.index('if(FrameTime>F1_0/5)')
    assert 'if(fixed_frametime)FrameTime=fixed_frametime;' in game
    assert 'GameTime+=FrameTime;' in game
    visit = block(ac, 'voiddo_ai_frame(')
    assert 'if(aip->SKIP_AI_COUNT){aip->SKIP_AI_COUNT--;return;}' in visit
    n = 'if(ailp->next_fire>-F1_0*8)ailp->next_fire-=FrameTime;'
    t = 'if(ailp->time_since_processed<F1_0*256)ailp->time_since_processed+=FrameTime;'
    reset = 'ailp->time_since_processed=-((objnum&0x03)*FrameTime)/2;'
    assert visit.index('if(aip->SKIP_AI_COUNT)') < visit.index(n) < visit.index(t) < visit.index(reset)
    vis = block(ac, 'voidcompute_vis_and_vec(')
    assert '#defineMAX_AI_CLOAK_INFO8' in ac
    assert 'if(!*flag){if(Players[Player_num].flags&PLAYER_FLAGS_CLOAKED)' in vis
    assert 'cloak_index=(objp-Objects)%MAX_AI_CLOAK_INFO;' in vis
    assert 'delta_time=GameTime-Ai_cloak_info[cloak_index].last_time;' in vis
    assert 'if(delta_time>F1_0*2)' in vis and '8*delta_time' in vis
    assert 'Ai_cloak_info[cloak_index].last_time=GameTime;' in vis
    assert 'GameTime-cloak_time>CLOAK_TIME_MAX/4' in ac
    assert 'fixdiv(GameTime-cloak_time,CLOAK_TIME_MAX)/2' in ac
    assert '#defineCLOAK_TIME_MAX(F1_0*30)' in compact('MAIN/PLAYER.H')
    assert 'dot>field_of_view-(Overall_agitation<<9)' in ac
    assert 'if(Overall_agitation>70){if((dist_to_player<F1_0*200)&&(rand()<FrameTime/4)){if(rand()*(Overall_agitation-40)>F1_0*5)' in visit
    assert '#defineOVERALL_AGITATION_MAX100' in ac
    assert 'Overall_agitation++;if(Overall_agitation>OVERALL_AGITATION_MAX)Overall_agitation=OVERALL_AGITATION_MAX;' in ac
    assert '#defineNDL5' in compact('MAIN/GAME.H')
    assert 'typedefsignedcharbyte;' in compact('INCLUDES/TYPES.H')
    assert 'byterapidfire_count[NDL];' in compact('MAIN/ROBOT.H')
    assert 'byterapidfire_count;' in compact('MAIN/AISTRUCT.H')
    assert '#definePLAYER_AWARENESS_INITIAL_TIME(3*F1_0)' in compact('MAIN/AI.H')
    decay = block(visit, 'if(ailp->player_awareness_type){if(ailp->player_awareness_time>0)')
    assert decay == ('if(ailp->player_awareness_type){if(ailp->player_awareness_time>0){'
                     'ailp->player_awareness_time-=FrameTime;if(ailp->player_awareness_time<=0){'
                     'ailp->player_awareness_time=F1_0*2;ailp->player_awareness_type--;}}'
                     'else{ailp->player_awareness_type--;ailp->player_awareness_time=F1_0*2;}}')
    assert decay+'elseaip->GOAL_STATE=AIS_REST;' in visit
    assert visit.index(decay) < visit.index(reset)
    assert 'if(player_visibility==2)if(ailp->player_awareness_type==0)ailp->player_awareness_type=PA_PLAYER_COLLISION;' in visit
    assert 'if(ailp->player_awareness_type==PA_WEAPON_ROBOT_COLLISION){ailp->player_awareness_type--;ailp->player_awareness_time=F1_0*3;}' in visit
    assert 'New_awareness[Objects[i].segnum]>Ai_local_info[i].player_awareness_type' in ac
    assert 'Ai_local_info[i].player_awareness_time=PLAYER_AWARENESS_INITIAL_TIME;' in ac
    assert 'if(ailp->player_awareness_type<=PA_NEARBY_ROBOT_FIRED){ailp->player_awareness_type=PA_NEARBY_ROBOT_FIRED;ailp->player_awareness_time=PLAYER_AWARENESS_INITIAL_TIME;}' in ac
    assert 'if(player_visibility){ailp->player_awareness_type=1;ailp->player_awareness_time=F1_0;}' in path
    assert 'if((ailp->next_misc_sound_time<GameTime)&&(ailp->next_fire<F1_0)&&(dist<F1_0*20))' in vis
    assert 'ailp->next_misc_sound_time=GameTime+(rand()+F1_0)*(7-Difficulty_level)/1;' in vis
    trans = vis.index('if(!Player_exploded&&(ailp->previous_visibility!=*player_visibility)&&(*player_visibility==2))')
    first = vis.index('if(ailp->time_player_seen+F1_0/2<GameTime)', trans)
    reacquire = vis.index('ailp->next_misc_sound_time=GameTime+F1_0+rand()*4;', first)
    attack = vis.index('elseif(ailp->time_player_sound_attacked+F1_0/4<GameTime)', reacquire)
    periodic = vis.index('if((*player_visibility==2)&&(ailp->next_misc_sound_time<GameTime))', attack)
    assert periodic < vis.index('ailp->next_misc_sound_time=GameTime+(rand()+F1_0)*(7-Difficulty_level)/2;', periodic)
    assert periodic < vis.index('ailp->previous_visibility=*player_visibility;', periodic) < vis.index('*flag=1;if(*player_visibility){ailp->time_player_seen=GameTime;}')
    for fun in ('voidcreate_path_to_player(', 'voidcreate_path_to_station('):
        ctor = block(path, fun)
        assert ctor.index('ailp->time_player_seen=GameTime;') < ctor.index('if(end_seg==-1)') < ctor.index('create_path_points(')
    assert '#defineCHASE_TIME_LENGTH(F1_0*8)' in ac
    chase = block(visit, 'caseAIM_CHASE_OBJECT:{')
    assert chase.index('compute_vis_and_vec(') < chase.index('GameTime-ailp->time_player_seen>CHASE_TIME_LENGTH')
    fire = block(ac, 'voidset_next_fire_time(')
    assert 'ailp->rapidfire_count++;if(ailp->rapidfire_count<robptr->rapidfire_count[Difficulty_level]){ailp->next_fire=min(F1_0/8,robptr->firing_wait[Difficulty_level]/2);}else{ailp->rapidfire_count=0;ailp->next_fire=robptr->firing_wait[Difficulty_level];}' in fire
    assert 'Ai_local_info[objp-Objects].next_fire=0;' in ac and 'ailp->next_fire=F1_0*5;' in ac
    # Search committed MAIN tree; only these two pinned blobs mention old
    # field names, and stripped AI.C contains no active member use.
    dead_fields = git('grep', '-l', '-E', 'last_see_time|last_attack_time|wait_time', 'HEAD', '--', 'MAIN').splitlines()
    assert set(dead_fields) == {'HEAD:MAIN/AI.C', 'HEAD:MAIN/AISTRUCT.H'}
    assert not re.search(r'(?:last_see_time|last_attack_time|->wait_time|\.wait_time)\b', ac)
    assert '#defineBOSS_CLOAK_DURATION(F1_0*7)' in ac
    assert '#defineBOSS_DEATH_DURATION(F1_0*6)' in ac
    assert '#defineBOSS_DEATH_SOUND_DURATION0x2ae14' in ac
    boss = block(ac,'voiddo_boss_stuff(')
    assert boss.index('if(Last_teleport_time>GameTime)Last_teleport_time=GameTime;') < boss.index('if(Last_gate_time>GameTime)Last_gate_time=GameTime;') < boss.index('if(!Boss_dying)')
    assert 'if(objp->ctype.ai_info.CLOAKED==1)' in boss
    assert 'if((GameTime-Boss_cloak_start_time>BOSS_CLOAK_DURATION/3)&&(Boss_cloak_end_time-GameTime>BOSS_CLOAK_DURATION/3)&&(GameTime-Last_teleport_time>Boss_teleport_interval)){if(ai_multiplayer_awareness(objp,98))teleport_boss(objp);}elseif(Boss_hit_this_frame){Boss_hit_this_frame=0;Last_teleport_time-=Boss_teleport_interval/4;}' in boss
    assert 'if(GameTime>Boss_cloak_end_time)objp->ctype.ai_info.CLOAKED=0;' in boss
    assert 'if((GameTime-Boss_cloak_end_time>Boss_cloak_interval)||Boss_hit_this_frame){if(ai_multiplayer_awareness(objp,95))' in boss
    assert 'Boss_cloak_start_time=GameTime;Boss_cloak_end_time=GameTime+Boss_cloak_duration;' in boss
    assert 'if(robptr->boss_flag)Last_teleport_time-=Boss_teleport_interval/2;' in ac
    assert 'Last_teleport_time=GameTime;' in block(ac,'voidteleport_boss(')
    super_boss = block(ac,'voiddo_super_boss_stuff(')
    assert super_boss.index('do_boss_stuff(objp);') < super_boss.index('if(GameTime-Last_gate_time>Gate_interval/2)') < super_boss.index('if(GameTime-Last_gate_time>Gate_interval)')
    assert 'Boss_dying' not in super_boss
    assert 'if(ai_multiplayer_awareness(objp,99))' in super_boss
    creation = block(ac,'intcreate_gated_robot(')
    assert creation.count('Last_gate_time=GameTime-3*Gate_interval/4;return0;') == 3
    assert 'Last_gate_time=GameTime;' in creation
    net = compact('MAIN/MULTIBOT.C')
    assert 'Boss_cloak_start_time=GameTime;Boss_cloak_end_time=GameTime+Boss_cloak_duration;' in net
    assert 'Last_teleport_time=GameTime;' in net
    assert 'gate_in_robot(secondary,segnum)' in net
    collision = block(compact('MAIN/COLLIDE.C'), 'voidcollide_robot_and_weapon(')
    assert collision.index('Boss_hit_this_frame=1;') < collision.index('PF_PERSISTENT')
    dying = block(ac,'voiddo_boss_dying_frame(')
    assert 'boss_roll_val=fixdiv(GameTime-Boss_dying_start_time,BOSS_DEATH_DURATION);' in dying
    assert 'fix_sincos(fixmul(boss_roll_val,boss_roll_val),' in dying
    assert 'fix_sincos(boss_roll_val-F1_0/8,' in dying
    for axis,divisor in zip('xyz',(9,5,7)):
        assert dying.index('fix_sincos(') < dying.index(f'objp->mtype.phys_info.rotvel.{axis}=(GameTime-Boss_dying_start_time)/{divisor};')
    assert 'if(Boss_dying_start_time+BOSS_DEATH_DURATION-BOSS_DEATH_SOUND_DURATION<GameTime)' in dying
    assert 'if(Boss_dying_start_time+BOSS_DEATH_DURATION<GameTime)' in dying
    fixed = compact('FIX/FIX.H')
    assert '"imuledx"' in fixed and '"shrdeax,edx,16"' in fixed
    assert '"saredx,16"' in fixed and '"shleax,16"' in fixed and '"idivebx"' in fixed
    asm = (source/'FIX/FIX.ASM').read_text(encoding='latin1')
    code = asm[asm.index('fix_sincos:'):asm.index('fix_acos:')]
    assert re.search(r'mov\s+dl,\s*ah',code) and re.search(r'mov\s+cl,\s*al',code)
    assert 'sin_table+2[edx]' in code and 'cos_table+2[edx]' in code
    # Sine prefix is contiguous with the cosine table; both index+1
    # reads remain in the declared words. Only lengths/bounds, no table
    # contents are exported.
    prefix = asm[asm.index('sin_table\t'):asm.index('cos_table\t')]
    cosine = asm[asm.index('cos_table\t'):asm.index('asin_table\t')]
    words = lambda text: [int(x) for x in re.findall(r'\bdw\s+(-?\d+)\b',text)]
    assert len(words(prefix)) == 64 and len(words(cosine)) == 257
    assert all(-16384 <= x <= 16384 for x in words(prefix+cosine))
    assert '#defineCLOAK_FADEOUT_DURATION_PLAYERF2_0' in oc and '#defineCLOAK_FADEOUT_DURATION_ROBOTF1_0' in oc
    pulse = block(oc,'draw_cloaked_object(object*obj,')
    assert 'staticintcloak_delta=0,cloak_dir=1;staticfixcloak_timer=0;' in pulse
    assert 'cloak_timer-=FrameTime;while(cloak_timer<0){cloak_timer+=Cloak_fadeout_duration/12;cloak_delta+=cloak_dir;if(cloak_delta==0||cloak_delta==4)cloak_dir=-cloak_dir;}' in pulse
    assert 'draw_cloaked_object(obj,light,&engine_glow_value,Boss_cloak_start_time,Boss_cloak_end_time,alt_textures);' in oc
    assert '(GameTime>Boss_cloak_start_time)&&(GameTime<Boss_cloak_end_time)' in compact('MAIN/NEWDEMO.C')
    print(len(paths), 'pinned source blobs; identical 18-field AI save/restore order; consumer/producer order anchors', flush=True)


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


def consumer_matrix(exe, folder):
    """Observe saved facts, not reachability; never run the original consumers."""
    save, _, rdl, _, _, _ = fixture(3)
    pig = valid_pig()
    s, p, l = (folder/n for n in ('consumer.sg0','consumer.pig','consumer.rdl'))
    _, objects, _, _, _, _, boss = locate(save, 3)
    robot = objects+264
    local = boss-8*16-2500*16-350*184+184
    p.write_bytes(pig); l.write_bytes(rdl)
    # count:first slot for door, pathless station, outside subset.
    none = ((0,0),)*3
    door = ((1,1),(0,0),(0,0))
    unowned = ((0,0),(1,1),(0,0))
    outside = ((0,0),(1,1),(1,1))
    count = 0

    def case(name, edits, expected, fail=False, copy=False, truncate=False, spatial_hold=False):
        nonlocal count
        data = bytearray(save)
        if copy:
            data[robot+264:robot+528] = data[robot:robot+264]
        for offset, fmt, value in edits:
            struct.pack_into('<'+fmt, data, offset, value)
        if truncate:
            data = data[:-1]
        s.write_bytes(data)
        q = subprocess.run([str(exe),'--inspect-ai-consumers',str(s),str(p),str(l)],
                           capture_output=True,text=True)
        assert not q.stderr, (name,q.stderr)
        lines = q.stdout.splitlines()
        assert len(lines)==2, (name,q.stdout)
        if fail:
            assert q.returncode==1 and lines[0].startswith('candidate=2 pending=3'), (name,lines)
        elif spatial_hold:
            assert q.returncode==1 and lines[0]=='candidate=3 pending=3 structure=0 spatial=2', (name,lines)
        else:
            assert q.returncode==3 and lines[0]=='candidate=1 pending=3 structure=0 spatial=1', (name,lines)
        want = 'checked='+str(int(not fail))+' '+ ' '.join(
            f'{key}={n}:{first}' for key,(n,first) in zip(
                ('door','station_pathless','station_outside'),expected))
        assert lines[1]==want, (name,lines[1],want)
        assert s.read_bytes()==data and p.read_bytes()==pig and l.read_bytes()==rdl
        count += 1
        print(name, ':', lines[1], flush=True)

    for value in (-32768,-2,-1,0,2,349,350,32767):
        case(f'danger domain {value}', [(robot+186,'h',value)],
             none, fail=value < -1 or value >=350)
    for value in (-128,-1,0,5,6,127):
        for mode in (0,7):
            case(f'door side {value} mode {mode}', [(robot+164,'b',value),(local+3,'B',mode)],
                 door if mode==7 and not 0<=value<6 else none)
    for start,length,expected in ((-1,0,outside),(-1,1,outside),(-1,2,unowned),
                                  (-1,2501,unowned),(-1,2502,outside),(-1,-1,outside),
                                  (0,0,outside),(1,0,unowned),(2500,0,unowned),
                                  (2501,0,outside),(5,1,none),(5,2,none)):
        for mode in (0,2):
            case(f'station span {start},{length} mode {mode}',
                 [(robot+158,'B',0x85),(robot+172,'h',start),(robot+174,'h',length),(local+3,'B',mode)],
                 expected if mode==2 else none)
    case('nonstation pathless follower',[(robot+172,'h',-1),(robot+174,'h',0),(local+3,'B',2)],none)
    case('unused stale slot and local mode',
         [(robot+264+186,'h',350),(robot+264+164,'b',-1),(local+184+3,'B',7)],none)
    case('two distinct active slot observations',
         [(robot+164,'b',-1),(robot+264+164,'b',-1),(local+3,'B',7),
          (local+184+3,'B',7)],((2,1),(0,0),(0,0)),copy=True)
    case('separate station and door observations',
         [(robot+158,'B',0x85),(robot+172,'h',-1),(robot+174,'h',0),(local+3,'B',2),
          (robot+264+164,'b',-1),(local+184+3,'B',7)],((1,2),(1,1),(1,1)),copy=True)
    case('observations cleared on later truncation',[(robot+164,'b',-1),(local+3,'B',7)],none,fail=True,truncate=True)
    case('observations cleared on later bad local mode',
         [(robot+164,'b',-1),(local+3,'B',7),(local+184+3,'B',8)],none,fail=True,copy=True)
    case('location hold does not erase completed AI observations',
         [(robot+164,'b',-1),(local+3,'B',7),(objects+18,'i',3*U//2)],door,spatial_hold=True)
    print(count, 'consumer cases; existing danger rejects, conditional observations only',flush=True)


def clock_matrix(library):
    """Independent unbounded-integer oracle; never execute unsafe engine code."""
    lib = C.CDLL(str(library))
    class Step(C.Structure):
        _fields_ = [(name,C.c_long) for name in ('next_fire','since_processed','reset_if_reached')]
    L, P, I, N = C.c_long, C.POINTER(C.c_long), C.c_int, C.c_uint
    def function(name, args):
        f = getattr(lib, 'dms_d1_ai_'+name)
        f.argtypes, f.restype = args, I
        return f
    step = function('clock_step', [L,L,L,N,C.POINTER(Step)])
    cloak = function('cloak_step', [L,L,P,P])
    fov = function('agitation_fov', [L,L,P])
    draw = function('agitation_draw', [L,N,P])
    cap = function('agitation_cap', [L,I,P])
    lo, hi = -(1<<31), (1<<31)-1
    inside = lambda x: lo <= x <= hi
    clocks = (lo, -8*U-1, -8*U, -8*U+1, -1, 0, 1, 256*U-1, 256*U, 256*U+1, hi)
    result, d, scale, value = Step(), L(), L(), L()
    count = 0
    # Every integer frame in the enlarged ordinary profile and all four
    # reset phases. Rotate the two inputs: each boundary visits both fields.
    for frame in range(U//5+1):
        for phase in range(4):
            for i,n in enumerate(clocks):
                t = clocks[(i+phase)%len(clocks)]
                assert step(n,t,frame,phase,C.byref(result))
                assert (result.next_fire,result.since_processed,result.reset_if_reached) == (
                    n-frame if n > -8*U else n,
                    t+frame if t < 256*U else t, -(phase*frame//2))
                count += 1
    print(count, 'clock/phase cases, every raw frame in 0..13107',flush=True)
    ages = (lo,lo+1,-1,0,1,2*U-1,2*U,2*U+1,hi//8,hi//8+1,hi-1,hi)
    count = 0
    for now in ages:
        for last in ages:
            delta = now-last
            d.value, scale.value = 123, 456
            expected = 0 if not inside(delta) else 1 if delta <= 2*U else 2 if inside(8*delta) else 3
            assert cloak(now,last,C.byref(d),C.byref(scale)) == expected
            assert d.value == (delta if expected else 123)
            assert scale.value == (8*delta if expected == 2 else 456)
            count += 1
    print(count, 'shared timestamp pairs',flush=True)
    agitations = (lo,-1,0,70,71,100,hi//32767+40,hi//32767+41,hi//512,hi//512+1,hi)
    count = 0
    for a in agitations:
        for field in (lo,lo+1,-U,-513,-512,-1,0,1,U,hi):
            threshold = field-a*512
            valid = 0 <= a*512 <= hi and inside(threshold)
            assert bool(fov(a,field,C.byref(value))) == valid
            if valid: assert value.value == threshold
            count += 1
        for r in range(32768):
            product = r*(a-40)
            valid = a > 70 and inside(product)
            assert bool(draw(a,r,C.byref(value))) == valid
            if valid: assert value.value == product
            count += 1
        for increment in (0,1):
            valid = inside(a+increment)
            assert bool(cap(a,increment,C.byref(value))) == valid
            if valid: assert value.value == min(100,a+increment)
            count += 1
    print(count, 'agitation/FOV/draw/cap cases; all 15-bit draws at selected boundaries',flush=True)


def timestamp_matrix(library):
    """Unbounded integer oracle of named phases, not an engine simulator."""
    lib = C.CDLL(str(library))
    L, I, N = C.c_long, C.c_int, C.c_uint
    class Awareness(C.Structure):
        _fields_ = [('time',L),('type',N),('rest_goal',I)]
    class Visibility(C.Structure):
        _fields_ = [('seen',L),('attacked',L),('misc',L),
                    ('previous_visibility',I),('sounds',N),('draws',N)]
        def values(self):
            return tuple(getattr(self,k) for k,_ in self._fields_)
    def function(name, args):
        f = getattr(lib, 'dms_d1_ai_'+name)
        f.argtypes, f.restype = args, I
        return f
    awareness = function('awareness_clock',[N,L,L,C.POINTER(Awareness)])
    visibility = function('visibility_clock',[C.POINTER(Visibility),L,I,I,I,I,N,N,C.POINTER(Visibility)])
    chase = function('chase_clock',[L,L,C.POINTER(I)])
    fire = function('fire_reset',[I,I,L,C.POINTER(I),C.POINTER(L)])
    lo, hi = -(1<<31), (1<<31)-1
    inside = lambda x: lo <= x <= hi
    a = Awareness()
    count = 0
    for frame in range(U//5+1):
        for kind in range(5):
            for time in (lo,-1,0,1,frame,frame+1,2*U,hi):
                assert awareness(kind,time,frame,C.byref(a))
                expected = ((time,0,1) if not kind else
                            (2*U,kind-1,0) if time <= frame else
                            (time-frame,kind,0))
                assert (a.time,a.type,a.rest_goal) == expected
                count += 1
    print(count, 'awareness clock cases; all ordinary-profile raw frames',flush=True)
    for frame in (2184,1092,546):
        kind,time,visits = 4,3*U,0
        while kind:
            assert awareness(kind,time,frame,C.byref(a))
            assert not a.rest_goal
            kind,time = a.type,a.time
            visits += 1
        expected = (3*U+frame-1)//frame+3*((2*U+frame-1)//frame)
        assert visits == expected and time == 2*U
        assert awareness(kind,time,frame,C.byref(a)) and a.rest_goal
        print(f'F={frame}: isolated 4->0 expiry after {visits} decay visits ({visits*frame/U:.9f} s); next visit sets REST',flush=True)

    result = Visibility()
    sentinel = (11,22,33,-7,123,456)
    def checked(b, now, v, cloak, exploded, close, difficulty, draw):
        seen, attacked, misc, prev, _, _ = b.values()
        sounds, draws = 0, 0
        try:
            def bound(x):
                if not inside(x): raise OverflowError
                return x
            if cloak:
                if misc < now and close:
                    misc = bound(now+(U+draw)*(7-difficulty))
                    sounds, draws = 1, 1
            else:
                if not exploded and v == 2 and prev != 2:
                    if prev == 0:
                        if now > bound(seen+U//2):
                            misc = bound(now+U+4*draw)
                            attacked, sounds, draws = now, 2, 1
                    elif now > bound(attacked+U//4):
                        attacked, sounds = now, 4
                if v == 2 and now > misc:
                    assert draws == 0  # positive new deadline precludes second draw
                    misc = bound(now+((U+draw)*(7-difficulty))//2)
                    sounds, draws = sounds|8, 1
                prev = v
            if v: seen = now
            expected = (seen,attacked,misc,prev,sounds,draws)
        except OverflowError:
            expected = None
        for (k,_),x in zip(result._fields_,sentinel):
            setattr(result,k,x)
        ok = visibility(C.byref(b),now,v,cloak,exploded,close,difficulty,draw,C.byref(result))
        assert bool(ok) == (expected is not None)
        assert result.values() == (sentinel if expected is None else expected)

    count = 0
    for now in (lo,0,8*U,hi-2*U,hi):
        clip = lambda x: max(lo,min(hi,x))
        profiles = [(lo,lo,lo),(hi,hi,hi),(0,0,0)]
        profiles += [(clip(now-U//2+eps),clip(now-U//4+eps),clip(now-1))
                     for eps in (-1,0,1)]
        profiles += [(lo,lo,clip(now+eps)) for eps in (-1,0,1)]
        for (seen,attacked,misc),prev,v,cloak,exploded,close,difficulty,draw in product(
                profiles,(-128,-1,0,1,2,127),range(3),range(2),range(2),range(2),
                (0,4),(0,32767)):
            checked(Visibility(seen,attacked,misc,prev,0,0),now,v,cloak,exploded,close,difficulty,draw)
            count += 1
    print(count, 'fresh visibility branch/order cases',flush=True)

    count = 0
    for phase in ('see','cloak','periodic'):
        for difficulty in (range(5) if phase != 'see' else (0,)):
            for draw in range(32768):
                if phase == 'see':
                    delay,prev,cloak = U+4*draw,0,0
                elif phase == 'cloak':
                    delay,prev,cloak = (U+draw)*(7-difficulty),1,1
                else:
                    delay,prev,cloak = ((U+draw)*(7-difficulty))//2,2,0
                for now in (hi-delay,hi-delay+1):
                    checked(Visibility(0,0,0,prev,0,0),now,2,cloak,0,1,difficulty,draw)
                    count += 1
    print(count, 'all-draw deadline edge cases (three producers)',flush=True)
    c, t = I(), L()
    count = 0
    for now,seen in product((lo,lo+1,-1,0,1,8*U-1,8*U,8*U+1,hi-1,hi),repeat=2):
        age = now-seen
        assert bool(chase(now,seen,C.byref(c))) == inside(age)
        if inside(age): assert c.value == (age > 8*U)
        count += 1
    print(count, 'chase timestamp pairs',flush=True)
    count = 0
    for counter,limit,wait in product(range(-128,128),range(128),(0,1,2,U//4-1,U//4,U//4+1,hi)):
        assert bool(fire(counter,limit,wait,C.byref(c),C.byref(t))) == (counter != 127)
        if counter != 127:
            assert (c.value,t.value) == ((counter+1,min(U//8,wait//2)) if counter+1 < limit else (0,wait))
        count += 1
    print(count, 'signed-byte counter / selected resource reset cases',flush=True)


def boss_clock_matrix(library):
    """Signed phase oracle; historical assembly angles are low bits."""
    lib = C.CDLL(str(library))
    L,I,N = C.c_long,C.c_int,C.c_uint
    class Clocks(C.Structure):
        _fields_ = [(name,L) for name in ('start','end','teleport','ti','ci','duration','gate','gi','hit')] + [('cloaked',I),('events',N)]
        def values(self):
            return tuple(getattr(self,k) for k,_ in self._fields_)
    class Death(C.Structure):
        _fields_ = [('elapsed',L),('roll',L),('rotvel',L*3),('angles',N*3),
                    ('square',I),('late',I),('terminal',I)]
        def values(self):
            return (self.elapsed,self.roll,tuple(self.rotvel),tuple(self.angles),
                    self.square,self.late,self.terminal)
    class Pulse(C.Structure):
        _fields_ = [('timer',L),('delta',I),('dir',I),('advances',N)]
        def values(self):
            return self.timer,self.delta,self.dir,self.advances
    def function(name,args):
        f = getattr(lib,'dms_d1_'+name)
        f.argtypes,f.restype = args,I
        return f
    common = function('boss_common',[C.POINTER(Clocks),L,I,I,I,C.POINTER(Clocks)])
    fire = function('boss_fire_adjust',[L,L,C.POINTER(L)])
    gate = function('boss_gate_clock',[L,L,L,I,C.POINTER(N)])
    fail = function('boss_gate_failure',[L,L,C.POINTER(L)])
    death = function('boss_death_clock',[L,L,C.POINTER(Death)])
    pulse = function('ai_cloak_pulse',[C.POINTER(Pulse),L,I,C.POINTER(Pulse)])
    lo,hi = -(1<<31),(1<<31)-1
    m = 7*U//3
    inside = lambda x: lo <= x <= hi
    clip = lambda x: max(lo,min(hi,x))
    def trunc(x,d):
        return (-1 if x<0 else 1)*(abs(x)//d)
    def bound(x):
        if not inside(x): raise OverflowError
        return x

    result = Clocks()
    sentinel = (11,22,33,44,55,66,77,88,99,-7,123)
    def common_case(b,now,dying,teleport_ok,cloak_ok):
        start,end,t,ti,ci,duration,g,gi,hit,cloaked,_ = b.values()
        events = (1 if t>now else 0)|(2 if g>now else 0)
        t,g = min(t,now),min(g,now)
        try:
            if dying: events |= 128
            elif cloaked == 1:
                if bound(now-start)>m and bound(end-now)>m and bound(now-t)>ti:
                    events |= 4
                    if teleport_ok: t,events = now,events|8
                elif hit:
                    t,hit,events = bound(t-trunc(ti,4)),0,events|16
                if now>end: cloaked,events = 0,events|64
            elif (bound(now-end)>ci or hit) and cloak_ok:
                start,end,hit,cloaked,events = now,bound(now+duration),0,1,events|32
            expected = (start,end,t,ti,ci,duration,g,gi,hit,cloaked,events)
        except OverflowError:
            expected = None
        for (k,_),x in zip(result._fields_,sentinel): setattr(result,k,x)
        ok = common(C.byref(b),now,dying,teleport_ok,cloak_ok,C.byref(result))
        assert bool(ok) == (expected is not None)
        assert result.values() == (sentinel if expected is None else expected)

    count = 0
    for now in (lo,lo+1,-1,0,8*U,hi-1,hi):
        profiles = [(clip(now-m+a),clip(now+m+b),clip(now-8*U+c),8*U,10*U,7*U,clip(now+1),5*U)
                    for a,b,c in product((-1,0,1),repeat=3)]
        profiles += [(lo,hi,lo,8*U,10*U,7*U,lo,5*U),
                     (hi,lo,hi,lo,hi,hi,hi,hi),
                     (now,hi,lo,hi,lo,lo,hi,lo)]
        profiles += [(now,now,clip(now-1),ti,ci,dur,clip(now+1),5*U)
                     for ti,ci,dur in ((lo,0,1),(hi,1,-1),(-3,-1,lo),(3,hi,hi))]
        for fields,hit,cloaked,dying,teleport_ok,cloak_ok in product(
                profiles,(-1,0,1),(-1,0,1,2),range(2),range(2),range(2)):
            common_case(Clocks(*fields,hit,cloaked,0),now,dying,teleport_ok,cloak_ok)
            count += 1
    print(count, 'boss common phase / signed edge / authority cases',flush=True)
    count = 0
    for now in range(7*U+1):
        b = Clocks(0,7*U,-8*U-1,8*U,10*U,7*U,0,5*U,0,1,0)
        assert common(C.byref(b),now,0,1,1,C.byref(result))
        assert bool(result.events&8) == (m < now < 7*U-m)
        count += 1
    for duration in (2*m,2*m+1,2*m+2,2*m+3,7*U):
        for now in (m,m+1,duration-m-1,duration-m):
            b = Clocks(0,duration,-8*U-1,8*U,10*U,duration,0,5*U,0,1,0)
            common_case(b,now,0,1,1)
            assert bool(result.events&8) == (m < now < duration-m)
            count += 1
    print(count, 'cloak middle-window raw-time cases (default complete)',flush=True)

    clock = (lo,lo+1,-1,0,1,5*U,hi-1,hi)
    intervals = (lo,-715827883,-715827882,-7,-1,0,1,5,7,5*U,715827882,715827883,hi)
    value, flags = L(),N()
    counts = [0,0,0]
    for last,interval in product(clock,intervals):
        expected = last-trunc(interval,2)
        assert bool(fire(last,interval,C.byref(value))) == inside(expected)
        if inside(expected): assert value.value == expected
        counts[0] += 1
        for now,permit in product(clock,range(2)):
            age = now-last
            assert bool(gate(now,last,interval,permit,C.byref(flags))) == inside(age)
            if inside(age): assert flags.value == ((2 if age>trunc(interval,2) else 1)|(4 if age>interval and permit else 0))
            counts[1] += 1
    for now,interval in product(clock,intervals):
        expected = now-trunc(3*interval,4)
        valid = inside(3*interval) and inside(expected)
        assert bool(fail(now,interval,C.byref(value))) == valid
        if valid: assert value.value == expected
        counts[2] += 1
    for interval in (1,2,3,4,5,7,3*U,4*U,5*U,5*U+1):
        assert fail(0,interval,C.byref(value))
        last = value.value
        edge=(interval+3)//4
        for now in (edge-1,edge,edge+1):
            assert gate(now,last,interval,1,C.byref(flags))
            assert bool(flags.value&4) == (now>edge)
    print(*counts,'fire adjustment / gate consumer / failure cases; 30 strict retry witnesses',flush=True)

    d = Death()
    def death_case(now,start):
        e,deadline = now-start,start+6*U
        valid = inside(e) and inside(deadline)
        assert bool(death(now,start,C.byref(d))) == valid
        if valid:
            roll = trunc(e,6)
            square = roll*roll//U
            expected = (e,roll,tuple(trunc(e,n) for n in (9,5,7)),
                        (square%U,roll%U,(roll-U//8)%U),
                        inside(square),now>deadline-0x2ae14,now>deadline)
            assert d.values() == expected
    count = 0
    times = (lo,lo+1,-71179704,-71179703,-1,0,1,217580,217581,6*U,6*U+1,
             71179703,71179704,hi-6*U,hi-6*U+1,hi)
    for now,start in product(times,repeat=2):
        death_case(now,start); count += 1
    for now in range(6*U+2):
        death_case(now,0); count += 1
    # Sample every low-16 input roll phase at three magnitudes including
    # the large discarded square. Both signs, all sampled roll residues.
    for high in (0,181,5460):
        for low in range(U):
            e=6*(high*U+low)
            if inside(e):
                death_case(e,0); death_case(-e,0); count += 2
    print(count,'death elapsed/deadline/overwritten-angle cases',flush=True)

    p = Pulse()
    count = 0
    phases = ((0,1),(1,1),(2,1),(3,1),(4,-1),(3,-1),(2,-1),(1,-1))
    for f,robot,timer,(delta,dr) in product(range(U//5+1),range(2),(0,10921),phases):
        step = U//12 if robot else 2*U//12
        n = max(0,(f-timer+step-1)//step)
        phase = delta if dr==1 else 8-delta
        want_delta,want_dir = phases[(phase+n)%8]
        assert pulse(C.byref(Pulse(timer,delta,dr,0)),f,robot,C.byref(p))
        assert p.values() == (timer-f+n*step,want_delta,want_dir,n)
        count += 1
    print(count,'shared render-pulse cases; all raw frame values',flush=True)
    for renders in (0,1,2,4):
        p = Pulse(0,0,1,0)
        advances = 0
        for tick in range(60):
            f=(tick+1)*U//60-tick*U//60
            for _ in range(renders):
                assert pulse(C.byref(p),f,1,C.byref(p))
                advances += p.advances
        assert advances == (renders*U+U//12-1)//(U//12)
        print(f'60 fixed simulation ticks, {renders} middle-phase robot draws/tick: {advances} pulse steps',flush=True)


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
    selection = parser.add_mutually_exclusive_group(required=True)
    selection.add_argument('--source', type=Path)
    selection.add_argument('--synthetic-only', action='store_true',
                           help='build and run all independent arithmetic and synthetic checks without a historical checkout')
    selection.add_argument('--structure-exe', type=Path, help='CI: run synthetic matrices with an existing build; no historical source required')
    parser.add_argument('--cc', default='gcc')
    parser.add_argument('--replay', action='store_true', help='also replay 18 earlier source probes')
    args = parser.parse_args()
    if args.replay and not args.source:
        parser.error('--replay requires --source')
    source = args.source.resolve() if args.source else None
    if source:
        source_contract(source)
    elif args.synthetic_only:
        print('Synthetic-only mode: historical source pins and replays are not checked', flush=True)
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        built = source is not None or args.synthetic_only
        exe = build(args.cc, folder) if built else args.structure_exe.resolve()
        matrix(exe, folder)
        consumer_matrix(exe, folder)
        if built:
            clock_matrix(folder/'ai.so')
            timestamp_matrix(folder/'ai.so')
            boss_clock_matrix(folder/'ai.so')
            from verify_d1_clock_vector_boundaries import matrix as clock_vector_matrix
            clock_vector_matrix(folder/'ai.so', folder/'math.so')
        if built:  # CI separately runs the full streaming-positions suite.
            for test in (portal_self_test,boss_self_test,ai_index_self_test,morph_state_self_test):
                test(exe)
        if args.replay:
            replay(source,folder,args.cc)
    print('AI snapshot audit passed; no production write authorization')


if __name__ == '__main__':
    main()
