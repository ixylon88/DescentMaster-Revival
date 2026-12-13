#!/usr/bin/env python3
"""Build a factual Descent weapon reference from user-owned PIG/HAM/HOG files.

Read-only; never publishes game assets. Decodes the D1 shareware
BITMAPS.BIN text from each version-matched HOG using the documented
rotate/XOR scheme from Parallax BMREAD.C; does not copy source text.
No external libraries or network needed.
"""
from __future__ import annotations
import argparse
import hashlib
import re
import struct
from collections import defaultdict
from pathlib import Path

BASE = Path(__file__).resolve().parent
D1_WEAPON_LEN = 115
D2_WEAPON_LEN = {2: 118, 3: 125}

# Reference-collection provenance, separate from the numeric weapon data.
REFERENCE_RESOURCE_SCOPE = "The examined D1 Shareware 1.0-1.4 resources retain the original `DESCENT.HOG` and `DESCENT.PIG` filenames. The reference archive distinguishes installations by directory (`D1DEMO10` through `D1DEMO14`), not by adding version suffixes to resource filenames. Test Flight 1.5 has the same filenames, but different resource hashes; its weapon data has not yet been independently compared. The paths below identify archive members, not required local filenames for the generator. The D2 Demo 1.0 archive is `D2DEMO.HOG`; its weapon records are read from `D2DEMO.HAM`."
REFERENCE_BUILD_BANNERS = "Runtime console banners captured by the maintainer confirm **Descent Registered v1.5 - Jan 5, 1996** and **DESCENT 2 Full Version v1.2  Vertigo Enhanced  Oct 30 1996 11:46:00**. These identifiers are not the D2 HAM format version (v2 or v3). See the separate executable inventory for exact strings and their scope. The original executables are not redistributed."

D1_SYMBOLS = {
    8: ('CONCUSSION_ID', 'Concussion missile'), 9: ('FLARE_ID', 'Flare'),
    10: ('LASER_ID', 'Robot laser'), 11: ('VULCAN_ID', 'Vulcan bullet'),
    12: ('XSPREADFIRE_ID', 'Alternate Spreadfire'),
    13: ('PLASMA_ID', 'Plasma shot'), 14: ('FUSION_ID', 'Fusion shot'),
    15: ('HOMING_ID', 'Homing missile'), 16: ('PROXIMITY_ID', 'Proximity bomb'),
    17: ('SMART_ID', 'Smart missile'), 18: ('MEGA_ID', 'Mega missile'),
    19: ('PLAYER_SMART_HOMING_ID', 'Player Smart missile tracker'),
    20: ('SPREADFIRE_ID', 'Spreadfire projectile'),
    21: ('SUPER_MECH_MISS', 'Slow homing missile'),
    22: ('REGULAR_MECH_MISS', 'Slow concussion missile'),
    23: ('SILENT_SPREADFIRE_ID', 'Silent Spreadfire projectile'),
    29: ('ROBOT_SMART_HOMING_ID', 'Robot Smart missile tracker'),
}
D2_SYMBOLS = {
    8: ('CONCUSSION_ID', 'Concussion missile'), 9: ('FLARE_ID', 'Flare'),
    11: ('VULCAN_ID', 'Vulcan bullet'), 12: ('SPREADFIRE_ID', 'Spreadfire shot'),
    13: ('PLASMA_ID', 'Plasma shot'), 14: ('FUSION_ID', 'Fusion shot'),
    15: ('HOMING_ID', 'Homing missile'), 16: ('PROXIMITY_ID', 'Proximity bomb'),
    17: ('SMART_ID', 'Smart missile'), 18: ('MEGA_ID', 'Mega missile'),
    19: ('PLAYER_SMART_HOMING_ID', 'Player Smart missile tracker'),
    21: ('SUPER_MECH_MISS', 'Alternate homing missile'),
    22: ('REGULAR_MECH_MISS', 'Alternate concussion missile'),
    23: ('SILENT_SPREADFIRE_ID', 'Silent Spreadfire shot'),
    29: ('ROBOT_SMART_HOMING_ID', 'Robot Smart missile tracker'),
    30: ('SUPER_LASER_ID', 'Super Laser 5'),
    31: ('SUPER_LASER_ID + 1', 'Super Laser 6'),
    32: ('GAUSS_ID', 'Gauss bullet'), 33: ('HELIX_ID', 'Helix bullet'),
    34: ('PHOENIX_ID', 'Phoenix bullet'), 35: ('OMEGA_ID', 'Omega bullet'),
    36: ('FLASH_ID', 'Flash missile'), 37: ('GUIDEDMISS_ID', 'Guided missile'),
    38: ('SUPERPROX_ID', 'Smart mine'), 39: ('MERCURY_ID', 'Mercury missile'),
    40: ('EARTHSHAKER_ID', 'Earthshaker missile'),
    47: ('SMART_MINE_HOMING_ID', 'Smart-mine tracker'),
    49: ('ROBOT_SMART_MINE_HOMING_ID', 'Robot Smart-mine tracker'),
    51: ('PMINE_ID', 'Designer mine'), 53: ('ROBOT_SUPERPROX_ID', 'Robot Smart mine'),
    54: ('EARTHSHAKER_MEGA_ID', 'Earthshaker fragment'),
    58: ('ROBOT_EARTHSHAKER_ID', 'Robot Earthshaker missile'),
}

FIELDS_D1 = [
    ('render', 'b'), ('model', 'b'), ('model_inner', 'b'), ('persistent', 'b'),
    ('flash_vclip', 'b'), ('flash_sound', 'h'), ('robot_hit_vclip', 'b'),
    ('robot_hit_sound', 'h'), ('wall_hit_vclip', 'b'), ('wall_hit_sound', 'h'),
    ('fire_count', 'b'), ('ammo_usage', 'b'), ('weapon_vclip', 'b'),
    ('destroyable', 'b'), ('matter', 'b'), ('bounce', 'b'), ('homing', 'b'),
    ('dummy', '3s'), ('energy', 'i'), ('fire_wait', 'i'), ('bitmap', 'h'),
    ('blob_size', 'i'), ('flash_size', 'i'), ('impact_size', 'i'),
] + [(f'strength_{i}', 'i') for i in range(5)] + [
    (f'speed_{i}', 'i') for i in range(5)
] + [(n, 'i') for n in ('mass','drag','thrust','ratio','light','lifetime','radius')] + [
    ('picture','h')]

