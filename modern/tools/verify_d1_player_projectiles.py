#!/usr/bin/env python3
"""Verify declared weapon visual summaries, potential player routes and paging."""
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
from inspect_d1_layout import probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_player_weapons import Rows, BILL, PLAYER, raw_rows
from verify_d1_smart_creation import Row, div_ok, at, trunc
from verify_d1_explosion_bitmaps import BitmapMetadata, oracle as bitmap_oracle
from verify_d1_explosion_payload import clip_safe
from verify_d1_life_death import Death
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import smart_child_fixture
from verify_d1_slot_identity import static

BASE, WIDTH = 57832, 115
MAX = 2**31-1


class Projectiles(C.Structure):
    _fields_ = [('row', Row*30), ('picture_ok', C.c_ubyte*30)]


def bind(old, new):
    old.dms_d1_pig_metadata_with_player_weapons.argtypes = [
        C.c_char_p,C.POINTER(PigMetadata),C.POINTER(Rows)]
    old.dms_d1_pig_metadata_with_player_weapons.restype = C.c_int
    old.dms_d1_pig_metadata_with_life_death.argtypes = [
        C.c_char_p,C.POINTER(PigMetadata),C.c_void_p,C.POINTER(BitmapMetadata),
        C.c_void_p,C.c_void_p,C.c_void_p,C.POINTER(Death)]
    old.dms_d1_pig_metadata_with_life_death.restype = C.c_int
    new.dms_d1_pig_metadata_with_projectiles.argtypes = [
        C.c_char_p,C.POINTER(PigMetadata),C.POINTER(BitmapMetadata),
        C.POINTER(Death),C.POINTER(Rows),C.POINTER(Projectiles)]
    new.dms_d1_pig_metadata_with_projectiles.restype = C.c_int
    new.dms_d1_resource_player_projectile.argtypes = [
        C.POINTER(PigMetadata), C.POINTER(BitmapMetadata), C.POINTER(Rows),
        C.POINTER(Projectiles), C.POINTER(C.c_ubyte),C.c_uint,C.c_uint,C.c_int]
    new.dms_d1_resource_player_projectile.restype = C.c_char_p
    new.dms_d1_resource_projectile_preload.argtypes = [
        C.POINTER(PigMetadata),C.POINTER(BitmapMetadata),C.POINTER(Death),
        C.POINTER(Projectiles)]
    new.dms_d1_resource_projectile_preload.restype = C.c_int


def oracle(data):
    d=at(data,'I',0)
    count=at(data,'I',d)
    n=at(data,'I',BASE-4)
    models=at(data,'I',61750)
    normal,alt=sound_map_offsets(data)
    _,pages,draw=bitmap_oracle(data)
    def shape(i):
        if i==0:
            return 64,64
        h=d+8+17*(i-1)
        return data[h+9]+256*bool(data[h+8]&128),data[h+10]
    def xlat(i):
        return at(data,'H',d-3600+2*i) if i else 0
    def page(i):
        return i<=count and (not i or xlat(i)<=count)
    def blob(i):
        return page(i) and min(*shape(i),*shape(xlat(i)))>0
    def clip_page(i):
        return i>=128 or i<70 and pages[i]

    rows, pictures, raw, impacts = [], [], [], []
    for i in range(n):
        b=data[BASE+i*WIDTH:BASE+(i+1)*WIDTH]
        mode,model,inner,_,flash=b[:5]
        wall,vc=b[10],b[15]
        bitmap,picture=at(b,'H',31),at(b,'H',113)
        sound=at(b,'h',5)
        sound_ok=sound<0 or sound<250 and data[normal+sound]<250 and (
            data[alt+sound]==255 or data[alt+sound]<250 and data[normal+data[alt+sound]]<250)
        flash_size=at(b,'i',37)>0
        valid_shape=mode==255 or mode in (1,3) and at(b,'i',33)>0
        if mode==1:
            valid_shape=valid_shape and blob(bitmap)
        if mode==2 and model<models:
            radius=at(data,'i',61754+734*model+726)
            ratio=at(b,'i',97)
            valid_shape=0<radius<=MAX//2 and div_ok(radius,ratio) and trunc(radius*65536,ratio)>0
        picture_ok=page(picture)
        paging=picture_ok and clip_page(flash) and clip_page(wall) and (
            mode!=1 or page(bitmap)) and (mode!=2 or model<models) and (mode!=3 or clip_page(vc))
        rows.append(bytes((mode,model,flash,wall))+b[31:33]+b[113:115]+b[105:109]+bytes((
            sound_ok,flash_size,valid_shape,0,paging)))
        pictures.append(picture_ok)
        raw.append((mode,model,inner,flash,vc,sound_ok,flash_size,valid_shape))
        impacts.append(not at(b,'i',109) or clip_page(b[7]))
    def error(player,action,diff,may_flash):
        if action>=12 or diff>=5 or may_flash not in (0,1):
            return 'player weapon input'
        bill=BILL[action]
        shot={0:player[42],2:20}.get(action,bill)
        if bill>=n:
            return 'player weapon billing row'
        if shot>=30:
            return 'player weapon physical row'
        if shot>=n:
            return 'player weapon undeclared row'
        if action<10 and not pictures[bill]:
            return 'player weapon picture'
        mode,model,inner,flash,vc,sound,flash_size,valid_shape=raw[shot]
        if not valid_shape or mode==2 and inner<128 and inner>=models or mode==3 and (
            vc>=70 or not draw[vc]):
            return 'player weapon render'
        if may_flash and flash<128 and (not clip_safe(data,flash) or
            at(data,'i',22912+82*flash)>0 and (not flash_size or not draw[flash])):
            return 'player weapon flash'
        if not sound:
            return 'player weapon sound'
        if mode==3 and at(data,'i',22912+82*vc)<=0:
            return 'player weapon vclip time'
        return None
    return rows,pictures,all(r[-1] for r in rows) and all(impacts),error


