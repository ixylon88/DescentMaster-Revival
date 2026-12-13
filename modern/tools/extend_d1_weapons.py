#!/usr/bin/env python3
"""Extend WEAPONS.md with independently checked historical D1 edition data.

Run from an extracted private corpus or the original 7z archives. No game
assets, executable strings, or decoded BITMAPS text are written or published.
The existing five-edition generator supplies the baseline reference tables.
"""
import argparse
from decimal import Decimal
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import entries, hog_status

START = '<!-- BEGIN D1 HISTORICAL WEAPON COMPARISON -->'
END = '<!-- END D1 HISTORICAL WEAPON COMPARISON -->'
INTRO = 'Independent, read-only comparison of **five game editions**,'
EXTENDED = ('Independent, read-only comparison of **five baseline game editions** '
            'and additional historical D1 releases,')
PROVENANCE = '## Provenance and limitations'
HISTORY_HEADING = '## D1 historical edition cross-check (examined releases)'
FIELDS = ('speed', 'damage', 'homing', 'lifetime', 'radius', 'bounce')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def selected(path, names):
    result = {}
    for name, data in entries(path):
        if name in names:
            if name in result:
                raise ValueError(f'duplicate archive member: {name}')
            result[name] = data
    if set(result) != set(names):
        raise ValueError(f'missing selected assets: {set(names) - set(result)}')
    return result


def bitmaps(hog):
    if not hog_status(hog).startswith('OK'):
        raise ValueError('malformed HOG')
    pos, result = 3, None
    while pos < len(hog):
        name = hog[pos:pos+13].split(b'\0', 1)[0].lower()
        size = struct.unpack_from('<I', hog, pos+13)[0]
        pos += 17
        if name == b'bitmaps.bin':
            if result is not None:
                raise ValueError('duplicate BITMAPS.BIN')
            result = hog[pos:pos+size]
        pos += size
    if result is None:
        raise ValueError('missing BITMAPS.BIN')
    return result


def text_weapons(encoded, shareware):
    def rol(x):
        return ((x << 1) & 255) | (x >> 7)
    # Preserve the original LF delimiters; don't interpret other encoded
    # byte values as line endings. Decode only in memory.
    text = '\n'.join(bytes(rol(rol(x) ^ 0xd3) for x in line).decode('latin1')
                     for line in encoded.split(b'\n'))
    rows = []
    for line in text.splitlines():
        tokens = line.split()
        if not tokens or tokens[0] not in ('$WEAPON', '@$WEAPON', '$WEAPON_UNUSED'):
            continue
        tag = tokens[0]
        if tag == '$WEAPON_UNUSED' or (shareware and tag.startswith('@')):
            rows.append(None)
            continue
        def field(key, count=1, default=None):
            found = [i for i, t in enumerate(tokens) if t.startswith(key+'=')]
            if not found and default is not None:
                return (Decimal(default),)
            if len(found) != 1 or found[0]+count > len(tokens):
                raise ValueError(f'missing or ambiguous {key}')
            i = found[0]
            return tuple(Decimal(x) for x in [tokens[i].split('=', 1)[1]] + tokens[i+1:i+count])
        rows.append((field('speed', 5), field('strength', 5), field('homing', default='0'),
                     field('lifetime'), field('damage_radius', default='0'), field('bounce', default='0')))
    return rows


def pig_records(data):
    # Known packed Registered/Saturn table boundaries, as established in
    # generate_weapons.py and D1_PIG_METADATA.md. Do not infer a layout
    # by searching for a matching count in an unsupported PIG.
    if len(data) < 61754:
        raise ValueError('short PIG metadata')
    if tuple(struct.unpack_from('<I', data, i)[0] for i in
             (4, 38440, 53024, 57828, 61282, 61750)) != (584, 24, 500, 30, 28, 78):
        raise ValueError('unverified packed PIG metadata')
    return [data[57832+i*115:57832+(i+1)*115] for i in range(30)]


def packed_values(record):
    # Same packed offsets and selected fields as the baseline weapon schema.
    def fixed(offset, count):
        return tuple(Decimal(x)/65536 for x in struct.unpack_from('<'+'i'*count, record, offset))
    return (fixed(65, 5), fixed(45, 5), (Decimal(record[19]),), fixed(105, 1),
            fixed(109, 1), (Decimal(record[18]),))


def fmt(values):
    def number(x):
        return format(x.normalize(), 'f')
    if len(values) == 5 and len(set(values)) == 1:
        return number(values[0])+' (all)'
    return '/'.join(number(x) for x in values)


def changes(a, b):
    if len(a) != len(b):
        raise ValueError('cannot compare differing slot counts')
    return [(i, field, fmt(x), fmt(y)) for i, (r, s) in enumerate(zip(a,b))
            if r is not None and s is not None
            for field, x, y in zip(FIELDS,r,s) if x != y]