# v2 demo HAM lacks 'children' (1 B), 'multi_scale' (4 B),
# and 'hires_picture' (2 B); see source BM.C v3 read_weapon_info.
FIELDS_D2 = [
    ('render', 'b'), ('persistent', 'b'), ('model', 'h'), ('model_inner', 'h'),
    ('flash_vclip', 'b'), ('robot_hit_vclip', 'b'), ('flash_sound', 'h'),
    ('wall_hit_vclip', 'b'), ('fire_count', 'b'), ('robot_hit_sound', 'h'),
    ('ammo_usage', 'b'), ('weapon_vclip', 'b'), ('wall_hit_sound', 'h'),
    ('destroyable', 'b'), ('matter', 'b'), ('bounce', 'b'), ('homing', 'b'),
    ('speedvar', 'B'), ('flags', 'B'), ('flash', 'b'), ('afterburner', 'b'),
    ('children', 'b'), ('energy', 'i'), ('fire_wait', 'i'),
    ('multi_scale', 'i'), ('bitmap', 'h'), ('blob_size', 'i'),
    ('flash_size', 'i'), ('impact_size', 'i'),
] + [(f'strength_{i}', 'i') for i in range(5)] + [
    (f'speed_{i}', 'i') for i in range(5)
] + [(n, 'i') for n in ('mass','drag','thrust','ratio','light','lifetime','radius')] + [
    ('picture', 'h'), ('hires_picture', 'h')]


def schema(fields):
    parts = []
    for name, kind in fields:
        parts.append((name, kind))
    return parts, sum(struct.calcsize('<'+kind) for _, kind in parts)


def decode(b, pos, fields):
    row = {}
    for name, kind in fields:
        if pos + struct.calcsize('<'+kind) > len(b):
            raise ValueError('Truncated weapon record')
        row[name] = struct.unpack_from('<'+kind, b, pos)[0]
        pos += struct.calcsize('<'+kind)
    return row


def check_file(path, minlen=1):
    b = path.read_bytes()
    if len(b) < minlen:
        raise ValueError(f'Invalid or too short file: {path}')
    return b


def read_d1_registered(path):
    b = check_file(path, 61400)
    # Original MAIN/BM.C uses fixed-length arrays, including 30 weapons.
    # The sizes below follow published D1 32-bit Watcom packed structures.
    pos = 4
    tex = struct.unpack_from('<I', b, pos)[0]
    if not 0 < tex <= 800:
        raise ValueError('D1 Registered texture count invalid')
    pos += 4 + 800*2 + 800*26 + 250*2
    for n, count, recsize in [
        ('vclips', 70, 82), ('effects', 60, 130), ('wall animations', 30, 66)]:
        pos += 4 + count*recsize
    robot_count = struct.unpack_from('<I', b, pos)[0]
    robot_pos = pos+4
    if not 0 < robot_count <= 30:
        raise ValueError('D1 Registered robot count invalid')
    pos += 4 + 30*486
    joints = struct.unpack_from('<I', b, pos)[0]
    if not 0 < joints <= 600:
        raise ValueError('D1 Registered robot joint count invalid')
    pos += 4 + 600*8
    count = struct.unpack_from('<I', b, pos)[0]
    if count != 30:
        raise ValueError(f'D1 Registered weapon count unexpected: {count}')
    pos += 4
    fields, size = schema(FIELDS_D1)
    if size != D1_WEAPON_LEN:
        raise AssertionError(('D1 schema size', size))
    weapons = [decode(b, pos+i*size, fields) for i in range(count)]
    if struct.unpack_from('<I', b, pos+count*size)[0] != 28:
        raise ValueError('D1 Registered: powerup count does not align')
    robots = defaultdict(list)
    for i in range(robot_count):
        # Original MAIN/ROBOT.H: weapon_type is a 16-bit value at +120,
        # boss_flag is at +298 relative to the 486-byte record start.
        ro = robot_pos + i*486
        weapon_type = struct.unpack_from('<h', b, ro+120)[0]
        boss = b[ro+298]  # validated against user-provided D1 report
        if 0 <= weapon_type < count:
            robots[weapon_type].append((i, bool(boss)))
    return weapons, robots, {'record_size':size,'weapon_pos':pos,'robots':robot_count,'joints':joints,'textures':tex}


def read_d2(path):
    b = check_file(path, 80000)
    if b[:4] != b'HAM!':
        raise ValueError('D2 HAM signature missing')
    v = struct.unpack_from('<I', b, 4)[0]
    if v not in (2,3):
        raise ValueError(f'Unsupported D2 HAM version {v}')
    pos = 12 if v == 2 else 8  # old v2 has an extra resource pointer

    def take_u32():
        nonlocal pos
        val = struct.unpack_from('<I', b, pos)[0]
        pos += 4
        return val
    def read_group(size, limit):
        nonlocal pos
        n = take_u32()
        if not 0 < n < limit:
            raise ValueError(f'Invalid HAM count {n} at {pos-4}')
        pos += n*size
        return n

    textures = read_group(2, 1600)
    pos += textures*20
    sound_count = take_u32()
    if sound_count > 300:
        raise ValueError('Invalid sounds count')
    pos += sound_count*2
    vclips = read_group(82, 200)
    effects = read_group(130, 200)
    walls = read_group(126, 100)
    robots_count = take_u32()
    if not 0 < robots_count < 100:
        raise ValueError('Invalid robot count')
    robot_pos = pos
    pos += robots_count*480
    joints = read_group(8, 2000)
    n = take_u32()
    expected = 53 if v==2 else 62
    if n != expected:
        raise ValueError(f'HAM v{v} unexpected weapon count {n}, wanted {expected}')
    fields = [(name, typ) for name,typ in FIELDS_D2 if v!=2 or name not in ('children','multi_scale','hires_picture')]
    fields, size = schema(fields)
    if size != D2_WEAPON_LEN[v]:
        raise AssertionError(('D2 schema size',v,size))
    weapon_pos = pos
    weapons = [decode(b, weapon_pos+i*size, fields) for i in range(n)]
    pos += n*size
    powerups = read_group(16, 100)
    if powerups != (43 if v==2 else 48):
        raise ValueError('D2 HAM powerup table alignment invalid')
    # Read both native weapon slots from every on-disk robot. A direct
    # 'weapon_type' reference is distinct from 'children' spawn links.
    r1 = defaultdict(list)
    r2 = defaultdict(list)
    for i in range(robots_count):
        o = robot_pos+i*480
        w1,w2 = struct.unpack_from('<bb', b, o+116)
        boss=b[o+280] != 0
        # Demo HAM v2 reserves many *empty* robot slots (model=-1,
        # zero shields, stored zero weapon IDs). They are NOT robots
        # firing Laser 1. Ignore these placeholder records.
        model = struct.unpack_from('<i', b, o)[0]
        shields = struct.unpack_from('<i', b, o+132)[0]
        if model < 0 or shields <= 0:
            continue
        if 0 <= w1 < n:
            r1[w1].append((i,boss))
        if 0 <= w2 < n:
            r2[w2].append((i,boss))
    return weapons, r1, r2, {'version':v,'record_size':size,'weapon_pos':weapon_pos,'textures':textures,'vclips':vclips,'effects':effects,'walls':walls,'robots':robots_count,'joints':joints,'powerups':powerups}



