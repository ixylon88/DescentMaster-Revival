#!/usr/bin/env python3
"""Compare saved robot model references with matching D1 PIG definitions."""
import argparse
from collections import Counter
import ctypes as C
import os
from pathlib import Path, PurePosixPath
import struct
import subprocess
import tempfile
import unittest

from inspect_d1_robot_joints import ROBOTS, JOINTS, MODELS, REFERENCE_SHA256
from verify_d1_archive_positions import key, resolve, scan, sha, hog_entry
from verify_d1_reactor_state import locate
from inspect_d1_side_textures import mine_sides
from inspect_d1_object_bitmaps import read_layout, lod_chain


def inventory(data, count, objects, pig):
    if sha(pig) != REFERENCE_SHA256:
        raise ValueError('unsupported reference PIG fingerprint')
    nr, = struct.unpack_from('<i', pig, ROBOTS)
    nm, = struct.unpack_from('<i', pig, MODELS)
    return compare_records(data, count, objects, pig, nr, nm)


def compare_records(data, count, objects, pig, nr, nm):
    totals = Counter()
    for i in range(count):
        at = objects + 264*i
        kind, rid, control, render = (data[at+j] for j in (4, 5, 10, 12))
        if kind == 255:
            continue
        if kind != 2 and control != 1:
            continue
        if kind != 2:
            totals['AI nonrobot'] += 1
            continue
        totals['robots'] += 1
        scope = 'AI' if control == 1 else 'non-AI'
        totals[scope] += 1
        totals[scope+' render '+str(render)] += 1
        if not 0 <= rid < nr:
            totals[scope+' invalid robot ID'] += 1
            continue
        if render not in (1, 6):
            continue  # never interpret an inactive render union
        saved, = struct.unpack_from('<i', data, at+188)
        model, guns = struct.unpack_from('<ii', pig, ROBOTS+4+486*rid)
        if not 0 <= saved < nm or not 0 <= model < nm:
            totals[scope+' invalid model ID'] += 1
            continue
        totals[scope+' equal' if saved == model else scope+' different'] += 1
        totals[scope+' zero guns' if guns == 0 else scope+' nonzero guns'] += 1
    return totals


def joint_minimum(pig, rid):
    at = ROBOTS + 4 + 486*rid
    guns, = struct.unpack_from('<i', pig, at+4)
    if not 0 <= guns <= 8:
        raise ValueError('invalid gun count')
    if not guns:
        return 0
    indices = []
    for group in range(guns+1):
        for state in range(5):
            n, offset = struct.unpack_from('<hh', pig, at+302+4*(5*group+state))
            if not 0 <= offset <= 600 or not 0 <= n <= 600-offset:
                raise ValueError('invalid list range')
            for j in range(offset, offset+n):
                index, = struct.unpack_from('<h', pig, JOINTS+4+8*j)
                if not 0 <= index < 10:
                    raise ValueError('invalid joint index')
                indices.append(index)
    return max(indices, default=-1)+1


class PigMetadata(C.Structure):
    _fields_ = [(name, C.c_uint) for name in ('textures', 'robots', 'weapons', 'powerups', 'models')] + [
        (name, C.c_ubyte * size) for name, size in (
            ('vclip_frames', 70), ('wall_frames', 30), ('homing', 30),
            ('boss_flags', 30), ('robot_joint_min', 30), ('model_submodels', 85),
            ('vclip_positive_time', 70), ('vclip_play_time', 280),
            ('weapon_vclip', 30), ('wall_play_time', 120), ('model_override_modes', 85),
            ('weapon_inner_model', 30), ('model_dying', 85), ('model_dead', 85))]


def load_resource_library(path):
    lib = C.CDLL(str(path.resolve()))
    lib.dms_d1_pig_metadata.argtypes = [C.c_char_p, C.POINTER(PigMetadata)]
    lib.dms_d1_pig_metadata.restype = C.c_int
    lib.dms_d1_resource_object.argtypes = [C.POINTER(PigMetadata), C.POINTER(C.c_ubyte)]
    lib.dms_d1_resource_object.restype = C.c_int
    lib.dms_d1_resource_wall.argtypes = [C.POINTER(PigMetadata), C.POINTER(C.c_ubyte)]
    lib.dms_d1_resource_wall.restype = C.c_int
    lib.dms_d1_door_time.argtypes = [C.c_ulong, C.c_uint, C.c_uint]
    lib.dms_d1_door_time.restype = C.c_int
    return lib


def model_override_modes(pig):
    """Independent caller-specific count bounds for each finite LOD chain."""
    models, _, _, _, _, _ = read_layout(pig)
    return [int(n <= 10) + 2*int(n <= 10 and
                                 all(models[j][0] <= n for j in lod_chain(models,i)))
            for i,(n,_,_) in enumerate(models)]


def verify_models(data, count, objects, pig, lib):
    if sha(pig) != REFERENCE_SHA256:
        raise ValueError('unsupported reference PIG fingerprint')
    nr, = struct.unpack_from('<i', pig, ROBOTS)
    nm, = struct.unpack_from('<i', pig, MODELS)
    minimum = [joint_minimum(pig, rid) for rid in range(nr)]
    sizes = [struct.unpack_from('<i', pig, MODELS+4+734*i)[0] for i in range(nm)]
    overrides = model_override_modes(pig)
    m = PigMetadata()
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'reference.pig'
        path.write_bytes(pig)
        if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != pig:
            raise ValueError('C89 PIG metadata rejected or changed')
    if (m.robots != nr or m.models != nm or list(m.robot_joint_min[:nr]) != minimum or
            list(m.model_submodels[:nm]) != sizes or any(m.robot_joint_min[nr:]) or
            any(m.model_submodels[nm:]) or list(m.model_override_modes[:nm]) != overrides or
            any(m.model_override_modes[nm:])):
        raise ValueError('C89 metadata differs from independent reference')
    totals = Counter()
    for i in range(count):
        at = objects+264*i
        if (data[at+4], data[at+10], data[at+12]) != (2, 1, 1):
            continue
        rid = data[at+5]
        original = data[at:at+264]
        record = (C.c_ubyte*264).from_buffer_copy(original)
        if not lib.dms_d1_resource_object(C.byref(m), record) or bytes(record) != original:
            raise ValueError('original robot record rejected or changed')
        totals['original robot records'] += 1
        for model, size in enumerate(sizes):
            changed = bytearray(original)
            struct.pack_into('<i', changed, 188, model)
            record = (C.c_ubyte*264).from_buffer_copy(changed)
            mask, override = struct.unpack_from('<Ii', changed, 252)
            expected = (size >= minimum[rid] and mask < 1 << size and
                        (override == -1 or bool(overrides[model] & (1 if mask else 2))))
            actual = lib.dms_d1_resource_object(C.byref(m), record)
            if bool(actual) != expected or bytes(record) != changed:
                raise ValueError('saved model compatibility differs from Python oracle')
            totals['accepted' if expected else 'rejected'] += 1
    return totals


