#!/usr/bin/env python3
"""Compare the native handle-bound review with the previous path-based route."""
import argparse
from collections import Counter
import os
from pathlib import Path
import tempfile

from verify_d1_archive_edits import edit
from verify_d1_installation import header, hog, contents
from verify_d1_installation_review import review, synthetic, reference
from verify_d1_integrated_resources import valid_pig
from verify_d1_streaming_positions import fixture


def differential(stats):
    def compare(exe, source, staged, game, intent, patches):
        old = review(exe, source, staged, game, intent, patches)
        new = review(exe, source, staged, game, intent, patches, guarded=True)
        counters = {k: int(new.pop(k)) for k in ('scope','opened','missing','reused')}
        if staged == source:
            assert counters == {'scope':2,'opened':0,'missing':0,'reused':0}
            assert new['review']=='0' and old['review']=='2'
            new['review']='2'
            stats['identical path holds']+=1
        else:
            assert counters['scope']==1, counters
            assert counters['opened'] <= 7
            stats['stable observed reviews']+=1
            stats['data streams opened']+=counters['opened']
            stats['cached absent paths']+=counters['missing']
            stats['stream reuses']+=counters['reused']
        assert old==new, (old,new)
        stats['identical review reports']+=1
        return new
    return compare


def dependencies(exe, compare):
    raw,_,rdl,_,_,_=fixture()
    data=bytes(header(raw,1,b'CUSTOM'))
    intent,modified,patches=edit(data,0,True)
    with tempfile.TemporaryDirectory() as temp:
        root=Path(temp);game=root/'game';game.mkdir()
        src=root/'source.sg0';dst=root/'staged.sg0'
        src.write_bytes(data);dst.write_bytes(modified)
        (game/'DESCENT.PIG').write_bytes(valid_pig())
        (game/'CUSTOM.MSN').write_text(
            'name = Fixture\ntype = normal\nnum_levels = 1\nROOM.RDL\nhog = ALT.HOG\n',
            encoding='ascii')
        alternate=game/'ALT.HOG'
        base=game/'DESCENT.HOG'
        loose=game/'ROOM.RDL'
        base.write_bytes(hog('ROOM.RDL',rdl))
        alternate.write_bytes(hog('OTHER.RDL',rdl))
        for expected_open,expected_missing in ((6,1),(5,1),(5,0)):
            before=contents(game)
            guarded=review(exe,src,dst,game,intent,patches,guarded=True)
            assert guarded['scope']=='1' and guarded['review']=='1'
            assert int(guarded['opened'])==expected_open and int(guarded['missing'])==expected_missing
            assert int(guarded['reused'])>0
            compare(exe,src,dst,game,intent,patches)
            assert before==contents(game) and src.read_bytes()==dst.read_bytes()==data
            if expected_open==6: alternate.write_bytes(hog('ROOM.RDL',rdl))
            elif expected_missing: loose.write_bytes(rdl)
        # Physical alias, unlike a distinct no-op copy, fails before parsing.
        dst.unlink();os.link(src,dst)
        a=review(exe,src,dst,game,intent,patches,guarded=True)
        assert a['scope']=='4' and a['review']=='0' and a['checked']=='0/0'
        alias=str(root)+os.sep+'.'+os.sep+src.name
        a=review(exe,src,alias,game,intent,patches,guarded=True)
        assert a['scope']=='4' and a['review']=='0' and a['checked']=='0/0'
        assert src.read_bytes()==dst.read_bytes()==data
        print('Dependency tests: 3 routes, 2 physical aliases held')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('--archive',type=Path)
    args=parser.parse_args()
    exe=args.exe.resolve()
    stats=Counter()
    compare=differential(stats)
    synthetic(exe,reviewer=compare)
    dependencies(exe,compare)
    print('Synthetic differential:',dict(stats))
    if args.archive:
        stats.clear()
        reference(exe,args.archive,reviewer=compare)
        print('Private aggregate differential:',dict(stats))
