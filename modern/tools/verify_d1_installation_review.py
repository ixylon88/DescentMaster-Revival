#!/usr/bin/env python3
"""Run read-only installation edit reviews on synthetic/optional private copies."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import subprocess
import struct
import tempfile

from verify_d1_archive_edits import BASE, Patch, edit
from verify_d1_installation import (archive_groups, check_group, contents, header,
                                    hog, materialize_group, run as candidate)
from verify_d1_integrated_resources import valid_pig
from verify_d1_streaming_positions import fixture

MODES = ((0, True), (0, False), (1, False), (3, False), (7, False),
         (15, False), (23, False), (31, False))


def intent_values(intent):
    return (intent.groups, intent.lives, intent.energy, intent.shields,
            intent.primary, intent.secondary, intent.inventory, intent.vulcan,
            *intent.secondary_ammo, intent.cloak, intent.invulnerable, intent.laser)


def review(exe, source, staged, game, intent, patches, guarded=False):
    values = intent_values(intent)
    triples = [v for p in patches for v in (p.file_offset, p.original_value, p.new_value)]
    args = ([str(exe), '--review-installation', str(source), str(staged), str(game)]
            if staged is not None else
            [str(exe), '--review-installation-plan', str(source), str(game)])
    if guarded:
        args[1] = '--guarded-' + args[1][2:]
    p = subprocess.run(args+list(map(str, (*values,*triples))), capture_output=True, text=True)
    lines = p.stdout.splitlines()
    assert len(lines)==(4 if guarded else 3) and not p.stderr, 'invalid review diagnostic'
    scope = dict(item.split('=',1) for item in lines.pop(0).split()) if guarded else {}
    result = dict(item.split('=',1) for item in lines[0].split())
    result.update(line.split('=',1) for line in lines[1:])
    assert p.returncode == (3 if result['review']=='1' else 1)
    for phase in ('source','staged'):
        assert result[phase+'_pending'] == ('0' if result[phase]=='0' else '3')
    return {**result, **scope}


def expect(result, status, plan, output, checked, context, staged_status='0'):
    for key,value in (('review',status),('plan',plan),('output',output),
                      ('checked',checked),('context',context),('staged',staged_status)):
        assert result[key]==value, (key,result)
    if status=='1':
        assert result['source']=='1'


def compare_modes(exe, src, dst, game, data, stats, strict=True, reviewer=review):
    for groups,noop in MODES:
        intent,modified,patches=edit(data,groups,noop)
        dst.write_bytes(modified)
        plan=reviewer(exe,src,None,game,intent,patches)
        expect(plan,'1','1/0','0/0','1/0','0')
        actual=reviewer(exe,src,dst,game,intent,patches)
        if actual['review']=='1':
            expect(actual,'1','1/0','1/0','1/1','1','1')
            stats['incomplete reviewed copies']+=1
            stats['no-op copies' if noop else 'edited copies']+=1
        else:
            assert not strict
            assert actual['review']=='6' and actual['plan']=='1/0' and actual['output']=='1/0'
            assert actual['checked']=='1/1' and actual['context']=='1'
            stats['post-edit semantic holds']+=1
            stats['staged section: '+actual['staged_section']]+=1
        stats['plan reviews']+=1
        assert src.read_bytes()==data and dst.read_bytes()==modified


def negative_cases(exe,src,dst,game,data,stats,reviewer=review):
    intent,modified,patches=edit(data,31)
    dst.write_bytes(modified)
    for bad_plan in (patches[:-1], [patches[0],*patches], list(reversed(patches)),
                     [Patch(patches[0].file_offset,patches[0].original_value^1,patches[0].new_value),*patches[1:]]):
        r=reviewer(exe,src,dst,game,intent,bad_plan)
        expect(r,'4','1/5','0/0','1/0','0')
        stats['bad plans rejected']+=1
        assert dst.read_bytes()==modified
    for at in (len(modified)-1,0,5032,BASE+40):
        bad=bytearray(modified);bad[at]^=1
        dst.write_bytes(bad)
        r=reviewer(exe,src,dst,game,intent,patches)
        expect(r,'5','1/0','1/6','1/0','0')
        assert dst.read_bytes()==bad
        stats['bad outputs rejected']+=1
    for bad in (modified[:-1],modified+b'\0'):
        dst.write_bytes(bad)
        r=reviewer(exe,src,dst,game,intent,patches)
        expect(r,'5','1/0','1/6','1/0','0')
        assert dst.read_bytes()==bad
        stats['bad outputs rejected']+=1

    # A correct, independently requested raw laser byte may still
    # make the integrated candidate invalid. This demonstrates why
    # the byte comparison alone is not a safety gate.
    intent.laser=255
    bad=bytearray(modified);bad[BASE+42]=255
    plan=[Patch(i,a,b) for i,(a,b) in enumerate(zip(data,bad)) if a!=b]
    dst.write_bytes(bad)
    r=reviewer(exe,src,None,game,intent,plan)
    expect(r,'1','1/0','0/0','1/0','0')
    r=reviewer(exe,src,dst,game,intent,plan)
    expect(r,'6','1/0','1/0','1/1','1','2')
    assert r['staged_section']=='player weapon physical row',r
    stats['byte-perfect but resource-invalid copies held']+=1
    assert src.read_bytes()==data and dst.read_bytes()==bad
    # The public research APIs cannot prove physical distinctness;
    # at least reject the identical path string, even for a no-op.
    intent,_,patches=edit(data,0,True)
    r=reviewer(exe,src,src,game,intent,patches)
    expect(r,'2','0/0','0/0','0/0','0')
    stats['same path rejected']+=1

    # An unsupported source remains held even with a byte-exact
    # independent edit plan and corresponding staged output.
    for offset, value, section in ((-24, 1, 'nonzero session ID'),
                                   (-16, 0x00bada55, 'active robot painting'),
                                   (-4, 0x80000000, 'active Lunacy'),
                                   (-8, 0x00bada55, 'active Ghosty mode'),
                                   (-20, 0x00bada55, 'active rapid fire')):
        unsupported = bytearray(data)
        struct.pack_into('<I', unsupported, len(unsupported)+offset, value)
        request, output, plan = edit(bytes(unsupported), 31)
        src.write_bytes(unsupported)
        dst.write_bytes(output)
        for target in (None, dst):
            r = reviewer(exe, src, target, game, request, plan)
            expect(r, '3', '0/0', '0/0', '1/0', '0')
            assert r['source_section'] == section and r['source_pending'] == '3', r
            assert src.read_bytes() == unsupported and dst.read_bytes() == output
            stats['footer source holds before plan'] += 1
        src.write_bytes(data)

    # Requested but unavailable source / context.
    r=reviewer(exe,src,dst,game/'missing',intent,patches)
    expect(r,'3','0/0','0/0','0/0','0')
    stats['source context holds']+=1


def synthetic(exe,reviewer=review):
    stats=Counter()
    data,_,rdl,_,_,_=fixture()
    data=bytes(header(data))
    with tempfile.TemporaryDirectory() as temp:
        root=Path(temp);game=root/'game';game.mkdir()
        src=root/'source.sg0';dst=root/'staged.sg0'
        src.write_bytes(data)
        (game/'DESCENT.PIG').write_bytes(valid_pig())
        (game/'DESCENT.HOG').write_bytes(hog('LEVEL01.RDL',rdl))
        initial=contents(game)
        compare_modes(exe,src,dst,game,data,stats,reviewer=reviewer)
        negative_cases(exe,src,dst,game,data,stats,reviewer=reviewer)
        assert contents(game)==initial and src.read_bytes()==data
    print('Synthetic installation review:',dict(stats))


def file_digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''):
            h.update(block)
    return h.digest()


def reference(exe,archive,reviewer=review):
    initial=file_digest(archive)
    groups,saves=archive_groups(archive)
    stats=Counter()
    accepted=set()
    with tempfile.TemporaryDirectory() as temp:
        root=Path(temp);src=root/'source.sg0';dst=root/'staged.sg0'
        for group in groups.values():
            if 'descent.pig' not in group:
                continue
            stats['directories']+=1
            with tempfile.TemporaryDirectory(dir=root) as folder:
                game=Path(folder);materialize_group(game,group)
                for digest,data in saves.items():
                    src.write_bytes(data)
                    base=candidate(exe,src,game)
                    stats['source combinations']+=1
                    if base[5]!=1:
                        stats['source holds']+=1
                        continue
                    stats['accepted source combinations']+=1
                    accepted.add(digest)
                    compare_modes(exe,src,dst,game,data,stats,strict=False,reviewer=reviewer)
                    negative_cases(exe,src,dst,game,data,stats,reviewer=reviewer)
                check_group(game,group)
    stats['unique source saves']=len(saves)
    stats['unique saves with reviewed combinations']=len(accepted)
    assert file_digest(archive)==initial
    print('Private installation reviews (not gameplay or provenance):',dict(stats))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('--archive',type=Path)
    args=parser.parse_args()
    synthetic(args.exe.resolve())
    if args.archive:
        reference(args.exe.resolve(),args.archive)