def object_modes(data, count, objects):
    """Count occupied type/control/movement/render tuples, not stale unions."""
    return Counter(tuple(data[at+j] for j in (4, 10, 11, 12))
                   for at in range(objects, objects+264*count, 264)
                   if data[at+4] != 255)


def reactor_snapshot(data, count, objects, timer, reactor, pig):
    """Relate reactor selectors to the saved global state and boss definitions."""
    present, dead = struct.unpack_from('<ii', data, reactor+12)
    destroyed, = struct.unpack_from('<i', data, timer)
    nr, = struct.unpack_from('<i', pig, ROBOTS)
    physical = ghost = other = 0
    bosses = Counter()
    for at in range(objects, objects+264*count, 264):
        kind, rid, control, render = (data[at+j] for j in (4, 5, 10, 12))
        if kind == 255:
            continue
        if kind == 9:
            physical += 1
        if control == 16:
            if kind == 12 and render == 0:
                ghost += 1
            elif kind != 9:
                other += 1
        if kind == 2:
            if rid >= nr:
                raise ValueError('robot ID outside matched definition table')
            flag = pig[ROBOTS+4+486*rid+298]
            if flag:
                bosses[flag] += 1
    return (present, destroyed, physical, ghost, other,
            dead == -1, tuple(sorted(bosses.items())))


def verify_morph_states(data, count, objects, executable):
    """Test the shared object-table parser on isolated copies of an exact save."""
    live = next((at for at in range(objects, objects+264*count, 264)
                 if (data[at+4], data[at+10], data[at+12]) == (2, 1, 1)), None)
    unused = next((at for at in range(objects, objects+264*count, 264)
                   if data[at+4] == 255), None)
    if live is None:
        raise ValueError('no active polygon robot for the mutation test')
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory)/'reference.sg0'

        def trial(blob, accepted):
            target.write_bytes(blob)
            result = subprocess.run([str(executable.resolve()), '--check-objects', str(target)],
                                    capture_output=True, check=False)
            if result.returncode != (0 if accepted else 1) or target.read_bytes() != blob:
                raise ValueError(f'morph matrix: exit {result.returncode}, expected {accepted}')
            totals['accepted' if accepted else 'rejected'] += 1

        trial(data, True)
        for control, render in ((11, 1), (1, 6), (11, 6)):
            changed = bytearray(data)
            changed[live+10], changed[live+12] = control, render
            trial(changed, False)
        if unused is not None:
            changed = bytearray(data)
            changed[unused+10], changed[unused+12] = 11, 6
            trial(changed, True)
            totals['unused slot cases'] += 1
    return totals


def powerup_clip_inventory(data, count, objects, pig):
    """Inspect clip references of every occupied CT_POWERUP object."""
    totals, clips = Counter(), Counter()
    for at in range(objects, objects+264*count, 264):
        kind, control, render = (data[at+j] for j in (4, 10, 12))
        if kind == 255 or control != 13:
            continue
        totals[(kind, render)] += 1
        clip, = struct.unpack_from('<i', data, at+188)
        if not 0 <= clip < 70:
            raise ValueError('active powerup clip outside physical table')
        frames, frame_time = struct.unpack_from('<ii', pig, 22916+82*clip)
        clips[(clip, frames, frame_time)] += 1
    return totals, clips


NORMAL_MAX_FRAME_TIME = 65536 // 5
INT32_MIN, INT32_MAX = -(1 << 31), (1 << 31) - 1


def animation_steps(timer, duration, delta):
    """Exact loop count, or None for an unrepresentable first subtraction."""
    if not INT32_MIN <= timer <= INT32_MAX or not 0 < duration <= INT32_MAX or not 0 <= delta <= INT32_MAX:
        raise ValueError('invalid animation input')
    remaining = timer - delta
    if remaining < INT32_MIN:
        return None
    return (max(0, -remaining) + duration - 1) // duration


def verify_powerup_clips(data, count, objects, pig, lib):
    """Exhaust clip indices with rendering disabled to isolate CT_POWERUP."""
    m = PigMetadata()
    clips = [struct.unpack_from('<ii', pig, 22916+82*i) for i in range(70)]
    frames = [n for n, _ in clips]
    positive = [int(1 <= n <= 30 and t > 0) for n, t in clips]
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'reference.pig'
        path.write_bytes(pig)
        if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != pig:
            raise ValueError('C89 PIG metadata rejected or changed')
    if list(m.vclip_frames) != [n if 1 <= n <= 30 else 0 for n in frames]:
        raise ValueError('C89 clip counts differ from reference')
    if list(m.vclip_positive_time) != positive:
        raise ValueError('C89 clip duration flags differ from reference')
    totals = Counter()
    for at in range(objects, objects+264*count, 264):
        if data[at+4] == 255 or data[at+10] != 13:
            continue
        original = data[at:at+264]
        record = (C.c_ubyte*264).from_buffer_copy(original)
        if not lib.dms_d1_resource_object(C.byref(m), record) or bytes(record) != original:
            raise ValueError('original powerup-controlled record rejected or changed')
        totals['original records'] += 1
        for clip in range(-1, 71):
            changed = bytearray(original)
            changed[12] = 0
            struct.pack_into('<i', changed, 188, clip)
            record = (C.c_ubyte*264).from_buffer_copy(changed)
            expected = 0 <= clip < 70 and positive[clip] != 0
            actual = lib.dms_d1_resource_object(C.byref(m), record)
            if bool(actual) != expected or bytes(record) != changed:
                raise ValueError('powerup clip compatibility differs from Python oracle')
            totals['accepted' if expected else 'rejected'] += 1
        changed[10] = 0
        record = (C.c_ubyte*264).from_buffer_copy(changed)
        if not lib.dms_d1_resource_object(C.byref(m), record) or bytes(record) != changed:
            raise ValueError('inactive union unexpectedly rejected or changed')
        totals['inactive accepted'] += 1
        clip, = struct.unpack_from('<i', original, 188)
        duration = clips[clip][1]
        for timer in (INT32_MIN, INT32_MIN+NORMAL_MAX_FRAME_TIME-1,
                      INT32_MIN+NORMAL_MAX_FRAME_TIME, -1, 0, 1,
                      duration, duration+1, INT32_MAX):
            changed = bytearray(original)
            struct.pack_into('<i', changed, 192, timer)
            record = (C.c_ubyte*264).from_buffer_copy(changed)
            expected = animation_steps(timer, duration, NORMAL_MAX_FRAME_TIME) is not None
            actual = lib.dms_d1_resource_object(C.byref(m), record)
            if bool(actual) != expected or bytes(record) != changed:
                raise ValueError('saved timer compatibility differs from Python oracle')
            totals['timer accepted' if expected else 'timer rejected'] += 1
        struct.pack_into('<i', changed, 192, INT32_MIN)
        changed[10] = 0
        record = (C.c_ubyte*264).from_buffer_copy(changed)
        if not lib.dms_d1_resource_object(C.byref(m), record) or bytes(record) != changed:
            raise ValueError('inactive timer unexpectedly rejected or changed')
        totals['inactive timer accepted'] += 1
        changed[4], changed[10] = 255, 13
        record = (C.c_ubyte*264).from_buffer_copy(changed)
        if not lib.dms_d1_resource_object(C.byref(m), record) or bytes(record) != changed:
            raise ValueError('unused timer unexpectedly rejected or changed')
        totals['unused timer accepted'] += 1
    return totals


