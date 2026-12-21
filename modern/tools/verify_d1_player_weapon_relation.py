#!/usr/bin/env python3
"""Independent signed-clock and raw identity oracle for the player-mover FVI query."""
import argparse
from collections import Counter
import ctypes as C
from itertools import product
from pathlib import Path
import random
import struct
import subprocess

from verify_d1_player_fvi_masks import REV

Q = 65536
MIN, MAX = -(1 << 31), (1 << 31) - 1
BLOBS = {
    'MAIN/LASER.C': '4e43db3c9cc0cc5d7ba10f8bcd734d33b46ba647',
    'MAIN/LASER.H': 'a45d375468243db7f18c52c2623d6f363fea4e14',
    'MAIN/FVI.C': 'b80747581e13ce2c2af220b410a66d2cd896d925',
    'MAIN/OBJECT.H': '8eba158be8a009a3813251c8ef04caabeb542788',
    'MAIN/STATE.C': '49acde87f394f336ab9167b3970d701ad7494204',
    'MAIN/GAME.C': 'a8b96b8c0dab275761f8e181b8dd225f85a4e19d',
    'MAIN/COLLIDE.C': 'a1f69c859ffda308c8f0b5a688f857d7c70c600c',
}


def source_probe(path):
    def git(*args):
        return subprocess.check_output(['git', '-C', str(path), *args]).decode().strip()
    assert git('rev-parse', 'HEAD') == REV
    for name, blob in BLOBS.items():
        assert git('rev-parse', f'HEAD:{name}') == blob
        assert git('hash-object', name) == blob
    print(f'{len(BLOBS)} pinned source blobs and working files match')


def model(record, slot, signature, saved_time, frame):
    # Independent mathematical integers: no unsigned bias or machine wrap.
    typ, wid = record[4:6]
    _, parent_slot, parent_signature, created = struct.unpack_from('<hHii',record,158)
    if typ != 5 or slot >= 350 or not 0 <= frame <= MAX:
        return -1
    if (parent_slot, parent_signature) != (slot, signature):
        return 0
    if wid != 16:
        return 1
    deadline, now = created+2*Q, saved_time+frame
    if deadline > MAX or now > MAX:
        return -1
    return int(now <= deadline)


def synthetic(f):
    stats = Counter()
    def trial(typ,wid,slot,parent_slot,signature,parent_signature,created,now,frame,ctrl=9,pt=4):
        rec = bytearray(264)
        rec[4:6] = bytes((typ,wid))
        rec[10] = ctrl
        struct.pack_into('<hHii',rec,158,pt,parent_slot,parent_signature,created)
        before=bytes(rec)
        cbuf=(C.c_ubyte*264).from_buffer(rec)
        got=f(cbuf,slot,signature & 0xffffffff,now & 0xffffffff,frame)
        expected=model(rec,slot,signature,now,frame)
        assert got == expected,(typ,wid,slot,parent_slot,signature,parent_signature,created,now,frame,got,expected)
        assert rec==before
        stats['comparisons']+=1
        stats[{1:'related',0:'unrelated',-1:'held'}[got]]+=1
        matched=(slot==parent_slot and signature==parent_signature)
        if typ==5 and wid==16 and slot<350 and frame<=MAX and matched:
            if created+2*Q > MAX:
                stats['deadline overflow']+=1
            if now+frame > MAX:
                stats['advanced clock overflow']+=1
            if created+2*Q==now+frame and got==1:
                stats['exact deadline']+=1
        if typ==5 and wid==16 and slot<350 and frame<=MAX and not matched and (created+2*Q>MAX or now+frame>MAX):
            assert got==0
            stats['unreached overflow']+=1

    # Crossing signed zero and both signed headroom boundaries.
    for created,frame,offset in product((MIN,MIN+1,-2*Q, -1,0,1,MAX-2*Q-1,MAX-2*Q,MAX-2*Q+1,MAX),
                                         (0,436,13107,MAX),(-2,-1,0,1,2)):
        now=created+2*Q-frame+offset
        if MIN<=now<=MAX:
            trial(5,16,3,3,-42,-42,created,now,frame)
    rng=random.Random(250)
    for _ in range(24000):
        typ=rng.choice((5,5,5,5,4,255))
        wid=rng.choice((0,7,16,16,16,29))
        slot=rng.choice((0,1,349,350))
        ps=rng.choice((slot,slot,slot,65535,0,1,349))
        sig=rng.choice((MIN,-1,0,42,MAX))
        parent_sig=rng.choice((sig,sig,sig,MIN,0,MAX))
        created=rng.choice((MIN,-2*Q,-1,0,MAX-2*Q,MAX-2*Q+1,MAX,rng.randint(MIN,MAX)))
        frame=rng.choice((0,436,13107,MAX,MAX+1))
        now=rng.choice((MIN,-1,0,MAX-13107,MAX-13107+1,MAX,rng.randint(MIN,MAX)))
        candidate=created+2*Q-frame+rng.choice((-1,0,1))
        if rng.randrange(2) and MIN<=candidate<=MAX:
            now=candidate
        trial(typ,wid,slot,ps,sig,parent_sig,created,now,frame,rng.choice((0,9)),rng.choice((-1,2,4,5)))
    assert all(stats[k]>0 for k in ('related','unrelated','held','deadline overflow','advanced clock overflow','exact deadline','unreached overflow'))
    print('Player weapon relation:', dict(stats))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('--source',type=Path)
    args=parser.parse_args()
    if args.source:
        source_probe(args.source)
    f=C.CDLL(str(args.library.resolve())).dms_d1_player_weapon_relation
    f.argtypes=[C.POINTER(C.c_ubyte),C.c_uint,C.c_ulong,C.c_ulong,C.c_ulong]
    f.restype=C.c_int
    synthetic(f)


if __name__=='__main__':
    main()
