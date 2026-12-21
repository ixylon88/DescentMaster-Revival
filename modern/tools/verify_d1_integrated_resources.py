#!/usr/bin/env python3
"""Differential combined PIG summary and integrated snapshot diagnostics."""
import argparse
from collections import Counter
import ctypes as C
import hashlib
import os
from pathlib import Path, PurePosixPath
import re
import struct
import subprocess
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_saved_models import PigMetadata, load_resource_library
from verify_d1_actor_resources import Actors, ROBOT, POWER, WEAPON, CLIP
from verify_d1_explosion_bitmaps import BitmapMetadata
from verify_d1_explosion_contents import Contents
from verify_d1_explosion_force import Force
from verify_d1_explosion_payload import ExplosionMetadata
from verify_d1_life_death import Death
from verify_d1_player_projectiles import Projectiles
from verify_d1_player_weapons import Rows
from verify_d1_powerup_bitmaps import PowerupBitmapMetadata
from verify_d1_powerup_expiry import Expiry
from verify_d1_smart_creation import Smart
from verify_d1_sound_map_copies import sound_map_offsets
from verify_d1_streaming_positions import fixture, bitmap_fixture
from verify_d1_wall_resources import Walls
from verify_d1_archive_positions import resolve, key, hog_entry

U = 65536
SLOT = FIXED_END+4
FIELDS = (('basic', PigMetadata), ('explosion', ExplosionMetadata),
          ('bitmaps', BitmapMetadata), ('contained', Contents),
          ('powerups', PowerupBitmapMetadata), ('expiry', Expiry),
          ('death', Death), ('smart', Smart), ('force', Force),
          ('equipment', Rows), ('projectiles', Projectiles),
          ('walls', Walls), ('actors', Actors))


class ResourceSet(C.Structure):
    _fields_ = list(FIELDS)+[('morph_sound_ok', C.c_ubyte), ('attack_type', C.c_ubyte*30), ('weapon_thrust_nonzero', C.c_ubyte*30), ('weapon_speed', ((C.c_ubyte*4)*5)*30)]


def bind(old,new):
    def bind_fields(name, fields):
        f=getattr(old,name)
        f.argtypes=[C.c_char_p]+[C.POINTER(dict(FIELDS)[k]) for k in fields]
        f.restype=C.c_int
        return f
    groups=[
        ('dms_d1_pig_metadata_with_explosion_force', tuple(k for k,_ in FIELDS[:9])),
        ('dms_d1_pig_metadata_with_projectiles', ('basic','bitmaps','death','equipment','projectiles')),
        ('dms_d1_pig_metadata_with_walls', ('basic','bitmaps','walls')),
        ('dms_d1_pig_metadata_with_actors', ('basic','bitmaps','contained','powerups','death','projectiles','actors')),
    ]
    new.dms_d1_pig_resource_set.argtypes=[C.c_char_p,C.POINTER(ResourceSet)]
    new.dms_d1_pig_resource_set.restype=C.c_int
    return [(bind_fields(n,fields),fields) for n,fields in groups]


def read_metadata(old_calls,new,path,data,stats):
    path.write_bytes(data)
    arg=os.fsencode(path)
    combined=ResourceSet()
    C.memset(C.byref(combined),255,C.sizeof(combined))
    actual=bool(new.dms_d1_pig_resource_set(arg,C.byref(combined)))
    for fn,fields in old_calls:
        old=[dict(FIELDS)[k]() for k in fields]
        expected=bool(fn(arg,*map(C.byref,old)))
        assert actual==expected
        for k,ref in zip(fields,old):
            assert bytes(getattr(combined,k))==bytes(ref), k
            stats['summary comparisons']+=1
    stats['PIG comparisons']+=1
    if actual:
        normal,alt=sound_map_offsets(data)
        sound=struct.unpack_from('<h',data,CLIP+10*82+16)[0]
        ok=sound<0 or sound<250 and data[normal+sound]<250 and (
            data[alt+sound]==255 or data[alt+sound]<250 and data[normal+data[alt+sound]]<250)
        assert bool(combined.morph_sound_ok)==ok
        assert list(combined.attack_type)==[
            data[ROBOT+486*i+297] if i<combined.basic.robots else 0
            for i in range(30)]
        assert list(combined.weapon_thrust_nonzero)==[
            int(any(data[WEAPON+115*i+93:WEAPON+115*i+97])) if i<combined.basic.weapons else 0
            for i in range(30)]
        for i in range(30):
            expected=data[WEAPON+115*i+65:WEAPON+115*i+85] if i<combined.basic.weapons else bytes(20)
            assert bytes(combined.weapon_speed[i])==expected
    else:
        assert not any(bytes(combined))
        stats['PIG rejected']+=1
    assert path.read_bytes()==data
    return actual