def verify_frame_durations(pig, lib):
    """Mutate each physical clip's duration, comparing control and render use."""
    if sha(pig) != REFERENCE_SHA256:
        raise ValueError('duration matrix requires the known reference PIG')
    clips = [struct.unpack_from('<ii', pig, 22916+82*i) for i in range(70)]
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'reference.pig'
        for clip, (frames, _) in enumerate(clips):
            for duration in (-2147483648, -1, 0, 1, 2147483647):
                changed = bytearray(pig)
                struct.pack_into('<i', changed, 22920+82*clip, duration)
                path.write_bytes(changed)
                m = PigMetadata()
                if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != changed:
                    raise ValueError('duration mutation changed or rejected by metadata reader')
                expected_flags = [int(1 <= n <= 30 and (duration if i == clip else t) > 0)
                                  for i, (n, t) in enumerate(clips)]
                if list(m.vclip_positive_time) != expected_flags:
                    raise ValueError('duration metadata differs from independent oracle')
                totals['metadata'] += 1
                for kind, control, render, expected in (
                        (3, 13, 0, 1 <= frames <= 30 and duration > 0),
                        (3, 0, 4, 1 <= frames <= 30),
                        (3, 0, 0, True), (255, 13, 4, True)):
                    obj = bytearray(264)
                    obj[4], obj[10], obj[12] = kind, control, render
                    struct.pack_into('<i', obj, 188, clip)
                    record = (C.c_ubyte*264).from_buffer_copy(obj)
                    actual = lib.dms_d1_resource_object(C.byref(m), record)
                    if bool(actual) != expected or bytes(record) != obj:
                        raise ValueError('duration consumer differs from independent oracle')
                    totals['accepted' if expected else 'rejected'] += 1
    return totals


def saved_frame_times(data, count, objects, pig):
    """Report raw signed saved timers separately from resource durations."""
    totals = Counter()
    for at in range(objects, objects+264*count, 264):
        if data[at+4] == 255 or data[at+10] != 13:
            continue
        clip, timer = struct.unpack_from('<ii', data, at+188)
        if not 0 <= clip < 70:
            raise ValueError('active powerup clip outside physical table')
        duration, = struct.unpack_from('<i', pig, 22920+82*clip)
        totals['negative' if timer < 0 else 'zero' if timer == 0 else 'positive'] += 1
        if timer > duration:
            totals['above resource duration'] += 1
        totals[('timer', timer)] += 1
        steps = animation_steps(timer, duration, NORMAL_MAX_FRAME_TIME)
        if steps is None:
            totals['possible underflow'] += 1
        else:
            totals[('worst loops', steps)] += 1
    return totals


def render_clip_inventory(data, count, objects, pig):
    """Separate saved frame indices from resource-selected lifetime rendering."""
    totals, references, lifetimes = Counter(), Counter(), Counter()
    weapons, = struct.unpack_from('<i', pig, 57828)
    for at in range(objects, objects+264*count, 264):
        kind, rid, control, render = (data[at+j] for j in (4, 5, 10, 12))
        if kind == 255:
            continue
        if control == 13:
            frame, = struct.unpack_from('<b', data, at+196)
            clip, = struct.unpack_from('<i', data, at+188)
            totals['powerup frame records'] += 1
            if not 0 <= clip < 70:
                totals['powerup invalid clip'] += 1
            else:
                frames, = struct.unpack_from('<i', pig, 22916+82*clip)
                if not 0 <= frame < frames:
                    totals['powerup frame outside clip'] += 1
            totals[('powerup frame', frame)] += 1
        if render not in (2, 7):
            continue
        life, = struct.unpack_from('<i', data, at+90)
        totals[('render', render)] += 1
        if render == 2 and life <= 0:
            totals['fireball draw skipped'] += 1
            continue
        if render == 7:
            if not 0 <= rid < weapons or rid >= 30:
                totals['weapon ID outside definition table'] += 1
                continue
            clip, = struct.unpack_from('<b', pig, 57832+115*rid+15)
        else:
            clip = rid
        if not 0 <= clip < 70:
            totals['lifetime clip outside physical table'] += 1
            continue
        play_time, frames = struct.unpack_from('<ii', pig, 22912+82*clip)
        references[(render, rid, clip, frames, play_time)] += 1
        lifetimes[(render, life)] += 1
        if not 1 <= frames <= 30 or play_time <= 0:
            totals['lifetime clip invalid frames or duration'] += 1
            continue
        if render == 7 and life > play_time:
            totals['weapon wrap required'] += 1
        if render == 7 and life < 0:
            totals['weapon negative lifetime'] += 1
        totals['valid lifetime clip'] += 1
    return totals, references, lifetimes