# The D1 shareware HOG stores BITMAPS.BIN rather than the full registered
# BM.C weapon_info block inside DESCENT.PIG. BITMAPS.BIN is a per-line
# rotate/XOR-encoded description, read by bm_init_use_tbl in original BMREAD.C.
# This implementation independently reads only the numeric weapon fields.
def read_d1_demo_hog(path):
    data = check_file(path, 50000)
    if data[:3] != b'DHF':
        raise ValueError('D1 demo HOG missing DHF signature')
    pos = 3
    bitmap_data = None
    while pos < len(data):
        if pos + 17 > len(data):
            raise ValueError('Truncated HOG file entry')
        name = data[pos:pos+13].split(b'\0')[0].decode('ascii', 'replace').lower()
        size = struct.unpack_from('<I', data, pos+13)[0]
        pos += 17
        if pos + size > len(data):
            raise ValueError('HOG entry exceeds file size')
        if name == 'bitmaps.bin':
            if bitmap_data is not None:
                raise ValueError('Duplicate BITMAPS.BIN in HOG')
            bitmap_data = data[pos:pos+size]
        pos += size
    if bitmap_data is None or len(bitmap_data) != 41634:
        raise ValueError('Unknown D1 demo BITMAPS.BIN layout')

    def rotate_left(value):
        return ((value << 1) & 255) | (value >> 7)

    decoded = bytearray()
    for line in bitmap_data.splitlines(keepends=True):
        payload = line[:-1] if line.endswith(b'\n') else line
        decoded.extend(rotate_left(rotate_left(x) ^ 0xd3) for x in payload)
        if line.endswith(b'\n'):
            decoded.append(10)
    text = decoded.decode('latin1')
    if not text.startswith('$ROBOT ') or text.count('\n') != 806:
        raise ValueError('Unexpected D1 shareware BITMAPS.BIN contents')

    def get_value(line, key, default=None):
        match = re.search(r'(?:^|\s)' + re.escape(key) + r'=([^\s]+)', line)
        return default if match is None else match.group(1)

    def get_five(line, key):
        tokens = line.split()
        indexes = [i for i,tok in enumerate(tokens) if tok.startswith(key+'=')]
        if len(indexes) != 1 or indexes[0]+4 >= len(tokens):
            raise ValueError('Missing five difficulty numbers in '+key)
        j = indexes[0]
        return [float(tokens[j].partition('=')[2])] + [float(x) for x in tokens[j+1:j+5]]

    weapon_lines = [line.strip() for line in text.splitlines()
                    if line.lstrip().startswith(('$WEAPON', '@$WEAPON'))]
    if len(weapon_lines) != 28:
        raise ValueError('Unexpected D1 shareware weapon ID count')
    weapons = []
    for i, line in enumerate(weapon_lines):
        excluded = line.startswith('@') or line.startswith('$WEAPON_UNUSED')
        if excluded:
            weapons.append(None)
            continue
        weapons.append({
            'speed': get_five(line, 'speed'),
            'strength': get_five(line, 'strength'),
            'homing': int(get_value(line, 'homing', '0')),
            'bounce': int(get_value(line, 'bounce', '0')),
            'lifetime': float(get_value(line, 'lifetime', '12')),
            'radius': float(get_value(line, 'damage_radius', '0')),
            'flash_sound': int(get_value(line, 'flash_sound', '-1')),
            'robot_hit_sound': int(get_value(line, 'robot_hit_sound', '-1')),
            'wall_hit_sound': int(get_value(line, 'wall_hit_sound', '-1')),
            'weapon_vclip': get_value(line, 'weapon_vclip', '-'),
        })
    if [i for i,w in enumerate(weapons) if w is None] != [7,13,14,18,26]:
        raise ValueError('Demo unavailable/registered-only weapon IDs shifted')

    robots = defaultdict(list)
    boss_strength = None
    robot_index = 0
    for line in text.splitlines():
        if not line.startswith(('$ROBOT ', '@$ROBOT ')):
            continue
        # Robot declaration indices depend on how SHAREWARE branches
        # handle gated robot entries. Do not assign IDs from these lines.
        if not line.startswith('@'):
            ident = get_value(line, 'name', 'unnamed').strip('"')
            weapon = get_value(line, 'weapon_type', None)
            boss = int(get_value(line, 'boss', '0'))
            if boss and ident == 'boss1':
                boss_strength = float(get_value(line, 'strength', '0'))
            if weapon is not None and 0 <= int(weapon) < len(weapons):
                robots[int(weapon)].append((ident, bool(boss)))
        robot_index += 1
    return weapons, robots, {
        'total_entries':len(weapon_lines), 'active_entries':sum(w is not None for w in weapons),
        'boss1_strength':boss_strength, 'decoded_lines':len(text.splitlines()),
        'bitmaps_size':len(bitmap_data),
        'bitmaps_sha256':hashlib.sha256(bitmap_data).hexdigest(),
    }


def shareware_name(idx, names):
    # The original 2.0 file's Shareware references were one-based, but
    # the current corrected description file is indexed by raw projectile ID.
    # Display the old historical number separately from the current name.
    ref = idx + 1
    return str(ref), names.get(idx, '(not in current reference)')


def md_rows_d1_demo(demo_a, demo_b, robots_a, robots_b, names):
    output=[]
    for i,(a,b) in enumerate(zip(demo_a,demo_b)):
        ref,name=shareware_name(i,names)
        if a is None or b is None:
            availability = ('reserved/unused' if i == 7 else 'registered-only; not configured in shareware')
            output.append(f'| {i} | {ref} | {esc(name)} | **{availability}** | - | - | - | - | - | - | - |')
            continue
        def arr_float(d,key):
            vals=[fmt_num(x) for x in d[key]]
            return vals[0]+' (all)' if len(set(vals))==1 else '/'.join(vals)
        if a['speed'] != b['speed'] or a['homing'] != b['homing'] or a['bounce'] != b['bounce'] or a['lifetime'] != b['lifetime'] or a['radius'] != b['radius']:
            raise ValueError('Demo weapon physics beyond strength differ; expand report before publishing')
        sa,sb=arr_float(a,'strength'),arr_float(b,'strength')
        change='**changed**' if sa!=sb else '-'
        robot_names=sorted(set(n for n,bb in robots_a.get(i,[])) | set(n for n,bb in robots_b.get(i,[])))
        robot_label=', '.join(robot_names) if robot_names else '-'
        output.append(f'| {i} | {ref} | {esc(name)} | {arr_float(a,"speed")} | {sa} | {sb} | {change} | {"yes" if a["homing"] else "no"} | {fmt_num(a["lifetime"])} | {fmt_num(a["radius"])} | {esc(robot_label)} |')
    return output


def parse_names(path):
    d = {}
    section = None
    for line in path.read_text(encoding='utf-8-sig',errors='replace').splitlines():
        line = line.strip()
        m = re.match(r'<(Descent(?: 2)? (?:shareware|registered|demo))>$',line,re.I)
        if m:
            section = m.group(1).lower()
            d[section]={}
            continue
        if line.startswith('</'):
            section=None
            continue
        m = re.match(r'^(\d+)\s+-\s+(.*)$',line)
        if section and m:
            d[section][int(m.group(1))]=m.group(2).strip()
    for name in ('descent shareware','descent registered','descent 2 demo','descent 2 registered'):
        if name not in d:
            raise ValueError(f'Missing names section {name}')
    return d