def read(old,new,path,data,stats):
    path.write_bytes(data)
    file=os.fsencode(path)
    a,b,c=PigMetadata(),PigMetadata(),PigMetadata()
    av,bv=BitmapMetadata(),BitmapMetadata()
    ad,bd=Death(),Death()
    aw,bw=Rows(),Rows()
    q=Projectiles()
    C.memset(C.byref(q),255,C.sizeof(q))
    ok1=old.dms_d1_pig_metadata_with_player_weapons(file,C.byref(a),C.byref(aw))
    ok2=old.dms_d1_pig_metadata_with_life_death(file,C.byref(b),None,C.byref(av),None,None,None,C.byref(ad))
    ok3=new.dms_d1_pig_metadata_with_projectiles(file,C.byref(c),C.byref(bv),C.byref(bd),C.byref(bw),C.byref(q))
    assert ok1==ok2==ok3 and bytes(a)==bytes(b)==bytes(c)
    assert bytes(av)==bytes(bv) and bytes(ad)==bytes(bd) and bytes(aw)==bytes(bw)
    assert path.read_bytes()==data
    stats['PIG comparisons']+=1
    if not ok3:
        assert bytes(q)==bytes(C.sizeof(q))
        stats['PIG rejected']+=1
        return None
    assert raw_rows(data)==bytes(bw)
    rows,pictures,preload,error=oracle(data)
    assert list(map(bytes,q.row[:c.weapons]))==rows
    assert list(q.picture_ok[:c.weapons])==pictures
    assert all(not any(bytes(r)) for r in q.row[c.weapons:]) and not any(q.picture_ok[c.weapons:])
    stats['row comparisons']+=c.weapons
    stats['paging comparisons']+=1
    got=bool(new.dms_d1_resource_projectile_preload(C.byref(c),C.byref(bv),C.byref(bd),C.byref(q)))
    assert got==preload
    stats['paging rejected']+=not got
    return c,bv,bw,q,error


def compare(new,table,p,act,diff,flash,stats):
    m,v,w,q,error=table
    raw=(C.c_ubyte*116).from_buffer_copy(p)
    expect=error(p,act,diff,flash)
    actual=new.dms_d1_resource_player_projectile(C.byref(m),C.byref(v),C.byref(w),
        C.byref(q),raw,act,diff,flash)
    assert actual==(expect.encode() if expect else None),(act,p[42],diff,flash,actual,expect)
    assert bytes(raw)==p
    stats['route comparisons']+=1
    stats[expect or 'route OK']+=1
    return expect


