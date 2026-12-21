#!/usr/bin/env python3
"""Exercise the integrated C89 position diagnostic with synthetic/private inputs."""
import argparse
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from inspect_d1_layout import AI_BYTES, FIXED_END, MAP_BYTES, FOOTER_BYTES
from verify_d1_saved_points import Inputs, inspect
from verify_d1_points import load

U = 65536


def pig_fixture(submodels=(1,)):
    # All declared robots reference model zero, including zero-gun
    # types. Supply actual disjoint point definitions and a rooted
    # parent tree, not an EOF-only model that cannot materialize.
    base = 61754
    payload = base + 734*len(submodels)
    directory = payload + 22*sum(submodels) + 6640
    pig = bytearray(directory+8)
    for off, val in ((0, directory), (4, 584), (38440, 24),
                     (57828, 30), (61282, 28), (61750, len(submodels))):
        struct.pack_into('<I', pig, off, val)
    for i in range(800):
        struct.pack_into('<i', pig, 1608+26*i+22, -1)
    for i in range(70):
        struct.pack_into('<I', pig, 22916+82*i, 0xffffffff)
    for i in range(30):
        struct.pack_into('<H', pig, 36464+66*i, 65535)
    for i, count in enumerate(submodels):
        desc = base+734*i
        struct.pack_into('<II', pig, desc, count, 22*count)
        pig[desc+452] = 255
        for j in range(count):
            struct.pack_into('<I', pig, desc+12+4*j, 22*j)
            # DEFP_START, one point, first=j, pad, zero vector, EOF.
            struct.pack_into('<4H', pig, payload+22*j, 7, 1, j, 0)
        payload += 22*count
    assert payload+6640 == directory
    return pig


def bitmap_fixture():
    data = pig_fixture()
    d, = struct.unpack_from('<I', data)
    struct.pack_into('<170i', data, d-6640+160, *([-1]*170))
    struct.pack_into('<I', data, d, 3)
    for i in range(1800):
        struct.pack_into('<H', data, d-3600+2*i, i)
    struct.pack_into('<H', data, d-3600, 65535)  # zero ignores Xlat
    data.extend(bytes(3*17+4096))
    for j,(w,h) in enumerate(((64,64),(8,4),(0,0))):
        data[d+8+17*j+9:d+8+17*j+11] = bytes((w,h))
    for clip in (0,2,69):
        struct.pack_into('<iii',data,22912+82*clip,100,3,1)
    struct.pack_into('<h',data,38444+116,-1)
    return data