def f16(x):
    return x/65536.0


def fmt_num(x):
    if abs(x) < 1e-8:
        return '0'
    return f'{x:.4f}'.rstrip('0').rstrip('.')


def arr(rec, key):
    vals=[fmt_num(f16(rec[f'{key}_{j}'])) for j in range(5)]
    return vals[0]+' (all)' if len(set(vals))==1 else '/'.join(vals)


def used(rec):
    return any(rec.get(f'strength_{i}',0) or rec.get(f'speed_{i}',0) for i in range(5)) or rec.get('lifetime',0)!=0


def robot_str(seq):
    if not seq:
        return '-'
    return ', '.join(str(i)+(' (boss)' if boss else '') for i,boss in seq)


def esc(s):
    return str(s).replace('|','\\|').replace('\n',' ').strip()


def intro_file(path):
    b=path.read_bytes()
    return len(b), hashlib.sha256(b).hexdigest()


def d2_raw(idx):
    return str(idx) if idx < 4 else str(idx-26) if idx >=30 else '-'



def historical_raw(edition, reference_number):
    """Map Descent Master 2.0's printed number to a game raw laser byte."""
    if edition in ('descent shareware', 'descent 2 demo',
                   'descent 2 registered'):
        return reference_number - 1
    if edition == 'descent registered':
        return reference_number - 1 if reference_number <= 4 else reference_number
    raise ValueError('Unrecognized historical edition: ' + edition)


def current_raw(edition, reference_number):
    """Current DMLASERS(5) labels use actual RAW bytes in every edition."""
    if edition not in ('descent shareware', 'descent registered',
                       'descent 2 demo', 'descent 2 registered'):
        raise ValueError('Unrecognized corrected name section')
    return reference_number


def historical_name_notes(edition, maintained, original):
    """Derived short-label reference only; never ship historical DMLASERS.TXT."""
    titles = {
        'descent shareware': 'D1 Shareware demos 1.0/1.4',
        'descent registered': 'D1 Registered',
        'descent 2 demo': 'D2 Demo 1.0',
        'descent 2 registered': 'D2 Registered',
    }
    if edition not in titles:
        raise ValueError('Unrecognized historical name section')
    old_by_raw = {}
    for original_number, label in original.items():
        raw = historical_raw(edition, original_number)
        if raw in old_by_raw or raw < 0:
            raise ValueError('Duplicate or invalid historic raw laser reference')
        old_by_raw[raw] = (original_number, label)
    new_by_raw = {}
    for number, label in maintained.items():
        raw = current_raw(edition, number)
        if raw in new_by_raw or raw < 0:
            raise ValueError('Duplicate or invalid corrected raw laser reference')
        new_by_raw[raw] = label

    result = [
        '',
        '### Original Descent Master 2.0 names - ' + titles[edition],
        '',
        'Historical note: Descent Master displays every entry supplied in its '
        'DMLASERS.TXT, independently of the real game weapon availability. '
        'The original reference numbers shown below are not necessarily stored '
        'raw laser bytes. Names do not prove gameplay availability. ' 
        '**Bold text denotes a difference** '
        '(including spelling/capitalization) from the current corrected '
        'description. These comparisons do not change any weapon data.',
        '',
        '| Original reference no. | Raw laser | Projectile ID | Original Descent Master 2.0 name | Current description |',
        '|---:|---:|---:|---|---|',
    ]
    for raw in sorted(set(old_by_raw) | set(new_by_raw)):
        original_number, old_name = old_by_raw.get(raw, ('-', '(not listed)'))
        new_name = new_by_raw.get(raw, '(not listed)')
        out_of_range = edition == 'descent registered' and raw >= 30
        if out_of_range:
            new_name = 'OUT OF RANGE (D1 weapon table ends at ID 29)'
        projectile = (raw if edition.startswith('descent ') and
                      not edition.startswith('descent 2 ')
                      else (raw if raw <= 3 else raw + 26))
        different = old_name != new_name
        original_text = esc(old_name)
        new_text = esc(new_name)
        if different:
            original_text = '**' + original_text + '**'
            new_text = '**' + new_text + '**'
        result.append('| {} | {} | {} | {} | {} |'.format(
            original_number, raw, projectile, original_text, new_text))
    if edition == 'descent registered':
        result += [
            '',
            'D1 Registered raw **30** appears in the historical file as '
            '`Laser 1`, but is **outside** the 30 valid weapon IDs '
            '(0..29). Raw **7** is unsafe/unconfigured in the registered game '
            'data even though the old list labeled it `screw up`.',
        ]
    return result


def d1_demo_registered_differences(demo, registered):
    """Compare data at matching D1 projectile IDs, not historic text labels."""
    rows = [
        '',
        '## What changed between D1 Shareware Demo 1.4 and D1 Registered?',
        '',
        'These are **original game-data differences** by projectile ID, '
        'independent of the historical naming convention. A missing/gated '
        'shareware record is not evidence of a playable demo weapon. '
        'Demo 1.0 vs 1.4 is compared separately above.',
        '',
        '| Projectile ID | Demo 1.4 | Registered | Differences in weapon data |',
        '|---:|---|---|---|',
    ]
    count = 0
    for i, rec in enumerate(registered):
        demo_rec = demo[i] if i < len(demo) else None
        reg_active = used(rec)
        demo_active = demo_rec is not None
        changes = []
        if demo_active != reg_active:
            changes.append('configured / available')
        if i >= len(demo):
            changes.append('additional Registered projectile')
        if demo_active and reg_active:
            for field, title in (('speed', 'speed'), ('strength', 'damage')):
                old_values = [fmt_num(value) for value in demo_rec[field]]
                new_values = [fmt_num(f16(rec[f'{field}_{j}'])) for j in range(5)]
                if old_values != new_values:
                    changes.append(title)
            for field, key, title in (
                ('homing', 'homing', 'homing'),
                ('bounce', 'bounce', 'bounce'),
            ):
                if demo_rec[field] != rec[key]:
                    changes.append(title)
            for field, key, title in (
                ('lifetime', 'lifetime', 'lifetime'),
                ('radius', 'radius', 'explosion radius'),
            ):
                if fmt_num(demo_rec[field]) != fmt_num(f16(rec[key])):
                    changes.append(title)
        if changes:
            count += 1
            rows.append('| {} | {} | {} | {} |'.format(
                i, 'configured' if demo_active else 'unavailable / reserved',
                'configured' if reg_active else 'unconfigured',
                ', '.join(changes)))
    rows += [
        '',
        'Total D1 projectile records with a documented Demo 1.4 -> '
        'Registered difference: **{}** (IDs 0..29; including added/'
        'previously unavailable slots).'.format(count),
        '',
        'In the Demo 1.0 -> Demo 1.4 transition, projectile **19** '
        'already changed its damage, so the comparison above deliberately '
        'uses **Demo 1.4**, not the earlier build.',
    ]
    return rows


