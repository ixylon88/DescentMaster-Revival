#!/usr/bin/env python3
"""Verify stage-2 explosion sound/clip choices with raw little-endian oracles."""
import argparse
from collections import Counter
import ctypes as C
import os
from pathlib import Path
import struct
import tempfile

from inspect_d1_normal_profile import code_object, disassemble
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import pig_fixture


class ExplosionMetadata(C.Structure):
    _fields_ = [('robot_exp2_vclip', C.c_ubyte * 30),
                ('player_exp_vclip', C.c_ubyte),
                ('robot_exp2_sound_ok', C.c_ubyte * 30)]


def bind(new):
    f = new.dms_d1_pig_metadata_with_explosion
    f.argtypes = [C.c_char_p, C.POINTER(PigMetadata), C.POINTER(ExplosionMetadata)]
    f.restype = C.c_int
    f = new.dms_d1_resource_explosion_spawn_sound
    f.argtypes = [C.POINTER(ExplosionMetadata), C.POINTER(C.c_ubyte), C.c_int]
    f.restype = C.c_int
    f = new.dms_d1_resource_explosion_spawn_vclip
    f.argtypes = [C.POINTER(PigMetadata), C.POINTER(ExplosionMetadata),
                  C.POINTER(C.c_ubyte), C.c_int]
    f.restype = C.c_int


def oracle(data):
    directory, = struct.unpack_from('<I', data)
    normal, alternate = sound_map_offsets(data)
    clips, sounds = [], []
    for i in range(30):
        v, s = struct.unpack_from('<hh', data, 38444+486*i+116)
        clips.append(2 if v < 0 else v if v < 70 else 255)
        ok = s < 0
        if 0 <= s < 250:
            a = data[alternate+s]
            ok = data[normal+s] < 250 and (a == 255 or
                                          a < 250 and data[normal+a] < 250)
        sounds.append(int(ok))
    p, = struct.unpack_from('<i', data, directory-6640+1684)
    ship = 2 if p < 0 else p if p < 70 else 255
    return clips, ship, sounds


def clip_safe(data, selected):
    if not 0 <= selected < 70:
        return False
    play, frames = struct.unpack_from('<ii', data, 22912+82*selected)
    if not 1 <= frames <= 30:
        return False
    if play <= 0:
        return play - 65536//5 >= -2**31
    product = (frames-1)*play
    return product <= 2**31-1 and (product*65536)//play <= 2**31-1


def read(old, new, path, data):
    path.write_bytes(data)
    a, b, e = PigMetadata(), PigMetadata(), ExplosionMetadata()
    C.memset(C.byref(e), 255, C.sizeof(e))
    previous = bool(old.dms_d1_pig_metadata(os.fsencode(path), C.byref(a)))
    actual = bool(new.dms_d1_pig_metadata_with_explosion(
        os.fsencode(path), C.byref(b), C.byref(e)))
    assert previous == actual and bytes(a) == bytes(b)
    assert path.read_bytes() == data
    if not actual:
        assert bytes(e) == bytes(C.sizeof(e))
        return None
    c, player, s = oracle(data)
    assert list(e.robot_exp2_vclip) == c and e.player_exp_vclip == player
    assert list(e.robot_exp2_sound_ok) == s
    return b, e, c, player, s


def target(new, data, state, typ, rid, flags, spawn, stats):
    m, e, clips, player, sounds = state
    p = (C.c_ubyte * 264)()
    p[4], p[5], p[13] = typ, rid, flags
    before = bytes(p)
    active = bool(spawn and typ != 255 and not flags & 2)
    sound = not active or rid < 30 and sounds[rid]
    selected = clips[rid] if typ == 2 and rid < 30 else player if typ == 4 else 2
    vclip = not active or ((typ != 2 or rid < 30) and clip_safe(data, selected))
    got_sound = bool(new.dms_d1_resource_explosion_spawn_sound(C.byref(e), p, spawn))
    got_clip = bool(new.dms_d1_resource_explosion_spawn_vclip(C.byref(m), C.byref(e), p, spawn))
    assert (got_sound, got_clip) == (bool(sound), bool(vclip)), (typ,rid,flags,spawn)
    stats['targets'] += 1
    stats['sound rejected'] += not got_sound
    stats['clip rejected'] += not got_clip
    assert bytes(p) == before