def synthetic(old,new):
    stats=Counter()
    original=smart_child_fixture()
    # All ordinary routes initially use invisible, silent projectiles
    # with no flash, then change specific declared/undeclared resources.
    for i in range(30):
        o=BASE+WIDTH*i
        original[o]=original[o+4]=original[o+10]=255
        struct.pack_into('<h',original,o+5,-1)
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'candidate.pig'
        def trial(data,full=False):
            table=read(old,new,path,bytes(data),stats)
            if table is None:
                return
            for level in (range(256) if full else (0,3,4,20,29,30,255)):
                p=bytearray(116);p[42]=level
                for action in range(13):
                    for flash in (0,1):
                        compare(new,table,bytes(p),action,2,flash,stats)
            if full:
                compare(new,table,bytes(116),0,5,1,stats)
                compare(new,table,bytes(116),0,2,2,stats)
        for n in (0,1,12,20,21,30,31):
            data=bytearray(original)
            struct.pack_into('<I',data,BASE-4,n)
            trial(data,True)
        for oid in (0,12,20,29):
            o=BASE+WIDTH*oid
            for off,fmt,values in (
                (0,'B',(0,1,2,3,4,255)),(1,'B',(0,1,85,255)),
                (2,'B',(0,1,85,255)),(4,'B',(0,2,69,70,128,255)),
                (5,'h',(-1,0,249,250,32767)),(7,'B',(0,69,70,255)),
                (10,'B',(0,69,70,255)),(15,'B',(0,2,69,70,255)),
                (31,'H',(0,1,2,3,4,65535)),(33,'i',(-1,0,1,MAX)),
                (37,'i',(0,1)),(97,'i',(-1,0,1,65536,MAX)),
                (109,'i',(0,1,-1)),(113,'H',(0,1,2,3,4,65535))):
                for value in values:
                    data=bytearray(original)
                    if off in (1,2,97):
                        data[o]=2
                    if off in (31,33):
                        data[o]=1;struct.pack_into('<i',data,o+33,65536)
                    if off==15:
                        data[o]=3;struct.pack_into('<i',data,o+33,65536)
                    if off==37:
                        data[o+4]=2
                    if off in (7,109):
                        struct.pack_into('<i',data,o+109,1)
                    struct.pack_into('<'+fmt,data,o+off,value)
                    trial(data)
        for play in (-1,0,1,65536,MAX):
            data=bytearray(original)
            data[BASE]=3;data[BASE+15]=2
            struct.pack_into('<i',data,BASE+33,65536)
            struct.pack_into('<i',data,22912+82*2,play)
            trial(data)
        trial(original[:BASE+114])
    print('Synthetic:',dict(stats))


def reference(old,new,archive):
    stats, seen, tables, saves = Counter(),set(),[],set()
    with tempfile.TemporaryDirectory() as folder:
        path=Path(folder)/'reference.pig'
        for _,data in archive_entries(archive,lambda n:n.lower().endswith('.pig')):
            digest=hashlib.sha256(data).digest()
            if digest in seen:
                continue
            seen.add(digest)
            table=read(old,new,path,data,stats)
            if table is not None:
                tables.append(table)
    assert tables
    print('Compatible PIG profiles:',len(tables))
    for _,data in archive_entries(archive,lambda n:bool(re.search(r'\.sg[0-9]$',n,re.I))):
        digest=hashlib.sha256(data).digest()
        if digest in saves:
            continue
        saves.add(digest)
        matches=probe(data)
        if len(matches)!=1 or matches[0] is None:
            continue
        p=data[PLAYER:PLAYER+116]
        primary,secondary,diff=struct.unpack_from('<BBI',data,PLAYER+116)
        stats['exact candidate layouts']+=1
        for table in tables:
            for action in range(12):
                for flash in (0,1):
                    err=compare(new,table,p,action,diff,flash,stats)
                    if action in (primary,secondary+5):
                        stats['selected route observations']+=1
                        stats['selected route diagnostic']+=err is not None
    assert stats['exact candidate layouts']
    print('Reference (candidate layouts cross-applied; possible flash scenarios):',dict(stats))


# Route anchors from the previous audit, plus cockpit and paging reads.
ANCHORS=(
    (0xe321,0xe339,{0xe327:'test ecx,ecx',0xe32b:'ds:0x7064',0xe335:'[esp+0x30],edi'}),
    (0xf1ad,0xf1be,{0xf1ad:'[esp+0x228],0x73',0xf1b5:'[eax+0x1357bb],0x0'}),
    (0x94f0,0x9526,{0x94f0:'ebx,edi,0x73',0x94f5:'[ebx+0x135819]',
                      0x9515:'dl,0x10',0x9521:'call'}),
    (0x55b77,0x55c66,{0x55b81:'ds:0x7064',0x55b87:'jg',
                       0x55b90:'[ebx+0x135819],0x0',
                       0x55bc5:'[ebx+0x1357a9]',0x55bf0:'[ebx+0x1357af]',
                       0x55c1b:'[eax+0x135815],0x0',
                       0x55c24:'[eax+0x1357ac]',0x55c4f:'[edx+0x1357a8]'}),
)


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('previous',type=Path)
    p.add_argument('reader',type=Path)
    p.add_argument('--archive',type=Path)
    p.add_argument('--objdump',default='objdump')
    args=p.parse_args()
    old,new=map(load_resource_library,(args.previous,args.reader))
    bind(old,new)
    synthetic(old,new)
    if args.archive:
        before=hashlib.sha256(args.archive.read_bytes()).digest()
        reference(old,new,args.archive)
        static(args.archive,args.objdump,False,anchors=ANCHORS)
        assert hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Archive unchanged')


if __name__=='__main__':
    main()