def valid_pig():
    p=bitmap_fixture()
    for i in (10,61,62):
        struct.pack_into('<iiiIh',p,CLIP+82*i,100,1,1,0,-1)
    for i in range(30):
        row=WEAPON+115*i
        p[row]=p[row+4]=p[row+10]=255
        struct.pack_into('<h',p,row+5,-1)
    for i in range(24):
        struct.pack_into('<5h',p,ROBOT+486*i+112,0,0,-1,-1,0)
    return p


def sprite(save,kind,renderer,clip=69):
    p=bytearray(save)
    pos=SLOT+528
    p[pos:pos+264]=bytes(264)
    p[pos+4],p[pos+5],p[pos+12]=kind,1,renderer
    struct.pack_into('<Hiii',p,pos+16,65535,U//2,U//2,U//2)
    struct.pack_into('<i',p,pos+188,clip)
    return p


def dropped(save,kind,child):
    p=bytearray(save)
    target=SLOT+264
    source=SLOT+528
    p[source:source+264]=bytes(264)
    p[source+4],p[source+10]=1,2
    struct.pack_into('<Hiii',p,source+16,65535,U//2,U//2,U//2)
    struct.pack_into('<iiH',p,source+158,0,-1,1)
    p[target+86:target+89]=bytes((kind,child,1))
    return p


def factory(save,mask):
    p=bytearray(save)
    cursor=Cursor(p,FIXED_END)
    for limit,width in ((350,264),(175,24),(50,16),(100,54)):
        cursor.counted(limit,width)
    cursor.take(36+8)
    center=cursor.take(4)
    c=bytearray(16)
    struct.pack_into('<I',c,0,mask)
    p[center:center+4]=struct.pack('<I',1)+c
    station=center+4+16+42
    f=bytearray(40)
    struct.pack_into('<II',f,0,4,0)
    p[station:station+4]=struct.pack('<I',1)+f
    assert probe(p)==[1]
    return p


def wall_fixture():
    save,_,rdl,_,_,_=fixture(3)
    start=FIXED_END+4+3*264
    walls=[]
    for seg,side in ((0,3),(1,1)):
        w=bytearray(24)
        struct.pack_into('<II',w,0,seg,side)
        struct.pack_into('<I',w,12,0xffffffff)
        w[16],w[19],w[20]=2,255,29
        walls.append(w)
    save=bytearray(save[:start]+struct.pack('<I',2)+b''.join(walls)+save[start+4:])
    sides=start+4+48+8
    struct.pack_into('<H',save,sides+6*3,0)
    struct.pack_into('<H',save,sides+6*7,1)
    return save,rdl


def run(exe,mode,*args):
    p=subprocess.run([str(exe),mode,*map(str,args)],capture_output=True,text=True)
    if p.stderr:
        raise AssertionError(p.stderr)
    m=re.match(r'^(\d+): (.+) at (\d+)\n',p.stdout)
    assert m and p.returncode==(0 if int(m[1])==0 else 1),p.stdout
    return int(m[1]),m[2],int(m[3]),p.stdout[m.end():]


def synthetic(previous,current,calls,new):
    save,_,rdl,hog,_,_=fixture()
    base=valid_pig()
    stats=Counter()
    with tempfile.TemporaryDirectory() as folder:
        root=Path(folder)
        s,p,l,h=(root/name for name in ('save.sg0','input.pig','level.rdl','level.hog'))
        l.write_bytes(rdl);h.write_bytes(hog)

        def trial(data,meta,expected,count=1,old_expected=None):
            s.write_bytes(data)
            assert read_metadata(calls,new,p,meta,stats)
            old=run(previous,'--check-resources',s,count,p)
            legacy=run(current,'--check-resources',s,count,p)
            assert old==legacy
            actual=run(current,'--check-integrated-resources',s,count,p)
            assert actual[:2]==((0,'end of file') if expected is None else (8,expected)),(actual,expected,old)
            if old_expected:
                assert old[:2]==old_expected
            else:
                assert old[0]==0,old
            assert s.read_bytes()==data and p.read_bytes()==meta
            stats['integrated snapshot comparisons']+=1
            stats['integrated snapshot rejected']+=bool(expected)
            return actual

        trial(save,base,None)
        for attack in (1,255):
            meta=bytearray(base)
            meta[ROBOT+297]=attack
            meta[ROBOT+486*29+297]=77  # undeclared row stays zero
            trial(save,meta,None)
        trial(save,base,None)
        # Independently resolved RDL, loose and inside a HOG. The old
        # and new position reports are the same on the valid fixture.
        old=run(previous,'--locate-positions',s,p,l)
        both=run(current,'--locate-integrated-positions',s,p,l)
        assert old==both==run(current,'--locate-integrated-positions',s,p,h,'LEVEL01.RDL')
        candidate=subprocess.run([str(current),'--validate-integrated-candidate',str(s),str(p),str(l)],
                                 capture_output=True,text=True)
        assert candidate.returncode==3 and 'pending=3' in candidate.stdout and 'structure=0' in candidate.stdout
        stats['geometry/candidate comparisons']+=3

        for off,fmt,value,error in (
            (WEAPON+5,'h',250,'player weapon sound'),
            (WEAPON+115*27+4,'B',70,'weapon projectile preload'),
            (ROBOT+120,'h',-1,'robot weapon id'),
            (ROBOT+114,'h',250,'robot hit sound'),
            (ROBOT+486*5+120,'h',-1,None), # dormant unselected robot
        ):
            data=bytearray(base);struct.pack_into('<'+fmt,data,off,value)
            trial(save,data,error)
        for kind,render,image,error in (
            (7,5,2,None),(7,5,3,'saved sprite bitmap'),
            (3,4,1,None),(3,4,2,'saved sprite bitmap'),
        ):
            data=bytearray(base);struct.pack_into('<H',data,CLIP+82*69+18,image)
            trial(sprite(save,kind,render),data,error)
        data=bytearray(base);struct.pack_into('<i',data,POWER+16+4,250)
        trial(sprite(save,7,5),data,'saved pickup sound')
        for kind,child,offset,fmt,value,error in (
            (2,5,ROBOT+486*5+120,'h',-1,'robot weapon id'),
            (2,5,ROBOT+486*5+120,'h',0,None),
            (7,13,POWER+16*22+4,'i',250,'explosion spawn pickup sound'),
        ):
            data=bytearray(base);struct.pack_into('<'+fmt,data,offset,value)
            trial(dropped(save,kind,child),data,error)
        # Factory raw flags, including zero and the physical overrun bit.
        for mask,off,fmt,value,error in (
            (0,CLIP+82*10+16,'h',-1,None),
            (1<<5,ROBOT+486*5+120,'h',0,None),
            (1<<5,ROBOT+486*5+120,'h',-1,'robot weapon id'),
            (1<<31,ROBOT+120,'h',0,'robot candidate id'),
            (0,CLIP+82*10+16,'h',250,'robot morph sound'),
        ):
            data=bytearray(base);struct.pack_into('<'+fmt,data,off,value)
            trial(factory(save,mask),data,error)
        # A factory may nominate a super boss; its gate candidate
        # union is checked even if no super boss is in the saved slots.
        # Legacy boss-state validation is untouched (the active save has no boss).
        for member,flag,error in ((23,2,None),(8,2,'robot gate paging cycle')):
            data=bytearray(base);data[ROBOT+486*23+298]=2
            data[ROBOT+486*member+298]=flag
            trial(factory(save,1<<23),data,error)
        data=bytearray(base);data[ROBOT+486*23+298]=2
        struct.pack_into('<h',data,ROBOT+486*22+120,-1)
        trial(factory(save,1<<23),data,'robot weapon id')
        walls,rl=wall_fixture()
        for tex,sound,error in ((1,-1,None),(584,-1,'wall preload'),(1,250,'wall open sound')):
            data=bytearray(base)
            struct.pack_into('<ihh',data,36460+66*29,100,1,tex)
            struct.pack_into('<hhH',data,36460+66*29+46,sound,-1,4)
            trial(walls,data,error,3)
        for cut in (0,ROBOT+1,POWER+5,len(base)-1):
            read_metadata(calls,new,p,base[:cut],stats)
    print('Synthetic:',dict(stats))


def reference(previous,current,calls,new,archive):
    stats=Counter()
    seen=set()
    with tempfile.TemporaryDirectory() as folder:
        root=Path(folder)
        s,p=(root/name for name in ('save.sg0','input.pig'))
        compatible=[]
        roots=set()
        for name,data in archive_entries(archive,lambda n:n.lower().endswith('.pig')):
            digest=hashlib.sha256(data).digest()
            if digest not in seen:
                seen.add(digest)
                if read_metadata(calls,new,p,data,stats):
                    compatible.append(data)
            if any(data==c for c in compatible) and PurePosixPath(key(name)).name=='descent.pig':
                roots.add(str(PurePosixPath(key(name)).parent))
        assert compatible
        cases=[]
        seen.clear()
        for _,data in archive_entries(archive,lambda n:bool(re.search(r'\.sg[0-9]$',n,re.I))):
            digest=hashlib.sha256(data).digest()
            if digest in seen: continue
            seen.add(digest)
            matches=probe(data)
            if len(matches)!=1 or matches[0] is None: continue
            stats['exact candidate layouts']+=1
            cases.append((data,matches[0]))
            s.write_bytes(data)
            for meta in compatible:
                p.write_bytes(meta)
                old=run(previous,'--check-resources',s,matches[0],p)
                legacy=run(current,'--check-resources',s,matches[0],p)
                assert old==legacy
                result=run(current,'--check-integrated-resources',s,matches[0],p)
                stats['baseline accepted' if old[0]==0 else 'baseline held']+=1
                stats['integrated accepted' if result[0]==0 else 'integrated held']+=1
                if result[0]: stats['first diagnostic: '+result[1]]+=1
                assert s.read_bytes()==data and p.read_bytes()==meta
        print('Private layout cross-check (not independently paired RDLs):',dict(stats))
        # Reuse the existing mission resolver rather than infer an RDL
        # from the save length. Try all compatible archive installation
        # roots and available mission definition roots, and keep only
        # unambiguous byte-identical resolved level/resource pairs.
        assets={}
        for name,data in archive_entries(archive,lambda n:n.lower().endswith(('.pig','.hog','.msn','.rdl'))):
            k=key(name)
            if k in assets and assets[k]!=data:
                raise ValueError('ambiguous case-insensitive resource member')
            assets[k]=data
        fallbacks={str(PurePosixPath(k).parent) for k in assets if k.endswith('.msn')}
        levels=Counter()
        l=root/'level.bin'
        for data,seg in cases:
            options={}
            for install in roots:
                for fallback in (None,*sorted(fallbacks)):
                    try:
                        meta,level,entry,_,_=resolve(assets,install,fallback,data)
                        rdl=hog_entry(level,entry) if entry is not None else level
                        if rdl is not None:
                            options[(hashlib.sha256(meta).digest(),hashlib.sha256(rdl).digest())]=(meta,level,entry)
                    except (ValueError,UnicodeError):
                        continue
            if len(options)!=1:
                levels['unresolved or ambiguous']+=1
                continue
            meta,level,entry=next(iter(options.values()))
            s.write_bytes(data);p.write_bytes(meta);l.write_bytes(level)
            args=(s,p,l) if entry is None else (s,p,l,entry)
            old=run(previous,'--locate-positions',*args)
            legacy=run(current,'--locate-positions',*args)
            assert old==legacy
            combined=run(current,'--locate-integrated-positions',*args)
            levels['resolved candidates']+=1
            levels['baseline geometry accepted' if old[0]==0 else 'baseline geometry held']+=1
            levels['integrated geometry accepted' if combined[0]==0 else 'integrated geometry held']+=1
            if combined[0]:
                levels['first diagnostic: '+combined[1]]+=1
            else:
                assert old==combined
                levels['matching position reports']+=1
            def policy(exe,mode):
                result=subprocess.run([str(exe),mode,*map(str,args)],capture_output=True,text=True)
                assert not result.stderr
                assert re.fullmatch(r'candidate=\d+ pending=3 structure=\d+ spatial=\d+\n',result.stdout)
                return result.returncode,result.stdout.strip()
            old_policy=policy(previous,'--validate-candidate')
            assert old_policy==policy(current,'--validate-candidate')
            new_policy=policy(current,'--validate-integrated-candidate')
            if not combined[0]:
                assert old_policy==new_policy
            levels['candidate policy: '+new_policy[1]]+=1
            assert s.read_bytes()==data and p.read_bytes()==meta and l.read_bytes()==level
        print('Private mission-resolved resource candidates (not installation identity proof):',dict(levels))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('previous_exe',type=Path)
    parser.add_argument('current_exe',type=Path)
    parser.add_argument('previous_lib',type=Path)
    parser.add_argument('current_lib',type=Path)
    parser.add_argument('--archive',type=Path)
    args=parser.parse_args()
    old,new=map(load_resource_library,(args.previous_lib,args.current_lib))
    calls=bind(old,new)
    previous,current=args.previous_exe.resolve(),args.current_exe.resolve()
    synthetic(previous,current,calls,new)
    if args.archive:
        reference(previous,current,calls,new,args.archive)