def md_rows_d1(records,robots,names):
    rows=[]
    for i,rec in enumerate(records):
        code, desc = D1_SYMBOLS.get(i,('-','-'))
        name = names.get(i, '- (no user label)')
        if i==28: desc='Boss Mega missile (robot weapon 23)'
        if i==27: desc='Yellow robot fireball variant'
        if i==7: desc='UNSAFE / unconfigured; has crashed in game'
        rows.append(f'| {i} | {esc(name)} | {esc(desc)} | {arr(rec,"speed")} | {arr(rec,"strength")} | {"yes" if rec["homing"] else "no"} | {fmt_num(f16(rec["lifetime"]))} | {fmt_num(f16(rec["radius"]))} | {rec["bounce"]} | {robot_str(robots.get(i,[]))} |')
    return rows


def d2_projectile_sections(count):
    """Partition the D2 HAM table by ordinary-Laser raw accessibility."""
    selectable = [i for i in range(count) if d2_raw(i) != '-']
    selectable.sort(key=lambda i: int(d2_raw(i)))
    other = [i for i in range(count) if d2_raw(i) == '-']
    if (set(selectable) & set(other)) or len(selectable) + len(other) != count:
        raise ValueError('D2 projectile sections overlap or omit records')
    return selectable, other


def md_rows_d2(records,r1,r2,names,section,registered=None):
    """Keep normal-Laser choices distinct from other HAM weapon slots."""
    if section not in ('selectable', 'other'):
        raise ValueError('Invalid D2 table section')
    selectable, other = d2_projectile_sections(len(records))
    indices = selectable if section == 'selectable' else other
    rows=[]
    for i in indices:
        rec=records[i]
        code,desc=D2_SYMBOLS.get(i,('-','-'))
        raw= int(d2_raw(i)) if d2_raw(i)!='-' else None
        if raw is not None:
            # A source-code name is not an entry in the user's chosen
            # DMLASERS list. Keep separate name and game-data evidence.
            name = names.get(raw, '(not listed in current DMLASERS)')
        else:
            name = desc if desc != '-' else '(unlabeled)'
        if not used(rec) and registered is None:
            name='UNCONFIGURED'+ (' ('+name+')' if name not in ('(unlabeled)','-') else '')
        child=rec.get('children',None)
        if child is None:
            child_text='n/a (HAM v2)'
        else:
            child_text='-' if child==-1 else str(child)
        row=f'| {d2_raw(i)} | {i} | {esc(name)} | {esc(desc) if code!="-" else "-"} | {arr(rec,"speed")} | {arr(rec,"strength")} | {"yes" if rec["homing"] else "no"} | {fmt_num(f16(rec["lifetime"]))} | {fmt_num(f16(rec["radius"]))} | {rec["bounce"]} | {child_text} | {robot_str(r1.get(i,[]))} | {robot_str(r2.get(i,[]))} |'
        if registered is not None:
            if i >= len(registered):
                raise ValueError('Demo projectile outside Registered comparison')
            if used(rec):
                status='configured in Demo'
            elif used(registered[i]):
                status='**not configured in Demo; configured in Registered**'
            else:
                status='**not configured in Demo or Registered**'
            row+=' '+status+' |'
        rows.append(row)
    return rows