def canonical_frame_after(frame, frames, steps):
    """For canonical signed-byte indices only, the wrap rule is modulo n."""
    if not 1 <= frames <= 30 or not 0 <= frame < frames or steps < 0:
        raise ValueError('not a canonical frame state')
    return (frame+steps) % frames


def lifetime_frame(frames, play, life, weapon):
    """Exact mathematical model of the original signed product and IDIV."""
    if not 1 <= frames <= 30 or not INT32_MIN <= life <= INT32_MAX or not 0 < play <= INT32_MAX:
        raise ValueError('invalid lifetime input')
    if not weapon and life <= 0:
        return None  # expired fireball: no arithmetic
    if weapon and life > play:
        life -= ((life-1)//play)*play
    product = (frames-1)*life
    if not INT32_MIN <= product <= INT32_MAX:
        raise OverflowError('signed product')
    quotient = (abs(product)*65536)//play
    if product < 0:
        quotient = -quotient
    if not INT32_MIN <= quotient <= INT32_MAX:
        raise OverflowError('signed IDIV quotient')
    frame = min(frames-1, frames-1-(quotient//65536))
    return frame if frame >= 0 else None


def verify_lifetime_arithmetic(lib):
    """Compare C89 guard against unbounded Python math near both limits."""
    totals = Counter()
    m = PigMetadata()
    m.weapons = 1
    m.weapon_vclip[0] = 65
    for frames in range(1, 31):
        m.vclip_frames[65] = frames
        for play in (1, 2, 32767, 32768, 32769, 65535, 65536, 65537, INT32_MAX):
            m.vclip_play_time[65*4:65*4+4] = struct.pack('<i', play)
            lives = {INT32_MIN, INT32_MAX, -1, 0, 1, -32768, 32767, 32768,
                     play-1, play, min(INT32_MAX, play+1), min(INT32_MAX, 2*play)}
            if frames > 1:
                factor = frames-1
                for edge in (INT32_MAX//factor, -(2147483648//factor),
                             (32768*play-1)//factor, -(32768*play//factor)):
                    lives.update(edge+i for i in (-1, 0, 1))
            for life in sorted(lives):
                if not INT32_MIN <= life <= INT32_MAX:
                    continue
                for weapon in (False, True):
                    obj = bytearray(264)
                    obj[4], obj[5], obj[12] = (5, 0, 7) if weapon else (1, 65, 2)
                    struct.pack_into('<i', obj, 90, life)
                    expected = True
                    try:
                        lifetime_frame(frames, play, life, weapon)
                    except OverflowError as e:
                        expected = False
                        totals[str(e)] += 1
                    record = (C.c_ubyte*264).from_buffer_copy(obj)
                    if bool(lib.dms_d1_resource_object(C.byref(m), record)) != expected or bytes(record) != obj:
                        raise ValueError(f'lifetime arithmetic mismatch: {frames}, {play}, {life}, {weapon}')
                    totals['accepted' if expected else 'rejected'] += 1
    return totals


def verify_lifetime_clips(pig, lib):
    """Mutate total duration and weapon-selected clip fields independently."""
    if sha(pig) != REFERENCE_SHA256:
        raise ValueError('lifetime matrix requires the known reference PIG')
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'reference.pig'

        def metadata(changed):
            path.write_bytes(changed)
            m = PigMetadata()
            if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != changed:
                raise ValueError('lifetime metadata rejected or changed')
            clips = [struct.unpack_from('<ii', changed, 22912+82*i) for i in range(70)]
            durations = b''.join(struct.pack('<i', t) for t, _ in clips)
            weapons, = struct.unpack_from('<i', changed, 57828)
            ids = [changed[57832+115*i+15] if i < weapons else 0 for i in range(30)]
            if bytes(m.vclip_play_time) != durations or list(m.weapon_vclip) != ids:
                raise ValueError('lifetime metadata differs from independent oracle')
            totals['metadata'] += 1
            return m, clips

        def trial(m, kind, rid, render, life, expected):
            obj = bytearray(264)
            obj[4], obj[5], obj[12] = kind, rid, render
            struct.pack_into('<i', obj, 90, life)
            struct.pack_into('<i', obj, 188, -1)  # not the lifetime clip source
            record = (C.c_ubyte*264).from_buffer_copy(obj)
            if bool(lib.dms_d1_resource_object(C.byref(m), record)) != expected or bytes(record) != obj:
                raise ValueError('lifetime consumer differs from independent oracle')
            totals['accepted' if expected else 'rejected'] += 1

        for clip in range(70):
            for play in (INT32_MIN, -1, 0, 1, INT32_MAX):
                changed = bytearray(pig)
                struct.pack_into('<i', changed, 22912+82*clip, play)
                changed[57832+15] = clip
                m, clips = metadata(changed)
                defined = 1 <= clips[clip][1] <= 30
                positive = defined and play > 0
                trial(m, 1, clip, 2, 1, positive)
                trial(m, 1, clip, 2, 0, defined)
                trial(m, 5, 0, 7, -1, positive)
                trial(m, 5, 0, 0, -1, True)
        for weapon in range(30):
            for clip in (-128, -1, 0, 56, 64, 69, 70, 127):
                changed = bytearray(pig)
                struct.pack_into('<b', changed, 57832+115*weapon+15, clip)
                m, clips = metadata(changed)
                expected = 0 <= clip < 70 and clips[clip][0] > 0 and 1 <= clips[clip][1] <= 30
                trial(m, 5, weapon, 7, 1, expected)
                trial(m, 5, weapon, 0, 1, True)
    return totals


def verify_lifetime_records(data, count, objects, pig, lib):
    """Check the actual saved lifetime render records, including expired fireballs."""
    m = PigMetadata()
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'reference.pig'
        path.write_bytes(pig)
        if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != pig:
            raise ValueError('original lifetime PIG rejected or changed')
    total = 0
    for at in range(objects, objects+264*count, 264):
        if data[at+4] == 255 or data[at+12] not in (2, 7):
            continue
        original = data[at:at+264]
        record = (C.c_ubyte*264).from_buffer_copy(original)
        if not lib.dms_d1_resource_object(C.byref(m), record) or bytes(record) != original:
            raise ValueError('original lifetime record rejected or changed')
        total += 1
    return total


def weapon_wrap_steps(life, play):
    """Exact iteration count of VCLIP.C's strict positive wrap loop."""
    if not 0 < play <= INT32_MAX or not INT32_MIN <= life <= INT32_MAX:
        raise ValueError('invalid wrap input')
    return max(0, (life-1)//play)


def door_clock_valid(elapsed, parts, state):
    """Independent unbounded arithmetic for the conservative frame budget."""
    if not 1 <= parts <= 2 or not 0 <= state <= 3:
        return False
    if state == 0:
        return True
    steps = 1 if state == 2 else parts
    return elapsed >= 0 and elapsed + steps*13107 <= INT32_MAX


def verify_door_clocks(lib):
    totals = Counter()
    values = {INT32_MIN, -1, 0, 1, 327680, INT32_MAX}
    for steps in (1, 2):
        values.update(INT32_MAX-steps*13107+d for d in range(-256, 257))
    for parts in range(4):
        for state in range(5):
            for elapsed in sorted(values):
                expected = door_clock_valid(elapsed, parts, state)
                actual = bool(lib.dms_d1_door_time(elapsed & 0xffffffff, parts, state))
                if actual != expected:
                    raise ValueError('door clock arithmetic differs from oracle')
                totals['accepted' if expected else 'rejected'] += 1
    return totals


def door_membership_inventory(data, count, objects, rdl):
    """Independent active-door membership and level adjacency inventory."""
    sides = mine_sides(rdl)
    offset = objects+264*count
    nw, = struct.unpack_from('<I', data, offset)
    start = offset+4
    end = start+24*nw
    nd, = struct.unpack_from('<I', data, end)
    if nw > 175 or nd > 50:
        raise ValueError('door inventory count outside physical table')
    walls = [data[at:at+24] for at in range(start, end, 24)]
    seen, totals = set(), Counter()
    for at in range(end+4, end+4+16*nd, 16):
        parts, f0, f1, b0, b1, _ = struct.unpack_from('<I4Hi', data, at)
        if not 1 <= parts <= 2:
            raise ValueError('invalid door part count')
        for front, back in zip((f0, f1)[:parts], (b0, b1)[:parts]):
            if (front >= nw or back >= nw or front == back or
                    front in seen or back in seen or
                    walls[front][16] != 2 or walls[back][16] != 2):
                raise ValueError('invalid door membership')
            seen.update((front, back))
            totals['state pair', walls[front][18], walls[back][18]] += 1
            if walls[f0][18] != 0:
                sf, tf = struct.unpack_from('<II', walls[front])
                sb, tb = struct.unpack_from('<II', walls[back])
                if not (sf < len(sides)//6 and sb < len(sides)//6 and
                        tf < 6 and tb < 6 and sides[sf*6+tf][0] == sb and
                        sides[sb*6+tb][0] == sf):
                    raise ValueError('active door faces not reciprocal')
                totals['reciprocal active pairs'] += 1
    for i, w in enumerate(walls):
        if w[16] != 2:
            continue
        totals['door state / member', w[18], i in seen] += 1
        if w[18] == 3 and i not in seen:
            raise ValueError('closing door missing reversal lookup entry')
        if struct.unpack_from('<i', w, 12)[0] != -1:
            totals['linked door walls'] += 1
    return totals


def wall_animation_inventory(data, count, objects, pig, lib=None):
    """Read bounded saved wall records and separate active door clocks."""
    totals, clips, clocks, wraps = Counter(), Counter(), Counter(), Counter()
    offset = objects+264*count
    nw, = struct.unpack_from('<I', data, offset)
    if nw > 175:
        raise ValueError('wall count outside physical table')
    start = offset+4
    end = start+24*nw
    nd, = struct.unpack_from('<I', data, end)
    if nd > 50:
        raise ValueError('door count outside physical table')
    totals['walls'] += nw
    totals['active doors'] += nd
    m = None
    if lib is not None:
        m = PigMetadata()
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'reference.pig'
            path.write_bytes(pig)
            if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != pig:
                raise ValueError('original wall PIG rejected or changed')
    for at in range(start, end, 24):
        record = data[at:at+24]
        kind, clip = record[16], record[20]
        totals['wall type', kind] += 1
        if kind in (1, 2):
            if clip >= 30:
                raise ValueError('wall clip outside physical table')
            play, frames = struct.unpack_from('<ih', pig, 36460+66*clip)
            clips[kind, clip, frames, play] += 1
            if not 1 <= frames <= 20 or (kind == 2 and play < frames):
                raise ValueError('original animated wall prerequisite failed')
        if m is not None:
            raw = (C.c_ubyte*24).from_buffer_copy(record)
            if not lib.dms_d1_resource_wall(C.byref(m), raw) or bytes(raw) != record:
                raise ValueError('original wall rejected or changed')
            totals['C89 original walls'] += 1
    for at in range(end+4, end+4+16*nd, 16):
        parts, = struct.unpack_from('<i', data, at)
        elapsed, = struct.unpack_from('<i', data, at+12)
        front, = struct.unpack_from('<H', data, at+4)
        if not 1 <= parts <= 2 or front >= nw:
            raise ValueError('active door references outside bounds')
        state = data[start+24*front+18]
        clocks[state, parts, elapsed] += 1
        if not door_clock_valid(elapsed, parts, state):
            raise ValueError('original door clock outside prerequisite')
        if lib is not None:
            if not lib.dms_d1_door_time(elapsed & 0xffffffff, parts, state):
                raise ValueError('original door clock rejected')
            totals['C89 original door clocks'] += 1
    for at in range(objects, objects+264*count, 264):
        if data[at+4] == 255 or data[at+12] != 7:
            continue
        rid = data[at+5]
        weapons, = struct.unpack_from('<i', pig, 57828)
        if not 0 <= rid < weapons or rid >= 30:
            raise ValueError('weapon ID outside table')
        clip, = struct.unpack_from('<b', pig, 57832+115*rid+15)
        if not 0 <= clip < 70:
            raise ValueError('weapon clip outside table')
        play, = struct.unpack_from('<i', pig, 22912+82*clip)
        life, = struct.unpack_from('<i', data, at+90)
        wraps[weapon_wrap_steps(life, play)] += 1
    return totals, clips, clocks, wraps


def verify_wall_durations(pig, lib):
    """Check all physical slots, defined/undefined frames and signed duration boundaries."""
    if sha(pig) != REFERENCE_SHA256:
        raise ValueError('wall duration matrix requires the known reference PIG')
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'reference.pig'
        for clip in range(30):
            for frames in (-1, 1, 20):
                for play in (INT32_MIN, -1, 0, 1, 19, 20, INT32_MAX):
                    changed = bytearray(pig)
                    struct.pack_into('<ih', changed, 36460+66*clip, play, frames)
                    path.write_bytes(changed)
                    m = PigMetadata()
                    if not lib.dms_d1_pig_metadata(os.fsencode(path), C.byref(m)) or path.read_bytes() != changed:
                        raise ValueError('wall metadata rejected or changed')
                    expected = b''.join(changed[36460+66*i:36464+66*i] for i in range(30))
                    if bytes(m.wall_play_time) != expected or m.wall_frames[clip] != max(0, frames):
                        raise ValueError('wall metadata differs from independent oracle')
                    totals['metadata'] += 1
                    for kind in (1, 2, 4):
                        record = bytearray(24)
                        record[16], record[20] = kind, clip
                        valid = kind == 4 or (frames > 0 and (kind == 1 or play//frames >= 1))
                        raw = (C.c_ubyte*24).from_buffer_copy(record)
                        if bool(lib.dms_d1_resource_wall(C.byref(m), raw)) != valid or bytes(raw) != record:
                            raise ValueError('wall consumer differs from independent oracle')
                        totals['accepted' if valid else 'rejected'] += 1
    return totals


class Tests(unittest.TestCase):
    def test_door_clock_valid(self):
        for state in (1, 2, 3):
            for parts in (1, 2):
                steps = 1 if state == 2 else parts
                bound = INT32_MAX-steps*13107
                self.assertTrue(door_clock_valid(bound, parts, state))
                self.assertFalse(door_clock_valid(bound+1, parts, state))
                self.assertFalse(door_clock_valid(-1, parts, state))
        self.assertTrue(door_clock_valid(INT32_MIN, 2, 0))
        self.assertFalse(door_clock_valid(0, 3, 1))
        self.assertFalse(door_clock_valid(0, 1, 4))

    def test_weapon_wrap_steps(self):
        for play in range(1, 21):
            for life in range(-5, 121):
                remaining, steps = life, 0
                while remaining > play:
                    remaining -= play
                    steps += 1
                self.assertEqual(weapon_wrap_steps(life, play), steps)
        self.assertEqual(weapon_wrap_steps(INT32_MAX, 1), INT32_MAX-1)
        self.assertEqual(weapon_wrap_steps(INT32_MIN, 1), 0)
        with self.assertRaises(ValueError):
            weapon_wrap_steps(1, 0)

    def test_scope(self):
        pig = bytearray(ROBOTS+4+486)
        struct.pack_into('<ii', pig, ROBOTS+4, 1, 2)
        data = bytearray(264*6)
        for i, (kind, rid, control, render, model) in enumerate((
                (2, 0, 1, 1, 1), (2, 0, 1, 1, 0),
                (2, 0, 0, 1, 0), (2, 0, 1, 0, -1),
                (255, 255, 1, 1, -1), (3, 0, 1, 1, 1))):
            at = 264*i
            for j, value in zip((4, 5, 10, 12), (kind, rid, control, render)):
                data[at+j] = value
            struct.pack_into('<i', data, at+188, model)
        self.assertEqual(compare_records(data, 6, 0, pig, 1, 2),
                         Counter({'robots': 4, 'AI': 3, 'AI render 1': 2,
                                  'AI equal': 1, 'AI different': 1,
                                  'AI nonzero guns': 2, 'non-AI': 1,
                                  'non-AI render 1': 1, 'non-AI different': 1,
                                  'non-AI nonzero guns': 1, 'AI render 0': 1,
                                  'AI nonrobot': 1}))

    def test_invalid_ids(self):
        pig = bytearray(ROBOTS+4+486)
        data = bytearray(264)
        data[4], data[5], data[10], data[12] = 2, 1, 1, 1
        self.assertEqual(compare_records(data, 1, 0, pig, 1, 1)['AI invalid robot ID'], 1)
        data[5] = 0
        struct.pack_into('<i', data, 188, -1)
        self.assertEqual(compare_records(data, 1, 0, pig, 1, 1)['AI invalid model ID'], 1)

    def test_joint_minimum(self):
        pig = bytearray(MODELS+4)
        self.assertEqual(joint_minimum(pig, 0), 0)
        struct.pack_into('<i', pig, ROBOTS+8, 1)
        struct.pack_into('<hh', pig, ROBOTS+4+302, 1, 599)
        struct.pack_into('<h', pig, JOINTS+4+8*599, 3)
        self.assertEqual(joint_minimum(pig, 0), 4)
        struct.pack_into('<h', pig, JOINTS+4+8*599, -1)
        with self.assertRaises(ValueError):
            joint_minimum(pig, 0)
        struct.pack_into('<i', pig, ROBOTS+8, 0)
        self.assertEqual(joint_minimum(pig, 0), 0)

    def test_object_modes(self):
        data = bytearray(264*4)
        for i, values in enumerate(((2, 1, 1, 1), (2, 11, 1, 6),
                                    (255, 11, 1, 6), (2, 0, 0, 1))):
            for j, value in zip((4, 10, 11, 12), values):
                data[264*i+j] = value
        self.assertEqual(object_modes(data, 4, 0),
                         Counter({(2, 1, 1, 1): 1, (2, 11, 1, 6): 1,
                                  (2, 0, 0, 1): 1}))

    def test_reactor_snapshot(self):
        pig = bytearray(ROBOTS+4+486)
        struct.pack_into('<i', pig, ROBOTS, 1)
        pig[ROBOTS+4+298] = 2
        data = bytearray(264*3+28)
        data[4], data[10], data[12] = 12, 16, 0
        data[264+4], data[264+10] = 2, 1
        data[528+4], data[528+10] = 255, 16
        timer = 792
        reactor = timer+8
        struct.pack_into('<ii', data, reactor+12, 0, -1)
        self.assertEqual(reactor_snapshot(data, 3, 0, timer, reactor, pig),
                         (0, 0, 0, 1, 0, True, ((2, 1),)))
        struct.pack_into('<i', data, reactor+12, 1)
        self.assertEqual(reactor_snapshot(data, 3, 0, timer, reactor, pig)[:5],
                         (1, 0, 0, 1, 0))
        data[4], data[12] = 9, 1
        self.assertEqual(reactor_snapshot(data, 3, 0, timer, reactor, pig)[:5],
                         (1, 0, 1, 0, 0))
        data[4] = 4
        self.assertEqual(reactor_snapshot(data, 3, 0, timer, reactor, pig)[:5],
                         (1, 0, 0, 0, 1))
        data[264+5] = 1
        with self.assertRaises(ValueError):
            reactor_snapshot(data, 3, 0, timer, reactor, pig)

    def test_powerup_clip_inventory(self):
        pig = bytearray(22916+82*70)
        struct.pack_into('<ii', pig, 22916+82*65, 10, 1000)
        data = bytearray(264*3)
        for i, kind in enumerate((3, 7, 255)):
            at = 264*i
            data[at+4], data[at+10], data[at+12] = kind, 13, 4 if kind == 3 else 0
            struct.pack_into('<i', data, at+188, 65)
        self.assertEqual(powerup_clip_inventory(data, 3, 0, pig),
                         (Counter({(3, 4): 1, (7, 0): 1}), Counter({(65, 10, 1000): 2})))
        struct.pack_into('<i', data, 188, -1)
        with self.assertRaises(ValueError):
            powerup_clip_inventory(data, 3, 0, pig)

    def test_saved_frame_times(self):
        pig = bytearray(22920+82*70)
        struct.pack_into('<i', pig, 22920+82*33, 100)
        data = bytearray(264*4)
        for i, timer in enumerate((-1, 0, 101, -2147483648)):
            at = 264*i
            data[at+4], data[at+10] = (255 if i == 3 else 3), 13
            struct.pack_into('<ii', data, at+188, 33, timer)
        self.assertEqual(saved_frame_times(data, 4, 0, pig),
                         Counter({'negative': 1, 'zero': 1, 'positive': 1,
                                  'above resource duration': 1,
                                  ('timer', -1): 1, ('timer', 0): 1, ('timer', 101): 1,
                                  ('worst loops', 132): 2, ('worst loops', 131): 1}))

    def test_animation_steps(self):
        self.assertIsNone(animation_steps(INT32_MIN, 1, 1))
        self.assertIsNone(animation_steps(INT32_MIN+13106, 1, 13107))
        self.assertEqual(animation_steps(INT32_MIN+13107, 1, 13107), 1 << 31)
        self.assertEqual(animation_steps(13107, 1, 13107), 0)
        self.assertEqual(animation_steps(INT32_MAX, 1, 13107), 0)
        with self.assertRaises(ValueError):
            animation_steps(0, 0, 1)
        for timer in range(-12, 13):
            for duration in range(1, 7):
                for delta in range(0, 7):
                    remaining, steps = timer-delta, 0
                    while remaining < 0:
                        remaining += duration
                        steps += 1
                    self.assertEqual(animation_steps(timer, duration, delta), steps)

    def test_render_clip_inventory(self):
        pig = bytearray(57832+115*30)
        struct.pack_into('<i', pig, 57828, 30)
        struct.pack_into('<ii', pig, 22912+82*33, 100, 8)
        struct.pack_into('<ii', pig, 22912+82*4, 200, 5)
        pig[57832+115*15+15] = 4
        data = bytearray(264*5)
        for i, (kind, rid, control, render, life) in enumerate((
                (3, 0, 13, 4, 1), (5, 15, 9, 7, 201),
                (1, 33, 2, 2, 5), (1, 255, 2, 2, 0), (255, 255, 13, 7, 1))):
            at = 264*i
            data[at+4], data[at+5], data[at+10], data[at+12] = kind, rid, control, render
            struct.pack_into('<i', data, at+90, life)
            struct.pack_into('<i', data, at+188, 33 if i == 0 else -1)
        data[196] = 255
        counts, refs, lives = render_clip_inventory(data, 5, 0, pig)
        self.assertEqual(counts, Counter({'powerup frame records': 1,
            'powerup frame outside clip': 1, ('powerup frame', -1): 1,
            ('render', 7): 1, ('render', 2): 2, 'weapon wrap required': 1,
            'valid lifetime clip': 2, 'fireball draw skipped': 1}))
        self.assertEqual(refs, Counter({(7, 15, 4, 5, 200): 1, (2, 33, 33, 8, 100): 1}))
        self.assertEqual(lives, Counter({(7, 201): 1, (2, 5): 1}))
        pig[57832+115*15+15] = 255
        self.assertEqual(render_clip_inventory(data, 5, 0, pig)[0]['lifetime clip outside physical table'], 1)

    def test_lifetime_frame(self):
        self.assertEqual([lifetime_frame(5, 100, t, False) for t in (100, 75, 50, 25, 1)], [0, 1, 2, 3, 4])
        self.assertIsNone(lifetime_frame(5, 100, 0, False))
        self.assertEqual(lifetime_frame(5, 100, 200, True), 0)
        self.assertEqual(lifetime_frame(5, 100, 201, True), 4)
        self.assertIsNone(lifetime_frame(5, 100, 200, False))
        self.assertEqual(lifetime_frame(2, 1, -32768, True), 1)
        with self.assertRaises(OverflowError):
            lifetime_frame(2, 1, -32769, True)
        with self.assertRaises(OverflowError):
            lifetime_frame(2, 1, 32768, False)
        with self.assertRaises(OverflowError):
            lifetime_frame(30, INT32_MAX, INT32_MAX, True)
        self.assertEqual(lifetime_frame(1, 1, INT32_MIN, True), 0)

    def test_canonical_frame_after(self):
        for frames in range(1, 31):
            for frame in range(frames):
                actual = frame
                for steps in range(61):
                    self.assertEqual(canonical_frame_after(frame, frames, steps), actual)
                    actual += 1
                    if actual >= frames:
                        actual = 0
        for frame in (-128, -1, 30, 127):
            with self.assertRaises(ValueError):
                canonical_frame_after(frame, 30, 1)

    def test_fingerprint(self):
        with self.assertRaises(ValueError):
            inventory(b'', 0, 0, b'')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--archive', type=Path)
    p.add_argument('--root', action='append', default=[])
    p.add_argument('--fallback')
    p.add_argument('--special', type=Path)
    p.add_argument('--special-root')
    p.add_argument('--library', type=Path, help='matching host C89 resource library')
    p.add_argument('--object-executable', type=Path, help='matching C89 object-table test CLI')
    args = p.parse_args()
    if args.self_test:
        return 0 if unittest.TextTestRunner().run(unittest.defaultTestLoader.loadTestsFromTestCase(Tests)).wasSuccessful() else 1
    if not args.archive or not args.root or (args.special and not args.special_root):
        p.error('supply an archive, explicit roots and a special root if needed')
    paths = [args.archive] + ([args.special] if args.special else [])
    hashes = {path: sha(path.read_bytes()) for path in paths}
    roots = args.root + [r for r in (args.fallback, args.special_root) if r]
    assets, saves, _ = scan(args.archive, roots)
    chosen = {key(r): r for r in args.root}
    cases = [(chosen[key(str(PurePosixPath(n).parent))], d) for n, d in saves
             if key(str(PurePosixPath(n).parent)) in chosen]
    if args.special:
        _, saves, _ = scan(args.special, [])
        cases.extend((args.special_root, d) for _, d in saves)
    if not cases:
        raise ValueError('no selected v7 saves')
    totals = Counter()
    matrix = Counter()
    modes, morph_matrix = Counter(), Counter()
    reactor_states, ghost_levels = Counter(), Counter()
    powerup_modes, powerup_clips, powerup_matrix = Counter(), Counter(), Counter()
    duration_matrix, timers = Counter(), Counter()
    render_counts, render_refs, render_lives = Counter(), Counter(), Counter()
    lifetime_matrix, lifetime_records = Counter(), 0
    wall_counts, wall_clips, door_clocks, weapon_wraps, wall_matrix = (Counter() for _ in range(5))
    door_memberships = Counter()
    lib = load_resource_library(args.library) if args.library else None
    for root, data in cases:
        pig, level, entry, _, _ = resolve(assets, root, args.fallback, data)
        rdl = hog_entry(level, entry) if entry else level
        mine, = struct.unpack_from('<I', rdl, 8)
        segments, = struct.unpack_from('<H', rdl, mine+3)
        count, objects, timer, _, _, reactor, _ = locate(data, segments)
        totals.update(inventory(data, count, objects, pig))
        door_memberships.update(door_membership_inventory(data, count, objects, rdl))
        wc, wl, dc, ww = wall_animation_inventory(data, count, objects, pig, lib)
        wall_counts.update(wc)
        wall_clips.update(wl)
        door_clocks.update(dc)
        weapon_wraps.update(ww)
        modes.update(object_modes(data, count, objects))
        pmodes, pclips = powerup_clip_inventory(data, count, objects, pig)
        powerup_modes.update(pmodes)
        powerup_clips.update(pclips)
        timers.update(saved_frame_times(data, count, objects, pig))
        rc, rr, rl = render_clip_inventory(data, count, objects, pig)
        render_counts.update(rc)
        render_refs.update(rr)
        render_lives.update(rl)
        state = reactor_snapshot(data, count, objects, timer, reactor, pig)
        reactor_states[state] += 1
        if state[3]:
            level_number, = struct.unpack_from('<i', data, 5041)
            ghost_levels[(data[5032] == 0, level_number)] += 1
        if args.object_executable is not None:
            morph_matrix.update(verify_morph_states(data, count, objects, args.object_executable))
        if lib is not None:
            matrix.update(verify_models(data, count, objects, pig, lib))
            powerup_matrix.update(verify_powerup_clips(data, count, objects, pig, lib))
            lifetime_records += verify_lifetime_records(data, count, objects, pig, lib)
            if not duration_matrix:
                duration_matrix.update(verify_frame_durations(pig, lib))
                lifetime_matrix.update(verify_lifetime_clips(pig, lib))
                wall_matrix.update(verify_wall_durations(pig, lib))
        totals['originals'] += 1
    if any(sha(path.read_bytes()) != digest for path, digest in hashes.items()):
        raise ValueError('archive changed')
    print('Saved robot model inventory:', dict(sorted(totals.items())))
    print('Occupied object modes (type, control, movement, render):', dict(sorted(modes.items())))
    print('Reactor snapshots (present, destroyed, physical, ghost, other control, dead sentinel, boss flags):', dict(sorted(reactor_states.items())))
    print('Ghost reactor levels (built-in, level):', dict(sorted(ghost_levels.items())))
    print('Powerup control modes (type, render):', dict(sorted(powerup_modes.items())))
    print('Powerup control clips (index, frames, frame_time):', dict(sorted(powerup_clips.items())))
    print('Saved frame timer classes:', {k: v for k, v in timers.items() if isinstance(k, str)})
    values = [k[1] for k in timers if isinstance(k, tuple) and k[0] == 'timer']
    print('Worst normal-frame loop counts:', {k[1]: v for k, v in sorted((k, v) for k, v in timers.items() if isinstance(k, tuple) and k[0] == 'worst loops')})
    if values:
        print('Saved frame timer raw range:', min(values), max(values))
    if args.object_executable is not None:
        print('C89 morph-state object-table matrix:', dict(sorted(morph_matrix.items())))
    if lib is not None:
        print('C89 saved model record matrix:', dict(sorted(matrix.items())))
        print('C89 powerup clip record matrix:', dict(sorted(powerup_matrix.items())))
        print('C89 duration matrix:', dict(sorted(duration_matrix.items())))
        print('C89 lifetime matrix:', dict(sorted(lifetime_matrix.items())))
        print('C89 lifetime arithmetic matrix:', dict(sorted(verify_lifetime_arithmetic(lib).items())))
        print('C89 original lifetime records:', lifetime_records)
    print('Lifetime render and signed frame counts:', {str(k): v for k, v in render_counts.items()})
    print('Lifetime clip references (render, ID, clip, frames, play_time):', dict(sorted(render_refs.items())))
    for render in (2, 7):
        lives = [life for r, life in render_lives if r == render]
        if lives:
            print('Lifetime raw range:', render, min(lives), max(lives))
    print('Saved wall inventory:', {str(k): v for k, v in wall_counts.items()})
    print('Saved wall clips (type, ID, frames, play_time):', dict(sorted(wall_clips.items())))
    print('Active door clocks (state, parts, elapsed):', dict(sorted(door_clocks.items())))
    print('Weapon wrap loop counts:', dict(sorted(weapon_wraps.items())))
    if lib is not None:
        print('C89 wall duration matrix:', dict(sorted(wall_matrix.items())))
        print('C89 door clock matrix:', dict(sorted(verify_door_clocks(lib).items())))
    print('Door membership inventory:', {str(k): v for k, v in door_memberships.items()})
    print('Original archive hashes unchanged:', *hashes.values())
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