def table(lines, headers, rows):
    lines.extend(['| '+' | '.join(headers)+' |', '| '+' | '.join('---' for _ in headers)+' |'])
    lines.extend('| '+' | '.join(map(str, row))+' |' for row in rows)
    lines.append('')


def build(shareware, registered, saturn, anniversary, reference):
    sw = selected(shareware, [f'DEMO1{i}/DESCENT.HOG' for i in range(5)] +
                  [f'DEMO1{i}/DESCENT.PIG' for i in range(5)])
    reg = selected(registered, ['Descent v1.0/DESCENT.HOG'] +
                   [f'Descent v{v}/DESCENT.PIG' for v in ('1.0','1.4','1.4a')])
    sat = selected(saturn, ['DESCENT.PIG'])['DESCENT.PIG']
    ann = selected(anniversary, ['DESCENT.PIG'])['DESCENT.PIG']
    late = selected(reference, ['DESCENT.PIG'])['DESCENT.PIG']
    swbins = [bitmaps(sw[f'DEMO1{i}/DESCENT.HOG']) for i in range(5)]
    if any(b != swbins[0] for b in swbins[:4]):
        raise ValueError('Shareware 1.0-1.3 BITMAPS identity changed')
    if any(p != late for p in [reg['Descent v1.4/DESCENT.PIG'], reg['Descent v1.4a/DESCENT.PIG'], ann]):
        raise ValueError('Registered PIG identity changed')
    early = bitmaps(reg['Descent v1.0/DESCENT.HOG'])
    sw_rows = [text_weapons(b, True) for b in swbins]
    early_rows = text_weapons(early, False)
    late_records, sat_records = pig_records(late), pig_records(sat)
    if any(len(r) != 28 or [i for i, x in enumerate(r) if x is None] != [7,13,14,18,26] for r in sw_rows):
        raise ValueError('unverified Shareware weapon layout')
    if len(early_rows) != 30 or [i for i,x in enumerate(early_rows) if x is None] != [7]:
        raise ValueError('unverified Registered 1.0 weapon layout')
    late_rows = [packed_values(r) if i != 7 else None for i,r in enumerate(late_records)]
    sat_rows = [packed_values(r) if i != 7 else None for i,r in enumerate(sat_records)]
    if any(late_records[7]) or any(sat_records[7]):
        # Unused packed record may have nonzero sentinel/padding bytes. The
        # six displayed physics fields must nevertheless remain zero.
        if any(x for row in (packed_values(late_records[7]), packed_values(sat_records[7])) for field in row for x in field):
            raise ValueError('unexpected configured slot 7')
    changed = [i for i,(a,b) in enumerate(zip(late_records,sat_records)) if a != b]
    delta = changes(early_rows, late_rows)
    sat_delta = changes(sat_rows, late_rows)
    if changed != [14,28,29] or [i for i,_,_,_ in sat_delta] != changed:
        raise ValueError('unexpected Saturn weapon differences')
    if any(a[:45] != b[:45] or a[65:] != b[65:] for a,b in zip(late_records,sat_records)):
        raise ValueError('Saturn difference outside strength fields')
    lines = [START, '', HISTORY_HEADING, '',
             'The five baseline tables remain unchanged. This supplement extends D1 coverage',
             'to Shareware 1.1/1.2/1.3, Registered 1.0/1.4/1.4a, Anniversary Edition',
             'and Destination Saturn. Resource identity is not executable identity or save compatibility.', '',
             '### Shareware 1.0-1.4', '',
             'The weapon declarations are in BITMAPS.BIN inside each HOG, not in the early PIG.',
             'The full encoded BITMAPS.BIN is byte-identical across 1.0, 1.1, 1.2 and 1.3.',
             'Their 28 slots (23 configured) therefore share the baseline 1.0 weapon table.',
             'The 1.4 table differs; its values remain in the baseline comparison above.', '',]
    table(lines, ('Edition','HOG bytes','HOG SHA-256','BITMAPS.BIN SHA-256','PIG SHA-256'),
          [(f'Shareware 1.{i}',len(sw[f'DEMO1{i}/DESCENT.HOG']),sha(sw[f'DEMO1{i}/DESCENT.HOG']),sha(swbins[i]),sha(sw[f'DEMO1{i}/DESCENT.PIG'])) for i in range(5)])
    lines.extend(['Compared displayed Shareware 1.0 -> 1.4 fields:', ''])
    table(lines, ('Projectile ID','Field','1.0-1.3','1.4'), changes(sw_rows[0],sw_rows[4]))
    lines.extend(['### Registered 1.0, later Registered releases and Saturn', '',
                  'Registered 1.0 has an early graphics/audio PIG and a 30-declaration weapon',
                  'table in BITMAPS.BIN in its HOG. The published BMREAD.C consumes a slot for',
                  'WEAPON_UNUSED and treats @ declarations as Registered-only, not unused.',
                  'There are 29 configured declarations in Registered mode. This interprets',
                  'the table using published source rules; the 1.0 executable was not disassembled.', '',
                  'Registered 1.4, 1.4a, Anniversary and 1.5 have byte-identical full PIGs.',
                  'The 1.5 packed weapon table above therefore also describes their resource data.',
                  'Saturn uses the same bounded 30 x 115-byte layout, but is not byte-identical.', '',])
    table(lines, ('Edition','Source','Bytes','SHA-256'), [
        ('Registered 1.0','HOG / BITMAPS.BIN',len(early),sha(early)),
        ('Registered 1.0','DESCENT.HOG',len(reg['Descent v1.0/DESCENT.HOG']),sha(reg['Descent v1.0/DESCENT.HOG'])),
        ('Registered 1.0','DESCENT.PIG',len(reg['Descent v1.0/DESCENT.PIG']),sha(reg['Descent v1.0/DESCENT.PIG'])),
        *[(f'Registered {v}','DESCENT.PIG',len(late),sha(late)) for v in ('1.4','1.4a')],
        ('Anniversary Edition','DESCENT.PIG',len(ann),sha(ann)),
        ('Registered 1.5','DESCENT.PIG',len(late),sha(late)),
        ('Destination Saturn','DESCENT.PIG',len(sat),sha(sat)),
        ('Registered 1.4-1.5 / Anniversary','packed weapon table',3450,sha(b''.join(late_records))),
        ('Destination Saturn','packed weapon table',3450,sha(b''.join(sat_records))),])
    lines.extend(['The six displayed physics fields (speed, damage, homing, lifetime, radius,',
                  'bounce) were compared for every one of the 29 configured early Registered',
                  'declarations against the later packed table. Fields not listed below agree',
                  'in this comparison; slot 7 is unused in both. Other fields and runtime',
                  'behavior are not established by this text-to-binary comparison.', ''])
    table(lines, ('Projectile ID','Field','Registered 1.0','Registered 1.4-1.5 / Anniversary'), delta)
    lines.extend(['For Saturn the entire 3,450-byte weapon table was compared record by record.',
                  'All differences are confined to the five strength integers of IDs 14, 28, 29.',
                  'The other 27 packed records are byte-identical to the later Registered table.', ''])
    table(lines, ('Projectile ID','Field','Destination Saturn','Registered 1.4-1.5 / Anniversary'), sat_delta)
    lines.extend(['In particular, do not infer that a shared DGSS or RLPD version identifies',
                  'one exact resource set. Conversely, identical PIG or BITMAPS bytes do not',
                  'prove identical executable behavior. The D2 tables are unaffected.', '',
                  'Sources: [BMREAD.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BMREAD.C)',
                  'and the existing [BM.C](https://github.com/videogamepreservation/descent/blob/master/MAIN/BM.C) packed layout.', '', END, ''])
    return '\n'.join(lines)