def primary_weapon_availability(demo10, demo14, d1_registered,
                                d2_demo, d2_registered):
    """Verify selectable primary weapon slots separately from projectile IDs."""
    d1_slots = (
        ('Laser cannon (levels 1-4)', (0, 1, 2, 3)),
        ('Vulcan cannon', (11,)),
        ('Spreadfire cannon', (12,)),
        ('Plasma cannon', (13,)),
        ('Fusion cannon', (14,)),
    )
    d2_slots = (
        ('Laser cannon (levels 1-4)', (0, 1, 2, 3)),
        ('Vulcan cannon', (11,)),
        ('Spreadfire cannon', (12,)),
        ('Plasma cannon', (13,)),
        ('Fusion cannon', (14,)),
        ('Super Laser (levels 5-6)', (30, 31)),
        ('Gauss cannon', (32,)),
        ('Helix cannon', (33,)),
        ('Phoenix cannon', (34,)),
        ('Omega cannon', (35,)),
    )

    def demo_present(records, ids):
        return all(i < len(records) and records[i] is not None for i in ids)

    def present(records, ids):
        return all(i < len(records) and used(records[i]) for i in ids)

    d1_available = (True, True, True, False, False)
    d2_available = (True, True, True, True, False,
                    True, True, True, False, False)
    for records in (demo10, demo14):
        if tuple(demo_present(records, ids) for _, ids in d1_slots) != d1_available:
            raise ValueError('Unexpected D1 Shareware primary-weapon data')
    if not all(present(d1_registered, ids) for _, ids in d1_slots):
        raise ValueError('Unexpected D1 Registered primary-weapon data')
    if tuple(present(d2_demo, ids) for _, ids in d2_slots) != d2_available:
        raise ValueError('Unexpected D2 Demo primary-weapon data')
    if not all(present(d2_registered, ids) for _, ids in d2_slots):
        raise ValueError('Unexpected D2 Registered primary-weapon data')

    rows = [
        '',
        '## Primary weapon slots and availability',
        '',
        'The following tables describe **selectable primary-weapon slots**, '
        'not laser-level raw values or every projectile stored in PIG/HAM. '
        '**Configured** means a weapon-info record contains actual '
        'projectile parameters. It does NOT prove that the weapon is owned '
        'by an individual player or appears as a pickup in a particular level.',
        '',
        '### Descent I: Shareware 1.0/1.4 versus Registered',
        '',
        'The original [D1 weapon-index definitions]'
        '(https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H)'
        ' define five primary slots. In SHAREWARE, the '
        '[original weapon-selection code]'
        '(https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.C)'
        ' rejects slot indices **3 and 4** (NUM_SHAREWARE_WEAPONS = 3). '
        'The version-matched BITMAPS.BIN files for both demos mark '
        '**projectile 13 (Plasma)** and **14 (Fusion)** with '
        'registered-only weapon declarations. These are separate checks '
        'of weapon-slot availability and projectile configuration.',
        '',
        '| Slot | Primary weapon | Projectile ID(s) | D1 Shareware 1.0 / 1.4 | D1 Registered |',
        '|---:|---|---|---|---|',
    ]
    for index, (name, ids) in enumerate(d1_slots):
        available = demo_present(demo10, ids) and demo_present(demo14, ids)
        demo_status = ('configured / selectable' if available else
                       '**registered-only / disabled in Shareware**')
        rows.append('| {} | {} | {} | {} | configured |'.format(
            index, name, ', '.join(str(i) for i in ids), demo_status))
    rows += [
        '',
        'The Shareware game has **Laser, Vulcan and Spreadfire**, but '
        '**Plasma and Fusion** are explicitly excluded. A historical '
        'Descent Master text label must not override this game-data rule.',
        '',
        '### Descent II: Demo 1.0 versus Registered',
        '',
        'The published [D2 primary-weapon index mapping]'
        '(https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.C)'
        ' assigns ten slots, shown below. In the supplied original '
        'D2DEMO.HAM (format v2), the records for **Fusion (14)**, '
        '**Phoenix (34)** and **Omega (35)** contain zero speed, '
        'damage and lifetime. Other listed primary projectiles are '
        'configured, including **Plasma (13)**, **Gauss (32)**, '
        '**Helix (33)** and Super Laser levels 5/6 (30/31).',
        '',
        '| Slot | Primary weapon | Projectile ID(s) | D2 Demo 1.0 HAM | D2 Registered HAM |',
        '|---:|---|---|---|---|',
    ]
    for index, (name, ids) in enumerate(d2_slots):
        status = ('configured' if present(d2_demo, ids) else
                  '**not configured in Demo; configured in Registered**')
        rows.append('| {} | {} | {} | {} | configured |'.format(
            index, name, ', '.join(str(i) for i in ids), status))
    rows += [
        '',
        'The **Super Laser** row refers to the ordinary Laser upgrade '
        '(levels 5 and 6), not an additional checkbox in Descent Master 2.0a. '
        'The three unconfigured Demo primary weapons match the historical '
        'editors grayed-out **Fusion, Phoenix, Omega** controls.',
        '',
        '**Limit:** This verifies on-disk game-weapon configuration '
        'and the published D2 index mapping. The exact D2 Demo 1.0 '
        'executable firing/pickup logic has not been disassembled. '
        'Savegame ownership bits and any future editor disablement '
        'must be investigated and tested separately.',
        '',
    ]
    return rows


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--d1-registered',type=Path,required=True)
    ap.add_argument('--d1-demo10',type=Path,required=True)
    ap.add_argument('--d1-demo14',type=Path,required=True)
    ap.add_argument('--d1-demo10-hog',type=Path,required=True)
    ap.add_argument('--d1-demo14-hog',type=Path,required=True)
    ap.add_argument('--d2-registered',type=Path,required=True)
    ap.add_argument('--d2-demo',type=Path,required=True)
    ap.add_argument('--names',type=Path,required=True)
    ap.add_argument('--historical-names',type=Path,required=True)
    ap.add_argument('--output',type=Path,required=True)
    ap.add_argument('--d1-history-section',type=Path,
                    help='generated historical D1 supplement (extend_d1_weapons.py stdout)')
    a=ap.parse_args()
    # Do not silently discard the historical supplement on regeneration.
    if a.output.exists() and a.d1_history_section is None:
        if '<!-- BEGIN D1 HISTORICAL WEAPON COMPARISON -->' in a.output.read_text(encoding='ascii'):
            ap.error('existing reference has historical D1 data; supply --d1-history-section or a new output path')
    names=parse_names(a.names)
    historical=parse_names(a.historical_names)
    d1,r1,meta1=read_d1_registered(a.d1_registered)
    d2,r21,r22,meta2=read_d2(a.d2_registered)
    dm,rm1,rm2,metam=read_d2(a.d2_demo)
    if meta1['weapon_pos']!=0xe1e8 or meta2['weapon_pos']!=90258 or metam['weapon_pos']!=70908:
        raise ValueError('Weapon table offsets mismatch: stop; do not emit guessed data')
    demo10=check_file(a.d1_demo10,2000000)
    demo14=check_file(a.d1_demo14,2000000)
    d10, rob10, d10meta = read_d1_demo_hog(a.d1_demo10_hog)
    d14, rob14, d14meta = read_d1_demo_hog(a.d1_demo14_hog)
    changed_demo = [i for i,(x,y) in enumerate(zip(d10,d14)) if x != y]
    if changed_demo != [19]:
        raise ValueError(f'D1 Demo weapon changes unexpected: {changed_demo}')
    if d10meta['boss1_strength'] != 1200.0 or d14meta['boss1_strength'] != 2000.0:
        raise ValueError('D1 boss strength version comparison did not match')
    # Both PIGs begin with graphical resource names, not with the
    # registered PIG's full BM.C fixed-array metadata block.
    for blob in (demo10,demo14):
        if blob[:8]!=b'\x80\x04\x00\x00\x46\x00\x00\x00' or b'rbot010' not in blob[:40]:
            raise ValueError('Unexpected D1 demo PIG format; do not assume complete data')
    if demo10[:1152]!=demo14[:1152]:
        raise ValueError('D1 demos have different resource header; inspect before comparing')
    h1= [('D1 Shareware 1.0',a.d1_demo10),('D1 Shareware 1.4',a.d1_demo14),('D1 Registered v1.5',a.d1_registered),('D2 Demo 1.0',a.d2_demo),('D2 Registered v1.2 (Vertigo Enhanced)',a.d2_registered)]
    head=['# WEAPONS - Descent I & II projectile reference','','Independent, read-only comparison of **five game editions**, using version-matched user-supplied PIG, HOG and HAM files. Prepared for the Descent Master Revival editors.','This document contains **derived numeric parameters and short descriptions**, not the original PIG/HAM files, their graphics, audio or historical third-party text file.','','**Important:** A saved `laser_level` is an 8-bit game field; **it is not always the projectile ID**. In Descent I, the normal Laser fires projectile ID equal to the saved raw byte. In Descent II the raw values **0..3** use projectile IDs **0..3**, while raw values **4 and higher** use projectile ID **raw + 26** in the published D2 engine source (the exact early demo executable was not available for code-level confirmation). The displayed description does **not** change the stored byte or another weapon slot.','', '## Input files and reproducibility','', '| Edition / user-supplied version | File (size and SHA-256 refer to this file) | File bytes | SHA-256 | Weapon-data source |', '|---|---|---:|---|---|']
    head[-2:-2] = [REFERENCE_RESOURCE_SCOPE, '']
    for i,(label,path) in enumerate(h1):
        size,sha=intro_file(path)
        msg=['`D1DEMO10/DESCENT.HOG` / `BITMAPS.BIN`: 28 slots (23 configured)','`D1DEMO14/DESCENT.HOG` / `BITMAPS.BIN`: 28 slots (23 configured)','`DESCENT.PIG`: 30 x 115-byte weapon records','`D2DEMO.HAM`: 53 x 118-byte records (HAM v2)','`DESCENT2.HAM`: 62 x 125-byte records (HAM v3)'][i]
        input_name = ('D1DEMO10/DESCENT.PIG', 'D1DEMO14/DESCENT.PIG')[i] if i < 2 else path.name
        head.append(f'| {label} | `{input_name}` | {size:,} | `{sha}` | {msg} |')
    head += ['', 'The original Descent Master lists descriptions from DMLASERS.TXT even for projectile IDs that do not exist or have zero-value weapon data in a particular game edition. Availability is established from PIG/HAM or BITMAPS.BIN, never from the presence of a text entry.', '']
    head += ['', REFERENCE_BUILD_BANNERS, '']
    head += ['', 'Original demo executable strings identify D1 Shareware **1.0 (15 December 1994)** and **1.4 (11 April 1995)**. Each HOG contains encoded `BITMAPS.BIN`; D1 demo PIGs contain graphics/resources. D1 shareware weapon attributes below are from each version-matched HOG, **not inferred from Registered**.','', '## Reading the numbers','', '- `Speed` and `damage` show five difficulty levels, **Trainee / Rookie / Hotshot / Ace / Insane** (game data order). A single number followed by `(all)` means the same value across all five.', '- `Speed` is the game\'s internal speed parameter, **not meters per second**; `damage` is the weapon-info strength field, not necessarily final health lost. Both are decoded from signed 16.16 fixed-point.', '- `Homing` reports the stored homing flag; `Radius` is the explosion damage radius; `Bounce` is the stored bounce code. These do not alone capture every engine special case.', '- `Children` is a HAM v3 field naming a projectile ID spawned when the parent explodes; it does **not exist in the older HAM v2 record layout**. `-` means none.', '- Robot references list **internal robot IDs**, not robot display names. `(boss)` means that robot record has a nonzero boss flag.', '- Labels from the current maintainer test list are **provisional descriptions** unless independently identified in source or backed by observed game behavior. `UNCONFIGURED` denotes a zero/unused-looking record; do not test it by firing.', '- Avoid firing unverified raw values. D1 Registered raw **30+** is outside its 30-entry table and raw 7 has crashed in a game test. D1 Shareware has only 28 weapon declarations (IDs 0..27) with five unavailable/reserved slots (7,13,14,18,26); raw 28+ has no corresponding declaration. D2 Demo raw **27+** maps beyond its 53 available weapon records, while D2 Registered raw **36+** maps beyond its 62 data-defined records. Expendable saves and backups remain essential.', '', '## Descent I - registered (30 complete weapon records)','', 'Source: on-disk `weapon_info` table from `DESCENT.PIG`. In D1, the table index equals the normal-Laser raw value. The 30 valid indices are **0..29**; raw 30/31 descriptions in historic lists are out of bounds for this version.','', '| Raw = projectile ID | Projectile description | Source-derived interpretation | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Robot types |','|---:|---|---|---|---|---|---:|---:|---:|---|']
    d1_section = head.index('## Descent I - registered (30 complete weapon records)')
    head[d1_section:d1_section] = primary_weapon_availability(d10, d14, d1, dm, d2)
    head += md_rows_d1(d1,r1,names['descent registered'])
    head+=historical_name_notes('descent registered',names['descent registered'],historical['descent registered'])
    head+=['','### D1 registered - verified distinctions','', '- **5 vs 27:** different robot projectiles with different damage curves; 27 is considerably stronger at higher difficulty.', '- **18 vs 28:** regular Mega missile versus boss-fired Mega missile (robot ID 23). They use equal base speed but different strength values.', '- **12 / 20 / 23:** XSpreadfire, standard Spreadfire and Silent Spreadfire are separate projectile IDs. ID 23 has no wall-hit sound; its muzzle sound is *not* wholly disabled.', '- **19 vs 29:** player and robot Smart missile children. Their damage and lifetime differ.', '', '## Descent I - Shareware demos 1.0 and 1.4 (28 projectile slots)', '',
        '**Source:** each version-matched `DESCENT.HOG` contains a `BITMAPS.BIN` encoded using the rotate/XOR scheme in the original [BMREAD.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BMREAD.C#L450-L477). Both decode to **28 `$WEAPON` declarations**, of which **23** are active in shareware. ID 7 is reserved (`$WEAPON_UNUSED`); IDs 13, 14, 18, 26 are registered-only (`@$WEAPON`) and unavailable in shareware.',
        '', '**Two numberings:** `Projectile ID` is the zero-based position of the `$WEAPON` declaration. The original user-maintained DMLASERS Shareware list numbers special items one higher (for example reference 5 = projectile ID 4, reference 9 = ID 8); both are shown here without changing any stored bytes. The exact 1994/1995 demo EXE firing path is not independently disassembled.',
        '', '| Projectile ID | Historical list number | Current projectile description | Speed (5 levels) | Damage Demo 1.0 | Damage Demo 1.4 | Change | Homing | Lifetime | Radius | Explicit robot weapon refs |',
        '|---:|---:|---|---|---|---|---|---|---:|---:|---|']
    head+=md_rows_d1_demo(d10,d14,rob10,rob14,names['descent shareware'])
    head+=['','### D1 Demo 1.0 -> 1.4: version-specific differences','',
        '- The 806-line decoded `BITMAPS.BIN` descriptions differ in **exactly two lines**: the Smart Missile tracker weapon ID 19 and the boss1 robot. All other 27 `$WEAPON` declarations are text-identical.',
        '- **Projectile 19 / Smart missile tracker:** speed is 90 on all levels and homing is unchanged. Damage changed from **60 (all)** in Demo 1.0 to **22/24/26/28/30** in Demo 1.4.',
        '- **Boss `boss1`:** shields/strength rose from **1,200** (Demo 1.0) to **2,000** (Demo 1.4), a robot property rather than projectile damage.',
        '', '### D1 Demo input hashes and source limitations','',
        f'- Demo 1.0 HOG SHA-256: `{intro_file(a.d1_demo10_hog)[1]}`; encoded BITMAPS.BIN SHA-256: `{d10meta["bitmaps_sha256"]}`.',
        f'- Demo 1.4 HOG SHA-256: `{intro_file(a.d1_demo14_hog)[1]}`; encoded BITMAPS.BIN SHA-256: `{d14meta["bitmaps_sha256"]}`.',
        '- Parameters are read directly from the corresponding original, private BITMAPS.BIN numeric declarations. Missing optional parameters use BMREAD.C defaults. The robot column includes only explicit weapon_type= references in non-gated robot definitions; absent default-weapon references and numeric robot type IDs have not been independently verified in these early builds.',
        '- This is file-data evidence, not a full reverse engineering of the corresponding executable. Unsafe/registered-only IDs are deliberately not presented as playable weapons.',

    ]
    d2_columns=['| Raw laser | Projectile ID | Projectile description | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 |',
        '|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|']
    demo_columns=[d2_columns[0]+' Demo status |',
                  d2_columns[1]+'---|']
    head+=historical_name_notes('descent shareware',names['descent shareware'],historical['descent shareware'])
    head+=d1_demo_registered_differences(d14,d1)
    head+=['','## Descent II - laser-level to projectile-ID mapping','',
        'The normal Laser uses its **stored raw laser-level byte**. Raw 0..3 select ordinary Laser 1..4; raw 4+ selects the later projectile IDs. The equation applies only where a corresponding weapon record exists in the selected edition:',
        '', '$$',
        r'\text{Projectile-ID} = \begin{cases}',
        r'\text{Rohwert}, & 0 \le \text{Rohwert} \le 3, \\',
        r'\text{Rohwert} + 26, & \text{Rohwert} \ge 4.',
        r'\end{cases}', '$$',
        '', 'In plain text: **projectile ID = raw** for raw 0..3; **projectile ID = raw + 26** for raw 4 and above. D2 Registered has 62 stored weapon records (maximum valid raw 35); D2 Demo has 53 (maximum valid raw 26). The original D2 Demo 1.0 EXE was not independently disassembled to confirm its early firing path.','',
        '## Descent II - registered (62 stored weapon records)','',
        f'Source: `descent2.ham`, `HAM!` format **v{meta2["version"]}**, containing {len(d2)} weapon records.',
        '', '### D2 registered - normal-Laser raw selections (36 entries)', '',
        'These are the **actual D2 Laser-level choices**: raw 0..3 fire normal lasers (projectile IDs 0..3); raw 4..35 fire projectile IDs 30..61. Names below come from the current D2 registered list, not from Descent I. This is the main D2 dropdown reference.', '']
    head+=d2_columns
    head+=md_rows_d2(d2,r21,r22,names['descent 2 registered'],'selectable')
    head+=['', '### D2 registered - other stored projectile types (26 entries)', '',
        'Projectile IDs **4..29** are retained in the D2 HAM for other player and enemy weapons; they are **not** selected directly by the normal-Laser raw field. Shared IDs and visuals with Descent I do **not** mean D2 inherited identical parameters. These records are reference data only.', '']
    head+=d2_columns
    head+=md_rows_d2(d2,r21,r22,names['descent 2 registered'],'other')
    head+=historical_name_notes('descent 2 registered',names['descent 2 registered'],historical['descent 2 registered'])
    head+=['','## Descent II - demo 1.0 (53 stored weapon records)','',
        f'Source: `D2DEMO.HAM`, `HAM!` format **v{metam["version"]}**, with {len(dm)} weapon records. Unlike Registered v3, the **older 118-byte v2 record omits the children field, multiplayer damage scale, and high-resolution weapon icon**. Treat a missing children field as **unknown**, not proof that no projectile spawns children.',
        '', '### D2 demo - normal-Laser raw selections (27 entries)', '',
        'Raw 0..3 selects normal Laser 1..4; raw 4..26 corresponds to projectile IDs 30..52 according to the published D2 firing path (the exact early demo EXE is not independently confirmed).', '']
    head+=['**Demo status** is determined from the actual HAM weapon record, independently of whether Descent Master 2.0 listed a descriptive name. Zero-valued demo records are shown with their stored numeric zeros; a configured Registered record is not evidence that the projectile worked in the demo.', '']
    head+=demo_columns
    head+=md_rows_d2(dm,rm1,rm2,names['descent 2 demo'],'selectable',registered=d2)
    head+=['', '### D2 demo - other stored projectile types (26 entries)', '',
        'The remaining projectile IDs 4..29 are retained here as game engine records, **not** normal-Laser raw choices. Some are unconfigured in the demo.', '']
    head+=['**Demo status** is determined from the actual HAM weapon record, independently of whether Descent Master 2.0 listed a descriptive name. Zero-valued demo records are shown with their stored numeric zeros; a configured Registered record is not evidence that the projectile worked in the demo.', '']
    head+=demo_columns
    head+=md_rows_d2(dm,rm1,rm2,names['descent 2 demo'],'other',registered=d2)
    head+=historical_name_notes('descent 2 demo',names['descent 2 demo'],historical['descent 2 demo'])
    head+=['','## What changed between D2 demo and registered?','', 'The **53 demo weapon slots** and the **62 registered weapon slots** can be compared by projectile ID, but several demo records are unconfigured and **the respective game engines may differ**. The following is a data-table comparison only, not a claim about whether every item can be fired in normal gameplay.','', '| Projectile ID | Demo configured | Registered configured | Speed / damage different? |','|---:|---|---|---|']
    changed=0
    for idx in range(len(dm)):
        a1,b1=dm[idx],d2[idx]
        cfg1,cfg2=used(a1),used(b1)
        speed_changed=any(a1[f'speed_{j}']!=b1[f'speed_{j}'] for j in range(5))
        dmg_changed=any(a1[f'strength_{j}']!=b1[f'strength_{j}'] for j in range(5))
        homing_changed=a1['homing']!=b1['homing']
        if cfg1!=cfg2 or speed_changed or dmg_changed or homing_changed:
            changed+=1
            changes=[]
            if speed_changed: changes.append('speed')
            if dmg_changed: changes.append('damage')
            if homing_changed: changes.append('homing')
            if cfg1!=cfg2: changes.append('configured state')
            head.append(f'| {idx} | {"yes" if cfg1 else "no"} | {"yes" if cfg2 else "no"} | {", ".join(changes) or "-"} |')
    head+=['',f'Total changed/available-state-different weapon records among IDs 0..52: **{changed}**. Registered contains **nine additional stored IDs 53..61**.','', '## Historical Descent Master 2.0 naming ambiguities explained by game data','', '- **D2 raw 21 vs 22 vs 23:** actual projectile IDs **47 / 48 / 49**. ID 48 is **not homing** and has speed 50/80/100/120/150. IDs 47 and 49 are homing and receive an additional *quarter initial speed* adjustment in the published registered-game firing code. Thus appearance alone is misleading.', '- **D2 raw 14 -> 28:** in Registered, Earthshaker ID 40 has `children=54` (raw 28); the latter is its homing fragment, not a second regular Earthshaker rocket.', '- **D2 raw 32 -> 33:** robot Earthshaker ID 58 has `children=59` (raw 33); distinct missile and homing child.', '- **D2 raw 18 / 19:** different Phoenix variants (IDs 44/45), with different speeds/damage values.', '', '## Provenance and limitations','', '- Public reference engine code: [Descent I BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C), [Descent I WEAPON.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H), [Descent I LASER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/LASER.C), [Descent II BM.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/BM.C), [Descent II WEAPON.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.H), [Descent II LASER.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/LASER.C).', '- The data describes the **specific files identified by SHA-256 above**. A modded HAM, different patch release or extra mission may change these numbers.', '- D1 Demo 1.0 and 1.4 weapon definitions were recovered from the matching HOGs (BITMAPS.BIN) rather than inferred from their PIGs; the early EXEs were not disassembled to validate all firing-path mappings.', '- In-editor raw-value/weapon labels and this reference are **read-only descriptions**; this file does not change gameplay and is not required by the application at runtime.', '- No original game data files, recovered historical VB3 source, graphics or sounds are redistributed with this document.', '']
    output='\n'.join(head)
    if a.d1_history_section is not None:
        from extend_d1_weapons import merge_reference
        output = merge_reference(output, a.d1_history_section.read_text(encoding='ascii'))
    if not output.isascii():
        raise AssertionError('Output must remain 7-bit ASCII for original Windows Notepad')
    a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(output, encoding='ascii',newline='\n')
    print(f'Wrote {a.output} ({len(output)} bytes), counts: D1 reg 30, D1 demos 28 slots/23 active, D2 62, D2 demo 53, changed D2 {changed}')
    print('D1 meta',meta1,'D2 meta',meta2,'D2 demo meta',metam)

if __name__=='__main__':
    main()