def fixture(segments=1, reactor=False, *, cube_size=U, external_side=None):
    # Packed v25 RDL: a chain of cubes sharing real global face IDs.
    assert 0 <= int(reactor) <= segments
    d = cube_size
    cube = ((0, 0, d), (d, 0, d), (d, d, d), (0, d, d),
            (0, 0, 0), (d, 0, 0), (d, d, 0), (0, d, 0))
    assert external_side is None or segments == 1 and 0 <= external_side < 6
    vertices, vertex_ids, records = [], {}, []
    for seg in range(segments):
        ids = []
        for x, y, z in cube:
            point = x + seg*d, y, z
            if point not in vertex_ids:
                vertex_ids[point] = len(vertices)
                vertices.append(point)
            ids.append(vertex_ids[point])
        children = {}
        if external_side is not None:
            children[external_side] = 65534
        if seg:
            children[1] = seg-1
        if seg+1 < segments:
            children[3] = seg+1
        special = bytes([3, 0]) + struct.pack('<H', seg) if seg < int(reactor) else b''
        mask = sum(1 << side for side in children) | (64 if special else 0)
        records.append(bytes([mask]) +
                       b''.join(struct.pack('<H', children[i]) for i in sorted(children)) +
                       struct.pack('<8H', *ids) + special + bytes(3 + (6-len(children))*26))
    mine = struct.pack('<BHH', 0, len(vertices), segments)
    mine += b''.join(struct.pack('<iii', *p) for p in vertices) + b''.join(records)
    game = 20 + len(mine)
    header = bytearray(119)
    struct.pack_into('<HHI', header, 0, 0x6705, 25, 119)
    struct.pack_into('<III', header, 107, game+119, 0, 16)
    rdl = b'LVLP' + struct.pack('<IIII', 1, 20, game, game+119) + mine + header
    hog = b'DHF' + b'LEVEL01.RDL\0\0' + struct.pack('<I', len(rdl)) + rdl

    pig = pig_fixture()

    prefix = bytearray(FIXED_END)
    prefix[:8] = b'DGSS\x07\0\0\0'
    player, robot, stale = (bytearray(264) for _ in range(3))
    player[4], robot[4], stale[4] = 4, 2, 255
    struct.pack_into('<9i', player, 30, U,0,0,0,U,0,0,0,U)
    for rec in (player, robot):
        struct.pack_into('<Hiii', rec, 16, 65535, U//2, U//2, U//2)
        struct.pack_into('<i', rec, 66, U) # physically sized target
    robot[10], robot[158], robot[162] = 1, 0x81, 1
    struct.pack_into('<HHH', robot, 172, 5, 2, 0)
    struct.pack_into('<H', stale, 14, 65535)
    stale[10] = 1
    struct.pack_into('<HH', stale, 172, 2499, 2)
    save = prefix + struct.pack('<I', 3) + player + robot + stale + bytes(12)
    save += struct.pack('<HHH', 65535, 0, 0)*(6*segments)
    save += bytes(8 + 4 + 42) + struct.pack('<I', int(reactor))
    for seg in range(int(reactor)):
        save += struct.pack('<II', 3, seg) + bytes(32)
    save += bytes(16) + struct.pack('<I', 0xffffffff)
    ai = bytearray(AI_BYTES)
    for i in (5, 6):
        struct.pack_into('<iiii', ai, 8+350*184+16*i, 0, U//2, U//2, U//2)
    struct.pack_into('<i', ai, 8+350*184+4*16, -1)  # unreferenced
    ai_offset = len(save) + 8+350*184+5*16+4
    save += ai + bytes(MAP_BYTES+FOOTER_BYTES)
    return save, bytes(pig), rdl, hog, FIXED_END+4+18, ai_offset


def run(exe, save, pig, level, entry=None, locate=False, assessment=None, witness=None):
    command = [str(exe), '--locate-positions' if locate else '--check-positions',
               str(save), str(pig), str(level)]
    if entry is not None:
        command.append(entry)
    p = subprocess.run(command, capture_output=True, text=True, check=False)
    lines = p.stdout.splitlines(keepends=True)
    location = ()
    if locate and len(lines) == 3:
        extra = re.fullmatch(r'object_alternative=(\d+) object_unmatched=(\d+) ai_alternative=(\d+) ai_unmatched=(\d+) object_alternative_offset=(\d+) object_alternative_segment=(\d+) ai_alternative_offset=(\d+) ai_alternative_segment=(\d+) ai_portal_witness=(\d+)\n?', lines.pop())
        if extra:
            location = tuple(int(x) for x in extra.groups()[:-1])
            if witness is not None and int(extra.groups()[-1]) != witness:
                raise ValueError("unexpected exact AI portal count")
    if locate and not location:
        raise ValueError(f'missing location report: {p.stdout!r}')
    m = re.fullmatch(r'(\d+): ([^\n]+) at (\d+)\nobjects=(\d+) outside=(\d+) ai=(\d+) outside=(\d+) object_offset=(\d+) object_mask=(\d+) ai_offset=(\d+) ai_mask=(\d+)\n?', ''.join(lines))
    if not m:
        raise ValueError(f'unexpected diagnostic output: {p.stdout!r} {p.stderr!r}')
    status, section, end = int(m[1]), m[2], int(m[3])
    if p.returncode != (1 if status else 0):
        raise ValueError('inconsistent exit status')
    if assessment is not None:
        if not locate:
            raise ValueError('assessment requires location lookup')
        command[1] = '--assess-positions'
        q = subprocess.run(command, capture_output=True, text=True, check=False)
        expected_exit = 0 if assessment == 1 else 1 if assessment == 0 else 3
        if q.returncode != expected_exit or q.stdout != p.stdout + f'position_decision={assessment}\n':
            raise ValueError(f'wrong spatial decision: {q.returncode}, {q.stdout!r}, {q.stderr!r}')
    return status, section, end, tuple(int(x) for x in m.groups()[3:]) + location


def portal_self_test(exe):
    # Synthetic pair of cuboids, with one of the four shared vertices
    # offset by U/8. No coordinates or geometry from reference saves.
    save, pig, rdl, _, obj, ai = fixture(2)
    level = bytearray(rdl)
    for vertex, delta in zip((1, 2, 5, 6), (-4, -4, -4, -3)):
        struct.pack_into('<i', level, 25+12*vertex, U+delta*U//8)
    data = bytearray(save)
    slots = FIXED_END+4
    robot, spare = slots+264, slots+528
    struct.pack_into('<HHH', data, robot+172, 5, 3, 0)
    # P, C and Q computed independently as vertex averages; R from
    # C - trunc_zero((P-C)/16). Exact raw integers.
    for off, seg, x in ((ai, 0, 17408), (ai+16, 1, 35904), (ai+32, 1, 82944)):
        struct.pack_into('<iiii', data, off-4, seg, x, U//2, U//2)
    cases = []
    cases.append(('exact', bytearray(data), 1, 1))
    changed = bytearray(data)
    struct.pack_into('<i', changed, ai+16, 35905)
    cases.append(('one raw unit', changed, 0, 2))
    changed = bytearray(data)
    struct.pack_into('<i', changed, ai+32, 82945)
    cases.append(('non-exact following center', changed, 0, 2))
    changed = bytearray(data)
    struct.pack_into('<i', changed, ai, 17409)
    cases.append(('non-exact preceding center', changed, 0, 2))
    changed = bytearray(data)
    struct.pack_into('<H', changed, robot+174, 2)
    cases.append(('missing endpoint', changed, 0, 2))
    changed = bytearray(data)
    changed[spare:spare+264] = changed[robot:robot+264]
    cases.append(('two identical owners', bytearray(changed), 1, 1))
    struct.pack_into('<HHH', changed, spare+172, 6, 1, 0)
    cases.append(('overlapping single-point owner', changed, 0, 2))
    changed = bytearray(data)
    struct.pack_into('<i', changed, obj, 82944)
    cases.append(('object alternative', changed, 1, 2))
    changed = bytearray(data)
    struct.pack_into('<i', changed, obj, 3*U)
    cases.append(('object unmatched', changed, 1, 3))
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig); l.write_bytes(level)
        for label, changed, witness, decision in cases:
            s.write_bytes(changed)
            result = run(exe,s,p,l,locate=True,assessment=decision,witness=witness)
            assert result[:3] == (0,'end of file',len(changed)), (label,result)
            assert result[3][3] == result[3][10] == 1, (label,result)
            assert result[3][7] == 2, (label,result)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,level)
        s.write_bytes(data[:-1])
        result = run(exe,s,p,l,locate=True,assessment=0,witness=0)
        assert result[3] == (0,)*16
    print('10 synthetic AI portal policy cases; byte preservation passed')


def self_test(exe):
    portal_self_test(exe)
    save, pig, rdl, hog, obj_offset, ai_offset = fixture()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        s, p, l, h = (root / n for n in ('save.sg0', 'assets.pig', 'level.rdl', 'levels.hog'))
        for path, data in ((s, save), (p, pig), (l, rdl), (h, hog)):
            path.write_bytes(data)
        good = (0, 'end of file', len(save), (2, 0, 2, 0, 0, 0, 0, 0))
        assert run(exe, s, p, l) == good
        assert run(exe, s, p, h, 'level01.rdl') == good
        changed = bytearray(save)
        struct.pack_into('<i', changed, obj_offset, U+251)
        s.write_bytes(changed)
        assert run(exe, s, p, l) == (0, 'end of file', len(save), (2, 1, 2, 0, obj_offset, 8, 0, 0))
        struct.pack_into('<i', changed, ai_offset, U+251)
        s.write_bytes(changed)
        assert run(exe, s, p, h, 'level01.rdl') == (0, 'end of file', len(save), (2, 1, 2, 1, obj_offset, 8, ai_offset, 8))
        s.write_bytes(changed[:-1])
        result = run(exe, s, p, l)
        assert result[:2] == (4, 'v7 footer') and result[3] == (0,)*8
        struct.pack_into('<i', changed, obj_offset, -2147483648)
        s.write_bytes(changed)
        result = run(exe, s, p, l)
        assert result[:2] == (11, 'object position calculation') and result[3] == (0,)*8
        s.write_bytes(save)
        result = run(exe, s, p, h, 'missing.rdl')
        assert result[:2] == (9, 'RDL geometry') and result[3] == (0,)*8
        # An ordinary EOF model and a self-parent root are invalid
        # for a declared robot, even without guns. Verify the
        # integrated resource diagnostic rather than relaxing it.
        for off, width in ((62488, 2), (61754+452, 1)):
            damaged = bytearray(pig)
            damaged[off:off+width] = bytes(width)
            p.write_bytes(damaged)
            assert run(exe, s, p, l) == (8, 'PIG metadata', 0, (0,)*8)
            assert (s.read_bytes(), p.read_bytes()) == (save, damaged)
        # Exercise the LOD gate through the resource-aware save reader
        # with two independent valid point-root models. The terminal
        # radius is not used in a threshold; the linked source is.
        for link, radius, accepted in (
                (0, -1, True), (1, 0, False), (3, 0, False),
                (2, 42949672, True), (2, 42949673, False), (2, -1, False)):
            candidate = pig_fixture((1, 1))
            struct.pack_into('<i', candidate, 61754+726, radius)
            candidate[61754+733] = link
            p.write_bytes(candidate)
            expected = good if accepted else (8, 'PIG metadata', 0, (0,)*8)
            assert run(exe, s, p, l) == expected, (link, radius)
            assert (s.read_bytes(), p.read_bytes(), l.read_bytes()) == (save, candidate, rdl)
        p.write_bytes(pig)
        assert all(path.read_bytes() == data for path, data in ((s, save), (p, pig), (l, rdl), (h, hog)))
    print('15 integrated synthetic diagnostic cases (including 2 morph and 4 LOD resource rejections) and byte preservation passed')


def lookup_self_test(exe):
    save, pig, rdl, hog, obj, ai = fixture(3)
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        s, p, l, h = (root / n for n in ('save.sg0', 'assets.pig', 'level.rdl', 'levels.hog'))
        for path, data in ((s, save), (p, pig), (l, rdl), (h, hog)):
            path.write_bytes(data)
        zeros = (0,)*8
        assert run(exe, s, p, l, locate=True, assessment=1) == (
            0, 'end of file', len(save), (2, 0, 2, 0, 0, 0, 0, 0) + zeros)
        changed = bytearray(save)
        struct.pack_into('<i', changed, obj, 3*U//2)
        struct.pack_into('<i', changed, ai, 5*U//2)
        s.write_bytes(changed)
        result = run(exe, s, p, h, 'level01.rdl', locate=True, assessment=2)
        assert result == (0, 'end of file', len(save),
                          (2, 1, 2, 1, obj, 8, ai, 8, 1, 0, 1, 0, obj, 1, ai, 2))
        assert s.read_bytes() == changed
        # Shared boundary is still accepted in the declared segment.
        struct.pack_into('<i', changed, obj, U)
        s.write_bytes(changed)
        assert run(exe, s, p, l, locate=True, assessment=2)[3] == (
            2, 0, 2, 1, 0, 0, ai, 8, 0, 0, 1, 0, 0, 0, ai, 2)
        struct.pack_into('<i', changed, obj, 4*U)
        struct.pack_into('<i', changed, ai, 4*U)
        s.write_bytes(changed)
        assert run(exe, s, p, l, locate=True, assessment=3)[3] == (
            2, 1, 2, 1, obj, 8, ai, 8, 0, 1, 0, 1, 0, 0, 0, 0)
        # First outside object need not be the first alternative.
        struct.pack_into('<i', changed, obj+264, 3*U//2)
        s.write_bytes(changed)
        assert run(exe, s, p, l, locate=True, assessment=3)[3] == (
            2, 2, 2, 1, obj, 8, ai, 8, 1, 1, 0, 1, obj+264, 1, 0, 0)
        s.write_bytes(changed[:-1])
        result = run(exe, s, p, l, locate=True, assessment=0)
        assert result[:2] == (4, 'v7 footer') and result[3] == (0,)*16
        struct.pack_into('<i', changed, obj, -2147483648)
        s.write_bytes(changed)
        result = run(exe, s, p, l, locate=True, assessment=0)
        assert result[:2] == (11, 'object position calculation') and result[3] == (0,)*16
        assert s.read_bytes() == changed
        assert all(path.read_bytes() == data for path, data in ((p, pig), (l, rdl), (h, hog)))
    print('7 integrated alternative lookup and 7 assessment cases; byte preservation passed')


def review_self_test(exe):
    save, pig, rdl, hog, obj, _ = fixture(3)
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        s, t, p, l, h = (root / n for n in ('save.sg0', 'staged.sg0', 'assets.pig', 'level.rdl', 'levels.hog'))
        for path, data in ((s, save), (p, pig), (l, rdl), (h, hog)):
            path.write_bytes(data)

        def candidate(path, asset, entry, expected):
            cmd = [str(exe), '--validate-candidate', str(path), str(p), str(asset)]
            if entry:
                cmd.append(entry)
            q = subprocess.run(cmd, capture_output=True, text=True, check=False)
            assert (q.returncode, q.stdout.strip()) == expected, q.stdout + q.stderr

        def review(lives, expected, entry=None):
            cmd = [str(exe), '--review-lives', str(s), str(t), str(p),
                   str(h if entry else l), str(lives)]
            if entry:
                cmd.append(entry)
            before = (s.read_bytes(), t.read_bytes())
            q = subprocess.run(cmd, capture_output=True, text=True, check=False)
            assert (q.returncode, q.stdout.strip()) == expected, q.stdout + q.stderr
            assert (s.read_bytes(), t.read_bytes()) == before

        candidate(s, l, None, (3, 'candidate=1 pending=3 structure=0 spatial=1'))
        candidate(s, h, 'missing.rdl', (1, 'candidate=2 pending=3 structure=9 spatial=0'))
        clean = (3, 'review=1 source=1 staged=1 source_pending=3 staged_pending=3 plan=1/0 output=1/0 source_structure=0 staged_structure=0 source_spatial=1 staged_spatial=1')
        t.write_bytes(save)
        review(0, clean)
        changed = bytearray(save)
        changed[0x13e5] = 3
        t.write_bytes(changed)
        review(3, clean, 'level01.rdl')
        output_error = (1, 'review=5 source=1 staged=0 source_pending=3 staged_pending=0 plan=1/0 output=1/6 source_structure=0 staged_structure=0 source_spatial=1 staged_spatial=0')
        review(4, output_error)
        bad = bytearray(changed)
        bad[-1] ^= 1
        for damaged in (bad, changed[:-1], changed+b'\0'):
            t.write_bytes(damaged)
            review(3, output_error)
        t.write_bytes(changed)
        s.write_bytes(save[:-1])
        review(3, (1, 'review=3 source=2 staged=0 source_pending=3 staged_pending=0 plan=0/0 output=0/0 source_structure=4 staged_structure=0 source_spatial=0 staged_spatial=0'))
        outside = bytearray(save)
        struct.pack_into('<i', outside, obj, 4*U)
        s.write_bytes(outside)
        review(3, (1, 'review=3 source=3 staged=0 source_pending=3 staged_pending=0 plan=0/0 output=0/0 source_structure=0 staged_structure=0 source_spatial=3 staged_spatial=0'))
        invalid = bytearray(save)
        invalid[0x1431] = 255
        s.write_bytes(invalid)
        candidate(s, l, None, (1, 'candidate=2 pending=3 structure=12 spatial=0'))
        review(3, (1, 'review=3 source=2 staged=0 source_pending=3 staged_pending=0 plan=0/0 output=0/0 source_structure=12 staged_structure=0 source_spatial=0 staged_spatial=0'))
        invalid = bytearray(save)
        invalid[0x13e6] = 255
        s.write_bytes(invalid)
        candidate(s, l, None, (1, 'candidate=2 pending=3 structure=7 spatial=0'))
        review(3, (1, 'review=3 source=2 staged=0 source_pending=3 staged_pending=0 plan=0/0 output=0/0 source_structure=7 staged_structure=0 source_spatial=0 staged_spatial=0'))
        invalid = bytearray(save)
        invalid[FIXED_END+4+5] = 1
        s.write_bytes(invalid)
        candidate(s, l, None, (1, 'candidate=2 pending=3 structure=7 spatial=0'))
        review(3, (1, 'review=3 source=2 staged=0 source_pending=3 staged_pending=0 plan=0/0 output=0/0 source_structure=7 staged_structure=0 source_spatial=0 staged_spatial=0'))
        # Future or expired effects alone do not block review. An active
        # signed-arithmetic risk does; identical inactive timestamp does not.
        timed = bytearray(save)
        struct.pack_into('<I', timed, 0x13d9, 1)
        struct.pack_into('<i', timed, 0x1415, 1000*U)
        s.write_bytes(timed)
        candidate(s, l, None, (3, 'candidate=1 pending=3 structure=0 spatial=1'))
        struct.pack_into('<i', timed, 0x13b9, 1031*U)
        s.write_bytes(timed)
        candidate(s, l, None, (3, 'candidate=1 pending=3 structure=0 spatial=1'))
        struct.pack_into('<i', timed, 0x1415, 0x7fffffff)
        s.write_bytes(timed)
        candidate(s, l, None, (1, 'candidate=4 pending=3 structure=0 spatial=1'))
        review(3, (1, 'review=3 source=4 staged=0 source_pending=3 staged_pending=0 plan=0/0 output=0/0 source_structure=0 staged_structure=0 source_spatial=1 staged_spatial=0'))
        struct.pack_into('<I', timed, 0x13d9, 0)
        s.write_bytes(timed)
        candidate(s, l, None, (3, 'candidate=1 pending=3 structure=0 spatial=1'))
        assert all(path.read_bytes() == data for path, data in ((p, pig), (l, rdl), (h, hog)))
    print('21 integrated common review cases; no authorization; byte preservation passed')


def reactor_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3, reactor=True)
    # Independent fixture offsets: 3 objects, no walls/doors/triggers,
    # 3 segments, no robot centers, 1 station.
    timer = FIXED_END+4+3*264+12+3*36
    reactor = timer+8+4+42+4+40
    with tempfile.TemporaryDirectory() as folder:
        s, p, l = (Path(folder)/n for n in ('save.sg0', 'assets.pig', 'level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        expected = (0, 'end of file', len(save), (2,0,2,0,0,0,0,0)+(0,)*8)
        for destroyed, seconds, present, dead, section in (
                (0, -32752, 0, -1, None),
                (1, -32751, 0, -1, None),
                (1, -32752, 0, -1, 'reactor countdown arithmetic'),
                (1, -2147483648, 0, -1, 'reactor countdown arithmetic'),
                (1, 2147483647, 0, -1, None),
                (1, -4, 0, -1, None),
                (0, 1, 1, 2, 'active dead reactor object'),
                (0, 1, 0, 2, None),
                (0, 0, 1, 2, None),
                (0, 1, 1, 1, None)):
            changed = bytearray(save)
            struct.pack_into('<ii', changed, timer, destroyed, seconds)
            struct.pack_into('<ii', changed, reactor+12, present, dead)
            s.write_bytes(changed)
            result = run(exe, s, p, l, locate=True)
            assert result == ((7, section, reactor+20, (0,)*16) if section else expected), result
            assert s.read_bytes() == changed
        # With no type-3 station the rumble expression is not executed.
        other, _, other_rdl, _, _, _ = fixture(3)
        struct.pack_into('<ii', other, timer, 1, -2147483648)
        s.write_bytes(other)
        l.write_bytes(other_rdl)
        assert run(exe, s, p, l, locate=True) == (0, 'end of file', len(other), expected[3])
        assert s.read_bytes() == other and p.read_bytes() == pig and l.read_bytes() == other_rdl
        # Independent arithmetic model, worst possible low FrameTime nibble.
        low = -((1 << 31)//(0x50000*15))*U
        flash_limit = ((1 << 31)-1)//16
        assert low == -436*U
        assert (low//U)*0x50000*15 >= -(1 << 31)
        assert ((low-1)//U)*0x50000*15 < -(1 << 31)
        station = reactor-40
        l.write_bytes(rdl)
        cases = 0
        for difficulty in range(5):
            threshold = (50-5*difficulty)*U
            upper = threshold+flash_limit
            assert (upper-threshold)*16 <= (1 << 31)-1 < (upper+1-threshold)*16
            for elapsed in (-(1 << 31), low-1, low, low+1, -2, -1, 0,
                            threshold-1, threshold, upper, upper+1, (1 << 31)-1):
                changed = bytearray(save)
                struct.pack_into('<I', changed, 0x1433, difficulty)
                struct.pack_into('<ii', changed, timer, 1, 30)
                struct.pack_into('<i', changed, station+20, elapsed)
                s.write_bytes(changed)
                wanted = expected if low <= elapsed <= upper else (
                    7, 'reactor station timer arithmetic', reactor+20, (0,)*16)
                assert run(exe, s, p, l, locate=True) == wanted
                assert s.read_bytes() == changed
                cases += 1
        for elapsed in (-(1 << 31), (1 << 31)-1):
            changed = bytearray(save)
            struct.pack_into('<i', changed, station+20, elapsed)
            s.write_bytes(changed)
            assert run(exe, s, p, l, locate=True) == expected
            assert s.read_bytes() == changed
            cases += 1
        # A boss-style hidden reactor slot, with no present/dead reference.
        # This is not a copy or a simulation of any original boss level.
        ghost = FIXED_END+4+2*264
        changed = bytearray(save)
        changed[ghost:ghost+264] = bytes(264)
        changed[ghost+4], changed[ghost+10] = 12, 16
        struct.pack_into('<Hiii', changed, ghost+16, 65535, U//2, U//2, U//2)
        struct.pack_into('<ii', changed, timer, 1, 30)
        for present in (0, 1):
            struct.pack_into('<i', changed, reactor+12, present)
            for elapsed in (-1, (1 << 31)-1):
                struct.pack_into('<i', changed, station+20, elapsed)
                s.write_bytes(changed)
                result = run(exe, s, p, l, locate=True)
                wanted = (0, 'end of file', len(save), (3,0,2,0,0,0,0,0)+(0,)*8) if elapsed == -1 else (
                    7, 'reactor station timer arithmetic', reactor+20, (0,)*16)
                assert result == wanted, result
                assert s.read_bytes() == changed
                cases += 1
        # Two independent stations, not just the first one.
        multi, _, multi_rdl, _, _, _ = fixture(3, reactor=2)
        l.write_bytes(multi_rdl)
        struct.pack_into('<ii', multi, timer, 1, 30)
        for a,b in ((-1,0), ((1 << 31)-1,0), (0,(1 << 31)-1)):
            struct.pack_into('<i', multi, station+20, a)
            struct.pack_into('<i', multi, station+40+20, b)
            s.write_bytes(multi)
            result = run(exe, s, p, l, locate=True)
            wanted = (7, 'reactor station timer arithmetic', reactor+40+20, (0,)*16) if max(a,b)>0 else (
                0, 'end of file', len(multi), expected[3])
            assert result == wanted, result
            assert s.read_bytes() == multi
            cases += 1
        assert p.read_bytes() == pig and l.read_bytes() == multi_rdl
    print(f'11 reactor active-reference/arithmetic and {cases} station timer integration cases; byte preservation passed')


def rotation_bounds(seconds, stations=1):
    """Independent model: signed product shifted right 16, exact RNG endpoints."""
    def kick(s, r):
        amplitude = 3*U//16 + U*(16-min(s,16))//32
        return (r-16384)*amplitude//U
    low = kick(seconds, 0) + (stations-1)*kick(-4, 0)
    high = kick(seconds, 32767) + (stations-1)*kick(-4, 32767)
    return -(1 << 31)-low, (1 << 31)-1-high


def reactor_rotation_self_test(exe):
    seconds_cases = (-32751, -64, -4, 0, 15, 16, 30, (1 << 31)-1)
    # Exhaustively evaluate the independent 15-bit RNG domain; compare
    # against the endpoint model used to generate boundary mutations.
    for seconds in seconds_cases:
        amplitude = 3*U//16 + U*(16-min(seconds,16))//32
        kicks = [(r-16384)*amplitude//U for r in range(32768)]
        lo, hi = rotation_bounds(seconds)
        assert lo == -(1 << 31)-min(kicks) and hi == (1 << 31)-1-max(kicks)
    assert rotation_bounds(30) == (-(1 << 31)+3072, (1 << 31)-1-3071)
    assert rotation_bounds(-4) == (-(1 << 31)+13312, (1 << 31)-1-13311)
    assert rotation_bounds(-32751) == (-(1 << 31)+16779776, (1 << 31)-1-16778751)
    # The first post-threshold value causing flash >64 also stops the
    # same active countdown; the preceding tick yields seconds == -4.
    c = 50*U
    edge = c+65*U//16
    assert (edge-1-c)*16//U == 64 and (edge-c)*16//U == 65
    assert 50-(edge-1)//U == -4
    cases = 0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        player = FIXED_END+4
        section = 'reactor rotation arithmetic'

        def trial(base, pig, rdl, timer, stations, seconds, x, y, z,
                  reject=None, destroyed=1, nonlocal_x=0, ghost=False):
            nonlocal cases
            raw = bytearray(base)
            raw[player+11] = 1  # physical local player, positive mass
            struct.pack_into('<i', raw, player+118, U)
            struct.pack_into('<iii', raw, player+130, x,y,z)
            struct.pack_into('<i', raw, player+264+130, nonlocal_x)
            struct.pack_into('<ii', raw, timer, destroyed, seconds)
            if ghost:
                # A non-player reactor ghost, not a local death-state ghost.
                slot = player+2*264
                raw[slot:slot+264] = bytes(264)
                raw[slot+4], raw[slot+10] = 12, 16
                struct.pack_into('<Hiii', raw, slot+16,65535,U//2,U//2,U//2)
            s.write_bytes(raw)
            p.write_bytes(pig)
            l.write_bytes(rdl)
            end = timer+8+4+42+4+40*stations+20
            result = run(exe,s,p,l,locate=True)
            wanted = (7,reject,end,(0,)*16) if reject else (
                0,'end of file',len(raw),(3 if ghost else 2,0,2,0,0,0,0,0)+(0,)*8)
            assert result == wanted, (stations,seconds,x,y,z,result,wanted)
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases += 1

        base,pig,rdl,_,_,_ = fixture(3,reactor=1)
        timer = FIXED_END+4+3*264+12+3*36
        for seconds in seconds_cases:
            lo,hi = rotation_bounds(seconds)
            for value in (lo-1,lo,hi,hi+1):
                reject = section if not lo<=value<=hi else None
                trial(base,pig,rdl,timer,1,seconds,value,-(1 << 31),0,reject)
                trial(base,pig,rdl,timer,1,seconds,0,(1 << 31)-1,value,reject)
        # Inactive, no station, nonlocal rotvel and hidden reactor controls.
        trial(base,pig,rdl,timer,1,30,-(1 << 31),0,(1 << 31)-1,destroyed=0)
        empty,_,empty_rdl,_,_,_ = fixture(3)
        trial(empty,pig,empty_rdl,timer,0,30,-(1 << 31),0,(1 << 31)-1)
        trial(base,pig,rdl,timer,1,30,0,0,0,nonlocal_x=(1 << 31)-1)
        trial(base,pig,rdl,timer,1,30,0,0,(1 << 31)-1,section,ghost=True)
        trial(base,pig,rdl,timer,1,30,0,0,0,ghost=True)
        # Earlier global-seconds/station timer diagnostics retain priority.
        trial(base,pig,rdl,timer,1,-32752,(1 << 31)-1,0,0,'reactor countdown arithmetic')
        bad_station = bytearray(base)
        struct.pack_into('<i',bad_station,timer+8+4+42+4+20,(1 << 31)-1)
        trial(bad_station,pig,rdl,timer,1,30,(1 << 31)-1,0,0,'reactor station timer arithmetic')
        # Multiple stations: the first may fit but the cumulative envelope
        # can fail. The maximum source table size is 50.
        for n in (2,50):
            multi,mpig,mrdl,_,_,_ = fixture(n,reactor=n)
            mtimer = FIXED_END+4+3*264+12+n*36
            for seconds in (30,-32751):
                lo,hi = rotation_bounds(seconds,n)
                first_lo,first_hi = rotation_bounds(seconds)
                assert first_lo<lo<hi<first_hi
                for x,z,reject in ((lo,hi,None),(hi,lo,None),(lo-1,0,section),
                                   (0,hi+1,section),(first_lo,first_hi,section)):
                    trial(multi,mpig,mrdl,mtimer,n,seconds,x,0,z,reject)
    print(f'{cases} reactor rotation integration cases; independent RNG endpoint and byte preservation checks passed')


def rotation_input(data, *, mass=U, drag=1, flags=0x40,
                   velocity=(1,0,0), thrust=(0,0,0), movement=1,
                   pending=False, slot=0, bank=0, orientation=None):
    """Independent packed-object fixture; no real game data."""
    raw = bytearray(data)
    obj = FIXED_END+4+264*slot
    raw[obj+11] = movement
    if pending:
        raw[obj+13] |= 2
    struct.pack_into('<ii', raw, obj+118, mass,drag)
    struct.pack_into('<6i', raw, obj+130, *velocity, *thrust)
    struct.pack_into('<hH', raw, obj+154, bank,flags)
    if orientation is not None:
        struct.pack_into('<9i', raw, obj+30, *orientation)
    return raw


def linear_input(data, *, velocity=(1,0,0), thrust=(0,0,0), position=None,
                 rotation=(0,0,0), rotthrust=(0,0,0), brakes=0, radius=None, **kwargs):
    """Reuse the physical object layout; keep linear and rotation inputs distinct."""
    raw = rotation_input(data, velocity=rotation, thrust=rotthrust, **kwargs)
    obj = FIXED_END+4+264*kwargs.get('slot',0)
    struct.pack_into('<6i', raw, obj+94, *velocity, *thrust)
    struct.pack_into('<i', raw, obj+126, brakes)
    if radius is not None:
        struct.pack_into('<i', raw, obj+66, radius)
    if position is not None:
        struct.pack_into('<3i', raw, obj+18, *position)
    return raw


def linear_integration_self_test(exe):
    from verify_d1_linear_integration import MIN, MAX, FRAMES, endpoint_limit, safe
    base,pig,rdl,_,_,_ = fixture(3)
    cases = 0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig); l.write_bytes(rdl)
        end = FIXED_END+4+264
        passed = (0,'end of file',len(base),(2,0,2,0,0,0,0,0)+(0,)*8)
        def trial(section=None, code=7, **kwargs):
            nonlocal cases
            raw=linear_input(base,**kwargs)
            expected=(code,section,end,(0,)*16) if section else passed
            if not section and kwargs.get('position') is not None:
                # The position itself may already fail the independent
                # geometry check. Compare the same stationary snapshot.
                control=bytearray(raw)
                struct.pack_into('<6i',control,FIXED_END+4+94,*([0]*6))
                s.write_bytes(control)
                expected=run(exe,s,p,l,locate=True)
            s.write_bytes(raw)
            result=run(exe,s,p,l,locate=True)
            assert result==expected,(kwargs,result,expected)
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1

        drag_error='player linear drag arithmetic'
        drag_profile='player linear damping profile'
        mass_error='player linear mass reciprocal'
        mass_profile='player linear mass profile'
        accel_error='player linear acceleration arithmetic'
        integration='player linear integration arithmetic'
        destination='player linear destination arithmetic'
        profile='player linear destination profile'
        for drag,section,code in (
                (MIN,drag_error,7),(-2147418112,drag_error,7),
                (-2147418111,drag_profile,3),(-1,drag_profile,3),
                (0,None,0),(1,None,0),(26215,None,0),
                (U,None,0),(U+1,drag_profile,3),(MAX,drag_profile,3)):
            trial(section,code,drag=drag)
        for mass,section,code in ((MIN,mass_profile,3),(-2,mass_profile,3),
                (-1,mass_error,7),(0,mass_error,7),(1,mass_error,7),
                (2,mass_error,7),(3,None,0),(U,None,0),(MAX,None,0)):
            trial(section,code,mass=mass)
        trial(movement=0,mass=0,drag=MAX)
        trial(movement=3,mass=0,drag=MAX)
        trial(pending=True,mass=0,drag=MAX)
        trial(slot=1,mass=0,drag=MAX)
        trial(velocity=(0,0,0),thrust=(0,0,0),mass=0,drag=MAX)
        trial(drag=0,mass=0,thrust=(MAX,MIN,MAX),brakes=MAX)
        trial(flags=0,mass=0,velocity=(MIN,MAX,MIN),thrust=(MAX,MIN,MAX))
        trial(flags=0,drag=U,mass=0,velocity=(MIN,MAX,MIN))
        trial(mass_error,mass=0,velocity=(0,0,0),thrust=(1,0,0))
        # Rotation executes first, and has a different damping profile.
        trial('player rotation damping profile',3,drag=26215,rotation=(1,0,0))
        trial('player rotation mass reciprocal',7,mass=0,rotation=(1,0,0))
        for axis in range(3):
            def vector(value, fill=0):
                out=[fill]*3
                out[axis]=value
                return tuple(out)
            for torque in (-100000,100000):
                trial(accel_error,mass=3,thrust=vector(torque))
                trial(integration,velocity=vector(MIN if torque<0 else MAX),thrust=vector(torque))
                limit=endpoint_limit(torque)
                trial(velocity=vector(limit),thrust=vector(torque))
                trial(integration,velocity=vector(limit+(1 if torque>0 else -1)),thrust=vector(torque))
            # Zero drag: exact destination endpoint on both signed limits.
            for sign in (-1,1):
                v=sign*U
                limit=(MIN if sign<0 else MAX)-sign*13107
                trial(drag=0,velocity=vector(v),position=vector(limit,U//2))
                trial(destination,drag=0,velocity=vector(v),position=vector(limit+sign,U//2))
                # Full drag: every actual frame is safe, but the
                # conservative interval can fail. Do not call it overflow.
                pos=(MIN+5000 if sign<0 else MAX-5000)
                assert all(safe(v,0,U,U,False,f,pos) for f in FRAMES)
                trial(profile,3,drag=U,flags=0,velocity=vector(v),position=vector(pos,U//2))
                # An interior frame can be unsafe even though F_max
                # ends at the original position.
                pos=(MIN+100 if sign<0 else MAX-100)
                assert safe(v,0,U,U,False,13107,pos)
                assert not safe(v,0,U,U,False,512,pos)
                trial(profile,3,drag=U,flags=0,velocity=vector(v),position=vector(pos,U//2))
        trial(mass=2*U,velocity=(MAX,0,0),thrust=(1,0,0))
        trial(integration,mass=2*U,velocity=(MIN,0,0),thrust=(-1,0,0))
        trial(integration,mass=U//2,velocity=(MAX-1,0,0),thrust=(1,0,0))
        trial(integration,mass=U//2,velocity=(MIN+1,0,0),thrust=(-1,0,0))
        trial(mass=U//2,drag=U,velocity=(0,0,0),thrust=(100000,-100000,100000))
        trial(velocity=(MIN,MAX,MIN),drag=U)
        trial(velocity=(MIN,MAX,MIN),drag=1)
    print(f'{cases} ordinary linear integration cases; destination endpoint/profile and byte preservation passed')


def ordinary_contact_input(*, velocity_y=16000*U, external=False, radius=U//8,
                           **kwargs):
    """Wide cube; x contact projects far along y before the first edge test.

    At drag=0 and F_max, the x-wall hit at radius U/8 has a projected
    two-product edge term beyond signed 32-bit. Setting vy=0, or using
    the initial entry sentinel for that side, removes that witness.
    Other records remain inside the wide cube.
    """
    base,pig,rdl,_,_,_=fixture(cube_size=100*U,external_side=3 if external else None)
    raw=linear_input(base,velocity=(8*U,velocity_y,0),drag=0,
                     position=(99*U+U//2,50*U,50*U),radius=radius,**kwargs)
    return raw,pig,rdl


def player_ordinary_contact_self_test(exe):
    cases=0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        for kwargs,hold in (({},True),({'velocity_y':0},False),
                            ({'velocity_y':100*U},False),({'radius':0},True),
                            ({'external':True},False),({'radius':U},'special'),
                            ({'pending':True},False)):
            raw,pig,rdl=ordinary_contact_input(**kwargs)
            s.write_bytes(raw); p.write_bytes(pig); l.write_bytes(rdl)
            result=run(exe,s,p,l,locate=True)
            expected=(3,'player FVI '+('special' if hold=='special' else 'ordinary')+' contact profile',FIXED_END+4+264,(0,)*16) if hold else (
                0,'end of file',len(raw),(2,0,2,0,0,0,0,0)+(0,)*8)
            assert result==expected,(kwargs,result,expected)
            for command in ([str(exe),'--check',str(s),'1'],
                            [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                preview=subprocess.run(command,capture_output=True,text=True)
                assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(raw)}\n',preview
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1
    print(f'{cases} ordinary-contact snapshot cases passed (including reclassified special hold and unchanged bytes)')


def special_contact_input(*, velocity_y=0, external=False, radius=U//4, **kwargs):
    """Start outside the projected bottom face, but inside its radius mask."""
    base,pig,rdl,_,_,_=fixture(cube_size=U,external_side=4 if external else None)
    raw=linear_input(base,velocity=(U,velocity_y,0),drag=0,
                     position=(U//2,-1,U//8),radius=radius,**kwargs)
    return raw,pig,rdl


def player_special_contact_self_test(exe):
    cases=0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        for kwargs,section in (({},'player FVI special undefined parameters'),
                               ({'velocity_y':6},'player FVI special undefined parameters'),
                               ({'velocity_y':U},None),({'external':True},None),
                               ({'radius':0},None),({'pending':True},None),
                               ({'velocity_y':U,'radius':(1<<31)//15+1},'player FVI special contact profile')):
            raw,pig,rdl=special_contact_input(**kwargs)
            s.write_bytes(raw); p.write_bytes(pig); l.write_bytes(rdl)
            result=run(exe,s,p,l,locate=True)
            expected=(3,section,FIXED_END+4+264,(0,)*16) if section else (
                0,'end of file',len(raw),(2,0,2,0,0,0,0,0)+(0,)*8)
            assert result==expected,(kwargs,result,expected)
            for command in ([str(exe),'--check',str(s),'1'],
                            [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                preview=subprocess.run(command,capture_output=True,text=True)
                assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(raw)}\n',preview
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1
    print(f'{cases} special starting-overlap snapshot cases; both hold classes and controls passed')


def sphere_contact_input(*, target_size=200*U, attack=0, behind=False,
                         target_pending=False, target_kind=2, other_segment=False,
                         target_first=False, radius=U//8, **kwargs):
    """Same-segment robot; reached R^2 overflow unless radius is reduced."""
    base,pig,rdl,_,_,_=fixture(2 if other_segment else 1)
    raw=linear_input(base,velocity=(U,0,0),drag=0,radius=radius,**kwargs)
    target=FIXED_END+4+264
    raw[target+4]=target_kind
    if target_kind!=2:
        raw[target+10]=0  # dormant AI union for nonrobot
    if target_pending:
        raw[target+13]|=2
    struct.pack_into('<H',raw,target+14,int(other_segment))
    x=U+U//2 if other_segment else U//4 if behind else 3*U//4
    struct.pack_into('<Hiii',raw,target+16,65535,x,U//2,U//2)
    struct.pack_into('<i',raw,target+66,target_size)
    pig=bytearray(pig)
    pig[38444+297]=attack
    if target_first:
        first=FIXED_END+4
        raw[first:first+528]=raw[first+264:first+528]+raw[first:first+264]
        struct.pack_into('<I',raw,0x13a4+4+37,1)
    return raw,bytes(pig),rdl


def player_sphere_contact_self_test(exe):
    maximum=(1<<31)-1
    square_limit=11863283-U//8
    cases=0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        sphere='player FVI object sphere profile'; radius='player FVI object radius profile'
        trials=(({},sphere),({'attack':1},None),({'attack':255},None),
                ({'target_size':square_limit},None),({'target_size':square_limit+1},sphere),
                ({'target_size':maximum},radius),({'target_size':maximum,'attack':1},radius),
                ({'target_size':maximum//3,'attack':1,'behind':True},None),
                ({'target_size':maximum//3+1,'attack':1,'behind':True},radius),
                ({'target_size':-1},radius),({'behind':True},None),
                ({'target_pending':True},None),({'target_kind':6},None),
                ({'other_segment':True},None),({'pending':True},None),
                ({'target_kind':3},sphere),({'target_kind':7},sphere),
                ({'target_kind':9},sphere),({'target_kind':11},sphere),
                ({'target_kind':4},None),({'target_kind':5},sphere),({'target_kind':255},None),
                ({'target_first':True},sphere),({'target_first':True,'attack':1},None))
        for kwargs,section in trials:
            raw,pig,rdl=sphere_contact_input(**kwargs)
            s.write_bytes(raw); p.write_bytes(pig); l.write_bytes(rdl)
            result=run(exe,s,p,l,locate=True)
            end=FIXED_END+4+(264 if kwargs.get('target_first') else 528)
            expected=(3,section,end,(0,)*16) if section else (
                0,'end of file',len(raw),(1 if kwargs.get('target_kind')==255 else 2,0,2 if kwargs.get('target_kind',2)==2 else 0,0,0,0,0,0)+(0,)*8)
            assert result==expected,(kwargs,result,expected)
            for command in ([str(exe),'--check',str(s),'2' if kwargs.get('other_segment') else '1'],
                            [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                preview=subprocess.run(command,capture_output=True,text=True)
                assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(raw)}\n',preview
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1
    print(f'{cases} initial player object sphere snapshot cases; radius, reduction, reachability and unchanged bytes passed')


def weapon_contact_input(*, weapon_id=16, creation=0, game_time=0,
                         parent_match=True, signature_match=True, parent_type=4,
                         control=9, target_first=False, **kwargs):
    """Same-segment candidate, with raw parent number/signature and age."""
    raw,pig,rdl=sphere_contact_input(target_kind=5,target_first=target_first,**kwargs)
    first=FIXED_END+4
    local_slot=int(target_first)
    player=first+264*local_slot
    weapon=first+264*(1-local_slot)
    signature=-12345
    struct.pack_into('<i',raw,player,signature)
    raw[weapon+5]=weapon_id
    raw[weapon+10]=control
    struct.pack_into('<I',raw,weapon+90,0x3fffffff)
    struct.pack_into('<hhiihh',raw,weapon+158,parent_type,
                     local_slot if parent_match else 2,
                     signature if signature_match else signature+1,creation,-1,-1)
    struct.pack_into('<i',raw,5032+17,game_time)
    return raw,pig,rdl


def player_weapon_relation_self_test(exe):
    deadline=2*U-13107
    max32=(1<<31)-1
    sphere='player FVI object sphere profile'
    relation='player FVI weapon relation profile'
    radius='player FVI object radius profile'
    cases=(
        ({},None),({'game_time':deadline-1},None),
        ({'game_time':deadline},None),({'game_time':deadline+1},sphere),
        ({'game_time':deadline+1,'target_size':U},None),
        ({'game_time':deadline+1,'target_size':max32},radius),
        ({'weapon_id':0,'creation':max32,'game_time':max32},None),
        ({'parent_type':2},None),({'parent_type':-1},None),({'control':0},None),
        ({'parent_match':False},sphere),({'signature_match':False},sphere),
        ({'parent_match':False,'creation':max32},sphere),
        ({'signature_match':False,'creation':max32},sphere),
        ({'creation':max32-2*U},None),({'creation':max32-2*U+1},relation),
        ({'creation':max32,'target_size':max32},relation),
        ({'creation':max32,'behind':True},relation),
        ({'creation':max32,'target_pending':True},None),
        ({'creation':max32,'other_segment':True},None),
        ({'creation':max32,'pending':True},None),
        ({'game_time':max32-13107,'creation':max32-2*U},None),
        ({'game_time':max32-13107+1,'creation':0},relation),
        ({'game_time':max32,'parent_match':False},sphere),
        ({'creation':-2*U,'game_time':-13107},None),
        ({'creation':-2*U,'game_time':-13106},sphere),
        ({'target_first':True,'creation':max32},relation),
        ({'target_first':True,'game_time':deadline},None),
        ({'target_first':True,'game_time':deadline+1},sphere),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        for kwargs,section in cases:
            raw,pig,rdl=weapon_contact_input(**kwargs)
            s.write_bytes(raw); p.write_bytes(pig); l.write_bytes(rdl)
            result=run(exe,s,p,l,locate=True)
            end=FIXED_END+4+(264 if kwargs.get('target_first') else 528)
            expected=(3,section,end) if section else (0,'end of file',len(raw))
            assert result[:3]==expected,(kwargs,result,expected)
            for command in ([str(exe),'--check',str(s),'2' if kwargs.get('other_segment') else '1'],
                            [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                preview=subprocess.run(command,capture_output=True,text=True)
                assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(raw)}\n',preview
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(raw,pig,rdl)
    print(f'{len(cases)} initial player weapon relation snapshot cases; time boundaries, reachability and unchanged bytes passed')


def weapon_drift_input(*, target_kind=2, target_size=200*U, mover_id=0,
                       mover_control=9, mover_velocity=(3*U,0,0), mover_drag=0,
                       mover_life=0x3fffffff, mover_radius=U//8, mover_parent=True,
                       target_id=0, target_parent=False, siblings=False,
                       creation=0, game_time=0, attack=0, homing=0, resource_thrust=0,
                       target_pending=False, mover_pending=False, other_segment=False,
                       target_first=False, behind=False, player_size=U//8,
                       target_control=0, mutual=False, mover_position=None, translate_x=0,
                       mover_mass=U, mover_thrust=(0,0,0), mover_flags=0,
                       resource_speed=(0,0,0,0,0), difficulty=0, translate_axis=0):
    """Three saved slots: stationary player, one drift mover, one target."""
    base,pig,rdl,_,_,_=fixture(2 if other_segment else 1)
    raw=bytearray(base)
    first=FIXED_END+4
    moverslot,targetslot=(2,1) if target_first else (1,2)
    mo,ta=first+264*moverslot,first+264*targetslot
    struct.pack_into('<i',raw,first,42)
    struct.pack_into('<i',raw,first+66,player_size)
    # stationary player is ahead; the ordinary parent relationship
    # excludes it unless a specific reverse test requests a mismatch.
    struct.pack_into('<i',raw,first+18,3*U//4)
    for off,typ,ident,sig,flags,x in (
        (mo,5,mover_id,100,2 if mover_pending else 0,U//4),
        (ta,target_kind,target_id,200,2 if target_pending else 0,
         U+U//2 if other_segment else U//8 if behind else 3*U//4)):
        raw[off:off+264]=bytes(264)
        struct.pack_into('<i',raw,off,sig)
        raw[off+4]=typ; raw[off+5]=ident; raw[off+13]=flags
        struct.pack_into('<Hiii',raw,off+16,65535,x,U//2,U//2)
        struct.pack_into('<I',raw,off+90,0x3fffffff)
    raw[mo+10]=mover_control; raw[mo+11]=1
    raw[ta+10]=target_control
    struct.pack_into('<i',raw,mo+90,mover_life)
    struct.pack_into('<3i',raw,mo+94,*mover_velocity)
    struct.pack_into('<3i',raw,mo+106,*mover_thrust)
    struct.pack_into('<i',raw,mo+118,mover_mass)
    struct.pack_into('<i',raw,mo+122,mover_drag)
    struct.pack_into('<H',raw,mo+156,mover_flags)
    struct.pack_into('<i',raw,mo+66,mover_radius)
    struct.pack_into('<i',raw,ta+66,target_size)
    if mover_position is not None:
        struct.pack_into('<3i',raw,mo+18,*mover_position)
    struct.pack_into('<H',raw,ta+14,int(other_segment))
    parent_slot=targetslot if mutual else 0
    parent_sig=200 if mutual else (42 if mover_parent else 43)
    struct.pack_into('<hhiihh',raw,mo+158,4,parent_slot,parent_sig,0,-1,-1)
    if target_kind == 5:
        psig=100 if target_parent else parent_sig if siblings else 555
        struct.pack_into('<hhiihh',raw,ta+158,5,moverslot if target_parent else 0,psig,creation,-1,-1)
    struct.pack_into('<i',raw,5032+17,game_time)
    struct.pack_into('<i',raw,0x1433,difficulty)
    pig=bytearray(pig)
    pig[38444+297]=attack
    pig[57832+115*mover_id+19]=homing
    struct.pack_into('<i',pig,57832+115*mover_id+93,resource_thrust)
    struct.pack_into('<5i',pig,57832+115*mover_id+65,*resource_speed)
    if translate_x:
        assert not other_segment and 0<=translate_axis<3
        rdl=bytearray(rdl)
        for i in range(8):
            off=25+12*i+4*translate_axis
            struct.pack_into('<i',rdl,off,struct.unpack_from('<i',rdl,off)[0]+translate_x)
        for off in (first,mo,ta):
            at=off+18+4*translate_axis
            struct.pack_into('<i',raw,at,struct.unpack_from('<i',raw,at)[0]+translate_x)
        rdl=bytes(rdl)
    return raw,bytes(pig),rdl


def weapon_drift_self_test(exe):
    maximum=(1<<31)-1
    deadline=2*U-13107
    sphere='weapon FVI object sphere profile'; radius='weapon FVI object radius profile'
    relation='weapon FVI object relation profile'
    destination='weapon FVI destination profile'
    shift=maximum-2*U
    v_limit=((maximum-(shift+U//4)+1)*U+13106)//13107
    trials=(
        ({'translate_x':shift,'mover_velocity':(v_limit-1,0,0),'target_size':U},None),
        ({'translate_x':shift,'mover_velocity':(v_limit,0,0),'target_size':U},destination),
        ({'translate_x':shift,'mover_velocity':(v_limit,0,0),'target_size':U,'target_first':True},destination),
        ({},sphere),({'attack':1},None),({'attack':255},None),
        ({'target_size':11863283-U//8},None),({'target_size':11863284-U//8},sphere),
        ({'target_size':maximum},radius),({'behind':True},None),
        ({'target_kind':3},sphere),({'target_kind':4},sphere),
        ({'target_kind':8},sphere),({'target_kind':9},sphere),({'target_kind':11},sphere),
        ({'target_kind':7},None),({'target_kind':6},None),({'target_kind':255},None),
        ({'target_pending':True},None),({'mover_pending':True},None),({'other_segment':True},None),
        ({'target_kind':5},sphere),({'target_kind':5,'siblings':True},None),
        ({'target_kind':5,'siblings':True,'target_id':16},sphere),
        ({'target_kind':5,'siblings':True,'mover_id':16},sphere),
        ({'target_kind':5,'target_parent':True},None),
        ({'target_kind':5,'target_parent':True,'target_id':16,'game_time':deadline},None),
        ({'target_kind':5,'target_parent':True,'target_id':16,'game_time':deadline+1},sphere),
        ({'target_kind':5,'target_parent':True,'target_id':16,'creation':maximum},relation),
        ({'target_kind':5,'target_parent':True,'target_id':16,'game_time':deadline+1,'mutual':True},sphere),
        ({'target_kind':5,'target_id':16,'creation':maximum},sphere),
        ({'mover_id':16,'player_size':200*U,'game_time':3*U,'target_size':U},None),
        ({'mover_id':16,'player_size':200*U,'game_time':3*U,'target_size':U,'mover_parent':False},sphere),
        ({'mover_drag':1},sphere),({'homing':1},None),({'resource_thrust':1},None),
        ({'resource_thrust':-1},None),({'mover_id':14},None),
        ({'mover_velocity':(2*U-1,0,0)},None),({'mover_velocity':(2*U,0,0)},sphere),
        ({'mover_velocity':(0,0,0)},None),({'mover_velocity':(4*U,0,0),'mover_life':13106},None),
        ({'mover_life':13107},sphere),({'mover_control':0,'homing':1,'resource_thrust':1},sphere),
        ({'mover_control':0,'mover_velocity':(1,0,0)},None),
        ({'target_first':True},sphere),
        ({'target_first':True,'target_kind':5,'target_parent':True,'target_id':16,'creation':maximum},relation),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        for kwargs,section in trials:
            raw,pig,rdl=weapon_drift_input(**kwargs)
            s.write_bytes(raw); p.write_bytes(pig); l.write_bytes(rdl)
            result=run(exe,s,p,l,locate=True)
            index=0 if kwargs.get('mover_parent') is False and kwargs.get('player_size')==200*U else 1 if kwargs.get('target_first') else 2
            if section==destination:
                index=2 if kwargs.get('target_first') else 1
            end=FIXED_END+4+264*(index+1)
            expected=(3,section,end) if section else (0,'end of file',len(raw))
            assert result[:3]==expected,(kwargs,result,expected)
            for command in ([str(exe),'--check',str(s),'2' if kwargs.get('other_segment') else '1'],
                            [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                preview=subprocess.run(command,capture_output=True,text=True)
                assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(raw)}\n',preview
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(raw,pig,rdl)
    print(f'{len(trials)} moving weapon drift snapshot cases; ordered relation, radius and controls passed')


def weapon_speed_self_test(exe):
    """Controller cap followed by saved linear branch, exact max-frame endpoints."""
    from verify_d1_linear_integration import MAX, MIN, capped_velocity, frame_axis
    sphere='weapon FVI object sphere profile'; destination='weapon FVI destination profile'
    cap='weapon controller speed cap profile'; damping='weapon linear damping profile'
    mass='weapon linear mass reciprocal'; mass_profile='weapon linear mass profile'
    acceleration='weapon linear acceleration profile'; integration='weapon linear integration profile'
    full=(4*U,)*5
    trials=[
        ({'resource_thrust':1,'resource_speed':full},sphere),
        ({'resource_thrust':-1,'resource_speed':full},sphere),
        ({'resource_thrust':1,'resource_speed':(3*U,)*5},sphere),
        ({'resource_thrust':1,'resource_speed':(3*U-1,)*5},sphere),
        ({'resource_thrust':1,'resource_speed':(-1,)*5},cap),
        ({'resource_speed':(-1,)*5},sphere),
        ({'resource_thrust':1,'resource_speed':(0,-1,4*U,0,0),'difficulty':1},cap),
        ({'resource_thrust':1,'resource_speed':(0,-1,4*U,0,0),'difficulty':2},sphere),
        ({'resource_thrust':1,'resource_speed':(0,-1,4*U,0,0),'difficulty':3},None),
        ({'resource_thrust':1,'mover_drag':-1},None), # cap zero; no saved thrust -> no physics
        ({'resource_thrust':1,'mover_drag':-1,'mover_thrust':(1,0,0)},damping),
        ({'resource_thrust':1,'mover_drag':1,'mover_flags':64,'mover_thrust':(U,0,0)},sphere),
        ({'resource_thrust':1,'mover_drag':0,'mover_flags':64,'mover_thrust':(U,0,0)},None),
        ({'resource_thrust':1,'resource_speed':(-1,)*5,'mover_control':0},sphere),
        ({'resource_thrust':1,'resource_speed':(-1,)*5,'mover_velocity':(2*U-1,0,0)},None),
        ({'resource_thrust':1,'resource_speed':(-1,)*5,'homing':1},None),
        ({'resource_thrust':1,'resource_speed':(-1,)*5,'mover_id':14},None),
        ({'mover_drag':-1},damping),({'mover_drag':U+1},damping),
        ({'mover_drag':U},None),({'mover_drag':1},sphere),
        ({'mover_drag':1,'mover_mass':0},sphere), # dormant mass
        ({'mover_drag':0,'mover_mass':0,'mover_flags':64},sphere),
        ({'mover_drag':1,'mover_mass':0,'mover_flags':64},mass),
        ({'mover_drag':1,'mover_mass':2,'mover_flags':64},mass),
        ({'mover_drag':1,'mover_mass':-3,'mover_flags':64},mass_profile),
        ({'mover_drag':1,'mover_mass':3,'mover_flags':64,'mover_thrust':(MAX,0,0)},acceleration),
        ({'mover_drag':1,'mover_flags':64,'mover_velocity':(MAX,0,0),'mover_thrust':(1,0,0)},integration),
        ({'mover_drag':1,'mover_flags':64,'mover_control':0,'mover_velocity':(MIN,0,0),'mover_thrust':(-1,0,0)},integration),
        ({'mover_drag':1,'mover_flags':64,'mover_control':0,'mover_velocity':(0,0,0),'mover_thrust':(U,0,0)},sphere),
        ({'mover_drag':1,'mover_flags':0,'mover_control':0,'mover_velocity':(0,0,0),'mover_thrust':(U,0,0)},None),
        ({'mover_drag':1,'mover_flags':64,'mover_control':0,'mover_velocity':(0,0,0),'mover_mass':0},None),
        ({'mover_drag':1,'mover_flags':64,'mover_control':0,'mover_velocity':(0,0,0),'mover_mass':0,'mover_thrust':(1,0,0)},mass),
        ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'target_first':True},mass),
        ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'mover_pending':True},None),
        ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'mover_life':13106},None),
        ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'homing':1},None),
        ({'mover_drag':1,'mover_flags':64,'mover_mass':2,'mover_id':14},None),
    ]
    # Compare against an independent wide-integer model at the exact
    # positive/negative representable endpoint boundary. Powerup target
    # avoids unrelated sphere holds; the reverse parent excludes player.
    for sign in (-1,1):
        for velocity, thrust, mass_raw, drag, flags, limit in (
                (40*U+123,0,U,1,0,None),
                (40*U+123,0,U,1000,0,19*U+9),
                (40*U+123,2*U+1,U,1000,64,19*U+9),
                (40*U+123,2*U+1,2*U,1000,64,None),
                (40*U+123,2*U+1,U,0,64,19*U+9),
                (40*U,4*U,U,U//8,64,20*U)):
            v=sign*velocity; t=sign*thrust
            capped=capped_velocity((v,0,0),limit)[0] if limit is not None else v
            _,delta=frame_axis(capped,t,mass_raw,drag,bool(flags),13107)
            boundary=MAX if sign>0 else MIN
            shift=boundary-U//4-delta
            for extra in (0,sign):
                kwargs=dict(mover_velocity=(v,0,0),mover_thrust=(t,0,0),
                            mover_mass=mass_raw,mover_drag=drag,mover_flags=flags,
                            translate_x=shift+extra,target_kind=7,target_size=U)
                if limit is not None:
                    kwargs.update(resource_thrust=1,resource_speed=(limit,)*5)
                trials.append((kwargs,destination if extra else None))
    # A cap uses the complete quick vector, not Euclidean length or x alone.
    for sign in (-1,1):
        vec=(sign*(35*U+3),-9*U-11,4*U+7)
        limit=19*U+13
        after=capped_velocity(vec,limit)
        _,delta=frame_axis(after[0],0,U,123,False,13107)
        shift=(MAX if sign>0 else MIN)-U//4-delta
        for extra in (0,sign):
            trials.append((dict(mover_velocity=vec,resource_thrust=1,
                                resource_speed=(limit,)*5,mover_drag=123,
                                translate_x=shift+extra,target_kind=7,target_size=U),
                           destination if extra else None))
    for axis in (1,2):
        for sign in (-1,1):
            vec=[5*U+41,9*U+7,4*U+3]
            vec[axis]=sign*(37*U+19)
            thrust=[0,0,0]; thrust[axis]=sign*(U+3)
            limit=21*U+1
            after=capped_velocity(vec,limit)
            _,delta=frame_axis(after[axis],thrust[axis],2*U,123,True,13107)
            shift=(MAX if sign>0 else MIN)-U//2-delta
            for extra in (0,sign):
                trials.append((dict(mover_velocity=vec,mover_thrust=thrust,mover_mass=2*U,
                                    resource_thrust=1,resource_speed=(limit,)*5,
                                    mover_drag=123,mover_flags=64,translate_axis=axis,
                                    translate_x=shift+extra,target_kind=7,target_size=U),
                               destination if extra else None))
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        for kwargs,section in trials:
            raw,pig,rdl=weapon_drift_input(**kwargs)
            s.write_bytes(raw); p.write_bytes(pig); l.write_bytes(rdl)
            result=run(exe,s,p,l,locate=True)
            index=(1 if kwargs.get('target_first') else 2) if section==sphere else (2 if kwargs.get('target_first') else 1)
            expected=(3,section,FIXED_END+4+264*(index+1)) if section else (0,'end of file',len(raw))
            assert result[:3]==expected,(kwargs,result,expected)
            for command in ([str(exe),'--check',str(s),'1'],
                            [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                preview=subprocess.run(command,capture_output=True,text=True)
                assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(raw)}\n',preview
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(raw,pig,rdl)
    print(f'{len(trials)} moving weapon speed/linear snapshot cases; cap, branch and signed endpoint boundaries passed')


def player_fvi_self_test(exe):
    """Finite-radius first wall-mask prerequisite; no simulated collision."""
    from verify_d1_linear_integration import MAX, MIN, FRAMES, frame_axis
    base,pig,rdl,_,_,_ = fixture(3)
    cases=0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig); l.write_bytes(rdl)
        end=FIXED_END+4+264
        passed=(0,'end of file',len(base),(2,0,2,0,0,0,0,0)+(0,)*8)
        def trial(section=None, code=7, *, target_hold=False, **kwargs):
            nonlocal cases
            raw=linear_input(base,**kwargs)
            expected=(code,section,end+(264 if target_hold else 0),(0,)*16) if section else passed
            if not section and kwargs.get('position') is not None:
                # Earlier center classification retains its result.
                control=bytearray(raw)
                struct.pack_into('<6i',control,FIXED_END+4+94,*([0]*6))
                s.write_bytes(control)
                expected=run(exe,s,p,l,locate=True)
            s.write_bytes(raw)
            result=run(exe,s,p,l,locate=True)
            assert result==expected,(kwargs,result,expected)
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            # Radius/coordinate gate must not contaminate the existing
            # structure-only or non-coordinate geometry preview routes.
            if section:
                for command in ([str(exe),'--check',str(s),'3'],
                                [str(exe),'--check-geometry',str(s),str(p),str(l)]):
                    preview=subprocess.run(command,capture_output=True,text=True)
                    assert preview.returncode==0 and preview.stdout==f'0: end of file at {len(base)}\n', preview
                assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1

        radius='player FVI radius profile'
        start='player FVI start mask arithmetic'
        dest='player FVI destination mask arithmetic'
        profile='player FVI mask profile'
        trial(radius,3,velocity=(U,0,0),radius=-1)
        trial(radius,3,velocity=(-1,0,0),radius=MIN,drag=0)
        trial(radius=MIN,velocity=(1,0,0),drag=0)  # all displacements zero
        trial(radius=MIN,velocity=(0,0,0),thrust=(MAX,0,0),drag=0)
        trial(radius=MIN,velocity=(0,0,0),thrust=(0,0,0))
        trial(radius=MIN,velocity=(U,0,0),movement=0)
        trial(radius=MIN,velocity=(U,0,0),movement=3)
        trial(radius=MIN,velocity=(U,0,0),pending=True)
        trial(radius=MIN,velocity=(U,0,0),slot=1)
        # A bad recorded center follows the earlier position policy;
        # original FVI returns HIT_BAD_P0 before finite-radius masks.
        trial(radius=MIN,velocity=(U,0,0),position=(U+251,U//2,U//2))
        for axis in range(3):
            def vector(value, fill=0):
                out=[fill]*3
                out[axis]=value
                return tuple(out)
            for sign in (-1,1):
                edge=0 if sign<0 else U
                # Center still accepted (within 250 raw), radius
                # subtraction is still the earlier failure at MAX. At MAX-1
                # the newly included special arithmetic can hold later.
                for r,section,code in ((MAX-1,"player FVI special contact profile",3),(MAX,start,7)):
                    trial(section,code,radius=r,drag=0,velocity=vector(-sign*U),
                          position=vector(edge+sign*2,U//2))
                # Start exactly on a wall, move out by 13107 raw.
                # Radius at threshold fits; one extra raw unit fails.
                limit=(1<<31)-13107
                trial("player FVI object radius profile",3,target_hold=True,radius=limit,drag=0,velocity=vector(sign*U),
                      position=vector(edge,U//2))
                trial(dest,radius=limit+1,drag=0,velocity=vector(sign*U),
                      position=vector(edge,U//2))
                # Face candidates and crossing an ordinary wall are
                # not themselves evidence of damaged data.
                for r in (0,1,U//2,U):
                    trial(radius=r,drag=0,velocity=vector(sign*4*U))
                # F_max = 0 displacement under full damping, but the
                # interior may move and the common box can be too wide.
                v=sign*1000*U
                for margin in (1000000,100000):
                    rad=MAX-margin
                    trial(profile,3,flags=0,drag=U,radius=rad,velocity=vector(v))
                    distances=[]
                    for f in FRAMES:
                        _,p1=frame_axis(v,0,U,U,False,f,U//2)
                        distances.append(min(p1,U-p1)-rad)
                    assert (min(distances)>=MIN)==(margin==1000000)
                    assert distances[-1]>=MIN
        # FVI possible but exact maximum frame dormant.
        trial(radius,3,flags=0,drag=U,radius=-1,velocity=(U,0,0))
        trial(radius=0,flags=0,drag=U,velocity=(U,0,0))
    print(f'{cases} player FVI first mask cases; exact/possible arithmetic, inactive paths and byte preservation passed')


def ordinary_rotation_self_test(exe):
    """Exact Python frame oracle differs from the C prefix proof."""
    mi,ma = -(1 << 31),(1 << 31)-1
    drag_error = 'player rotation drag arithmetic'
    drag_profile = 'player rotation damping profile'
    mass_error = 'player rotation mass reciprocal'
    mass_profile = 'player rotation mass profile'
    accel_error = 'player rotation acceleration arithmetic'
    integrate_error = 'player rotation integration arithmetic'

    def frame_ok(v, torque, time):
        # Independent frame evaluation for mass Q, drag raw 1.
        count,rem = divmod(time,1024)
        for _ in range(count):
            v += torque
            if not mi<=v<=ma:
                return False
            v = v*(U-2)//U
        k = rem*U//1024
        v += k*torque//U
        if not mi<=v<=ma:
            return False
        return mi<=v*(U-k*2//U)//U<=ma

    def boundary(torque):
        # Inverse search for an exact last-residual overflow witness.
        lo,hi = (0,ma) if torque>0 else (mi,0)
        while lo<hi:
            mid = (lo+hi+1)//2 if torque>0 else (lo+hi)//2
            if frame_ok(mid,torque,13107):
                if torque>0:
                    lo=mid
                else:
                    hi=mid
            elif torque>0:
                hi=mid-1
            else:
                lo=mid+1
        return lo

    base,pig,rdl,_,_,_ = fixture(3)
    cases = 0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        end = FIXED_END+4+264
        passed = (0,'end of file',len(base),(2,0,2,0,0,0,0,0)+(0,)*8)

        def trial(section=None, code=7, **kwargs):
            nonlocal cases
            raw=rotation_input(base,**kwargs)
            s.write_bytes(raw)
            result=run(exe,s,p,l,locate=True)
            expected=(code,section,end,(0,)*16) if section else passed
            assert result==expected,(kwargs,result,expected)
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1

        # Exact multiply-by-five boundaries separate arithmetic from
        # the ordinary nonnegative contraction profile.
        for drag,section,code in (
                (mi,drag_error,7),(-429496730,drag_error,7),
                (-429496729,drag_profile,3),(-1,drag_profile,3),
                (0,None,0),(1,None,0),(26214,None,0),
                (26215,drag_profile,3),(429496729,drag_profile,3),
                (429496730,drag_error,7),(ma,drag_error,7)):
            trial(section,code,drag=drag)
        for mass,section,code in ((mi,mass_profile,3),(-2,mass_profile,3),
                (-1,mass_error,7),(0,mass_error,7),(1,mass_error,7),
                (2,mass_error,7),(3,None,0),(U,None,0),(ma,None,0)):
            trial(section,code,mass=mass)
        # Inactive union and inactive inner-branch controls.
        trial(movement=0,mass=0,drag=ma)
        trial(movement=3,mass=0,drag=ma)
        trial(pending=True,mass=0,drag=ma)
        trial(velocity=(0,0,0),thrust=(0,0,0),mass=0,drag=ma)
        trial(drag=0,mass=0,thrust=(ma,mi,ma))
        trial(flags=0,mass=0,velocity=(mi,ma,mi),thrust=(ma,mi,ma))
        trial(flags=1,drag=0,mass=0,velocity=(mi,ma,mi))
        trial(slot=1,mass=0,drag=ma)  # not the referenced player
        # Rotthrust alone activates the outer branch, and reciprocal
        # is evaluated even if no full FT step is required.
        trial(mass_error,mass=0,velocity=(0,0,0),thrust=(1,0,0))
        for axis in range(3):
            for torque in (-100000,100000):
                tv=[0,0,0]; tv[axis]=torque
                trial(accel_error,mass=3,thrust=tv)
            for value,torque in ((mi,-1),(ma,1)):
                vv=[0,0,0]; tv=[0,0,0]
                vv[axis]=value; tv[axis]=torque
                trial(integrate_error,velocity=vv,thrust=tv)
        # A saved value can survive all 12 full steps, then overflow
        # only at the largest residual (FrameTime=13107). Exhaust
        # every legal FrameTime for the independently found endpoint.
        for torque in (100000,-100000):
            limit=boundary(torque)
            bad=limit+(1 if torque>0 else -1)
            assert all(frame_ok(limit,torque,f) for f in range(436,13108))
            assert all(frame_ok(bad,torque,f) for f in range(436,13107))
            assert not frame_ok(bad,torque,13107)
            for axis in range(3):
                vv=[0,0,0]; tv=[0,0,0]; tv[axis]=torque
                vv[axis]=limit
                trial(velocity=vv,thrust=tv)
                vv[axis]=bad
                trial(integrate_error,velocity=vv,thrust=tv)
        # Fractional reciprocals: negative fixed products floor rather
        # than truncate, so +/-1 raw torque differs at double mass.
        trial(mass=2*U,velocity=(ma,0,0),thrust=(1,0,0))
        trial(integrate_error,mass=2*U,velocity=(mi,0,0),thrust=(-1,0,0))
        trial(integrate_error,mass=U//2,velocity=(ma-1,0,0),thrust=(1,0,0))
        trial(integrate_error,mass=U//2,velocity=(mi+1,0,0),thrust=(-1,0,0))
        trial(mass=U//2,drag=26214,velocity=(0,0,0),thrust=(100000,-100000,100000))
        trial(mass=3,drag=26214,velocity=(0,0,0),thrust=(1,-1,1))
        # Damping contracts even an extreme negative value; positive
        # mass and zero torque require no additional signed headroom.
        trial(velocity=(mi,ma,mi),drag=26214)
        trial(velocity=(mi,ma,mi),drag=1)
    print(f'{cases} ordinary rotation integration cases; exhaustive legal FrameTime witnesses and byte preservation passed')




def orientation_normalization_status(orientation, *, bank=0, flags=0x40,
                                     velocity=(1,0,0), thrust=(0,0,0),
                                     drag=1, movement=1, pending=False, slot=0, **unused):
    """Independent wide integer oracle after ordinary rotation arithmetic."""
    if slot or movement!=1 or pending or not any((*velocity,*thrust)):
        return 0,None
    max32=(1<<31)-1
    weights=(6,6,4) if bank else (4,2,4) if flags&1 else (2,1,2)
    rows=[sum(abs(orientation[r+3*c])*weights[c] for c in range(3)) for r in range(3)]
    if max(rows)>max32:
        return 3,'player orientation multiplication profile'
    if sum(x*x for x in rows)>max32**2:
        return 3,'player orientation normalization range'
    stationary=all(0<=v<=5 for v in velocity) and (not drag or not flags&0x40 or not any(thrust))
    if not any(orientation) or (stationary and not any(orientation[6:])):
        return 7,'player orientation zero forward'
    if not stationary:
        gram=[[sum(orientation[3*i+k]*orientation[3*j+k] for k in range(3))
               for j in range(3)] for i in range(3)]
        if (max(map(abs,orientation))>2*U or
                any(gram[i][i]<U*U//2 for i in range(3)) or
                any(abs(gram[i][j])>U*U//8 for i in range(3) for j in range(i))):
            return 3,'player orientation forward profile'
    return 0,None


def banking_self_test(exe):
    """Phase semantics plus the source-independent row-envelope fixtures."""
    ma,mi=(1<<31)-1,-(1<<31)
    section='player orientation multiplication profile'

    def signed_phase(n):
        return (n+32768)%65536-32768

    # Every old phase relative to the zero target, including the
    # antipodal signed tie. Translation on the ring covers all targets.
    for cap in (54,1638):
        for old in range(-32768,32768):
            d=signed_phase(-old)
            step=max(-cap,min(cap,d))
            after=signed_phase(old+step)
            assert abs(signed_phase(-after))==max(0,abs(d)-cap)
            assert -32768<=after<=32767
    assert signed_phase(32767+1)==-32768
    assert signed_phase(-32768-1)==32767
    assert signed_phase(-(-32768))==-32768
    assert signed_phase(-32768-32767)==1
    assert signed_phase(32767-(-32768))==-1

    base,pig,rdl,_,_,_=fixture(3)
    cases=0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig); l.write_bytes(rdl)
        end=FIXED_END+4+264
        passed=(0,'end of file',len(base),(2,0,2,0,0,0,0,0)+(0,)*8)

        def trial(reject=False, **kwargs):
            nonlocal cases
            raw=rotation_input(base,**kwargs)
            s.write_bytes(raw)
            result=run(exe,s,p,l,locate=True)
            code,diagnostic=orientation_normalization_status(**kwargs)
            assert (diagnostic==section)==reject,(kwargs,diagnostic,reject)
            expected=(code,diagnostic,end,(0,)*16) if diagnostic else passed
            assert result==expected,(kwargs,result,expected)
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1

        # Different rows and columns, sign asymmetry, all three budgets.
        # The model uses a wide Python weighted sum, not C's division.
        for flags,bank,weights in ((0x40,0,(2,1,2)),(0x41,0,(4,2,4)),
                                   (0x40,-32768,(6,6,4))):
            for row in range(3):
                for col,w in enumerate(weights):
                    for sign in (-1,1):
                        for delta in (0,1):
                            v=[0]*9
                            v[row+3*col]=sign*(ma//w+delta)
                            if any(x>ma or x<mi for x in v):
                                continue
                            rejected=any(sum(weights[c]*abs(v[r+3*c]) for c in range(3))>ma for r in range(3))
                            trial(rejected,orientation=v,flags=flags,bank=bank)
                # Weighted sums across the row, not independent entry
                # limits; distinct mathematical rows remain independent.
                a,b,c=weights
                v=[0]*9
                v[row]=ma//(4*a); v[row+3]=-ma//(4*b)
                left=ma-a*abs(v[row])-b*abs(v[row+3])
                v[row+6]=left//c
                trial(orientation=v,flags=flags,bank=bank)
                v[row+6]+=1
                trial(True,orientation=v,flags=flags,bank=bank)
            # Ordinary basis matrices and signed-angle extremes.
            trial(orientation=(U,0,0,0,U,0,0,0,U),flags=flags,bank=bank,
                  velocity=(mi,ma,mi),drag=0)
            trial(orientation=(0,U,0,-U,0,0,0,0,U),flags=flags,bank=bank)
        # Bank flag not required to unbank/reapply an existing bank.
        v=(ma//2,0,0,0,0,0,0,0,0)
        trial(orientation=v,flags=0,drag=0)
        trial(True,orientation=v,flags=0,drag=0,bank=1)
        trial(True,orientation=v,flags=1,drag=0)
        trial(True,orientation=v,flags=1,drag=1)
        trial(True,orientation=v,flags=1,drag=0,velocity=(0,0,0),thrust=(1,0,0))
        v=(mi,)*9
        trial(True,orientation=v,drag=0)
        trial(orientation=v,movement=0)
        trial(orientation=v,movement=3)
        trial(orientation=v,pending=True)
        trial(orientation=v,slot=1)
        trial(orientation=v,velocity=(0,0,0),thrust=(0,0,0))
        # A nonzero bank by itself does not activate the source branch.
        trial(orientation=v,velocity=(0,0,0),bank=-32768)
    print(f'{cases} orientation row-budget cases; 131072 cyclic bank transitions and byte preservation passed')



def orientation_normalization_self_test(exe):
    """Snapshot envelope and zero/uncertain-forward distinctions."""
    ma=(1<<31)-1
    base,pig,rdl,_,_,_=fixture(3)
    cases=0
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig); l.write_bytes(rdl)
        end=FIXED_END+4+264
        passed=(0,'end of file',len(base),(2,0,2,0,0,0,0,0)+(0,)*8)
        def trial(orientation, code, diagnostic=None, **kwargs):
            nonlocal cases
            raw=rotation_input(base,orientation=orientation,**kwargs)
            s.write_bytes(raw)
            result=run(exe,s,p,l,locate=True)
            assert orientation_normalization_status(orientation,**kwargs)==(code,diagnostic)
            expected=(code,diagnostic,end,(0,)*16) if code else passed
            assert result==expected,(orientation,kwargs,result,expected)
            assert s.read_bytes()==raw and p.read_bytes()==pig and l.read_bytes()==rdl
            cases+=1

        zero='player orientation zero forward'
        profile='player orientation forward profile'
        length='player orientation normalization range'
        identity=(U,0,0,0,U,0,0,0,U)
        no_forward=(U,0,0,0,U,0,0,0,0)
        # Exact zero-forward proof only with invariant zero or a
        # rotation whose angular increments remain zero.
        for vel in ((0,0,0),(1,0,0),(5,5,5)):
            trial(no_forward,7,zero,velocity=vel,thrust=(1,0,0),drag=0)
        for vel in ((6,0,0),(-1,0,0),(0,100000,0)):
            trial(no_forward,3,profile,velocity=vel,drag=0)
        trial((0,)*9,7,zero,velocity=(100000,0,0))
        trial((0,)*9,0,velocity=(0,0,0),bank=-32768)
        trial((0,)*9,0,pending=True)
        trial((0,)*9,0,slot=1)
        # Up zero, parallel, antiparallel, exact vertical and a tiny
        # forward vector: the engine has a defined fallback direction.
        for f in ((0,0,U),(0,U,0),(0,-U,0),(1,0,0),(1,1,1)):
            for u in ((0,0,0),f,tuple(-v for v in f)):
                mat=(0,0,0,*u,*f)
                trial(mat,0,velocity=(5,0,0),drag=0)
                trial(mat,3,profile,velocity=(6,0,0),drag=0)
        # General angular path with ordinary / slightly imperfect basis,
        # bank flags and sign combinations.
        for bank in (0,-32768):
            for flags in (0,1,0x40,0x41):
                for mat in (identity,(U,1,-1,2,U,-1,1,0,U)):
                    trial(mat,0,bank=bank,flags=flags,velocity=(0,100000,-10000),drag=0)
        # Exact Gram boundary for off-diagonal; compare both signs.
        for sign in (-1,1):
            for off in (U//8,U//8+1):
                mat=(U,0,0,sign*off,U,0,0,0,U)
                trial(mat,0 if off==U//8 else 3,None if off==U//8 else profile,
                      velocity=(6,0,0),drag=0)
        # Individual row products fit, but the root range can fail
        # when independent row bounds compose to a vector.
        for sign in (-1,1):
            for flags,bank,w in ((0,0,1),(1,0,2),(0,1,6)):
                # Put the entire row budget into the up column.
                # Keep the forward column nonzero in another row.
                mat=(0,0,0,sign*(ma//w),sign*(ma//w),0,0,0,1)
                trial(mat,3,length,flags=flags,bank=bank,drag=0)
        # A single row exactly at S leaves no squared headroom.
        mat=(0,0,0,ma,0,0,0,0,1)
        trial(mat,3,length,flags=0,drag=0)
        mat=(0,0,0,ma-1,0,0,0,0,1)
        trial(mat,0,flags=0,drag=0)
    print(f'{cases} orientation normalization snapshot cases; fallback/hold distinctions and byte preservation passed')


def boss_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3)
    boss = len(save)-MAP_BYTES-FOOTER_BYTES-52
    flag_offset = 38444+298  # active fixture robot ID 0
    with tempfile.TemporaryDirectory() as folder:
        s, p, l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        good = (0, 'end of file', len(save), (2,0,2,0,0,0,0,0)+(0,)*8)
        for flag, death, now, start, rejected in (
            (0,1,0,2147483647,False),
            (1,0,0,2147483647,False),
            (1,1,0,2147483647,True),
            (2,1,2147483647,-2147483648,True),
            (2,1,-2147483648,0,False),
            (1,1,0,2147483647-6*U,False),
            (1,1,10*U,9*U,False),
            (2,1,-2147483648,1,True)):
            assets = bytearray(pig)
            assets[flag_offset] = flag
            changed = bytearray(save)
            struct.pack_into('<i', changed, 0x13b9, now)
            struct.pack_into('<ii', changed, boss+32, start, death)
            p.write_bytes(assets)
            s.write_bytes(changed)
            expected = (7, 'boss death arithmetic', boss+52, (0,)*16) if rejected else good
            assert run(exe,s,p,l,locate=True) == expected
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,assets,rdl)
        assets[flag_offset] = 3
        p.write_bytes(assets)
        s.write_bytes(save)
        assert run(exe,s,p,l,locate=True) == (
            8, 'AI boss resource flag', FIXED_END+4+2*264, (0,)*16)
        assert s.read_bytes() == save and p.read_bytes() == assets
    print('9 resource-defined boss integration cases; byte preservation passed')


def ai_index_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3)
    robot = FIXED_END+4+264
    local = len(save)-MAP_BYTES-FOOTER_BYTES-AI_BYTES+8+184
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        good = (0, 'end of file', len(save), (2,0,2,0,0,0,0,0)+(0,)*8)
        for at, bound, section, end in (
                (robot+159,9,'objects',robot+264),
                (robot+160,6,'objects',robot+264),
                (robot+161,6,'objects',robot+264),
                (local,4,'AI local state',local+184)):
            for value in (bound, bound+1, 255):
                changed = bytearray(save)
                changed[at] = value
                s.write_bytes(changed)
                expected = good if value == bound else (7,section,end,(0,)*16)
                assert run(exe,s,p,l,locate=True) == expected
                assert s.read_bytes() == changed
        # Stale bytes in unused slot and its local record must be ignored.
        changed = bytearray(save)
        changed[robot+264+159:robot+264+162] = b'\xff'*3
        changed[local+184] = 255
        s.write_bytes(changed)
        assert run(exe,s,p,l,locate=True) == good
        assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('13 integrated AI index cases; byte preservation passed')


def saved_model_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3)
    robot = FIXED_END+4+264
    save[robot+12] = 1
    # The second model has four real roots, only three initially
    # declared. Increasing its declared count exposes the fourth
    # valid root rather than relying on aliases to EOF commands.
    pig = pig_fixture((4, 4))
    struct.pack_into('<I', pig, 62488, 3)
    struct.pack_into('<I', pig, 38448, 1)
    struct.pack_into('<HH', pig, 38444+302, 1, 0)
    struct.pack_into('<h', pig, 53028, 3)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        p.write_bytes(pig)
        s.write_bytes(save)
        good = (0, 'end of file', len(save), (2,0,2,0,0,0,0,0)+(0,)*8)
        assert run(exe,s,p,l,locate=True) == good
        struct.pack_into('<I', save, robot+188, 1)
        s.write_bytes(save)
        assert run(exe,s,p,l,locate=True) == (8,'objects',robot+264,(0,)*16)
        struct.pack_into('<I', pig, 62488, 4)
        p.write_bytes(pig)
        assert run(exe,s,p,l,locate=True) == good
        assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (save,pig,rdl)
    print('3 integrated saved-model cases; byte preservation passed')


def override_self_test(exe):
    save, _, rdl, _, _, _ = fixture(3)
    robot = FIXED_END+4+264
    pig = pig_fixture((2, 2))
    pig[61754+733] = 2
    # Both streams are valid; the selected LOD may have more
    # Textures than the starting override list has initialized.
    good = (0,'end of file',len(save),(2,0,2,0,0,0,0,0)+(0,)*8)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for first, later, mask, override, render, accepted in (
                (1,2,0,-1,1,True), (1,2,0,0,1,False),
                (1,2,1,0,1,True), (1,2,2,0,1,True),
                (1,2,4,0,1,False), (1,2,0x80000000,0,1,False),
                (1,2,4,-1,1,False), (11,2,1,0,1,False),
                (11,2,1,-1,1,True), (10,10,0,0,1,True),
                (10,10,0,584,1,False), (1,2,0xffffffff,584,0,True)):
            pig[61754+730],pig[62488+730] = first,later
            changed = bytearray(save)
            changed[robot+12] = render
            struct.pack_into('<Ii',changed,robot+252,mask,override)
            p.write_bytes(pig)
            s.write_bytes(changed)
            expected = good if accepted else (8,'objects',robot+264,(0,)*16)
            assert run(exe,s,p,l,locate=True) == expected, (first,later,mask,override,render)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('12 integrated override and part-mask cases; byte preservation passed')


def inner_weapon_self_test(exe):
    save, _, rdl, _, _, _ = fixture(3)
    obj = FIXED_END+4+264
    pig = pig_fixture((4,1,3))
    # Inner model 1 has a larger normal texture list in its LOD model 2.
    # A nonzero mask never uses that successor.
    pig[62488+730],pig[62488+733],pig[63222+730] = 1,3,11
    good = (0,'end of file',len(save),(2,0,0,0,0,0,0,0)+(0,)*8)
    cases = (
        (1,0,-1,1,0,True), (1,1,-1,1,2,True),
        (1,2,-1,1,2,False), (2,4,-1,1,0,True),
        (2,8,-1,1,2,False), (3,0,-1,1,2,False),
        (127,0,-1,1,0,False), (128,8,-1,1,2,True),
        (254,8,-1,1,2,True), (255,8,-1,1,2,True),
        (127,8,0,1,0,True), (127,0,0,1,2,True),
        (127,0xffffffff,584,0,2,True), (0,8,-1,1,0,True),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for inner,mask,override,render,nominal,accepted in cases:
            pig[57832],pig[57834] = nominal,inner
            changed = bytearray(save)
            changed[obj+4],changed[obj+10],changed[obj+12] = 5,0,render
            struct.pack_into('<Ii',changed,obj+252,mask,override)
            p.write_bytes(pig)
            s.write_bytes(changed)
            expected = good if accepted else (8,'objects',obj+264,(0,)*16)
            assert run(exe,s,p,l,locate=True) == expected, (inner,mask,override,render,nominal)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print(f'{len(cases)} integrated inner weapon model cases; byte preservation passed')


def morph_state_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3)
    robot = FIXED_END+4+264
    save[robot+12] = 1
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        good = (0, 'end of file', len(save), (2,0,2,0,0,0,0,0)+(0,)*8)
        s.write_bytes(save)
        assert run(exe,s,p,l,locate=True) == good
        for control, render in ((11,1), (1,6), (11,6)):
            changed = bytearray(save)
            changed[robot+10], changed[robot+12] = control, render
            s.write_bytes(changed)
            assert run(exe,s,p,l,locate=True) == (7,'objects',robot+264,(0,)*16)
            assert s.read_bytes() == changed
        changed = bytearray(save)
        changed[robot+264+10], changed[robot+264+12] = 11, 6
        s.write_bytes(changed)
        assert run(exe,s,p,l,locate=True) == good
        assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('5 integrated morph-state cases; byte preservation passed')


def powerup_control_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3)
    robot = FIXED_END+4+264
    save[robot+4], save[robot+10], save[robot+12] = 3, 13, 0
    struct.pack_into("<I", save, robot+90, 0x3fffffff)
    pig = bytearray(pig)
    struct.pack_into('<ii', pig, 22916+82*65, 10, 1)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        for clip in (65, 64, 70, -1):
            changed = bytearray(save)
            struct.pack_into('<i', changed, robot+188, clip)
            s.write_bytes(changed)
            result = run(exe,s,p,l,locate=True)
            expected = (0,'end of file',len(save)) if clip == 65 else (8,'objects',robot+264)
            assert result[:3] == expected
            assert s.read_bytes() == changed
        changed[robot+10] = 0
        s.write_bytes(changed)
        assert run(exe,s,p,l,locate=True)[:3] == (0,'end of file',len(save))
        assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
        changed[robot+10] = 13
        struct.pack_into('<i', changed, robot+188, 65)
        s.write_bytes(changed)
        for duration in (0, -1, -2147483648, 1, 2147483647):
            struct.pack_into('<i', pig, 22920+82*65, duration)
            p.write_bytes(pig)
            expected = (0,'end of file',len(save)) if duration > 0 else (8,'objects',robot+264)
            assert run(exe,s,p,l,locate=True)[:3] == expected
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
        for timer in (-2147483648, -2147483648+13106, -2147483648+13107, -1, 0, 2147483647):
            struct.pack_into('<i', changed, robot+192, timer)
            s.write_bytes(changed)
            expected = (0,'end of file',len(save)) if timer >= -2147483648+13107 else (8,'objects',robot+264)
            assert run(exe,s,p,l,locate=True)[:3] == expected
            assert s.read_bytes() == changed
        struct.pack_into('<i', changed, robot+192, -2147483648)
        changed[robot+10] = 0
        s.write_bytes(changed)
        assert run(exe,s,p,l,locate=True)[:3] == (0,'end of file',len(save))
        assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('17 integrated powerup-control, duration and timer cases; byte preservation passed')


def lifetime_clip_self_test(exe):
    save, pig, rdl, _, _, _ = fixture(3)
    obj = FIXED_END+4+264
    pig = bytearray(pig)
    struct.pack_into('<ii', pig, 22912+82*65, 1, 10)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for kind, rid, render, life, clip, play, accepted in (
                (5, 15, 7, 1, 65, 1, True),
                (5, 15, 7, 1, 64, 1, False),
                (5, 15, 7, 1, 70, 1, False),
                (5, 15, 7, 1, 255, 1, False),
                (5, 15, 7, 0, 65, 0, False),
                (5, 15, 7, -1, 65, -1, False),
                (5, 15, 0, 1, 255, 0, True),
                (1, 65, 2, 1, 255, 1, True),
                (1, 65, 2, 1, 255, 0, False),
                (1, 65, 2, 0, 255, 0, True),
                (1, 65, 2, -1, 255, -1, True),
                (1, 65, 2, 32768, 255, 1, False),
                (1, 65, 2, 3640, 255, 1, True),
                (1, 65, 2, 3641, 255, 1, False),
                (5, 15, 7, 2147483647, 65, 2147483647, False),
                (5, 15, 7, 2147483647, 65, 1, True),
                (5, 15, 7, -3640, 65, 1, True),
                (5, 15, 7, -3641, 65, 1, False)):
            changed = bytearray(save)
            changed[obj+4], changed[obj+5], changed[obj+10], changed[obj+12] = kind, rid, 2 if kind == 1 else 0, render
            if kind == 1:
                struct.pack_into("<ii", changed, obj+158, -1, -1)
            struct.pack_into('<i', changed, obj+90, life)
            struct.pack_into('<i', changed, obj+188, -1)
            pig[57832+115*15+15] = clip
            struct.pack_into('<i', pig, 22912+82*65, play)
            s.write_bytes(changed)
            p.write_bytes(pig)
            expected = (0,'end of file',len(save)) if accepted else (8,'objects',obj+264)
            assert run(exe,s,p,l,locate=True)[:3] == expected
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('18 integrated lifetime clip and arithmetic cases; byte preservation passed')


def wall_duration_self_test(exe, baseline=False):
    save, pig, rdl, _, _, _ = fixture(3)
    start = FIXED_END+4+3*264
    w0, w1 = bytearray(24), bytearray(24)
    for w, seg, side in ((w0, 0, 3), (w1, 1, 1)):
        struct.pack_into('<II', w, 0, seg, side)
        struct.pack_into('<I', w, 12, 0xffffffff)
        w[19], w[20] = 255, 29
    save = bytearray(save[:start]+struct.pack('<I', 2)+w0+w1+save[start+4:])
    sides = start+4+48+8
    struct.pack_into('<H', save, sides+6*3, 0)
    struct.pack_into('<H', save, sides+6*7, 1)
    pig = bytearray(pig)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for kind, frames, play, accepted in (
                (2, 20, 20, True), (2, 20, 19, False),
                (2, 20, 0, False), (2, 20, -1, False),
                (2, 1, 1, True), (2, 20, 2147483647, True),
                (1, 20, 0, True), (4, 20, 0, True),
                (2, 20, -2147483648, False)):
            save[start+4+16] = save[start+4+24+16] = kind
            struct.pack_into('<ih', pig, 36460+66*29, play, frames)
            s.write_bytes(save)
            p.write_bytes(pig)
            expected = (0,'end of file',len(save)) if accepted or baseline else (8,'walls',start+4+24)
            assert run(exe,s,p,l,locate=True)[:3] == expected
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (save,pig,rdl)
    print('9 integrated wall duration cases; byte preservation passed (baseline=%s)' % baseline)


def door_time_self_test(exe, baseline=False):
    save, pig, rdl, _, _, _ = fixture(3)
    start = FIXED_END+4+3*264
    walls = []
    for seg, side in ((0, 3), (1, 1)):
        w = bytearray(24)
        struct.pack_into('<II', w, 0, seg, side)
        struct.pack_into('<I', w, 12, 0xffffffff)
        w[16], w[19], w[20] = 2, 255, 29
        walls.append(w)
    save = bytearray(save[:start]+struct.pack('<I', 2)+b''.join(walls)+save[start+4:])
    door_count = start+4+48
    door = struct.pack('<I4Hi', 1, 0, 65535, 1, 65535, 0)
    save[door_count:door_count+4] = struct.pack('<I', 1)+door
    sides = door_count+4+16+4
    struct.pack_into('<H', save, sides+6*3, 0)
    struct.pack_into('<H', save, sides+6*7, 1)
    pig = bytearray(pig)
    struct.pack_into('<ih', pig, 36460+66*29, 65536, 5)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        for state, elapsed, accepted in (
                (0, -1, True), (1, -1, False), (2, -1, False),
                (3, -2147483648, False), (1, 0, True),
                (2, 327680, True), (3, 65537, True),
                (1, 2147483647-13107, True), (1, 2147483647-13106, False),
                (2, 2147483647, False), (3, 2147483647, False)):
            save[start+4+18] = save[start+4+24+18] = state
            struct.pack_into('<i', save, door_count+4+12, elapsed)
            s.write_bytes(save)
            expected = (0,'end of file',len(save)) if accepted or baseline else (7,'door timer',door_count+20)
            assert run(exe,s,p,l,locate=True)[:3] == expected
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (save,pig,rdl)
    print('11 integrated door time cases; byte preservation passed (baseline=%s)' % baseline)


def door_membership_self_test(exe, baseline=False):
    save, pig, rdl, _, _, _ = fixture(3)
    start = FIXED_END+4+3*264
    walls = []
    for seg, side in ((0, 3), (1, 1), (1, 3), (2, 1)):
        w = bytearray(24)
        struct.pack_into('<II', w, 0, seg, side)
        struct.pack_into('<I', w, 12, 0xffffffff)
        w[16], w[19], w[20] = 2, 255, 29
        walls.append(w)
    pig = bytearray(pig)
    struct.pack_into('<ih', pig, 36460+66*29, 65536, 5)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        for states, parts, ids, failure in (
                ((0,0,0,0), 0, (), None),
                ((1,1,0,0), 0, (), None),
                ((2,2,0,0), 0, (), None),
                ((3,2,0,0), 0, (), 'door reversal membership'),
                ((3,2,0,0), 1, (0,65535,1,65535), None),
                ((1,1,3,2), 1, (0,65535,1,65535), 'door reversal membership'),
                ((1,1,3,2), 2, (0,2,1,3), None),
                ((1,1,3,2), 2, (0,2,3,1), 'door face pair'),
                ((2,2,1,1), 2, (1,3,0,2), None),
                ((0,0,0,0), 2, (0,2,3,1), None)):
            for w, state in zip(walls, states):
                w[18] = state
            doors = struct.pack('<I', bool(parts))
            if parts:
                doors += struct.pack('<I4Hi', parts, *ids, 0)
            changed = bytearray(save[:start]+struct.pack('<I', 4)+b''.join(walls)+doors+save[start+8:])
            door_end = start+4+96+len(doors)
            sides = door_end+4
            for i, side in enumerate((3,7,9,13)):
                struct.pack_into('<H', changed, sides+6*side, i)
            s.write_bytes(changed)
            expected = (0,'end of file',len(changed)) if failure is None or baseline else (7,failure,door_end)
            assert run(exe,s,p,l,locate=True)[:3] == expected, (states, parts, ids, expected)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('10 integrated door membership cases; byte preservation passed (baseline=%s)' % baseline)


def linked_door_self_test(exe, baseline=False):
    """A linked wall is a different doorway, not its reciprocal face."""
    save, pig, rdl, _, _, _ = fixture(3)
    start = FIXED_END+4+3*264
    pig = bytearray(pig)
    struct.pack_into('<ih', pig, 36460+66*29, 65536, 5)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        for links, types, boundary, failure in (
                ((-1,-1,-1,-1), (2,2,2,2), False, None),
                ((2,-1,0,-1), (2,2,2,2), False, None),
                ((3,-1,-1,0), (2,2,2,2), False, None),
                ((-1,3,-1,1), (2,2,2,2), False, None),
                ((1,0,-1,-1), (2,2,2,2), False, 'linked door faces'),
                ((2,-1,0,-1), (2,2,1,2), False, 'linked door type'),
                ((2,-1,0,-1), (4,2,2,2), False, 'linked door type'),
                ((2,-1,0,-1), (1,2,1,2), False, None),
                ((2,-1,0,-1), (2,2,2,2), True, 'linked door faces')):
            walls = []
            faces = ((0,0 if boundary else 3), (1,1), (1,3), (2,1))
            for (seg,side), link, kind in zip(faces, links, types):
                w = bytearray(24)
                struct.pack_into('<II', w, 0, seg, side)
                struct.pack_into('<i', w, 12, link)
                w[16], w[19], w[20] = kind, 255, 29
                walls.append(w)
            changed = bytearray(save[:start]+struct.pack('<I', 4)+b''.join(walls)+save[start+4:])
            wall_end = start+4+96
            sides = wall_end+8
            for i, (seg,side) in enumerate(faces):
                struct.pack_into('<H', changed, sides+6*(seg*6+side), i)
            s.write_bytes(changed)
            expected = (0,'end of file',len(changed)) if failure is None or baseline else (7,failure,wall_end)
            assert run(exe,s,p,l,locate=True)[:3] == expected, (links, types, boundary, expected)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('9 integrated linked door cases; byte preservation passed (baseline=%s)' % baseline)


def door_reserve_self_test(exe, baseline=False):
    """Check opposite wall ownership and the spare ActiveDoors slot."""
    save, pig, rdl, _, _, _ = fixture(3)
    start = FIXED_END+4+3*264
    pig = bytearray(pig)
    struct.pack_into('<ih', pig, 36460+66*29, 65536, 5)
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/n for n in ('save.sg0','assets.pig','level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        for kind, mapped, sentinel, linked, accepted in (
                (2, True, False, True, True),
                (2, True, True, True, True),
                (4, True, False, True, False),
                (2, False, True, True, False),
                (4, True, False, False, True),
                (2, False, True, False, True)):
            walls = []
            faces = ((0,3), (1,3), (1,1), (2,1))
            for i, (seg,side) in enumerate(faces):
                w = bytearray(24)
                struct.pack_into('<II', w, 0, seg, 0xffffffff if i == 2 and sentinel else side)
                struct.pack_into('<i', w, 12, 1-i if linked and i < 2 else -1)
                w[16], w[19], w[20] = kind if i == 2 else 2, 255, 29
                walls.append(w)
            changed = bytearray(save[:start]+struct.pack('<I', 4)+b''.join(walls)+save[start+4:])
            sides = start+4+96+8
            for i, (seg,side) in enumerate(faces):
                if i != 2 or mapped:
                    struct.pack_into('<H', changed, sides+6*(seg*6+side), i)
            s.write_bytes(changed)
            expected = (0,'end of file',len(changed)) if accepted or baseline else (7,'linked door opposite',sides+3*36)
            assert run(exe,s,p,l,locate=True)[:3] == expected, (kind, mapped, sentinel, linked)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
        save, _, rdl, _, _, _ = fixture(52)
        l.write_bytes(rdl)
        for count in (49, 50, 51):
            walls, doors = [], []
            for i in range(count):
                for seg,side in ((i,3),(i+1,1)):
                    w = bytearray(24)
                    struct.pack_into('<II', w, 0, seg, side)
                    struct.pack_into('<i', w, 12, -1)
                    w[16], w[18], w[19], w[20] = 2, 2, 255, 29
                    walls.append(w)
                doors.append(struct.pack('<I4Hi', 1, 2*i, 65535, 2*i+1, 65535, 0))
            wall_end = start+4+48*count
            changed = bytearray(save[:start]+struct.pack('<I', 2*count)+b''.join(walls)+
                                struct.pack('<I', count)+b''.join(doors)+save[start+8:])
            sides = wall_end+4+16*count+4
            for i in range(count):
                struct.pack_into('<H', changed, sides+6*(6*i+3), 2*i)
                struct.pack_into('<H', changed, sides+6*(6*(i+1)+1), 2*i+1)
            s.write_bytes(changed)
            if count == 51:
                expected = (5,'doors',wall_end+4)
            elif count == 50 and not baseline:
                expected = (7,'door list capacity',wall_end+4)
            else:
                expected = (0,'end of file',len(changed))
            assert run(exe,s,p,l,locate=True)[:3] == expected, count
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print('9 integrated door reserve/opposite cases; byte preservation passed (baseline=%s)' % baseline)


def replacement_self_test(exe):
    save, pig, rdl, _, _, _ = fixture()
    directory, = struct.unpack_from('<I', pig)
    n, = struct.unpack_from('<I', pig, 61750)
    with tempfile.TemporaryDirectory() as folder:
        s, p, l = (Path(folder)/name for name in ('save.sg0', 'assets.pig', 'level.rdl'))
        s.write_bytes(save)
        l.write_bytes(rdl)
        p.write_bytes(pig)
        good = run(exe, s, p, l)
        assert good[0] == 0
        for table in range(2):
            base = directory-6640+160+340*table
            for source, value, accepted in ((0,-1,True), (0,0,True),
                    (0,n,False), (0,-2,False), (0,85,False), (84,-2,True)):
                changed = bytearray(pig)
                struct.pack_into('<i', changed, base+4*source, value)
                p.write_bytes(changed)
                expected = good if accepted else (8, 'PIG metadata', 0, (0,)*8)
                assert run(exe, s, p, l) == expected
                assert (s.read_bytes(), p.read_bytes(), l.read_bytes()) == (save, changed, rdl)
    print('12 integrated replacement table cases; byte preservation passed')


def explosion_target_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    pig = pig_fixture((4,2,1,3))
    directory, = struct.unpack_from('<I', pig)
    # The newly checked spawn may select clip 0 (robot) or 2 (default).
    for clip in (0, 2):
        struct.pack_into('<iii', pig, 22912+82*clip, 1, 1, 1)
    tail = directory-6640
    struct.pack_into('<170i', pig, tail+160, *([-1]*170))
    struct.pack_into('<i', pig, tail+160, 1)  # dying[0]
    struct.pack_into('<i', pig, tail+500, 2)  # dead[0]
    struct.pack_into('<i', pig, tail+504, 2)  # dead[1]
    slots = FIXED_END+4
    cases = (
        (0,-1,8,-1,1,2,2,0,True),     # spawn: mask resets
        (-1,0,8,-1,1,2,2,0,False),     # delete: mask preserved
        (0,0,8,-1,1,2,2,0,False),      # both stages
        (-1,-1,8,-1,1,2,2,0,True),     # inactive timers
        (-2,-2,8,-1,1,2,2,0,True),     # other negative values
        (0,-1,8,-1,2,2,2,0,False),     # one-root dying preserves mask
        (0,-1,1,-1,2,2,2,0,True),
        (0,-1,0,0,1,2,3,0,False),      # bad post-dying override
        (0,-1,0,0,3,2,2,0,False),      # bad dying/debris override
        (0,-1,0,-1,3,2,2,0,True),      # normal list independent
        (0,-1,8,-1,1,2,2,2,True),      # flagged source is out of scope
        (-1,0,1,-1,1,2,2,0,True),
        (0,-1,8,-1,-1,2,2,0,True),     # absent dying still resets current mask
        (0,-1,8,-1,1,2,-1,0,True),     # absent post-dying dead
    )
    # Make the last model's override list too large, without making its
    # ordinary polygon texture list invalid.
    pig[61754+734*3+730] = 11
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False,True):
            for spawn,delete,mask,override,dying,dead0,dead1,flags,accepted in cases:
                changed = bytearray(save)
                target,source = ((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,typ in ((target,2),(source,1)):
                    changed[pos:pos+264] = bytes(264)
                    changed[pos+4] = typ
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+12] = 1
                struct.pack_into('<Ii',changed,target+252,mask,override)
                changed[source+10],changed[source+13] = 2,flags
                struct.pack_into('<iiH',changed,source+158,spawn,delete,(target-slots)//264)
                struct.pack_into('<i',pig,tail+160,dying)
                struct.pack_into('<ii',pig,tail+500,dead0,dead1)
                s.write_bytes(changed); p.write_bytes(pig)
                result = run(exe,s,p,l)
                expected = (0,'end of file',len(changed)) if accepted else (8,'explosion target model',target+264)
                assert result[:3] == expected, (reverse,spawn,delete,mask,override,dying,dead0,dead1,flags,result[:3])
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print(f'{2*len(cases)} integrated scheduled explosion model cases; byte preservation passed')


def explosion_union_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    pig = pig_fixture()
    # The newly checked spawn may select clip 0 (robot) or 2 (default).
    for clip in (0, 2):
        struct.pack_into('<iii', pig, 22912+82*clip, 1, 1, 1)
    tail = struct.unpack_from('<I', pig)[0]-6640
    struct.pack_into('<170i', pig, tail+160, *([-1]*170))
    # Sparse clips 0, 65 and 69; 69 has no positive frame duration.
    for clip,frames,duration in ((0,5,1),(65,3,1),(69,2,0)):
        struct.pack_into('<ii', pig, 22916+82*clip, frames, duration)
    slots = FIXED_END+4
    # raw source, replacement, renderer, control, frame, spawn, delete,
    # source flags, target flags, accepted. The current clip is always
    # valid when it is interpreted by the ordinary resource pass.
    cases = (
        (84,-1,0,0,0,0,-1,0,0,True),
        (85,-1,0,0,0,-1,0,0,0,False),
        (-1,-1,0,0,0,0,-1,0,0,False),
        (0x7fffffff,-1,0,0,0,-1,0,0,0,False),
        (85,-1,0,0,0,-1,-1,0,0,True),
        (85,-1,0,0,0,0,-1,2,0,True),
        (85,-1,0,0,0,0,-1,0,2,True),
        (84,-2,0,0,0,0,0,0,0,True),
        (65,69,4,0,1,-1,0,0,0,True),
        (65,69,4,0,2,0,-1,0,0,False),
        (65,70,4,0,0,-1,0,0,0,False),
        (65,-2,5,0,0,0,-1,0,0,False),
        (65,64,5,0,0,-1,0,0,0,False),
        (65,0,5,0,2,0,0,0,0,True),
        (65,-1,5,0,2,0,-1,0,0,True),
        (65,69,0,13,0,0,-1,0,0,False),
        (65,0,0,13,0,-1,0,0,0,True),
        (65,69,5,13,0,-1,0,0,0,False),
        (65,0,5,13,2,-1,0,0,0,True),
        (65,0,2,0,0,-1,0,0,0,True),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False,True):
            for raw,link,render,control,frame,spawn,delete,sflags,tflags,accepted in cases:
                changed = bytearray(save)
                target,source = ((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,typ in ((target,3),(source,1)):
                    changed[pos:pos+264] = bytes(264)
                    changed[pos+4] = typ
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+10],changed[target+12],changed[target+13] = control,render,tflags
                changed[target+196] = frame
                if control == 13:
                    struct.pack_into("<I", changed, target+90, 0x3fffffff)
                struct.pack_into('<i',changed,target+188,raw)
                changed[source+10],changed[source+13] = 2,sflags
                struct.pack_into('<iiH',changed,source+158,spawn,delete,(target-slots)//264)
                struct.pack_into('<85i',pig,tail+500,*([-1]*85))
                if 0 <= raw < 85:
                    struct.pack_into('<i',pig,tail+500+4*raw,link)
                s.write_bytes(changed); p.write_bytes(pig)
                result = run(exe,s,p,l)
                expected = (0,'end of file',len(changed)) if accepted else (8,'explosion target model',target+264)
                assert result[:3] == expected, (reverse,raw,link,render,control,frame,result[:3])
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print(f'{2*len(cases)} integrated nonpolygon explosion union cases; byte preservation passed')



def explosion_spawn_index_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    pig = pig_fixture()
    # The newly checked spawn may select clip 0 (robot) or 2 (default).
    for clip in (0, 2):
        struct.pack_into('<iii', pig, 22912+82*clip, 1, 1, 1)
    tail = struct.unpack_from('<I', pig)[0]-6640
    struct.pack_into('<170i', pig, tail+160, *([-1]*170))
    slots = FIXED_END+4
    # Declared robots, target type, id, renderer, spawn, delete, flags,
    # expected diagnostic; no change to the earlier model/union bounds.
    cases = (
        (0,11,0,0,0,-1,0,0,None),
        (0,11,29,0,0,-1,0,0,None),
        (0,11,30,0,0,-1,0,0,'explosion spawn robot index'),
        (24,11,24,0,0,-1,0,0,None),
        (24,11,29,1,0,-1,0,0,None),
        (24,11,30,1,0,-1,0,0,'explosion spawn robot index'),
        (30,11,29,1,0,0,0,0,None),
        (30,11,30,1,0,0,0,0,'explosion spawn robot index'),
        (24,11,255,0,0,-1,0,0,'explosion spawn robot index'),
        (24,11,255,0,-1,0,0,0,None),
        (24,11,255,0,-1,-1,0,0,None),
        (24,11,255,0,-2,0,0,0,None),
        (24,11,255,0,0,-1,2,0,None),
        (24,11,255,0,0,-1,0,2,None),
        (24,255,255,0,0,-1,0,0,None),
        (24,3,30,0,0,-1,0,0,'explosion spawn robot index'),
        (24,3,29,0,0,-1,0,0,None),
        (24,2,23,0,0,-1,0,0,None),
        (24,2,24,0,0,-1,0,0,'objects'),
        (30,2,30,0,-1,0,0,0,'objects'),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False,True):
            for n,typ,oid,render,spawn,delete,sflags,tflags,error in cases:
                changed = bytearray(save)
                target,source = ((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,typ),(source,1)):
                    changed[pos:pos+264] = bytes(264)
                    changed[pos+4] = t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+5],changed[target+12],changed[target+13] = oid,render,tflags
                struct.pack_into("<I",changed,target+90,0x3fffffff)
                struct.pack_into('<i',changed,target+256,-1)
                changed[source+10],changed[source+13] = 2,sflags
                struct.pack_into('<iiH',changed,source+158,spawn,delete,(target-slots)//264)
                struct.pack_into('<I',pig,38440,n)
                s.write_bytes(changed); p.write_bytes(pig)
                result = run(exe,s,p,l)
                expected = (0,'end of file',len(changed)) if error is None else (8,error,target+264)
                assert result[:3] == expected, (reverse,n,typ,oid,render,spawn,delete,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print(f'{2*len(cases)} integrated explosion spawn index cases; byte preservation passed')




def explosion_spawn_payload_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = pig_fixture()
    tail = struct.unpack_from('<I', base)[0]-6640
    struct.pack_into('<170i', base, tail+160, *([-1]*170))
    for clip in (0, 2, 69):
        struct.pack_into('<iii', base, 22912+82*clip, 1, 3, 1)
    slots = FIXED_END+4
    # Target type, ID, raw robot clip, sound, normal/alternate/indirect
    # values, play time of selected clip, active timers/flags, diagnosis.
    cases = (
        (2,0,69,249,249,255,0,1,0,-1,0,0,None),
        (2,23,-2,-32768,255,255,255,1,0,-1,0,0,None),
        (2,0,70,0,0,255,0,1,0,-1,0,0,'secondary explosion preload'),
        (2,0,256,0,0,255,0,1,0,-1,0,0,'secondary explosion preload'),
        (2,0,68,0,0,255,0,1,0,-1,0,0,'explosion spawn vclip'),
        (2,0,69,250,0,255,0,1,0,-1,0,0,'explosion spawn sound'),
        (11,29,32767,249,249,255,0,1,0,-1,0,0,None),
        (11,29,32767,250,0,255,0,1,0,-1,0,0,'explosion spawn sound'),
        (11,29,32767,249,250,255,0,1,0,-1,0,0,'explosion spawn sound'),
        (11,29,32767,249,249,1,255,1,0,-1,0,0,'explosion spawn sound'),
        (11,29,32767,249,249,1,249,1,0,-1,0,0,None),
        (11,29,32767,249,249,255,255,0x40000000,0,-1,0,0,'explosion spawn vclip'),
        (11,29,32767,249,249,255,255,0x3fffffff,0,-1,0,0,None),
        (11,29,32767,249,249,255,255,0,0,-1,0,0,None),
        (11,29,32767,249,249,255,255,-2147483648,0,-1,0,0,'explosion spawn vclip'),
        (11,29,32767,249,249,255,255,-2147483648+65536//5,0,-1,0,0,None),
        (11,29,32767,250,250,255,0,-2147483648,-1,0,0,0,None),
        (11,29,32767,250,250,255,0,-2147483648,0,-1,2,0,None),
        (11,29,32767,250,250,255,0,-2147483648,0,-1,0,2,None),
        (11,30,32767,250,250,255,0,1,0,-1,0,0,'explosion spawn robot index'),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False, True):
            for typ,rid,rv,sound,n,a,other,play,spawn,delete,sflags,tflags,error in cases:
                changed, pig = bytearray(save), bytearray(base)
                target,source = ((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,typ),(source,1)):
                    changed[pos:pos+264] = bytes(264)
                    changed[pos+4] = t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+5],changed[target+13] = rid,tflags
                struct.pack_into("<I",changed,target+90,0x3fffffff)
                changed[source+10],changed[source+13] = 2,sflags
                struct.pack_into('<iiH',changed,source+158,spawn,delete,(target-slots)//264)
                if rid < 30:
                    struct.pack_into('<hh',pig,38444+486*rid+116,rv,sound)
                if 0 <= sound < 250:
                    pig[tail+1824+sound],pig[tail+2074+sound] = n,a
                    pig[tail+1824+1] = other
                # Type-specific Vclip selection; for invalid selector use
                # an independent defined clip as a harmless mutation.
                selected = rv if typ == 2 and rv >= 0 else 2
                if selected in (0,2,69):
                    struct.pack_into('<i',pig,22912+82*selected,play)
                s.write_bytes(changed); p.write_bytes(pig)
                result = run(exe,s,p,l)
                expected = (0,'end of file',len(changed)) if error is None else (8,error,target+264)
                assert result[:3] == expected, (reverse,typ,rid,rv,sound,n,a,other,play,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
        # Use the actual player slot to prove the ship-specific selector
        # is reached by the integrated validator, not only its unit helper.
        for ship, sound, spawn, error in (
            (69, -1, 0, None), (-2, -1, 0, None),
            (256, -1, 0, 'secondary explosion preload'),
            (68, -1, 0, 'explosion spawn vclip'),
            (69, 250, 0, 'explosion spawn sound'),
            (256, 250, -1, 'secondary explosion preload'),
        ):
            changed, pig = bytearray(save), bytearray(base)
            source = slots+264
            changed[source:source+264] = bytes(264)
            changed[source+4],changed[source+10] = 1,2
            struct.pack_into('<Hiii',changed,source+16,65535,U//2,U//2,U//2)
            struct.pack_into('<iiH',changed,source+158,spawn,0,0)
            struct.pack_into('<i',pig,tail+1684,ship)
            struct.pack_into('<hh',pig,38444+116,32767,sound)
            s.write_bytes(changed); p.write_bytes(pig)
            result = run(exe,s,p,l)
            expected = (0,'end of file',len(changed)) if error is None else (8,error,slots+264)
            assert result[:3] == expected, (ship,sound,spawn,result[:3],expected)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes()) == (changed,pig,rdl)
    print(f'{2*len(cases)+6} integrated secondary explosion sound and clip cases; byte preservation passed')


def explosion_bitmap_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = bitmap_fixture()
    slots = FIXED_END+4
    d, = struct.unpack_from('<I',base)
    xlat = d-3600
    # Actual robot preload, fallback/dormant spawn, separate rod/blobs.
    # type, raw robot clip, selected frame, translation, flags, life,
    # spawn marker, target flags, expected diagnostic.
    cases = (
        (2,69,1,1,0,100,0,0,None),
        (2,69,4,1,0,100,-1,0,'secondary explosion preload'),
        (2,69,1,4,0,0,-1,2,'secondary explosion preload'),
        (2,-2,4,1,0,100,0,0,'explosion spawn bitmap'),
        (2,-2,4,1,0,0,0,0,None),
        (2,-2,4,1,0,100,-1,0,None),
        (11,69,4,1,0,100,0,0,'explosion spawn bitmap'),
        (11,69,1,4,0,100,0,0,'explosion spawn bitmap'),
        (11,69,1,0,0,100,0,0,None),
        (11,69,2,2,0,100,0,0,None),
        (11,69,2,2,1,100,0,0,'explosion spawn bitmap'),
        (11,69,1,2,1,100,0,0,'explosion spawn bitmap'),
        (11,69,1,1,1,100,0,0,None),
        (11,69,3,3,0,100,0,0,'explosion spawn bitmap'),
        (11,69,3,3,0,0,0,0,None),
        (11,69,4,1,0,100,0,2,None),
        (11,69,4,1,0,100,-1,0,None),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l = (Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False, True):
            for typ,raw,frame,translated,flag,life,spawn,tflags,error in cases:
                changed,pig=bytearray(save),bytearray(base)
                target,source=((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,typ),(source,1)):
                    changed[pos:pos+264]=bytes(264)
                    changed[pos+4]=t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+13]=tflags
                changed[source+10]=2
                struct.pack_into('<iiH',changed,source+158,spawn,-1,(target-slots)//264)
                struct.pack_into('<h',pig,38444+116,raw)
                selected=raw if typ==2 and raw>=0 else 2
                v=22912+82*selected
                struct.pack_into('<iiiI',pig,v,life,1,1,flag)
                struct.pack_into('<H',pig,v+18,frame)
                if frame<1800:
                    struct.pack_into('<H',pig,xlat+2*frame,translated)
                s.write_bytes(changed);p.write_bytes(pig)
                result=run(exe,s,p,l)
                expected=(0,'end of file',len(changed)) if error is None else (8,error,target+264)
                assert result[:3]==expected,(reverse,typ,raw,frame,translated,flag,life,spawn,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
        # Player paging selects the same ship clip even with no active spawn.
        player_cases=((69,4,0,0,-1,'secondary explosion preload'),
                      (-2,4,0,100,-1,'secondary explosion preload'),
                      (69,2,1,100,0,'explosion spawn bitmap'),
                      (69,2,1,0,0,None),
                      (-2,2,0,100,0,None))
        for ship,frame,flag,life,spawn,error in player_cases:
            changed,pig=bytearray(save),bytearray(base)
            source=slots+264
            changed[source:source+264]=bytes(264)
            changed[source+4],changed[source+10]=1,2
            struct.pack_into('<Hiii',changed,source+16,65535,U//2,U//2,U//2)
            struct.pack_into('<iiH',changed,source+158,spawn,-1,0)
            struct.pack_into('<i',pig,d-6640+1684,ship)
            v=22912+82*(2 if ship<0 else ship)
            struct.pack_into('<iiiI',pig,v,life,1,1,flag)
            struct.pack_into('<H',pig,v+18,frame)
            s.write_bytes(changed);p.write_bytes(pig)
            result=run(exe,s,p,l)
            expected=(0,'end of file',len(changed)) if error is None else (8,error,slots+264)
            assert result[:3]==expected,(ship,frame,flag,life,spawn,result[:3],expected)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{2*len(cases)+len(player_cases)} integrated explosion bitmap/preload cases; byte preservation passed')

def explosion_contents_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = bitmap_fixture()
    struct.pack_into("<iiiIh", base, 22912+82*62, 100, 1, 1, 0, -1)
    slots = FIXED_END+4
    # type, saved (type,id,count), template (id,count,prob,type),
    # radius ObjId, powerup override (id,clip), creator, spawn, source
    # flags, target flags, expected diagnostic (None means accepted).
    err = 'explosion spawn contents'
    cases = (
        (11,(99,255,1),(0,0,0,0),0,(0,0),0,0,0,0,err),
        (11,(99,255,0),(0,0,0,0),0,(0,0),0,0,0,0,None),
        (11,(99,255,255),(0,0,0,0),0,(0,0),0,0,0,0,None),
        (11,(99,255,1),(0,0,0,0),0,(0,0),0,-1,0,0,None),
        (11,(99,255,1),(0,0,0,0),0,(0,0),0,0,2,0,None),
        (11,(99,255,1),(0,0,0,0),0,(0,0),0,0,0,2,None),
        (2,(7,2,1),(255,1,16,99),0,(2,0),0,0,0,0,None),
        (2,(7,2,0),(255,1,16,99),0,(2,0),0,0,0,0,err),
        (2,(7,2,255),(255,1,0,99),0,(2,0),0,0,0,0,None),
        (2,(7,2,0),(255,1,128,99),0,(2,0),0,0,0,0,None),
        (2,(7,2,0),(255,255,1,7),0,(2,0),0,0,0,0,err),
        (2,(7,2,0),(23,1,1,2),23,(0,0),0,0,0,0,None),
        (2,(7,2,0),(24,1,1,2),0,(0,0),0,0,0,0,err),
        (11,(2,23,1),(0,0,0,0),29,(0,0),0,0,0,0,None),
        (11,(2,23,1),(0,0,0,0),30,(0,0),0,0,0,0,err),
        (11,(2,23,1),(0,0,0,0),255,(0,0),0,0,0,0,err),
        (11,(7,2,1),(0,0,0,0),255,(2,70),0,0,0,0,err),
        (11,(7,2,1),(0,0,0,0),255,(2,-1),0,0,0,0,err),
        (11,(7,2,1),(0,0,0,0),255,(2,1),0,0,0,0,err),
        (11,(7,13,1),(0,0,0,0),0,(22,70),0,0,0,0,err),
        (11,(7,14,1),(0,0,0,0),0,(1,70),0,0,0,0,err),
        # Negative selector is skipped by global preload; these two
        # cases isolate suppression of the child draw/creation path.
        (11,(7,14,1),(0,0,0,0),0,(1,-1),255,0,0,0,None),
        (11,(7,1,1),(0,0,0,0),0,(1,-1),255,0,0,0,None),
        (2,(7,2,0),(2,1,127,7),0,(2,0),0,0,0,0,None),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False,True):
            for typ,content,template,radius,override,creator,spawn,sflags,tflags,error in cases:
                pig=bytearray(base); changed=bytearray(save)
                target,source=((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,typ),(source,1)):
                    changed[pos:pos+264]=bytes(264)
                    changed[pos+4]=t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+86:target+90]=bytes((*content,creator))
                changed[target+13]=tflags
                changed[source+10],changed[source+13]=2,sflags
                struct.pack_into('<iiH',changed,source+158,spawn,-1,(target-slots)//264)
                pig[38444+122:38444+126]=bytes(template)
                pig[struct.unpack_from('<I',pig)[0]-6640+2430]=radius
                struct.pack_into('<i',pig,61286+16*override[0],override[1])
                s.write_bytes(changed);p.write_bytes(pig)
                result=run(exe,s,p,l)
                expected=(0,'end of file',len(changed)) if error is None else (8,error,target+264)
                assert result[:3]==expected,(reverse,typ,content,template,override,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{2*len(cases)} integrated contained-object cases; byte preservation passed')


def powerup_bitmap_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base=bitmap_fixture()
    struct.pack_into("<iiiIh", base, 22912+82*62, 100, 1, 1, 0, -1)
    d,=struct.unpack_from('<I',base)
    slots=FIXED_END+4
    draw='explosion spawn powerup bitmap'
    table='powerup table preload'
    saved='saved powerup preload'
    expiry='powerup disappearance preload'
    # (target type, stored content, robot template, creator, active spawn,
    # selected powerup slot, raw clip selector, clip to mutate, frame index,
    # bitmap, translation, clip flags, saved renderer, expected outcome)
    cases=(
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,0,2,2,1,0,None),  # rod flag ignored
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,2,2,2,1,0,None),
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,2,3,3,0,0,draw),
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,2,1,3,0,0,draw),
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,2,3,1,0,0,draw),
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,2,4,4,0,0,draw),
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,3,4,4,0,0,None),
        (11,(7,2,1),(0,0,0,0),0,0,2,69,69,0,0,65535,1,0,None),
        (2,(7,0,0),(2,1,1,7),0,0,2,69,69,1,3,3,0,0,draw),
        (11,(7,13,1),(0,0,0,0),0,0,22,69,69,2,3,3,0,0,draw),
        (11,(7,14,1),(0,0,0,0),0,0,1,69,69,2,3,3,0,0,draw),
        (11,(7,14,1),(0,0,0,0),255,0,1,69,69,2,3,3,0,0,None),
        (11,(7,14,1),(0,0,0,0),255,0,1,69,69,2,4,4,0,0,table),
        (11,(7,14,1),(0,0,0,0),255,0,1,70,69,2,0,0,0,0,table),
        (11,(7,2,1),(0,0,0,0),0,-1,2,69,69,2,4,4,0,0,table),
        (11,(7,2,1),(0,0,0,0),0,-1,2,69,69,2,3,3,0,0,None),
        (11,(0,0,0),(0,0,0,0),0,-1,27,70,69,0,0,0,0,0,table),
        (11,(0,0,0),(0,0,0,0),0,-1,28,70,69,0,0,0,0,0,None),
        (11,(0,0,0),(0,0,0,0),0,-1,27,-2,69,0,4,4,0,0,None),
        (11,(0,0,0),(0,0,0,0),0,-1,27,-2147483648,69,0,4,4,0,0,None),
        (11,(0,0,0),(0,0,0,0),0,-1,27,2147483647,69,0,0,0,0,0,table),
        (11,(0,0,0),(0,0,0,0),0,-1,27,68,68,0,4,4,0,0,None), # unused clip
        (7,(0,0,0),(0,0,0,0),0,-1,2,-1,69,2,4,4,0,5,saved),
        (7,(0,0,0),(0,0,0,0),0,-1,2,-1,69,2,3,3,0,5,None), # shape deferred
        (11,(0,0,0),(0,0,0,0),0,-1,2,-1,62,0,4,4,0,0,expiry),
        (11,(0,0,0),(0,0,0,0),0,-1,2,-1,62,0,3,3,0,0,None),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False,True):
            for typ,content,template,creator,spawn,slot,selector,clip,frame,bm,xlat,flag,renderer,error in cases:
                pig=bytearray(base);changed=bytearray(save)
                target,source=((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,typ),(source,1)):
                    changed[pos:pos+264]=bytes(264)
                    changed[pos+4]=t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+86:target+90]=bytes((*content,creator))
                changed[target+12]=renderer
                if renderer==5:
                    struct.pack_into('<i',changed,target+188,69)
                changed[source+10]=2
                struct.pack_into('<iiH',changed,source+158,spawn,-1,(target-slots)//264)
                pig[38444+122:38444+126]=bytes(template)
                struct.pack_into('<i',pig,61286+16*slot,selector)
                off=22912+82*clip
                if clip==62:
                    struct.pack_into('<iii',pig,off,100,1,1)
                struct.pack_into('<I',pig,off+12,flag)
                struct.pack_into('<H',pig,off+18+2*frame,bm)
                if bm<1800:
                    struct.pack_into('<H',pig,d-3600+2*bm,xlat)
                s.write_bytes(changed);p.write_bytes(pig)
                result=run(exe,s,p,l)
                offset=0 if error in (table,expiry) else target+264
                expected=(0,'end of file',len(changed)) if error is None else (8,error,offset)
                assert result[:3]==expected,(reverse,typ,content,slot,selector,clip,frame,bm,xlat,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{2*len(cases)} integrated powerup draw and preload cases; byte preservation passed')



def powerup_expiry_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = bitmap_fixture()
    slots = FIXED_END+4
    off = 22912+82*62
    d, = struct.unpack_from('<I', base)
    saved = 'saved powerup expiry'
    spawn = 'explosion spawn powerup expiry'
    # Saved controller/renderer are independent. Exact immortal sentinel,
    # minimum signed decrement bound, flag and type, sound and shape.
    cases = (
        (7,13,0,0,0,3,100,0,0,-1,None),
        (3,13,0,0,1,3,100,0,0,-2,None),
        (7,13,0,0,0x3fffffff,-1,0,0,0,250,None),
        (7,13,0,0,0x40000000,-1,0,0,0,-1,saved),
        (7,13,0,2,0,-1,0,0,0,250,None),
        (255,13,0,0,0,-1,0,0,0,250,None),
        (7,0,5,0,0,-1,0,0,0,250,None),
        (3,13,0,0,-2147483648,1,100,0,0,-1,saved),
        (3,13,0,0,-2147483648+13106,1,100,0,0,-1,saved),
        (3,13,0,0,-2147483648+13107,1,100,0,0,-1,None),
        (7,13,0,0,0,2,2147483647,0,0,-1,None),
        (7,13,0,0,0,3,2147483647,0,0,-1,saved),
        (7,13,0,0,0,3,0,3,1,-1,None),
        (7,13,0,0,0,1,-2147483648,0,0,-1,saved),
        (7,13,0,0,0,1,-2147483648+13107,3,1,-1,None),
        (7,13,0,0,0,1,100,2,0,-1,None),
        (7,13,0,0,0,1,100,2,1,-1,saved),
        (7,13,0,0,0,1,100,3,0,-1,saved),
        (7,13,0,0,0,1,100,0,0,249,None),
        (7,13,0,0,0,1,100,0,0,250,saved),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for typ,ctrl,render,flags,life,n,play,bm,rod,sound,error in cases:
            pig=bytearray(base); changed=bytearray(save); target=slots+264
            changed[target:target+264]=bytes(264)
            changed[target+4],changed[target+10],changed[target+12],changed[target+13]=typ,ctrl,render,flags
            struct.pack_into('<Hiii',changed,target+16,65535,U//2,U//2,U//2)
            struct.pack_into('<I',changed,target+90,life&0xffffffff)
            struct.pack_into('<iiiIhH',pig,off,play,n,1,rod,sound,bm)
            s.write_bytes(changed);p.write_bytes(pig)
            result=run(exe,s,p,l)
            expect=(8,error,target+264) if error else (0,'end of file',len(changed))
            assert result[:3]==expect,(typ,ctrl,life,n,play,bm,rod,sound,result[:3],expect)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
        # Same invalid expiry clip, only genuinely finite child candidates
        # require it. Test both record orders, and a suppressed energy
        # substitution vs a potential finite replacement.
        child_cases=((0,0,0,None),(1,0,0,spawn),(2,0,0,spawn),
                     (10,0,0,spawn),(11,0,0,spawn),(12,0,0,spawn),
                     (13,0,0,None),(14,255,0,None),(1,255,0,None),
                     (2,0,-1,None),(16,0,0,spawn),(22,0,0,None))
        for reverse in (False,True):
            for child,creator,when,error in child_cases:
                pig=bytearray(base);changed=bytearray(save)
                target,source=((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,11),(source,1)):
                    changed[pos:pos+264]=bytes(264);changed[pos+4]=t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+86:target+90]=bytes((7,child,1,creator))
                changed[source+10]=2
                struct.pack_into('<iiH',changed,source+158,when,-1,(target-slots)//264)
                struct.pack_into('<iiiIh',pig,off,100,1,1,0,249)
                # Logical sound 249 has a bad effective normal mapping.
                pig[d-6640+1824+249]=255
                s.write_bytes(changed);p.write_bytes(pig)
                result=run(exe,s,p,l)
                expect=(8,error,target+264) if error else (0,'end of file',len(changed))
                assert result[:3]==expect,(reverse,child,creator,when,result[:3],expect)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{len(cases)+2*len(child_cases)} integrated powerup expiry cases; byte preservation passed')



def life_death_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = bitmap_fixture()
    struct.pack_into('<iiiIh',base,22912+82*62,100,1,1,0,-1)
    slots = FIXED_END+4
    d,=struct.unpack_from('<I',base)
    err='object life death payload'
    global_err='weapon damage impact preload'
    # type, controller, ID, life, flags, declared weapons, radius,
    # raw hit clip, bitmap/rod, selected strength, difficulty, parent,
    # sound map, expected diagnostic.
    cases=(
        (11,0,29,0,0,28,0,255,0,0,0,0,65535,255,None),
        (11,0,30,0,0,28,0,0,0,0,0,0,0,0,err),
        (11,0,255,0,0,28,0,0,0,0,0,0,0,0,err),
        (11,0,255,0x3fffffff,0,28,0,0,0,0,0,0,0,0,None),
        (11,0,255,0x40000000,0,28,0,0,0,0,0,0,0,0,err),
        (11,0,255,0,2,28,0,0,0,0,0,0,0,0,None),
        (255,0,255,0,0,28,0,0,0,0,0,0,0,0,None),
        (1,2,69,-1,0,28,0,0,0,0,0,0,0,0,None),
        (1,2,69,-2147483648,0,28,0,0,0,0,0,0,0,0,err),
        (1,2,69,-2147483648+13107,0,28,0,0,0,0,0,0,0,0,None),
        (7,13,2,0,0,28,0,255,0,0,0,0,0,255,None),
        (7,13,2,0,0,28,1,255,0,0,0,0,0,0,err),
        (7,13,2,0,0,28,-1,69,0,0,0,0,0,0,None),
        (11,0,29,0,0,28,1,69,2,1,0,0,0,0,err),
        (11,0,29,0,0,28,1,69,2,0,0,0,0,0,None),
        (11,0,29,0,0,28,1,69,3,0,0,0,0,0,err),
        (11,0,29,0,0,28,1,69,0,0,0,0,65535,255,err),
        (11,0,29,0,0,28,1,69,0,0,1,0,65535,0,err),
        (11,0,29,0,0,28,1,69,0,0,1,1,65535,0,None),
        (11,0,29,0,0,28,1,69,0,0,1,0,349,0,None),
        (11,0,29,0,0,28,1,69,0,0,1,0,350,0,err),
        (11,0,17,0,0,28,1,69,0,0,0,0,350,0,err),
        (5,9,15,0,0,28,1,69,0,0,0,0,0,0,None),
        (11,0,29,0x3fffffff,0,30,1,70,0,0,0,0,0,0,global_err),
        (11,0,29,0x3fffffff,0,28,1,70,0,0,0,0,0,0,None),
        (11,0,29,0x3fffffff,0,30,1,255,0,0,0,0,0,0,None),
        (11,0,29,0x3fffffff,0,30,1,69,4,0,0,0,0,0,global_err),
        (11,0,29,0x3fffffff,0,30,1,69,3,1,0,0,0,0,None),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for typ,ctrl,oid,life,flags,n,radius,hit,bm,rod,strength,diff,parent,sound,error in cases:
            changed=bytearray(save);pig=bytearray(base);target=slots+264
            changed[target:target+264]=bytes(264)
            changed[target+4],changed[target+5],changed[target+10],changed[target+13]=typ,oid,ctrl,flags
            struct.pack_into('<Hiii',changed,target+16,65535,U//2,U//2,U//2)
            struct.pack_into('<I',changed,target+90,life&0xffffffff)
            struct.pack_into('<H',changed,target+160,parent)
            if ctrl==2: struct.pack_into('<ii',changed,target+158,-1,-1)
            struct.pack_into('<I',changed,0x13a8+139,diff)
            struct.pack_into('<I',pig,57828,n)
            row=57832+115*min(oid,29)
            pig[row+7]=hit
            struct.pack_into('<i',pig,row+109,radius)
            struct.pack_into('<i',pig,row+45,strength)
            struct.pack_into('<I',pig,22912+82*69+12,rod)
            struct.pack_into('<H',pig,22912+82*69+18,bm)
            pig[d-6640+1824+11]=sound
            s.write_bytes(changed);p.write_bytes(pig)
            result=run(exe,s,p,l)
            expected=(8,error,0 if error==global_err else target+264) if error else (0,'end of file',len(changed))
            assert result[:3]==expected,(typ,ctrl,oid,life,radius,hit,parent,result[:3],expected)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
        # Direct candidate energy, substitution, suppression and inactive spawn.
        child_err='explosion spawn powerup death'
        child_cases=((2,0,0,2,child_err),(1,0,0,1,child_err),
                     (10,0,0,10,child_err),(11,0,0,11,child_err),
                     (13,0,0,2,None),(14,0,0,1,child_err),
                     (14,255,0,1,None),(2,0,-1,2,None))
        for reverse in (False,True):
            for child,creator,when,rowid,error in child_cases:
                pig=bytearray(base);changed=bytearray(save)
                target,source=((slots+528,slots+264) if reverse else (slots+264,slots+528))
                for pos,t in ((target,11),(source,1)):
                    changed[pos:pos+264]=bytes(264);changed[pos+4]=t
                    struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
                changed[target+86:target+90]=bytes((7,child,1,creator))
                changed[source+10]=2
                struct.pack_into('<iiH',changed,source+158,when,-1,(target-slots)//264)
                # Negative selector deliberately skips independent paging.
                row=57832+115*rowid
                pig[row+7]=255
                struct.pack_into('<i',pig,row+109,1)
                s.write_bytes(changed);p.write_bytes(pig)
                result=run(exe,s,p,l)
                expected=(8,error,target+264) if error else (0,'end of file',len(changed))
                assert result[:3]==expected,(reverse,child,creator,when,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{len(cases)+2*len(child_cases)} integrated life death payload cases; byte preservation passed')


def smart_child_fixture():
    data = bitmap_fixture()
    for i in (19,29):
        row = 57832+115*i
        data[row] = 255 # invisible supported render mode
        data[row+4] = data[row+10] = 255
        struct.pack_into('<h',data,row+5,-1)
        struct.pack_into('<i',data,row+85,U)
        struct.pack_into('<i',data,row+105,U)
    return data


def smart_parent_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = smart_child_fixture()
    slots = FIXED_END+4
    # Active source, intermediate and terminal inserted in both orders.
    # Other controls deliberately differ from type to expose raw overlays.
    cases = (
        (5,9,0,4,30,1,5,0,'terminal',None),
        (5,9,0,2,30,1,5,0,'terminal',None),
        (5,9,0,4,19,1,5,0,'terminal','smart child resource'),
        (5,9,0,2,29,1,5,0,'terminal','smart child resource'),
        (5,9,0,4,20,1,5,0,'terminal',None),
        (5,9,0,4,30,1,5,0,'cycle','smart child parent chain'),
        (5,9,0,4,30,1,5,0,'self','smart child parent chain'),
        (5,9,0,4,30,1,5,0,'negative','smart child parent chain'),
        (5,9,0,4,30,1,5,0,'outside','smart child parent chain'),
        (5,9,0,4,30,1,255,0,'terminal','smart child parent chain'),
        (5,9,0,4,30,1,4,2,'terminal','smart child parent chain'),
        (5,9,0,4,30,0,5,0,'cycle',None),
        (5,9,2,4,30,1,5,0,'cycle',None),
        (11,0,0,4,30,1,5,0,'cycle',None),
        (11,0,0,4,19,1,5,0,'cycle','smart child resource'),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for reverse in (False, True):
            for typ,ctrl,flags,owner,n,radius,other,oflags,relation,error in cases:
                changed=bytearray(save); pig=bytearray(base)
                source,intermediate=(2,1) if reverse else (1,2)
                pos=slots+264*source; mid=slots+264*intermediate
                for offset,t,flag in ((pos,typ,flags),(mid,other,oflags)):
                    changed[offset:offset+264]=bytes(264)
                    changed[offset+4]=t; changed[offset+13]=flag
                    struct.pack_into('<Hiii',changed,offset+16,65535,U//2,U//2,U//2)
                    struct.pack_into('<I',changed,offset+90,0x3fffffff)
                changed[pos+5]=17; changed[pos+10]=ctrl
                if typ!=5: struct.pack_into('<i',changed,pos+90,0)
                struct.pack_into('<hh',changed,pos+158,owner,intermediate)
                if other==5:
                    changed[mid+5]=1 # inactive unrelated weapon; controller deliberately inert
                    parent={'terminal':0,'cycle':source,'self':intermediate,'negative':-1,'outside':350}[relation]
                    struct.pack_into('<h',changed,mid+160,parent)
                elif other==4:
                    changed[mid+4]=11 # non-player occupied terminal
                row=57832+115*17
                struct.pack_into('<I',pig,57828,n)
                pig[row+7]=69;struct.pack_into('<i',pig,row+109,radius)
                s.write_bytes(changed);p.write_bytes(pig)
                result=run(exe,s,p,l)
                expected=(8,error,pos+264) if error else (0,'end of file',len(changed))
                assert result[:3]==expected,(reverse,typ,owner,n,other,relation,result[:3],expected)
                assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{2*len(cases)} integrated Smart parent cases; byte preservation passed')


def smart_creation_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    base = smart_child_fixture()
    slots = FIXED_END+4
    # Field mutations are (row offset, format, value). Additional
    # Vclip/model/sound cases modify the bounded synthetic PIG.
    cases = (
        (5,4,(),None,None),
        (5,2,(),None,None),
        (5,4,((0,'B',0),),None,'smart child render'),
        (5,4,((0,'B',4),),None,'smart child render'),
        (5,4,((0,'B',1),(31,'H',2),(33,'i',U)),None,None),
        (5,4,((0,'B',1),(31,'H',3),(33,'i',U)),None,'smart child render'),
        (5,4,((0,'B',1),(33,'i',0)),None,'smart child render'),
        (5,4,((0,'B',2),(1,'B',0),(2,'B',255),(97,'i',U)), 'radius',None),
        (5,4,((0,'B',2),(1,'B',0),(97,'i',0)), 'radius','smart child render'),
        (5,4,((0,'B',2),(1,'B',0),(2,'B',84),(97,'i',U)), 'radius','smart child render'),
        (5,4,((0,'B',3),(15,'B',69),(33,'i',U)),None,None),
        (5,4,((0,'B',3),(15,'B',255),(33,'i',U)),None,'smart child render'),
        (5,4,((0,'B',3),(15,'B',69),(33,'i',U)), 'zero play','smart child lifetime'),
        (5,4,((0,'B',3),(15,'B',69),(33,'i',U),(19,'B',1)), 'short play','smart child lifetime'),
        (5,4,((5,'h',250),),None,'smart child sound'),
        (5,4,((5,'h',-32768),),None,None),
        (5,4,((5,'h',10),), 'sound map','smart child sound'),
        (5,4,((4,'B',69),), 'bad flash draw',None),
        (11,4,((4,'B',69),(37,'i',U)), 'bad flash draw','smart child flash'),
        (11,4,((4,'B',69),(37,'i',0)),None,'smart child flash'),
        (11,4,((4,'B',69),(37,'i',U)),None,None),
        (5,2,((105,'i',-2147483648),),None,'smart child lifetime'),
        (5,2,((105,'i',-2147483648+13107),),None,None),
        (5,4,((85,'i',0),),None,'smart child physics'),
        (5,4,((85,'i',2),),None,'smart child physics'),
        (5,4,((85,'i',3),),None,None),
        (5,4,((89,'i',-1),),None,'smart child physics'),
        (5,4,((89,'i',65537),),None,'smart child physics'),
        (5,4,((3,'B',2),),None,'smart child physics'),
        (5,4,((65,'i',7),(93,'i',1)),None,'smart child physics'),
        (5,4,((65,'i',8),(93,'i',1)),None,None),
        (5,4,((65,'i',8),(93,'i',32768)),None,'smart child physics'),
        (5,4,((65,'i',8),(93,'i',-32768)),None,None),
        (5,4,((65,'i',8),(93,'i',-32769)),None,'smart child physics'),
        (5,4,((65,'i',8),(93,'i',0),(81,'i',-1)),None,None),
        (5,4,((65,'i',8),(93,'i',0),(81,'i',-1)),'difficulty4','smart child physics'),
        # Independent global paging despite no Smart source.
        (255,4,((113,'H',4),),None,'smart child preload'),
        (255,4,((4,'B',70),),None,'smart child preload'),
        (255,4,((10,'B',70),),None,'smart child preload'),
        (255,4,((0,'B',3),(15,'B',70)),None,'smart child preload'),
        (255,4,((0,'B',1),(31,'H',4)),None,'smart child preload'),
        (255,4,((0,'B',2),(1,'B',84)),None,'smart child preload'),
        (255,4,((0,'B',0),(4,'B',255)),None,None),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for typ,owner,changes,extra,error in cases:
            changed=bytearray(save); pig=bytearray(base)
            pos=slots+264
            changed[pos:pos+264]=bytes(264)
            changed[pos+4]=typ; changed[pos+5]=17
            struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
            struct.pack_into('<hh',changed,pos+158,owner,0)
            if typ==5: changed[pos+10]=9
            source=57832+115*17; pig[source+7]=2
            struct.pack_into('<i',pig,source+109,1)
            row=57832+115*(19 if owner==4 else 29)
            for off,fmt,value in changes: struct.pack_into('<'+fmt,pig,row+off,value)
            if extra=='radius': struct.pack_into('<i',pig,61754+726,U)
            elif extra=='zero play': struct.pack_into('<i',pig,22912+82*69,0)
            elif extra=='short play': struct.pack_into('<i',pig,22912+82*69,1)
            elif extra=='sound map':
                d,=struct.unpack_from('<I',pig)
                pig[d-6640+1824+10]=250
            elif extra=='bad flash draw':
                struct.pack_into('<I',pig,22912+82*69+12,1)
                struct.pack_into('<H',pig,22912+82*69+18,2)
            elif extra=='difficulty4': struct.pack_into('<I',changed,0x13a8+139,4)
            s.write_bytes(changed);p.write_bytes(pig)
            actual=run(exe,s,p,l)
            expected=(8,error,0 if error=='smart child preload' else pos+264) if error else (0,'end of file',len(changed))
            assert actual[:3]==expected,(typ,owner,changes,extra,actual[:3],expected)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{len(cases)} integrated Smart creation cases; byte preservation passed')


def explosion_force_self_test(exe):
    save, _, rdl, _, _, _ = fixture()
    slots=FIXED_END+4
    # Baseline source is an occupied nonweapon with a finite life, raw
    # ID 29 and a safe impact clip. The player/robot are possible targets.
    cases=(
        ((),(),None),
        (((109,'i',0),),((118,'i',0),),None),
        (((45,'i',0),),((118,'i',0),),None),
        (((109,'i',-1),),((118,'i',0),),None),
        ((),((66,'i',0),),'explosion force size'),
        ((),((66,'i',-1),),'explosion force size'),
        (((109,'i',2147483647),),(), 'explosion force size'),
        ((),((118,'i',0),),'explosion force mass'),
        ((),((118,'i',2),),'explosion force mass'),
        ((),((118,'i',3),),None),
        ((),((118,'i',-1),),'explosion force mass'),
        ((),((94,'i',2147483647),),'explosion force velocity'),
        ((),((98,'i',-2147483648),),'explosion force velocity'),
        ((),((94,'i',2147483647-U),),None),
        (((45,'i',2147483647//14+1),),(),'explosion force rotation'),
        (((45,'i',2147483647//14),),(),None),
        ((),((18,'i',-2147483648),),'explosion force distance'),
        ((),((18,'i',2147483647),(22,'i',2147483647),(26,'i',2147483647)),'explosion force distance'),
        ((),((11,'B',0),(118,'i',0)),None),
        ((),((13,'B',2),(118,'i',0)),'explosion force mass'),
    )
    with tempfile.TemporaryDirectory() as folder:
        s,p,l=(Path(folder)/name for name in ('save.sg0','assets.pig','level.rdl'))
        l.write_bytes(rdl)
        for row_changes,target_changes,error in cases:
            changed=bytearray(save); pig=smart_child_fixture()
            source=slots+528; target=slots
            changed[source:source+264]=bytes(264)
            changed[source+4]=11; changed[source+5]=29
            struct.pack_into('<Hiii',changed,source+16,65535,U//2,U//2,U//2)
            changed[target+11]=1
            struct.pack_into('<i',changed,target+118,U)
            row=57832+115*29
            pig[row+7]=69
            struct.pack_into('<i',pig,row+45,U)
            struct.pack_into('<i',pig,row+109,2*U)
            for off,fmt,value in row_changes: struct.pack_into('<'+fmt,pig,row+off,value)
            for off,fmt,value in target_changes: struct.pack_into('<'+fmt,changed,target+off,value)
            s.write_bytes(changed);p.write_bytes(pig)
            want=(8,error,0) if error else (0,'end of file',len(changed))
            # Extreme coordinates can first fail the independent point
            # calculation. Exercise the resource-only entry separately.
            if error=='explosion force distance':
                result=subprocess.run([str(exe),'--check-resources',str(s),'1',str(p)],capture_output=True,text=True)
                assert result.returncode==1 and result.stdout==f'{want[0]}: {want[1]} at {want[2]}\n',result.stdout
            else:
                actual=run(exe,s,p,l)
                assert actual[:3]==want,(row_changes,target_changes,actual[:3],want)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
        # Potential direct collision even with immortal life, the chosen
        # new Smart row, and a later finite contained powerup producer.
        for route in ('collision','smart','contained'):
            changed=bytearray(save); pig=smart_child_fixture()
            player,mid,last=slots,slots+264,slots+528
            changed[player+11]=1 # deliberately zero mass
            for pos in (mid,last):
                changed[pos:pos+264]=bytes(264)
                struct.pack_into('<Hiii',changed,pos+16,65535,U//2,U//2,U//2)
            if route=='contained':
                changed[mid+4]=11
                changed[mid+86:mid+90]=bytes((7,2,1,0))
                changed[last+4]=1; changed[last+10]=2
                struct.pack_into('<iiH',changed,last+158,0,-1,1)
                struct.pack_into('<iiiIh',pig,22912+82*62,100,1,1,0,-1)
                rowid=2
                want=(8,'explosion spawn powerup force',mid+264)
            else:
                changed[mid+4]=11
                changed[last+4]=5; changed[last+10]=9
                changed[last+5]=17 if route=='smart' else 29
                struct.pack_into('<i',changed,last+90,0x3fffffff)
                struct.pack_into('<hh',changed,last+158,4,0)
                rowid=19 if route=='smart' else 29
                if route=='smart':
                    off=57832+115*17; pig[off+7]=69
                    struct.pack_into('<i',pig,off+109,U)
                want=(8,'explosion force mass',0)
            off=57832+115*rowid; pig[off+7]=69
            struct.pack_into('<i',pig,off+45,U)
            struct.pack_into('<i',pig,off+109,U)
            s.write_bytes(changed);p.write_bytes(pig)
            got=run(exe,s,p,l)
            assert got[:3]==want,(route,got[:3],want)
            assert (s.read_bytes(),p.read_bytes(),l.read_bytes())==(changed,pig,rdl)
    print(f'{len(cases)+3} integrated explosion force cases; byte preservation passed')


def player_death_state_self_test(exe):
    save, pig, rdl, _, _, _ = fixture()
    slot = FIXED_END + 4
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        s, p, l = (root / n for n in ('save.sg0', 'asset.pig', 'level.rdl'))
        p.write_bytes(pig)
        l.write_bytes(rdl)
        for typ, flags, nonlocal_ghost, expected in (
                (4, 0, False, 0), (4, 2, False, 0),
                (12, 0, False, 8), (12, 1, False, 8),
                (4, 0, True, 0)):
            changed = bytearray(save)
            changed[slot+4], changed[slot+13] = typ, flags
            if nonlocal_ghost:
                # Change the unused slot; retain the separate local player.
                other = slot + 528
                changed[other:other+264] = bytes(264)
                changed[other+4] = 12
                struct.pack_into('<Hiii', changed, other+16, 65535, U//2, U//2, U//2)
            s.write_bytes(changed)
            result = run(exe, s, p, l)
            want = (8, 'local player death state', slot+264) if expected else (0, 'end of file', len(changed))
            assert result[:3] == want, (result[:3], want)
            if typ == 12:
                preview = subprocess.run([str(exe), '--check', str(s), '1'],
                                         capture_output=True, text=True)
                assert preview.returncode == 0, preview.stdout
            assert (s.read_bytes(), p.read_bytes(), l.read_bytes()) == (changed,pig,rdl)
    print('5 integrated local death-state cases; structural preview and byte preservation passed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('--self-test', action='store_true')
    parser.add_argument('--portal-self-test', action='store_true')
    parser.add_argument('--model-library', type=Path)
    parser.add_argument('--pig', help='matching private PIG, optionally archive::member')
    parser.add_argument('--pair', nargs=2, action='append', default=[], metavar=('SAVE', 'RDL'))
    args = parser.parse_args()
    exe = args.executable.resolve()
    if args.portal_self_test and not args.self_test:
        portal_self_test(exe)
    if args.self_test:
        self_test(exe)
        lookup_self_test(exe)
        review_self_test(exe)
        reactor_self_test(exe)
        reactor_rotation_self_test(exe)
        ordinary_rotation_self_test(exe)
        banking_self_test(exe)
        orientation_normalization_self_test(exe)
        linear_integration_self_test(exe)
        player_fvi_self_test(exe)
        player_ordinary_contact_self_test(exe)
        player_special_contact_self_test(exe)
        player_sphere_contact_self_test(exe)
        player_weapon_relation_self_test(exe)
        weapon_drift_self_test(exe)
        weapon_speed_self_test(exe)
        boss_self_test(exe)
        ai_index_self_test(exe)
        saved_model_self_test(exe)
        override_self_test(exe)
        inner_weapon_self_test(exe)
        replacement_self_test(exe)
        explosion_target_self_test(exe)
        explosion_union_self_test(exe)
        explosion_spawn_index_self_test(exe)
        explosion_spawn_payload_self_test(exe)
        explosion_bitmap_self_test(exe)
        explosion_contents_self_test(exe)
        powerup_bitmap_self_test(exe)
        powerup_expiry_self_test(exe)
        life_death_self_test(exe)
        smart_parent_self_test(exe)
        smart_creation_self_test(exe)
        explosion_force_self_test(exe)
        player_death_state_self_test(exe)
        morph_state_self_test(exe)
        powerup_control_self_test(exe)
        lifetime_clip_self_test(exe)
        wall_duration_self_test(exe)
        door_time_self_test(exe)
        door_membership_self_test(exe)
        linked_door_self_test(exe)
        door_reserve_self_test(exe)
    if args.pair:
        if not args.pig or not args.model_library:
            parser.error('--pair requires --pig and --model-library')
        inputs = Inputs()
        pig = inputs.read(args.pig)
        lib = load(args.model_library)
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            s, p, l = (root / n for n in ('save.sg0', 'assets.pig', 'level.rdl'))
            p.write_bytes(pig)
            for i, (save, level) in enumerate(args.pair, 1):
                original, rdl = inputs.read(save), inputs.read(level)
                stats = inspect(lib, original, rdl)
                s.write_bytes(original)
                l.write_bytes(rdl)
                result = run(exe, s, p, l)
                expected = (stats['object'], stats['object outside'], stats['ai'], stats['ai outside'])
                if result[:3] != (0, 'end of file', len(original)) or result[3][:4] != expected:
                    raise ValueError(f'pair {i}: integrated {result}, expected {expected}')
                if s.read_bytes() != original or l.read_bytes() != rdl or p.read_bytes() != pig:
                    raise ValueError('private working copy changed')
                print(f'pair {i}: {expected}; matching counts and exact EOF')
        if not inputs.unchanged():
            raise ValueError('reference input changed')
    elif not (args.self_test or args.portal_self_test):
        parser.error('provide --self-test, --portal-self-test or --pair')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