def matrix(old, new, original, exhaustive):
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        initial = read(old,new,path,original)
        assert initial is not None
        if not exhaustive:
            declared, = struct.unpack_from('<I',original,38440)
            _,_,clips,player,sounds = initial
            print('Unmutated reference counts:', {
                'physical sound slots': len(sounds),
                'safe physical sound slots': sum(sounds),
                'declared robot slots': declared,
                'safe declared robot clips': sum(clip_safe(original,c) for c in clips[:declared]),
                'safe ship/default choices': sum(clip_safe(original,c) for c in (player,2)),
            }, flush=True)
        for typ in (*range(15), 255):
            for rid in range(256):
                for flags in (0,2,16):
                    for spawn in (0,1,128):
                        target(new,original,initial,typ,rid,flags,spawn,stats)

        def trial(offset, fmt, value, rid, expected=True):
            data = bytearray(original)
            struct.pack_into(fmt,data,offset,value)
            state = read(old,new,path,data)
            stats['PIG mutations'] += 1
            assert bool(state) == expected, (offset,fmt,value)
            if state is None:
                stats['PIG rejected'] += 1
                return
            for typ in (2,4,11):
                for flags in (0,2):
                    for spawn in (0,1):
                        target(new,data,state,typ,rid,flags,spawn,stats)

        ids = range(30) if exhaustive else (0,23,24,29)
        for rid in ids:
            base = 38444+486*rid+116
            for value in (-32768,-2,-1,0,2,69,70,255,256,32767):
                trial(base,'<h',value,rid)
            for value in (-32768,-2,-1,0,1,249,250,255,256,32767):
                trial(base+2,'<h',value,rid)
        ship = struct.unpack_from('<I', original)[0]-6640+1684
        for value in (-2**31,-2,-1,0,2,69,70,255,256,2**31-1):
            trial(ship,'<i',value,0)
        # Two copies: invalid early alternate bytes are ignored; the same
        # late alternate values fail the already established global check.
        for first_copy in (True,False):
            n,a = sound_map_offsets(original,first_copy)
            for rid in ids:
                logical, = struct.unpack_from('<h',original,38444+486*rid+118)
                if 0 <= logical < 250:
                    for value in (0,249,250,254,255):
                        # Existing global Eclip consumers may reject a changed
                        # late normal slot in real data: run these on synthetic
                        # metadata where no Eclip sound is reachable.
                        if exhaustive:
                            trial(n+logical,'<B',value,rid)
                            trial(a+logical,'<B',value,rid,first_copy or value not in (250,254))
        for clip in (0,2,69):
            if exhaustive:
                for value in (0,1,0x3fffffff,0x40000000,-2**31,
                              -2**31+65536//5-1,-2**31+65536//5,-1):
                    trial(22912+82*clip,'<i',value,0)
        assert read(old,new,path,original) is not None
    print(dict(sorted(stats.items())), flush=True)


def synthetic():
    data = pig_fixture((1,3))
    for clip in (0,2,69):
        struct.pack_into('<iii', data,22912+82*clip,1,3,1)
    directory, = struct.unpack_from('<I',data)
    struct.pack_into('<i',data,directory-6640+1684,69)
    n,a = sound_map_offsets(data)
    data[a:a+250] = bytes([255])*250
    for i in range(30):
        struct.pack_into('<hh',data,38444+486*i+116, (0,2,69)[i%3], i)
        data[n+i] = i
    return data


def verify_exe(path, objdump):
    data = path.read_bytes()
    code = code_object(data)[3]
    # Code-object-relative anchors for this manually selected DOS build;
    # no embedded reference fingerprints or executable contents.
    groups = [
        (0x17cf0,0x17d5a,{
            0x17cf1:'[eax+0x4]',0x17cf4:'cmp bl,0x2',
            0x17d1a:'cmp edx,0x1',0x17d1f:'[eax+0x5]',
            0x17d27:'0x1e6',0x17d2d:'0x12977a',
            0x17d33:'sar eax,0x10',0x17d39:'jle 0x17d53',
            0x17d3d:'cmp bl,0x4',0x17d42:'0x4f2c',
            0x17d47:'[eax+0x4]',0x17d4d:'jle 0x17d53',
            0x17d53:'mov eax,0x2'}),
        (0x17fb3,0x17fed,{0x17fb3:'mov edx,0x1',0x17fba:'call 0x17cf0',
                         0x17fe8:'call 0x16b40'}),
        (0x1807d,0x180ac,{0x1807f:'[ebp+0x5]',0x18082:'0x1e6',
                         0x18088:'0x12977c',0x1808e:'sar eax,0x10',
                         0x18091:'0xffffffff',0x18094:'jle 0x180ac',
                         0x180a7:'call 0x22eb4'}),
        (0x16b8d,0x16bca,{0x16ba3:'0x13413c',0x16bc7:'[edx+0x5a],eax'}),
        (0x11d0b,0x11d21,{0x11d0b:'0xd03a0',0x11d10:'0x84',
                         0x11d15:'0x1',0x11d1c:'call 0x69588'}),
    ]
    with tempfile.TemporaryDirectory() as folder:
        binary = Path(folder)/'code.bin'
        binary.write_bytes(code)
        for lo,hi,expected in groups:
            rows = {}
            for line in disassemble(binary,objdump,lo,hi).splitlines():
                fields = line.split('\t')
                if len(fields) >= 3 and fields[0].strip().endswith(':'):
                    rows[int(fields[0].strip()[:-1],16)] = ' '.join(fields[2].split())
            for at,part in expected.items():
                assert part in rows.get(at,''), (hex(at),part,rows.get(at))
    assert path.read_bytes() == data
    print(f'{sum(len(g[2]) for g in groups)} static anchors verified; executable unchanged')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--pig',type=Path)
    p.add_argument('--exe',type=Path)
    p.add_argument('--objdump',default='objdump')
    args = p.parse_args()
    old,new = map(load_resource_library,(args.baseline,args.reader))
    bind(new)
    print('Synthetic:')
    matrix(old,new,synthetic(),True)
    if args.pig:
        print('Caller-supplied reference:')
        original = args.pig.read_bytes()
        matrix(old,new,original,False)
        assert args.pig.read_bytes() == original
        print('Reference input unchanged')
    if args.exe:
        verify_exe(args.exe,args.objdump)


if __name__ == '__main__':
    main()
