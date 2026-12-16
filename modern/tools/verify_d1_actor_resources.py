#!/usr/bin/env python3
"""Independent sprite/pickup and direct robot resource comparisons, read-only."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_explosion_bitmaps import BitmapMetadata, oracle as bitmap_oracle
from verify_d1_explosion_contents import Contents, raw as contents_oracle
from verify_d1_explosion_payload import clip_safe
from verify_d1_life_death import Death
from verify_d1_player_projectiles import Projectiles, oracle as projectile_oracle
from verify_d1_powerup_bitmaps import PowerupBitmapMetadata, oracle as blob_oracle
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import bitmap_fixture
from verify_d1_slot_identity import static

ROBOT, POWER, WEAPON, CLIP = 38444, 61286, 57832, 22912
U8 = C.c_ubyte


class Actors(C.Structure):
    _fields_ = [('rod', U8*70), ('pickup', U8*29), ('robot', (U8*7)*30)]


def bind(old, new):
    def fn(lib, name, args, result=C.c_int):
        f = getattr(lib, name)
        f.argtypes, f.restype = args, result
        return f
    p, v, c, b, d, w, a = map(C.POINTER, (
        PigMetadata, BitmapMetadata, Contents, PowerupBitmapMetadata, Death, Projectiles, Actors))
    fn(old, 'dms_d1_pig_metadata_with_life_death', [C.c_char_p,p,C.c_void_p,v,c,b,C.c_void_p,d])
    fn(old, 'dms_d1_pig_metadata_with_projectiles', [C.c_char_p,p,v,d,C.c_void_p,w])
    fn(new, 'dms_d1_pig_metadata_with_actors', [C.c_char_p,p,v,c,b,d,w,a])
    fn(new, 'dms_d1_resource_saved_sprite', [p,b,a,C.POINTER(U8)])
    fn(new, 'dms_d1_resource_saved_sprite_paging', [v,C.POINTER(U8)])
    fn(new, 'dms_d1_resource_saved_pickup_sound', [p,a,C.POINTER(U8)])
    fn(new, 'dms_d1_resource_robot_direct', [p,v,d,w,a,C.c_uint], C.c_char_p)
    fn(new, 'dms_d1_resource_robot_drop', [p,v,c,d,w,a,C.POINTER(U8),C.c_int], C.c_char_p)


def at(data, fmt, off):
    return struct.unpack_from('<'+fmt, data, off)[0]


def oracle(data):
    count = at(data,'I',ROBOT-4)
    n = at(data,'I',WEAPON-4)
    models = at(data,'I',61750)
    directory = at(data,'I',0)
    bitmaps = at(data,'I',directory)
    norm, alt = sound_map_offsets(data)
    _, pages, draw = bitmap_oracle(data)
    _, blob, _ = blob_oracle(data)
    rows, _, _, _ = projectile_oracle(data)
    _, powerups, _, templates, _, radius, _ = contents_oracle(data)

    def sound(i):
        return i < 0 or i < 250 and data[norm+i] < 250 and (
            data[alt+i] == 255 or data[alt+i] < 250 and data[norm+data[alt+i]] < 250)

    def square(i):
        if i == 0:
            return True
        if i > bitmaps:
            return False
        h=directory+8+17*(i-1)
        return data[h+9]+256*(data[h+8]>>7)==64 and data[h+10]==64

    rod = []
    for i in range(70):
        off=CLIP+82*i
        frames=at(data,'i',off+4)
        ids=struct.unpack_from('<30H',data,off+18)[:max(0,frames)]
        rod.append(frames>0 and all(square(j) and square(at(data,'H',directory-3600+2*j) if j else 0)
                                    for j in ids))
    pickup = [sound(at(data,'i',POWER+16*i+4)) for i in range(29)]
    robots = []
    for i in range(count):
        off=ROBOT+486*i
        mod=at(data,'i',off)
        first,hit,second,death,weapon=struct.unpack_from('<5h',data,off+112)
        robots.append((mod,first,second,hit,death,weapon))

    def encoded(i):
        return 254 if i<0 else i if i<70 else 255

    raw_rows=[bytes((mod,encoded(first),encoded(second),sound(hit),sound(death)))+
              struct.pack('<h',weapon) for mod,first,second,hit,death,weapon in robots]

    def clip(raw):
        i=2 if raw<0 else raw
        return clip_safe(data,i) and (raw<0 or pages[i]) and (
            at(data,'i',CLIP+82*i)<=0 or draw[i])

    def robot(i):
        if i>=count or i<0:
            return 'robot id'
        mod,first,second,hit,death,weapon=robots[i]
        if not 0<=mod<models:
            return 'robot default model'
        if not clip(first):
            return 'robot stage 1 clip'
        if not clip(second):
            return 'robot stage 2 clip'
        if not sound(hit):
            return 'robot hit sound'
        if not sound(death):
            return 'robot death sound'
        if not 0<=weapon<n:
            return 'robot weapon id'
        row=rows[weapon]
        if not row[-1]:
            return 'robot weapon paging'
        off=WEAPON+115*weapon
        impact=at(data,'b',off+7)
        if at(data,'i',off+109) and impact>=0 and (impact>=70 or not pages[impact]):
            return 'robot weapon impact paging'
        mode,model,flash=row[:3]
        inner,vc=data[off+2],data[off+15]
        if not row[14] or mode not in (1,2,3,255) or (mode==2 and
            (model>=models or inner<128 and inner>=models)) or (mode==3 and (vc>=70 or not draw[vc])):
            return 'robot weapon visual or sound'
        if flash<128 and (not clip_safe(data,flash) or at(data,'i',CLIP+82*flash)>0
                          and (not row[13] or not draw[flash])):
            return 'robot weapon visual or sound'
        if not row[12]:
            return 'robot weapon visual or sound'
        if mode==3 and at(data,'i',CLIP+82*vc)<=0:
            return 'robot weapon vclip time'
        return None

    def sprite(p):
        if p[4]==255 or p[12] not in (4,5):
            return True, True
        i=at(p,'i',188)
        paging=(p[12]==5 and i<0) or 0<=i<70 and pages[i]
        ok=0<=i<70 and p[196]<at(data,'i',CLIP+82*i+4)
        if p[10]==13 and ok:
            ok=at(data,'i',CLIP+82*i+8)>0 and at(p,'i',192)>=-2**31+65536//5
        shape=ok and (rod[i] if p[12]==4 else blob[i])
        return bool(shape), bool(paging)

    def pick(p):
        i=p[5]
        return p[4]!=7 or bool(p[13]&2) or i<powerups and (
            i in (7,8,9,24,26,27,28) or pickup[i])

    def drop(p,spawn):
        if not spawn or p[4]==255 or p[13]&2:
            return None
        typ,child,qty=struct.unpack_from('<3b',p,86)
        if qty<=0:
            if p[4]!=2:
                return None
            if p[5]>=count:
                return 'robot drop parent'
            child,qty,prob,typ=templates[p[5]]
            if not qty or prob<=0:
                return None
        if typ!=2:
            return None
        if not 0<=radius<models:
            return 'robot drop radius model'
        return robot(child if child>=0 else child+256)

    return rod,pickup,raw_rows,robot,sprite,pick,drop


def read(old,new,path,data,stats):
    path.write_bytes(data)
    name=os.fsencode(path)
    m0,m1,m2=PigMetadata(),PigMetadata(),PigMetadata()
    v0,v1,v2=BitmapMetadata(),BitmapMetadata(),BitmapMetadata()
    c0,c1=Contents(),Contents()
    b0,b1=PowerupBitmapMetadata(),PowerupBitmapMetadata()
    d0,d1,d2=Death(),Death(),Death()
    w0,w1=Projectiles(),Projectiles()
    a=Actors()
    C.memset(C.byref(a),255,C.sizeof(a))
    x=old.dms_d1_pig_metadata_with_life_death(name,C.byref(m0),None,C.byref(v0),
        C.byref(c0),C.byref(b0),None,C.byref(d0))
    y=old.dms_d1_pig_metadata_with_projectiles(name,C.byref(m1),C.byref(v1),C.byref(d1),None,C.byref(w0))
    z=new.dms_d1_pig_metadata_with_actors(name,C.byref(m2),C.byref(v2),C.byref(c1),
        C.byref(b1),C.byref(d2),C.byref(w1),C.byref(a))
    assert x==y==z and bytes(m0)==bytes(m1)==bytes(m2)
    assert bytes(v0)==bytes(v1)==bytes(v2) and bytes(d0)==bytes(d1)==bytes(d2)
    assert bytes(c0)==bytes(c1) and bytes(b0)==bytes(b1) and bytes(w0)==bytes(w1)
    assert path.read_bytes()==data
    stats['PIG comparisons']+=1
    if not z:
        assert not any(bytes(a))
        stats['PIG rejected']+=1
        return None
    rod,pickup,rows,robot,sprite,pick,drop=oracle(data)
    assert list(a.rod)==rod and list(a.pickup)==pickup
    assert list(map(bytes,a.robot[:m2.robots]))==rows
    assert not any(bytes(a.robot[m2.robots:][i])[j] for i in range(30-m2.robots) for j in range(7))
    stats['actor field comparisons']+=99+len(rows)
    table=(m2,v2,c1,b1,d2,w1,a,robot,sprite,pick,drop)
    for i in range(31):
        err=robot(i)
        got=new.dms_d1_resource_robot_direct(C.byref(m2),C.byref(v2),C.byref(d2),C.byref(w1),C.byref(a),i)
        assert got==(err.encode() if err else None),(i,got,err)
        stats['robot route comparisons']+=1
        stats['robot rejected' if err else 'robot accepted']+=1
    return table


def compare(new,table,p,stats,spawns=(0,1)):
    m,v,c,b,d,w,a,_,sprite,pick,drop=table
    o=(U8*264).from_buffer_copy(p)
    shape,page=sprite(p)
    assert bool(new.dms_d1_resource_saved_sprite(C.byref(m),C.byref(b),C.byref(a),o))==shape
    assert bool(new.dms_d1_resource_saved_sprite_paging(C.byref(v),o))==page
    assert bool(new.dms_d1_resource_saved_pickup_sound(C.byref(m),C.byref(a),o))==pick(p)
    stats['sprite/pickup comparisons']+=3
    for name,ok in (('sprite draw',shape),('sprite paging',page),('pickup sound',pick(p))):
        if not ok: stats[name+' rejected']+=1
    for spawn in spawns:
        err=drop(p,spawn)
        got=new.dms_d1_resource_robot_drop(C.byref(m),C.byref(v),C.byref(c),
            C.byref(d),C.byref(w),C.byref(a),o,spawn)
        assert got==(err.encode() if err else None),(got,err)
        stats['drop route comparisons']+=1
        if err:
            stats['drop rejected']+=1
    assert bytes(o)==p


def synthetic(old,new):
    base=bitmap_fixture()
    for i in range(30):
        off=WEAPON+115*i
        base[off]=base[off+4]=base[off+10]=255
        struct.pack_into('<h',base,off+5,-1)
    for i in range(24):
        struct.pack_into('<5h',base,ROBOT+486*i+112,0,0,-1,-1,0)
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'fixture.pig'
        def trial(data,full=False):
            table=read(old,new,path,data,stats)
            if table is None:
                return
            for render in (0,4,5):
                for i in (0,2,69,70,-1,-2**31) if full else (0,2):
                    for frame in (0,1,2,3,255) if full else (0,3):
                        p=bytearray(264); p[4]=7; p[12]=render; p[196]=frame
                        struct.pack_into('<i',p,188,i)
                        compare(new,table,p,stats)
            for child in range(256) if full else (0,1,24,255):
                p=bytearray(264); p[4]=2; p[86:89]=bytes((2,child,1))
                compare(new,table,p,stats)
            for i in range(29) if full else (4,7,25):
                p=bytearray(264); p[4]=7; p[5]=i
                compare(new,table,p,stats)
            p=bytearray(264); p[4]=2
            compare(new,table,p,stats)
            p[13]=2
            compare(new,table,p,stats)
            if full:
                for time in (-2**31,-2**31+65536//5,-1,0):
                    for render in (4,5):
                        p=bytearray(264); p[4]=7; p[10]=13; p[12]=render
                        struct.pack_into('<i',p,192,time)
                        compare(new,table,p,stats)
        trial(base,True)
        for i in (0,2,69):
            for flags in (0,1):
                for image in (0,1,2,3,4,65535):
                    data=bytearray(base)
                    struct.pack_into('<iH',data,CLIP+82*i+12,flags,0)
                    struct.pack_into('<H',data,CLIP+82*i+18,image)
                    trial(data)
        for off in (112,114,116,118,120):
            for x in (-32768,-2,-1,0,2,23,29,30,69,70,249,250,32767):
                data=bytearray(base); struct.pack_into('<h',data,ROBOT+off,x); trial(data)
        for i in (0,4,7,25,28):
            for x in (-2**31,-1,0,249,250,2**31-1):
                data=bytearray(base); struct.pack_into('<i',data,POWER+16*i+4,x); trial(data)
        for x in (0,1,127,128,255):
            data=bytearray(base); data[ROBOT+122:ROBOT+126]=bytes((1,255,x,2)); trial(data)
        trial(base[:POWER])
    print('Synthetic:',dict(stats))


def reference(old,new,archive):
    stats, seen, tables=Counter(),set(),[]
    with tempfile.TemporaryDirectory() as folder:
        for _,data in archive_entries(archive,lambda n:n.lower().endswith('.pig')):
            key=hashlib.sha256(data).digest()
            if key not in seen:
                seen.add(key)
                t=read(old,new,Path(folder)/'input.pig',data,stats)
                if t: tables.append(t)
    assert tables
    seen.clear()
    for _,data in archive_entries(archive,lambda n:bool(re.search(r'\.sg[0-9]$',n,re.I))):
        key=hashlib.sha256(data).digest()
        if key in seen:
            continue
        seen.add(key)
        matches=probe(data)
        if len(matches)!=1 or matches[0] is None:
            continue
        cursor=Cursor(data,FIXED_END)
        count,start=cursor.counted(350,264)
        stats['exact candidate layouts']+=1
        for i in range(count):
            p=data[start+264*i:start+264*(i+1)]
            stats['object records']+=1
            if p[4]!=255 and p[12] in (4,5): stats['saved sprite observations']+=1
            if p[4]==7: stats['saved powerup observations']+=1
            if p[4]==2: stats['saved robot observations']+=1
            for t in tables:
                compare(new,t,p,stats)
                if p[4]==2:
                    err=t[7](p[5])
                    stats['saved direct robot rejected' if err else 'saved direct robot accepted']+=1
    assert stats['exact candidate layouts']
    print('Reference (cross-applied candidate layouts, not gameplay):',dict(stats))


# Code-object-relative addresses, not executable bytes.
ANCHORS=(
    (0x1f51c,0x1f558,{0x1f520:'[eax+0xbc]',0x1f534:'[edx+0xc1]',0x1f53c:'sar eax,0x18',
                     0x1f53f:'0x13414e',0x1f54b:'ebx,0x1',0x1f550:'call 0xbf80'}),
    (0x1f940,0x1f978,{0x1f944:'[eax+0xbc]',0x1f958:'[edx+0xc1]',
                     0x1f963:'0x13414e',0x1f96f:'call 0xbf00'}),
    (0x55dfa,0x55e27,{0x55dfa:'[edx+0xbc]',0x55e03:'jle 0x55e27',
                      0x55e07:'[edx+0xbc]',0x55e1d:'0x13413c',0x55e22:'call 0x55990'}),
    (0x20079,0x200a9,{0x2007b:'[esi+0x5]',0x2007e:'shl eax,0x4',
                      0x20086:'0x107b0c',0x200a4:'call 0x22000'}),
    (0x20502,0x20548,{0x20502:'test ecx,ecx',0x2050b:'shl eax,0x4',
                      0x2050e:'0x107b0c',0x20515:'jle 0x20548',0x20543:'call 0x22000'}),
    (0x55ccc,0x55d52,{0x55cd0:'0x1e6',0x55cd6:'0x129708',0x55cdc:'call 0x55ae0',
                      0x55ce1:'0x129776',0x55ce7:'sar ebx,0x10',0x55ced:'jle 0x55d09',
                      0x55d0f:'0x12977a',0x55d15:'sar ebx,0x10',0x55d1b:'jle 0x55d37',
                      0x55d3d:'0x12977e',0x55d43:'sar eax,0x10',0x55d46:'call 0x55b74'}),
    (0x1b9c3,0x1b9e5,{0x1b9cc:'0x1e6',0x1b9d2:'0x12977e',0x1b9d8:'sar eax,0x10',
                       0x1b9db:'0x73',0x1b9de:'0x1357bb'}),
    (0x1807d,0x180ac,{0x18082:'0x1e6',0x18088:'0x12977c',0x1808e:'sar eax,0x10',
                       0x18094:'jle 0x180ac',0x180a7:'call 0x22eb4'}),
    (0x2abdb,0x2abe8,{0x2abdb:'0x129778'}),
)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('previous',type=Path)
    parser.add_argument('current',type=Path)
    parser.add_argument('--archive',type=Path)
    parser.add_argument('--objdump',default='objdump')
    args=parser.parse_args()
    old,new=map(load_resource_library,(args.previous,args.current))
    bind(old,new)
    synthetic(old,new)
    if args.archive:
        reference(old,new,args.archive)
        static(args.archive,args.objdump,False,ANCHORS)
