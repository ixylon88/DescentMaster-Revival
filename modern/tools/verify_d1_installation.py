#!/usr/bin/env python3
"""Check installation-bound integrated D1 diagnostics; optional private cross-check."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path, PurePosixPath
import re
import struct
import subprocess
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import FIXED_END, probe
from verify_d1_actor_resources import WEAPON, CLIP
from verify_d1_archive_positions import key
from verify_d1_integrated_resources import valid_pig
from verify_d1_streaming_positions import fixture, rotation_bounds, rotation_input, linear_input, ordinary_contact_input, special_contact_input, sphere_contact_input, weapon_contact_input, weapon_drift_input, U

REPORT = re.compile(r'resolution=(\d+) mission=(\d+) level=(\d+) source=(\d+) '
                    r'checked=(\d+) candidate=(\d+) pending=(\d+) structure=(\d+) '
                    r'spatial=(\d+) section=([^\n]+)\n')
DIRECT = re.compile(r'candidate=(\d+) pending=(\d+) structure=(\d+) spatial=(\d+)\n')


def run(exe, save, root):
    p = subprocess.run([str(exe), '--validate-installation', str(save), str(root)],
                       capture_output=True, text=True)
    m = REPORT.fullmatch(p.stdout)
    assert m and not p.stderr, 'invalid installation diagnostic'
    vals = tuple(map(int, m.groups()[:-1])) + (m.group(10),)
    assert vals[6] == 3 and p.returncode == (3 if vals[5] == 1 else 1)
    assert bool(vals[4]) == (vals[0] == 5)
    return vals


def direct(exe, save, pig, level, entry=None):
    args = [str(exe), '--validate-integrated-candidate', str(save), str(pig), str(level)]
    if entry:
        args.append(entry)
    p = subprocess.run(args, capture_output=True, text=True)
    m = DIRECT.fullmatch(p.stdout)
    assert m and not p.stderr
    return tuple(map(int, m.groups()))


def header(data, level=1, mission=b'', between=0):
    out = bytearray(data)
    struct.pack_into('<I9sii', out, 5028, between, mission, level, level+1)
    out[0x13e6] = level & 255
    return out


def countdown_fixture(turbo, destroyed, reactor=True, *, elapsed=0, difficulty=0,
                      seconds=30, rotation=(0,0,0)):
    """One segment, three objects, no walls, doors, or triggers."""
    raw, _, rdl, _, _, _ = fixture(reactor=reactor)
    data = header(raw)
    struct.pack_into('<I', data, 0x1433, difficulty)
    struct.pack_into('<I', data, 0x143b, turbo)
    timer = FIXED_END+4+3*264+12+36
    struct.pack_into('<Ii', data, timer, destroyed, seconds)
    # A physical local player for the rotation-consumer tests.
    player = FIXED_END+4
    data[player+11] = 1
    struct.pack_into('<i', data, player+118, U)
    struct.pack_into('<iii', data, player+130, *rotation)
    if reactor:
        struct.pack_into('<i', data, timer+8+4+42+4+20, elapsed)
    return bytes(data), rdl


def ordinary_rotation_fixture(**kwargs):
    raw, _, rdl, _, _, _ = fixture()
    return bytes(rotation_input(header(raw), **kwargs)), rdl


def ordinary_linear_fixture(**kwargs):
    raw, _, rdl, _, _, _ = fixture()
    return bytes(linear_input(header(raw), **kwargs)), rdl


def ordinary_contact_fixture(**kwargs):
    raw, _, rdl = ordinary_contact_input(**kwargs)
    return bytes(header(raw)), rdl


def special_contact_fixture(**kwargs):
    raw, _, rdl = special_contact_input(**kwargs)
    return bytes(header(raw)), rdl


def sphere_contact_fixture(**kwargs):
    raw, _, rdl = sphere_contact_input(**kwargs)
    return bytes(header(raw)), rdl


def weapon_contact_fixture(**kwargs):
    raw, _, rdl = weapon_contact_input(**kwargs)
    return bytes(header(raw)), rdl


def weapon_drift_fixture(**kwargs):
    raw, _, rdl = weapon_drift_input(**kwargs)
    return bytes(header(raw)), rdl


def timing_witness():
    """Source-derived integer model only, not a game-frame simulation."""
    # LASER.C: a loop whose initial deadline is one maximum FrameTime
    # behind GameTime (no reset, no break, resources remain available).
    gap = U//5
    normal_wait, rapid_wait = U//4, U//25
    assert (gap//normal_wait+1, gap//rapid_wait+1) == (1, 6)
    assert list(range(0, gap+1, rapid_wait))[-1] == 13105
    # GAME.C: copy the doubled value before clamping. FUELCEN.C uses
    # that unclamped value, so crossing and even addition bounds differ.
    elapsed = 9830
    normal_real, turbo_real = elapsed, 2*elapsed
    clamp = lambda v: min(U//5, max(U//150, v))
    assert (clamp(normal_real), clamp(turbo_real)) == (9830, 13107)
    threshold = 30*U
    old = threshold-15000
    assert old+normal_real < threshold <= old+turbo_real
    limit = (1 << 31)-1
    old = limit-normal_real
    assert old+normal_real == limit < old+turbo_real
    print('Timing model: 1 vs 6 deadlines; FrameTime 9830/13107, RealFrameTime 9830/19660; threshold and signed-add witnesses')


def hog(entry, rdl):
    return b'DHF'+entry.encode().ljust(13, b'\0')+struct.pack('<I', len(rdl))+rdl


def translated(rdl, dx):
    out = bytearray(rdl)
    mine, = struct.unpack_from('<I', rdl, 8)
    n, = struct.unpack_from('<H', rdl, mine+1)
    for i in range(n):
        at = mine+5+12*i
        x, = struct.unpack_from('<i', out, at)
        struct.pack_into('<i', out, at, x+dx)
    return out


def contents(root):
    return {p.name: p.read_bytes() for p in root.iterdir() if p.is_file()}


def synthetic(exe):
    timing_witness()
    save, _, rdl, _, _, _ = fixture()
    data = header(save)
    pig = valid_pig()
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        game, other = root/'selected', root/'other'
        game.mkdir(); other.mkdir()
        s = root/'save.sg0'; s.write_bytes(data)
        p = game/'DESCENT.PIG'
        base = game/'DESCENT.HOG'
        l = game/'LEVEL01.RDL'
        p.write_bytes(pig); base.write_bytes(hog('LEVEL01.RDL', rdl))
        stats = Counter()

        def trial(resolution, source, candidate, structure=1, spatial=0, section='not checked', mission=0, level=0):
            before = (s.read_bytes(), contents(game), contents(other))
            r = run(exe, s, game)
            assert r == (resolution, mission, level, source, int(resolution==5), candidate,
                         3, structure, spatial, section), r
            assert (s.read_bytes(), contents(game), contents(other)) == before
            stats['trials'] += 1
            stats['accepted incomplete' if candidate == 1 else 'held'] += 1

        def accepted(source, level, entry=None):
            trial(5, source, 1, 0, 1, 'end of file')
            assert direct(exe,s,p,level,entry) == (1,3,0,1)
            stats['direct comparisons'] += 1

        accepted(3, base, 'LEVEL01.RDL')
        l.write_bytes(rdl)
        accepted(1, l)
        # Complete, syntactically correct in-level saves: test the
        # profile independently of geometry and game-directory identity.
        for game_id, paint, texture, section in (
                (1, 0, 0, 'nonzero session ID'),
                (0xffffffff, 0x00bada55, 0, 'nonzero session ID'),
                (0, 0x00bada55, 0, 'active robot painting'),
                (0, 0x00bada55, 0xffffffff, 'active robot painting'),
                (0, 0x80bada55, 0xffffffff, None),
                (0, 1, 0x80000000, None),
                (0, 0, 0xffffffff, None)):
            mutant = bytearray(data)
            struct.pack_into('<III', mutant, len(mutant)-24, game_id, 0, paint)
            struct.pack_into('<I', mutant, len(mutant)-12, texture)
            s.write_bytes(mutant)
            if section:
                trial(5, 1, 2, 3, 0, section)
                assert direct(exe, s, p, l) == (2, 3, 3, 0)
                stats['footer profile holds'] += 1
            else:
                accepted(1, l)
                stats['inactive paint values accepted incomplete'] += 1
        s.write_bytes(data)
        # With unmodified resources and every stored difficulty, the
        # full 32-bit Lunacy field is a profile hold, not a bad layout.
        for difficulty in range(5):
            ordinary = bytearray(data)
            struct.pack_into('<I', ordinary, 0x1433, difficulty)
            s.write_bytes(ordinary)
            accepted(1, l)
            for value in (1, 2, 0x80000000, 0xffffffff):
                mutant = bytearray(ordinary)
                struct.pack_into('<I', mutant, len(mutant)-4, value)
                s.write_bytes(mutant)
                trial(5, 1, 2, 3, 0, 'active Lunacy')
                assert direct(exe, s, p, l) == (2, 3, 3, 0)
                stats['Lunacy profile holds'] += 1
        # Controlled witness: identical PIG and object, two difficulty
        # rows. The potential life-death branch can dereference a
        # physical parent only when the selected strength is positive.
        # This is a C89 predicate comparison, not a simulated frame.
        witness = bytearray(data)
        pos = FIXED_END+4+264
        witness[pos:pos+264] = bytes(264)
        witness[pos+4:pos+6] = bytes((11, 29))
        struct.pack_into('<Hiii', witness, pos+16, 65535, U//2, U//2, U//2)
        struct.pack_into('<H', witness, pos+160, 350)
        meta = bytearray(pig)
        row = WEAPON+115*29
        meta[row+7] = 69
        struct.pack_into('<i', meta, row+109, 1)
        struct.pack_into('<5i', meta, row+45, 0, 0, 0, 0, 1)
        struct.pack_into('<iiiIh', meta, CLIP+82*69, 100, 1, 1, 0, -1)
        p.write_bytes(meta)
        s.write_bytes(witness)
        accepted(1, l)
        struct.pack_into('<I', witness, 0x1433, 4)
        s.write_bytes(witness)
        trial(5, 1, 2, 8, 0, 'object life death payload')
        assert direct(exe, s, p, l) == (2, 3, 8, 0)
        struct.pack_into('<I', witness, 0x1433, 0)
        struct.pack_into('<I', witness, len(witness)-4, 1)
        s.write_bytes(witness)
        trial(5, 1, 2, 3, 0, 'active Lunacy')
        assert direct(exe, s, p, l) == (2, 3, 3, 0)
        stats['difficulty-dependent life-death witness'] += 3
        p.write_bytes(pig)
        s.write_bytes(data)
        # Exact magic only; low-word matches, high-word mismatches and
        # mere truth values are not active. Exercise both fields jointly.
        for rapid, ghost, section in (
                (0x00bada55, 0, 'active rapid fire'),
                (0, 0x00bada55, 'active Ghosty mode'),
                (0x00bada55, 0x00bada55, 'active Ghosty mode'),
                (0x80bada55, 0x80bada55, None),
                (0x0000da55, 0x0000da55, None),
                (1, 0xffffffff, None),
                (0xffffffff, 1, None)):
            mutant = bytearray(data)
            struct.pack_into('<I', mutant, len(mutant)-20, rapid)
            struct.pack_into('<I', mutant, len(mutant)-8, ghost)
            s.write_bytes(mutant)
            if section:
                trial(5, 1, 2, 3, 0, section)
                assert direct(exe, s, p, l) == (2, 3, 3, 0)
                stats['physics/rapid profile holds'] += 1
            else:
                accepted(1, l)
                stats['inactive magic controls'] += 1
        # The turbo word is truth-tested, but only the destroyed type-3
        # station consumes the unbounded pre-clamp time in this snapshot.
        for reactor in (False, True):
            for destroyed in (0, 1, 0x80000000):
                for turbo in (0, 1, 2, 0x80000000, 0xffffffff):
                    mutant, level = countdown_fixture(turbo, destroyed, reactor)
                    s.write_bytes(mutant)
                    l.write_bytes(level)
                    if reactor and destroyed and turbo:
                        trial(5, 1, 2, 3, 0, 'turbo reactor countdown')
                        assert direct(exe, s, p, l) == (2, 3, 3, 0)
                        stats['turbo countdown holds'] += 1
                    else:
                        accepted(1, l)
                        stats['turbo/countdown controls'] += 1
        # Both selected-installation and direct paths consume the shared
        # reference predicate before the later turbo profile hold.
        for difficulty in range(5):
            upper = (50-5*difficulty)*U+((1 << 31)-1)//16
            for elapsed, destroyed, turbo, reject in (
                    (-436*U-1, 1, 0, True), (-436*U, 1, 0, False),
                    (-1, 1, 0, False), (upper, 1, 0, False),
                    (upper+1, 1, 0, True), (upper+1, 0, 0, False),
                    (upper+1, 1, 1, True)):
                mutant, level = countdown_fixture(turbo, destroyed, elapsed=elapsed,
                                                  difficulty=difficulty)
                s.write_bytes(mutant)
                l.write_bytes(level)
                if reject:
                    trial(5, 1, 2, 7, 0, 'reactor station timer arithmetic')
                    assert direct(exe, s, p, l) == (2, 3, 7, 0)
                    stats['station timer holds'] += 1
                else:
                    accepted(1, l)
                    stats['station timer controls'] += 1
        # Exact signed ends, independent axes, and earlier-than-turbo
        # precedence on both common candidate paths.
        def rotation_trial(seconds, rotation, destroyed=1, turbo=0, reactor=True,
                           reject=False):
            mutant, level = countdown_fixture(turbo, destroyed, reactor,
                                              seconds=seconds, rotation=rotation)
            s.write_bytes(mutant)
            l.write_bytes(level)
            if reject:
                trial(5, 1, 2, 7, 0, 'reactor rotation arithmetic')
                assert direct(exe, s, p, l) == (2, 3, 7, 0)
                stats['reactor rotation holds'] += 1
            else:
                accepted(1, l)
                stats['reactor rotation controls'] += 1
        for seconds in (30,-32751):
            lo,hi = rotation_bounds(seconds)
            for value in (lo-1,lo,hi,hi+1):
                reject = not lo<=value<=hi
                rotation_trial(seconds,(value,-(1 << 31),0),reject=reject)
                rotation_trial(seconds,(0,(1 << 31)-1,value),reject=reject)
        rotation_trial(30,((1 << 31)-1,0,0),turbo=1,reject=True)
        rotation_trial(30,((1 << 31)-1,0,-(1 << 31)),destroyed=0)
        rotation_trial(30,((1 << 31)-1,0,-(1 << 31)),reactor=False)
        for kwargs,section,code in (
                ({'mass':0},'player rotation mass reciprocal',7),
                ({'mass':2},'player rotation mass reciprocal',7),
                ({'mass':-2},'player rotation mass profile',3),
                ({'mass':3},None,0),
                ({'mass':0,'flags':0},None,0),
                ({'drag':429496730},'player rotation drag arithmetic',7),
                ({'drag':26215},'player rotation damping profile',3),
                ({'drag':26214},None,0),
                ({'mass':3,'thrust':(100000,0,0)},'player rotation acceleration arithmetic',7),
                ({'velocity':((1<<31)-1,0,0),'thrust':(1,0,0)},'player rotation integration arithmetic',7),
                ({'velocity':(2146990032,0,0),'thrust':(100000,0,0)},None,0),
                ({'velocity':(2146990033,0,0),'thrust':(100000,0,0)},'player rotation integration arithmetic',7),
                ({'velocity':(0,0,0),'drag':429496730},None,0),
                ({'movement':0,'mass':0,'drag':429496730},None,0)):
            mutant,level=ordinary_rotation_fixture(**kwargs)
            s.write_bytes(mutant)
            l.write_bytes(level)
            if section:
                trial(5,1,2,code,0,section)
                assert direct(exe,s,p,l)==(2,3,code,0)
                stats['ordinary rotation holds']+=1
            else:
                accepted(1,l)
                stats['ordinary rotation controls']+=1
        # Matrix multiplication envelope: hold the insufficient profile,
        # not every representable angle wrap or dormant orientation word.
        ma=(1<<31)-1
        for kwargs,reject in (
                ({'orientation':(ma,0,0,0,0,0,0,0,0)},True),
                ({'orientation':(0,0,0,0,0,0,ma//2,0,0),'bank':0},False),
                ({'orientation':(ma//2+1,0,0,0,0,0,0,0,0),'bank':0},True),
                ({'orientation':(ma//2,0,0,0,0,0,0,0,0),'bank':-32768},True),
                ({'orientation':(ma//2,0,0,0,0,0,0,0,0),'flags':0x41},True),
                ({'orientation':(ma//2,0,0,0,0,0,0,0,0),'flags':1,'drag':0},True),
                ({'orientation':(0,0,0,0,0,0,ma//2,0,0),'flags':0,'drag':0},False),
                ({'orientation':(ma,)*9,'velocity':(0,0,0),'bank':-32768},False),
                ({'orientation':(ma,)*9,'pending':True},False),
                ({'orientation':(ma,)*9,'slot':1},False),
                ({'orientation':(U,0,0,0,U,0,0,0,U),'bank':-32768,
                  'velocity':(-(1<<31),ma,ma),'flags':1,'drag':0},False)):
            mutant,level=ordinary_rotation_fixture(**kwargs)
            s.write_bytes(mutant)
            l.write_bytes(level)
            if reject:
                trial(5,1,2,3,0,'player orientation multiplication profile')
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['orientation profile holds']+=1
            else:
                accepted(1,l)
                stats['orientation profile controls']+=1
        for kwargs,code,section in (
                ({'orientation':(0,)*9},7,'player orientation zero forward'),
                ({'orientation':(U,0,0,0,U,0,0,0,0),'velocity':(6,0,0),'drag':0},3,'player orientation forward profile'),
                ({'orientation':(0,0,0,ma,ma,0,0,0,1),'flags':0,'drag':0},3,'player orientation normalization range'),
                ({'orientation':(0,0,0,0,0,0,0,U,0),'drag':0},0,None),
                ({'orientation':(0,0,0,0,U,0,0,U,0),'drag':0},0,None),
                ({'orientation':(U,0,0,U//8,U,0,0,0,U),'velocity':(6,0,0),'drag':0},0,None),
                ({'orientation':(U,0,0,U//8+1,U,0,0,0,U),'velocity':(6,0,0),'drag':0},3,'player orientation forward profile'),
                ({'orientation':(0,)*9,'velocity':(0,0,0)},0,None)):
            mutant,level=ordinary_rotation_fixture(**kwargs)
            s.write_bytes(mutant); l.write_bytes(level)
            if code:
                trial(5,1,2,code,0,section)
                assert direct(exe,s,p,l)==(2,3,code,0)
                stats['orientation normalization holds']+=1
            else:
                accepted(1,l)
                stats['orientation normalization controls']+=1
        for kwargs,code,section in (
                ({'drag':-2147418112},7,'player linear drag arithmetic'),
                ({'drag':U+1},3,'player linear damping profile'),
                ({'mass':0},7,'player linear mass reciprocal'),
                ({'mass':-2},3,'player linear mass profile'),
                ({'mass':3,'thrust':(100000,0,0)},7,'player linear acceleration arithmetic'),
                ({'velocity':(2146596817,0,0),'thrust':(100000,0,0)},7,'player linear integration arithmetic'),
                ({'drag':0,'velocity':(U,0,0),'position':(ma-13106,U//2,U//2)},7,'player linear destination arithmetic'),
                ({'drag':U,'flags':0,'velocity':(U,0,0),'position':(ma-5000,U//2,U//2)},3,'player linear destination profile'),
                ({'drag':U,'mass':U,'velocity':(ma,0,0)},0,None),
                ({'drag':26215},0,None),
                ({'drag':0,'mass':0,'thrust':(ma,0,0)},0,None),
                ({'flags':0,'mass':0},0,None),
                ({'velocity':(2146596816,0,0),'thrust':(100000,0,0)},0,None),
                ({'pending':True,'drag':ma,'mass':0},0,None),
                ({'slot':1,'drag':ma,'mass':0},0,None)):
            mutant,level=ordinary_linear_fixture(**kwargs)
            s.write_bytes(mutant); l.write_bytes(level)
            if code:
                trial(5,1,2,code,0,section)
                assert direct(exe,s,p,l)==(2,3,code,0)
                stats['ordinary linear holds']+=1
            else:
                accepted(1,l)
                stats['ordinary linear controls']+=1
        for kwargs,code,section in (
                ({'radius':-1,'velocity':(U,0,0)},3,'player FVI radius profile'),
                ({'radius':ma,'drag':0,'position':(U+2,U//2,U//2),
                  'velocity':(-U,0,0)},7,'player FVI start mask arithmetic'),
                ({'radius':ma,'drag':0,'velocity':(4*U,0,0)},7,'player FVI destination mask arithmetic'),
                ({'radius':ma-1000000,'drag':U,'flags':0,
                  'velocity':(1000*U,0,0)},3,'player FVI mask profile'),
                ({'radius':0,'drag':0,'velocity':(4*U,0,0)},0,None),
                ({'radius':U,'drag':0,'velocity':(4*U,0,0)},0,None),
                ({'radius':-1,'drag':0,'velocity':(1,0,0)},0,None),
                ({'radius':-1,'pending':True,'velocity':(U,0,0)},0,None)):
            mutant,level=ordinary_linear_fixture(**kwargs)
            s.write_bytes(mutant); l.write_bytes(level)
            if code:
                trial(5,1,2,code,0,section)
                assert direct(exe,s,p,l)==(2,3,code,0)
                stats['player FVI mask holds']+=1
            else:
                accepted(1,l)
                stats['player FVI mask controls']+=1
        for kwargs,hold in (({},True),({'velocity_y':0},False),({'external':True},False),
                            ({'radius':U},'special'),({'radius':0},True)):
            mutant,level=ordinary_contact_fixture(**kwargs)
            s.write_bytes(mutant); l.write_bytes(level)
            if hold:
                trial(5,1,2,3,0,'player FVI '+('special' if hold=='special' else 'ordinary')+' contact profile')
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['reclassified special control hold' if hold=='special' else 'ordinary contact holds']+=1
            else:
                accepted(1,l)
                stats['ordinary contact controls']+=1
        for kwargs,section in (({},'player FVI special undefined parameters'),
                               ({'velocity_y':6},'player FVI special undefined parameters'),
                               ({'velocity_y':U},None),({'external':True},None),
                               ({'radius':0},None),
                               ({'velocity_y':U,'radius':(1<<31)//15+1},'player FVI special contact profile')):
            mutant,level=special_contact_fixture(**kwargs)
            s.write_bytes(mutant); l.write_bytes(level)
            if section:
                trial(5,1,2,3,0,section)
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['special contact holds']+=1
            else:
                accepted(1,l)
                stats['special contact controls']+=1
        for kwargs,section in (({},'player FVI object sphere profile'),
                               ({'attack':1},None),({'attack':255},None),
                               ({'target_size':(1<<31)-1},'player FVI object radius profile'),
                               ({'behind':True},None),({'target_pending':True},None),
                               ({'target_kind':6},None),
                               ({'target_first':True},'player FVI object sphere profile')):
            mutant,level=sphere_contact_fixture(**kwargs)
            installed=bytearray(pig)
            installed[38444+297]=kwargs.get('attack',0)
            p.write_bytes(installed); s.write_bytes(mutant); l.write_bytes(level)
            if section:
                trial(5,1,2,3,0,section)
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['object sphere holds']+=1
            else:
                accepted(1,l)
                stats['object sphere controls']+=1
        p.write_bytes(pig)
        deadline=2*U-13107
        for kwargs,section in (({},None),({'game_time':deadline},None),
                               ({'game_time':deadline+1},'player FVI object sphere profile'),
                               ({'signature_match':False},'player FVI object sphere profile'),
                               ({'creation':(1<<31)-1},'player FVI weapon relation profile'),
                               ({'creation':(1<<31)-1,'target_pending':True},None),
                               ({'creation':(1<<31)-1,'weapon_id':0},None),
                               ({'game_time':(1<<31)-1},'player FVI weapon relation profile'),
                               ({'target_first':True,'creation':(1<<31)-1},'player FVI weapon relation profile'),
                               ({'game_time':deadline+1,'target_size':U},None)):
            mutant,level=weapon_contact_fixture(**kwargs)
            s.write_bytes(mutant); l.write_bytes(level)
            if section:
                trial(5,1,2,3,0,section)
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['weapon relation holds']+=1
            else:
                accepted(1,l)
                stats['weapon relation controls']+=1
        for kwargs,section in (({},'weapon FVI object sphere profile'),
                               ({'attack':1},None),({'target_kind':8},'weapon FVI object sphere profile'),
                               ({'target_kind':7},None),({'target_kind':5,'siblings':True},None),
                               ({'target_kind':5,'siblings':True,'target_id':16},'weapon FVI object sphere profile'),
                               ({'target_kind':5,'target_parent':True,'target_id':16,'creation':(1<<31)-1},
                                'weapon FVI object relation profile'),
                               ({'mover_id':16,'player_size':200*U,'game_time':3*U,'target_size':U},None),
                               ({'homing':1},None),({'resource_thrust':1},None),
                               ({'target_first':True},'weapon FVI object sphere profile')):
            mutant,level=weapon_drift_fixture(**kwargs)
            installed=bytearray(pig)
            installed[38444+297]=kwargs.get('attack',0)
            wid=kwargs.get('mover_id',0)
            installed[57832+115*wid+19]=kwargs.get('homing',0)
            struct.pack_into('<i',installed,57832+115*wid+93,kwargs.get('resource_thrust',0))
            p.write_bytes(installed); s.write_bytes(mutant); l.write_bytes(level)
            if section:
                trial(5,1,2,3,0,section)
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['moving weapon holds']+=1
            else:
                accepted(1,l)
                stats['moving weapon controls']+=1
        for kwargs,section in (
                ({'mover_drag':1},'weapon FVI object sphere profile'),
                ({'mover_drag':U},None),
                ({'mover_drag':1,'mover_flags':64,'mover_mass':2},'weapon linear mass reciprocal'),
                ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'mover_pending':True},None),
                ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'target_first':True},
                 'weapon linear mass reciprocal'),
                ({'resource_thrust':1,'resource_speed':(0,-1,4*U,0,0),'difficulty':1},
                 'weapon controller speed cap profile'),
                ({'resource_thrust':1,'resource_speed':(0,-1,4*U,0,0),'difficulty':2},
                 'weapon FVI object sphere profile'),
                ({'resource_thrust':1,'resource_speed':(0,-1,4*U,0,0),'difficulty':3},None),
                ({'resource_thrust':1,'mover_drag':1,'mover_flags':64,'mover_thrust':(U,0,0)},
                 'weapon FVI object sphere profile'),
                ({'resource_thrust':1,'mover_drag':0,'mover_flags':64,'mover_thrust':(U,0,0)},None)):
            mutant,level=weapon_drift_fixture(**kwargs)
            installed=bytearray(pig)
            wid=kwargs.get('mover_id',0)
            struct.pack_into('<i',installed,57832+115*wid+93,kwargs.get('resource_thrust',0))
            struct.pack_into('<5i',installed,57832+115*wid+65,*kwargs.get('resource_speed',(0,)*5))
            p.write_bytes(installed); s.write_bytes(mutant); l.write_bytes(level)
            if section:
                trial(5,1,2,3,0,section)
                assert direct(exe,s,p,l)==(2,3,3,0)
                stats['weapon speed/linear holds']+=1
            else:
                accepted(1,l)
                stats['weapon speed/linear controls']+=1
        p.write_bytes(pig)
        # A complete active snapshot has the new hold; malformed data
        # must retain earlier, more specific validation diagnostics.
        active, level = countdown_fixture(1, 1)
        l.write_bytes(level)
        bad = bytearray(active)
        struct.pack_into('<i', bad, FIXED_END+4+3*264+12+36+4, -32752)
        for mutant, code, section in (
                (active[:-1], 4, 'v7 footer'),
                (active+b'\0', 6, 'end of file'),
                (bad, 7, 'reactor countdown arithmetic')):
            s.write_bytes(mutant)
            trial(5, 1, 2, code, 0, section)
            assert direct(exe, s, p, l) == (2, 3, code, 0)
            stats['turbo earlier diagnostic precedence'] += 1
        s.write_bytes(data)
        l.write_bytes(translated(rdl, U//8))
        # Same mission, counts and plausible geometry, different level bytes.
        assert l.read_bytes()!=rdl
        accepted(1, l)
        stats['nonidentical but plausible level accepted incomplete'] += 1
        l.write_bytes(translated(rdl, 10*U))
        trial(5, 1, 3, 0, 3, 'end of file')
        l.write_bytes(b'bad')
        trial(4, 0, 2, level=4)
        l.unlink()
        p.unlink()
        (other/'DESCENT.PIG').write_bytes(pig)
        (other/'DESCENT.HOG').write_bytes(base.read_bytes())
        trial(5, 3, 2, 8, 0, 'PIG metadata')
        p.write_bytes(b'bad')
        trial(5, 3, 2, 8, 0, 'PIG metadata')
        p.write_bytes(pig)
        s.write_bytes(header(save,2))
        trial(4, 0, 2, level=6)
        base.unlink()
        s.write_bytes(data)
        trial(4, 0, 2, level=8)
        base.write_bytes(hog('LEVELS1.RDL',rdl))
        s.write_bytes(header(save,-1))
        accepted(3, base, 'LEVELS1.RDL')
        s.write_bytes(header(save,1,b'CUSTOM'))
        trial(2, 0, 2, mission=4, level=1)
        msn = game/'CUSTOM.MSN'
        msn.write_text('name = Fixture\ntype = normal\nnum_levels = 1\nROOM.RDL\nhog = ALT.HOG\n', encoding='ascii')
        alt = game/'ALT.HOG'
        alt.write_bytes(hog('ROOM.RDL',rdl))
        base.write_bytes(hog('ROOM.RDL',translated(rdl,10*U)))
        accepted(2, alt, 'ROOM.RDL')
        room = game/'ROOM.RDL'
        room.write_bytes(rdl)
        accepted(1, room)
        room.unlink()
        alt.write_bytes(b'bad')
        trial(4, 0, 2, level=5)
        alt.write_bytes(hog('OTHER.RDL',rdl))
        trial(5, 3, 3, 0, 3, 'end of file')
        base.write_bytes(hog('ROOM.RDL',rdl))
        accepted(3, base, 'ROOM.RDL')
        alt.write_bytes(hog('ROOM.RDL',rdl)+hog('ROOM.RDL',rdl)[3:])
        trial(4, 0, 2, level=7)
        s.write_bytes(header(save,1,between=1))
        trial(3,0,2,level=1)
        s.write_bytes(header(save,1,b'../BAD'))
        trial(2,0,2,mission=3,level=1)
        s.write_bytes(b'DGSS')
        trial(2,0,2,mission=2,level=1)
        print('Synthetic installation diagnostics:', dict(stats))


def archive_groups(archive):
    # Test each actual directory containing conventional assets separately.
    # Never union resources across roots or infer installation from a pass.
    # Case aliases in disposable folders emulate native DOS file names.
    groups, saves = {}, {}
    for name, data in archive_entries(archive, lambda n: bool(re.search(r'\.(pig|hog|rdl|msn|sg[0-9])$',n,re.I))):
        if re.search(r'\.sg[0-9]$',name,re.I):
            matches = probe(data)
            if len(matches)==1 and matches[0] is not None:
                saves[hashlib.sha256(data).digest()] = data
            continue
        k = PurePosixPath(key(name))
        group = groups.setdefault(str(k.parent), {})
        if k.name in group and group[k.name][1]!=data:
            raise ValueError('case-insensitive resource collision')
        group[k.name] = (PurePosixPath(name.replace('\\','/')).name, data)
    return groups, saves


def materialize_group(game, group):
    for name, data in group.values():
        for alias in {name,name.upper(),name.lower()}:
            (game/alias).write_bytes(data)


def check_group(game, group):
    for name, data in group.values():
        for alias in {name,name.upper(),name.lower()}:
            assert (game/alias).read_bytes()==data


def reference(exe, archive):
    groups, saves = archive_groups(archive)
    stats = Counter()
    accepted = Counter()
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        s = root/'save.sg0'
        for group in groups.values():
            if 'descent.pig' not in group:
                continue
            stats['directories with conventional PIG']+=1
            with tempfile.TemporaryDirectory(dir=root) as folder:
                game = Path(folder)
                materialize_group(game, group)
                for digest,data in saves.items():
                    s.write_bytes(data)
                    result=run(exe,s,game)
                    stats['directory/save comparisons']+=1
                    stats['accepted incomplete' if result[5]==1 else 'held']+=1
                    if result[5]==1:
                        accepted[digest] += 1
                    else:
                        stats['hold resolution/candidate/structure '+str((result[0], result[5], result[7]))]+=1
                    assert s.read_bytes()==data
                check_group(game, group)
        stats['unique exact layout saves']=len(saves)
        stats['unique saves with at least one accepted directory']=len(accepted)
        stats['unique saves with more than one accepted directory']=sum(n>1 for n in accepted.values())
        for digest,data in saves.items():
            if digest in accepted:
                continue
            name=data[5032:5041].split(b'\0')[0].decode('ascii',errors='replace').casefold()
            descriptor=name+'.msn'
            if name and not any(descriptor in g for g in groups.values() if 'descent.pig' in g):
                stats['unaccepted named saves with no descriptor in a PIG directory']+=1
                if any(descriptor in g for g in groups.values()):
                    stats['of these with descriptor elsewhere in archive']+=1
        print('Private same-directory cross-check (not installation provenance):',dict(stats))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('--archive',type=Path)
    args=parser.parse_args()
    synthetic(args.exe.resolve())
    if args.archive:
        reference(args.exe.resolve(),args.archive)