def merge_reference(markdown, section):
    if not section.startswith(START+'\n') or not section.rstrip().endswith(END) or not section.isascii():
        raise ValueError('invalid generated historical section')
    if START in markdown or END in markdown:
        if markdown.count(START) != 1 or markdown.count(END) != 1:
            raise ValueError('ambiguous history section')
        a, b = markdown.index(START), markdown.index(END)+len(END)
        if a >= b:
            raise ValueError('reversed history markers')
        markdown = markdown[:a]+markdown[b:].lstrip('\n')
    if markdown.count(PROVENANCE) != 1:
        raise ValueError('missing baseline provenance heading')
    markdown = markdown.replace(INTRO, EXTENDED, 1)
    return markdown.replace(PROVENANCE, section.rstrip()+'\n\n'+PROVENANCE, 1)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('shareware','registered','saturn','anniversary','reference'):
        p.add_argument('--'+name, type=Path, required=True)
    p.add_argument('--weapons', type=Path, help='merge generated section into existing WEAPONS.md')
    p.add_argument('--check', action='store_true', help='compare existing WEAPONS.md without writing')
    a = p.parse_args()
    paths = [a.shareware,a.registered,a.saturn,a.anniversary,a.reference]
    hashes = {x:sha(x.read_bytes()) for x in paths if x.is_file()}
    section = build(*paths)
    if any(sha(x.read_bytes()) != h for x,h in hashes.items()):
        raise ValueError('input archive changed')
    if a.weapons:
        before = a.weapons.read_text(encoding='ascii')
        after = merge_reference(before, section)
        if a.check:
            if before != after:
                raise ValueError('historical weapon section is stale')
        else:
            a.weapons.write_text(after, encoding='ascii', newline='\n')
    elif a.check:
        p.error('--check requires --weapons')
    else:
        print(section, end='')


if __name__ == '__main__':
    main()
