#!/usr/bin/env python3
"""Research-only fixed-point timeline and anonymized DGSS v7 snapshot audit."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import random
import re
import struct
import tempfile

from audit_d1_assets import archive_entries
from inspect_d1_layout import Cursor, FIXED_END, probe
from inspect_d1_normal_profile import code_object, disassemble
from verify_d1_life_death import check_static

Q = 65536


def wall_count(t):
    """Integer-count producer for an elapsed raw clock in [0,Q]."""
    return (32 * ((t * t) // Q)) // Q


def wall_size(e):
    return 0x48000 + (2 * 0x48000 * e) // 32


def wall_offset(e):
    return wall_size(e) * (32 - e) // 32


def death_controls(t, size):
    remaining = max(0, 2 * Q - t)
    return (remaining // 4, remaining // 2, remaining // 3,
            size + min(8 * t, 20 * Q), t > 2 * Q)


def arithmetic():
    counts = [wall_count(t) for t in range(Q + 1)]
    # Independent direct real-rational floor: the double floor is exact
    # here because 32 divides the fixed-point unit.
    assert counts == [32 * t * t // (Q * Q) for t in range(Q + 1)]
    assert counts[0] == 0 and counts[-1] == 32
    assert all(0 <= b-a <= 1 for a, b in zip(counts, counts[1:]))
    times = [counts.index(i) for i in range(1, 33)]
    assert all(counts[t - 1] == i - 1 and counts[t] == i
               for i, t in enumerate(times, 1))
    rng = random.Random(54)
    for _ in range(1000):
        t = 0
        emitted = []
        while t < Q:
            next_t = min(Q, t + rng.randrange(1, Q // 5 + 1))
            emitted.extend(range(wall_count(t), wall_count(next_t)))
            t = next_t
        assert emitted == list(range(32))
        assert [e for e in emitted if e % 4 == 0] == list(range(0, 32, 4))
    for e in range(32):
        assert wall_size(e) == (32 + 2*e) * 9216
        assert wall_offset(e) == (32 + 2*e) * (32-e) * 288
    for t in (0, 1, 2*Q-1, 2*Q, 2*Q+1, 5*Q//2, 5*Q//2+1, 5*Q):
        x, y, z, d, exploded = death_controls(t, Q)
        assert 0 <= x <= Q//2 and 0 <= y <= Q and 0 <= z <= 2*Q//3
        assert Q <= d <= 21*Q and exploded == (t > 2*Q)
    assert death_controls(2*Q,Q) == (0,0,0,17*Q,False)
    assert death_controls(2*Q+1,Q)[4]
    print('Timeline: 65537 raw wall clocks, 32 count crossings, 1000 frame partitions,'
          ' 32 size/offset pairs, 8 death boundary samples; PASS')
    print('Wall normal-offset maximum (raw):', max(map(wall_offset,range(32))))


def figure(path):
    """Deterministic teaching graph, no external assets or measured trajectories."""
    from xml.sax.saxutils import escape
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1120 790" width="1120" height="790">',
           '<rect width="1120" height="790" fill="#f5f7fa"/>',
           '<g font-family="DejaVu Sans, sans-serif" fill="#25384b">']
    def label(x,y,value,sz=14,color='#25384b',anchor='start',weight='normal'):
        svg.append(f'<text x="{x}" y="{y}" font-size="{sz}" fill="{color}" text-anchor="{anchor}" font-weight="{weight}">{escape(str(value))}</text>')
    def line(x1,y1,x2,y2,color='#b5c3d0',width=1,dash=''):
        svg.append(f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" stroke="{color}" stroke-width="{width}"'+(f' stroke-dasharray="{dash}"' if dash else '')+'/>')
    def panel(x,y,title,sub,xmax,ymax,xticks,yticks,xlabel,ylabel):
        svg.append(f'<rect x="{x}" y="{y}" width="536" height="329" rx="15" fill="white" stroke="#d1dde6"/>')
        label(x+18,y+29,title,20,weight='bold')
        label(x+18,y+51,sub,13)
        left,top,w,h=x+61,y+83,449,168
        def xy(a,b): return left+w*a/xmax,top+h*(1-b/ymax)
        for v in yticks:
            _,yy=xy(0,v); line(left,yy,left+w,yy); label(left-10,yy+5,f'{v:g}',12,anchor='end')
        for v in xticks:
            xx,_=xy(v,0); line(xx,top,xx,top+h,'#e4ebf1'); label(xx,top+h+19,f'{v:g}',12,anchor='middle')
        line(left,top,left,top+h,'#526b7e',1.4); line(left,top+h,left+w,top+h,'#526b7e',1.4)
        label(left,top-8,ylabel,12); label(left+w,top+h+39,xlabel,12,anchor='end')
        return xy
    def curve(xy,points,color,width=3,dash=''):
        coords=' '.join(f'{a:.2f},{b:.2f}' for a,b in (xy(x,y) for x,y in points))
        svg.append(f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linejoin="round" stroke-linecap="round"'+(f' stroke-dasharray="{dash}"' if dash else '')+'/>')
    def legend(x,y,color,word):
        line(x,y-5,x+25,y-5,color,3); label(x+31,y,word,12)
    blue,green,orange='#2369ae','#14815a','#c87517'
    label(24,37,'Zwei verschiedene Explosions-Zeitgeber in Descent I',26,weight='bold')
    label(24,62,'Quellcodebasierte Sollwerte (16.16-Festkomma), keine Laufzeitmessung',14)
    xy=panel(16,82,'Spielertod: Rotation','Schrumpfende Rotationsvorgaben bis 2 s',3,1,[0,1,2,3],[0,.25,.5,.75,1],'Zeit [s]','roher Fixwert / 65536')
    for j,c in enumerate((blue,orange,green)):
        curve(xy,[(t/Q,death_controls(t,0)[j]/Q) for t in (0,Q//2,Q,3*Q//2,2*Q,3*Q)],c)
    xx,yy=xy(2,0); line(xx,yy,xx,yy-168,'#687c8e',1.5,'5 4')
    legend(85,393,blue,'x: /4'); legend(211,393,orange,'y: /2'); legend(342,393,green,'z: /3')
    xy=panel(568,82,'Spielertod: Kameraziel','Zielabstand abzüglich der Schiffsgröße',3,24,[0,1,2,2.5,3],[0,8,16,24],'Zeit [s]','Abstand [Einheiten]')
    curve(xy,[(0,0),(2.5,20),(3,20)],blue)
    xx,yy=xy(2,0); line(xx,yy,xx,yy-168,'#687c8e',1.5,'5 4')
    label(616,393,'Explosion strikt nach 2 s; Ziel bei 2,5 s gesättigt.',12)
    xy=panel(16,431,'Wand: Anzahl der Feuerbälle','32 Erzeugungsversuche in einer Sekunde',1,32,[0,.25,.5,.75,1],[0,8,16,24,32],'Zeit [s]','kumulierte Anzahl')
    ticks=[(0,0)]; last=0
    for t in range(1,Q+1):
        n=wall_count(t)
        if n!=last:
            ticks.extend(((t/Q,last),(t/Q,n))); last=n
    curve(xy,ticks,blue)
    xx,yy=xy(.75,0); line(xx,yy,xx,yy-168,'#687c8e',1.5,'5 4')
    label(72,741,'8 mit Schaden; Texturwechsel strikt nach 0,75 s.',12)
    xy=panel(568,431,'Wand: Größe und Normalversatz','Versatz erreicht sein Maximum bei e = 8',31,14,[0,8,16,24,31],[0,4,8,12,14],'Feuerballindex e','Einheiten')
    curve(xy,[(e,wall_size(e)/Q) for e in range(32)],orange)
    curve(xy,[(e,wall_offset(e)/Q) for e in range(32)],green)
    xx,yy=xy(8,wall_offset(8)/Q); svg.append(f'<circle cx="{xx:.2f}" cy="{yy:.2f}" r="5" fill="{green}" stroke="white" stroke-width="2"/>')
    label(xx+10,yy-10,'5,0625',12,green)
    legend(630,741,orange,'Größe'); legend(810,741,green,'Normalversatz')
    svg.append('</g></svg>')
    path.write_text('\n'.join(svg)+'\n',encoding='utf-8')


def snapshot(archive):
    seen = set()
    stats = Counter({'local ghost': 0, 'local pending death': 0,
                     'local CT_NONE': 0, 'local camera': 0, 'local exploding': 0})
    for _, data in archive_entries(archive, lambda n: bool(re.search(r'\.sg[0-9]$', n, re.I))):
        digest = hashlib.sha256(data).digest()
        if digest in seen:
            continue
        seen.add(digest)
        match = probe(data)
        if len(match) != 1 or match[0] is None:
            continue
        cur = Cursor(data, FIXED_END)
        count, start = cur.counted(350, 264)
        player, = struct.unpack_from('<I', data, 0x13BD+16)
        if player >= count:
            stats['out of range local index'] += 1
            continue
        rec = data[start+264*player:start+264*(player+1)]
        stats['exact candidate layouts'] += 1
        stats['local ghost'] += rec[4] == 12
        stats['local pending death'] += bool(rec[13] & 2)
        stats['local CT_NONE'] += rec[10] == 0
        stats['local exploding'] += bool(rec[13] & 1)
        stats['local camera'] += rec[4] == 6
        stats['local player'] += rec[4] == 4
        walls, wall_start = cur.counted(175, 24)
        stats['wall records'] += walls
        for i in range(walls):
            w = data[wall_start+24*i:wall_start+24*(i+1)]
            stats['blasted wall sides'] += bool(w[17] & 1)
    assert stats['exact candidate layouts']
    print('Reference snapshot (candidate layout only):', dict(stats))


# Filled with code-object-relative instruction checks; no executable bytes.
ANCHORS = (
    (0xd48c,0xd60f,{0xd495:'0x4e44,0x0',0xd4b9:'sub ebp,ebx',
     0xd4fa:'0x6',0xd50a:'0xffffffff',0xd52c:'0x20000',
     0xd543:'sar eax,0x2',0xd54c:'[edx+0x82]',
     0xd566:'sar eax,1',0xd56e:'[edx+0x86]',
     0xd581:'0x3',0xd58b:'idiv ebx',0xd593:'[edx+0x8a]',
     0xd599:'ebp*8',0xd5a0:'0x140000',0xd5b2:'[edx+0x42]',
     0xd5b5:'add eax,ebx',0xd5c4:'call 0xd2bc',
     0xd5f1:'call 0x6753e',0xd5f6:'cmp ebp,0x20000',
     0xd5fc:'jle 0xd6e1',0xd602:'0x4e4c,0x0'}),
    (0xd663,0xd6e1,{0xd66d:'0x4e4c',0xd673:'call 0x2ada0',
     0xd6b8:'call 0x17004',0xd6c4:'call 0x17df8',
     0xd6ce:'[eax+0xc],0x0',0xd6d5:'[eax+0x4],0xc',
     0xd6d9:'and bh,0xfd'}),
    (0x17004,0x170a0,{0x1701b:'[esi+0x42]',0x1701e:'call 0x17cf0',
     0x17025:'0x108',0x17037:'idiv ebp',0x1703a:'push 0x960000',
     0x1703f:'push 0x280000',0x1704b:'push 0x320000',
     0x1705a:'call 0x16b40',0x17067:'call 0xfd8c',
     0x17070:'je 0x17098'}),
    (0x18270,0x183b8,{0x18274:'0x10000',0x18287:'idiv ebx',
     0x1829a:'add ecx,eax',0x182a4:'jle 0x182ac',
     0x182b0:'0xc000',0x182ba:'jle 0x1832d',
     0x18328:'call 0x2815c',0x1834c:'imul edx',0x1834e:'shrd eax,edx,0x10',
     0x18358:'imul edx',0x1835a:'shrd eax,edx,0x10',
     0x1835e:'shl eax,0x5',0x18361:'sar eax,0x10',
     0x18372:'shl ecx,0x5',0x18375:'sar ecx,0x10',
     0x18378:'0x90000',0x183a5:'0x20'}),
    (0x18410,0x184e6,{0x18410:'call 0x67b4d',0x18427:'call 0x67b4d',
     0x1843f:'sar eax,0x5',0x1844d:'0x48000',
     0x1845a:'imul eax,esi',0x18467:'sar eax,0x5',
     0x1847b:'test ah,0x3',0x1847e:'je 0x18492',
     0x18480:'push 0xffffffff',0x18482:'push 0x0',
     0x18484:'push 0x0',0x1848e:'push 0x0',
     0x18492:'push 0xffffffff',0x18494:'push 0x320000',
     0x18499:'push 0x140000',0x184a6:'push 0x40000',
     0x184b6:'push 0x2',0x184bb:'xor eax,eax',
     0x184bd:'call 0x16b40',0x184ce:'0x90000',0x184d4:'dec edi',
     0x184d5:'inc eax'}),
    (0x16bee,0x16c56,{0x16bee:'[esp+0x74]',0x16bf4:'shl eax,0x5',
     0x16bf7:'add eax,edx',0x16bf9:'shl eax,0x3',0x16bfc:'[esp+0x38]',0x16c25:'cmp ah,0x2',0x16c28:'jne 0x16ed4',
     0x16c2e:'[esp+0x38]',0x16c32:'[eax+0xb4198],0x2',
     0x16c3b:'[eax+0xb4199]',0x16c41:'[ebp+0x5]'}),
)


def static(archive, objdump, inspect):
    seen = set()
    for _, data in archive_entries(archive, lambda n: n.lower().endswith('.exe')):
        digest = hashlib.sha256(data).digest()
        if digest in seen or not check_static(data, objdump):
            continue
        seen.add(digest)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'code.bin'
            path.write_bytes(code_object(data)[3])
            if inspect:
                listing = disassemble(path, objdump)
                lines = listing.splitlines()
                for i, line in enumerate(lines):
                    if re.search(r'\b(?:0x960000|0x48000|0x17004)\b', line):
                        print('\n'.join(lines[max(0,i-12):i+13]))
                for lo,hi in ((0xd480,0xd740),(0x17004,0x170a0),(0x18270,0x18510),(0x16c1b,0x16c56)):
                    print(disassemble(path,objdump,lo,hi))
                continue
            for lo, hi, checks in ANCHORS:
                listing = {}
                for line in disassemble(path,objdump,lo,hi).splitlines():
                    fields = line.split('\t')
                    if len(fields) >= 3 and fields[0].strip().endswith(':'):
                        listing[int(fields[0].strip()[:-1],16)] = ' '.join(fields[2].split())
                for at, part in checks.items():
                    assert part in listing.get(at,''), (hex(at),part)
    assert seen
    print('Distinct matching executables:',len(seen),'new static anchors:',sum(len(x[2]) for x in ANCHORS))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archive',type=Path)
    parser.add_argument('--figure',type=Path)
    parser.add_argument('--objdump',default='objdump')
    parser.add_argument('--inspect',action='store_true',help='local discovery disassembly; do not publish')
    args = parser.parse_args()
    arithmetic()
    if args.figure:
        figure(args.figure)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        snapshot(args.archive)
        static(args.archive,args.objdump,args.inspect)
        assert hashlib.sha256(args.archive.read_bytes()).digest()==before
        print('Archive unchanged')


if __name__ == '__main__':
    main()
