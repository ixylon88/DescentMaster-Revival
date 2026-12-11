#!/usr/bin/env python3
"""Build a factual Descent weapon reference from user-owned PIG/HAM files.

Read-only; never publishes the input files. Does not claim D1 demo PIGs
contain full weapon tables. No external libraries or network needed.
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


def md_rows_d2(records,r1,r2,names):
    rows=[]
    for i,rec in enumerate(records):
        code,desc=D2_SYMBOLS.get(i,('-','-'))
        raw= int(d2_raw(i)) if d2_raw(i)!='-' else None
        listed = names.get(raw) if raw is not None else None
        name=listed or desc if desc!='-' else listed or '(unlabeled)'
        if not used(rec):
            name='UNCONFIGURED'+ (' ('+name+')' if name not in ('(unlabeled)','-') else '')
        child=rec.get('children',None)
        if child is None:
            child_text='n/a (HAM v2)'
        else:
            child_text='-' if child==-1 else str(child)
        rows.append(f'| {d2_raw(i)} | {i} | {esc(name)} | {esc(desc) if code!="-" else "-"} | {arr(rec,"speed")} | {arr(rec,"strength")} | {"yes" if rec["homing"] else "no"} | {fmt_num(f16(rec["lifetime"]))} | {fmt_num(f16(rec["radius"]))} | {rec["bounce"]} | {child_text} | {robot_str(r1.get(i,[]))} | {robot_str(r2.get(i,[]))} |')
    return rows


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--d1-registered',type=Path,required=True)
    ap.add_argument('--d1-demo10',type=Path,required=True)
    ap.add_argument('--d1-demo14',type=Path,required=True)
    ap.add_argument('--d2-registered',type=Path,required=True)
    ap.add_argument('--d2-demo',type=Path,required=True)
    ap.add_argument('--names',type=Path,required=True)
    ap.add_argument('--output',type=Path,required=True)
    a=ap.parse_args()
    names=parse_names(a.names)
    d1,r1,meta1=read_d1_registered(a.d1_registered)
    d2,r21,r22,meta2=read_d2(a.d2_registered)
    dm,rm1,rm2,metam=read_d2(a.d2_demo)
    if meta1['weapon_pos']!=0xe1e8 or meta2['weapon_pos']!=90258 or metam['weapon_pos']!=70908:
        raise ValueError('Weapon table offsets mismatch: stop; do not emit guessed data')
    demo10=check_file(a.d1_demo10,2000000)
    demo14=check_file(a.d1_demo14,2000000)
    # Both PIGs begin with graphical resource names, not with the
    # registered PIG's full BM.C fixed-array metadata block.
    for blob in (demo10,demo14):
        if blob[:8]!=b'\x80\x04\x00\x00\x46\x00\x00\x00' or b'rbot010' not in blob[:40]:
            raise ValueError('Unexpected D1 demo PIG format; do not assume complete data')
    if demo10[:1152]!=demo14[:1152]:
        raise ValueError('D1 demos have different resource header; inspect before comparing')
    h1= [('D1 Shareware 1.0',a.d1_demo10),('D1 Shareware 1.4',a.d1_demo14),('D1 Registered',a.d1_registered),('D2 Demo 1.0',a.d2_demo),('D2 Registered',a.d2_registered)]
    head=['# WEAPONS - Descent I & II projectile reference','','Independent, read-only comparison of **five user-supplied game data files**, prepared for the Descent Master Revival editors.','This document contains **derived numeric parameters and short descriptions**, not the original PIG/HAM files, their graphics, audio or historical third-party text file.','','**Important:** A saved `laser_level` is an 8-bit game field; **it is not always the projectile ID**. In Descent I, the normal Laser fires projectile ID equal to the saved raw byte. In Descent II the raw values **0..3** use projectile IDs **0..3**, while raw values **4 and higher** use projectile ID **raw + 26** in the published D2 engine source (the exact early demo executable was not available for code-level confirmation). The displayed description does **not** change the stored byte or another weapon slot.','', '## Input files and reproducibility','', '| Edition / user-supplied version | File bytes | SHA-256 | Weapon table |', '|---|---:|---|---|']
    for i,(label,path) in enumerate(h1):
        size,sha=intro_file(path)
        msg=['No weapon table verified; graphics/resource PIG','No weapon table verified; graphics/resource PIG','30 x 115-byte weapon records','53 x 118-byte records (HAM v2)','62 x 125-byte records (HAM v3)'][i]
        head.append(f'| {label} | {size:,} | `{sha}` | {msg} |')
    head += ['', 'Game versions 1.0/1.4 refer to the versions stated for the provided demo files, **not independently established from their PIG filenames**. Both D1 demo files share their first 1,152 bytes, but differ in total size; **identical weapon statistics cannot be inferred from that**.','', '## Reading the numbers','', '- `Speed` and `damage` show five difficulty levels, **Trainee / Rookie / Hotshot / Ace / Insane** (game data order). A single number followed by `(all)` means the same value across all five.', '- `Speed` is the game\'s internal speed parameter, **not meters per second**; `damage` is the weapon-info strength field, not necessarily final health lost. Both are decoded from signed 16.16 fixed-point.', '- `Homing` reports the stored homing flag; `Radius` is the explosion damage radius; `Bounce` is the stored bounce code. These do not alone capture every engine special case.', '- `Children` is a HAM v3 field naming a projectile ID spawned when the parent explodes; it does **not exist in the older HAM v2 record layout**. `-` means none.', '- Robot references list **internal robot IDs**, not robot display names. `(boss)` means that robot record has a nonzero boss flag.', '- Labels from the current maintainer test list are **provisional descriptions** unless independently identified in source or backed by observed game behavior. `UNCONFIGURED` denotes a zero/unused-looking record; do not test it by firing.', '- Avoid firing unverified raw values. D1 Registered raw **30+** is outside its 30-entry table and raw 7 has crashed in a game test. D2 Demo raw **27+** maps beyond its 53 available weapon records, while D2 Registered raw **36+** maps beyond its 62 data-defined records. Expendable saves and backups remain essential.', '', '## Descent I - registered (30 complete weapon records)','', 'Source: on-disk `weapon_info` table from `DESCENT.PIG`. In D1, the table index equals the normal-Laser raw value. The 30 valid indices are **0..29**; raw 30/31 descriptions in historic lists are out of bounds for this version.','', '| Raw = projectile ID | Maintainer name | Source-derived interpretation | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Robot types |','|---:|---|---|---|---|---|---:|---:|---:|---|']
    head += md_rows_d1(d1,r1,names['descent registered'])
    head+=['','### D1 registered - verified distinctions','', '- **5 vs 27:** different robot projectiles with different damage curves; 27 is considerably stronger at higher difficulty.', '- **18 vs 28:** regular Mega missile versus boss-fired Mega missile (robot ID 23). They use equal base speed but different strength values.', '- **12 / 20 / 23:** XSpreadfire, standard Spreadfire and Silent Spreadfire are separate projectile IDs. ID 23 has no wall-hit sound; its muzzle sound is *not* wholly disabled.', '- **19 vs 29:** player and robot Smart missile children. Their damage and lifetime differ.', '', '## Descent I - Shareware demo 1.0 and 1.4 (reference names only)', '', '**Limit:** These two supplied demo PIG files have an older bitmap/resource layout, unlike Registered. The standard 30-record `weapon_info` table is not present in the expected format. Therefore **the speed, damage, homing, lifetime, robot assignment and even complete weapon-ID correspondence for these exact demo builds remain unverified from the provided PIG files**. Do not copy Registered numbers into these version tables as fact.', '', 'The list below preserves the maintainer\'s provisional shareware reference-number labels for **both** demos. It is **not** evidence that each described projectile actually exists or behaves identically in both versions. A version-matched game executable or other original gameplay data would be needed to establish their full weapon properties.','', '| Provisional raw/list number | Shareware description (user-maintained) | Demo 1.0 stats | Demo 1.4 stats |','|---:|---|---|---|']
    for idx,name in sorted(names['descent shareware'].items()):
        head.append(f'| {idx} | {esc(name)} | not in supplied PIG | not in supplied PIG |')
    head+=['','### Demo PIG identity check','',f'- Demo 1.0 and 1.4 PIG resource prefixes (bytes 0..1,151) are identical; overall SHA-256 hashes differ. This confirms **different files**, not whether the weapon logic has changed.','', '## Descent II - registered (62 stored weapon records)','',f'Source: `descent2.ham`, `HAM!` format **v{meta2["version"]}**, containing {len(d2)} weapon records. A dash in the Raw column means the engine\'s *normal Laser* raw-level mapping does **not** directly select that low-numbered projectile ID (e.g. missiles and special shots can still be fired by other weapon slots).','', '| Raw laser | Projectile ID | Maintainer or reference name | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 |','|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|']
    head+=md_rows_d2(d2,r21,r22,names['descent 2 registered'])
    head+=['','## Descent II - demo 1.0 (53 stored weapon records)','',f'Source: `D2DEMO.HAM`, `HAM!` format **v{metam["version"]}**, with {len(dm)} weapon records. Unlike Registered v3, the **older 118-byte v2 record omits the children field, multiplayer damage scale, and high-resolution weapon icon**. Treat a missing children field as **unknown**, not proof that no projectile spawns children.','', '| Raw laser | Projectile ID | Maintainer or reference name | Named source meaning | Speed (5 levels) | Damage (5 levels) | Homing | Lifetime | Radius | Bounce | Children | Robots: weapon 1 | Robots: weapon 2 |','|---:|---:|---|---|---|---|---|---:|---:|---:|---:|---|---|']
    head+=md_rows_d2(dm,rm1,rm2,names['descent 2 demo'])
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
    head+=['',f'Total changed/available-state-different weapon records among IDs 0..52: **{changed}**. Registered contains **nine additional stored IDs 53..61**.','', '## Examples where apparently duplicate names are different weapons','', '- **D2 raw 21 vs 22 vs 23:** actual projectile IDs **47 / 48 / 49**. ID 48 is **not homing** and has speed 50/80/100/120/150. IDs 47 and 49 are homing and receive an additional *quarter initial speed* adjustment in the published registered-game firing code. Thus appearance alone is misleading.', '- **D2 raw 14 -> 28:** in Registered, Earthshaker ID 40 has `children=54` (raw 28); the latter is its homing fragment, not a second regular Earthshaker rocket.', '- **D2 raw 32 -> 33:** robot Earthshaker ID 58 has `children=59` (raw 33); distinct missile and homing child.', '- **D2 raw 18 / 19:** different Phoenix variants (IDs 44/45), with different speeds/damage values.', '', '## Provenance and limitations','', '- Public reference engine code: [Descent I BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C), [Descent I WEAPON.H](https://github.com/videogamepreservation/descent/blob/master/MAIN/WEAPON.H), [Descent I LASER.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/LASER.C), [Descent II BM.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/BM.C), [Descent II WEAPON.H](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/WEAPON.H), [Descent II LASER.C](https://github.com/OpenSourcedGames/Descent-2/blob/master/SOURCE/MAIN/LASER.C).', '- The data describes the **specific files identified by SHA-256 above**. A modded HAM, different patch release or extra mission may change these numbers.', '- Both D1 demos need further version-matched gameplay data before their weapon-statistics tables can be completed; that limitation is intentional.', '- In-editor raw-value/weapon labels and this reference are **read-only descriptions**; this file does not change gameplay and is not required by the application at runtime.', '- No original game data files, recovered historical VB3 source, graphics or sounds are redistributed with this document.', '']
    output='\n'.join(head)
    if not output.isascii():
        raise AssertionError('Output must remain 7-bit ASCII for original Windows Notepad')
    a.output.parent.mkdir(parents=True,exist_ok=True)
    a.output.write_text(output, encoding='ascii',newline='\n')
    print(f'Wrote {a.output} ({len(output)} bytes), counts: D1 30, D2 62, D2 demo 53, changed D2 {changed}, D1 demo labels {len(names["descent shareware"])}')
    print('D1 meta',meta1,'D2 meta',meta2,'D2 demo meta',metam)

if __name__=='__main__':
    main()
