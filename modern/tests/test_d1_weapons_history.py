#!/usr/bin/env python3
"""Asset-free regression checks for the historical D1 supplement."""
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from extend_d1_weapons import (START, END, INTRO, PROVENANCE, bitmaps, changes,
                              merge_reference, packed_values, pig_records, text_weapons)


def rejected(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError('invalid input accepted')


def encode(text):
    def ror(x):
        return (x >> 1) | ((x & 1) << 7)
    return b'\n'.join(bytes(ror(ror(x) ^ 0xd3) for x in line)
                      for line in text.encode('ascii').split(b'\n'))


def entry(name, data):
    return name.ljust(13, b'\0') + struct.pack('<I', len(data)) + data


row = 'speed=1 2 3 4 5 strength=6 7 8 9 10 lifetime=3'
encoded = encode('$WEAPON '+row+'\n@$WEAPON '+row+'\n$WEAPON_UNUSED '+row+'\n')
hog = b'DHF'+entry(b'OTHER.TXT', b'x')+entry(b'BITMAPS.BIN', encoded)
assert bitmaps(hog) == encoded
rejected(bitmaps, hog[:-1])
rejected(bitmaps, hog+entry(b'BITMAPS.BIN', encoded))
rejected(bitmaps, b'DHF'+entry(b'OTHER.TXT', b'x'))
assert [r is None for r in text_weapons(encoded, True)] == [False, True, True]
assert [r is None for r in text_weapons(encoded, False)] == [False, False, True]
assert text_weapons(encoded, False)[0] == text_weapons(encoded, False)[1]
assert changes(text_weapons(encoded, True), text_weapons(encoded, True)) == []
rejected(text_weapons, encode('$WEAPON speed=1 2 3 4 5 lifetime=3'), False)

pig = bytearray(61754)
for offset, count in zip((4,38440,53024,57828,61282,61750),(584,24,500,30,28,78)):
    struct.pack_into('<I', pig, offset, count)
record = 57832
struct.pack_into('<5i', pig, record+45, *(65536*i for i in range(6,11)))
struct.pack_into('<5i', pig, record+65, *(65536*i for i in range(1,6)))
struct.pack_into('<i', pig, record+105, 3*65536)
assert len(pig_records(pig)) == 30
assert packed_values(pig_records(pig)[0]) == text_weapons(encoded, False)[0]
struct.pack_into('<I', pig, 57828, 29)
rejected(pig_records, pig)
rejected(pig_records, pig[:20])

section = START+'\n\n## Historical example\n\n'+END+'\n'
baseline = '# WEAPONS\n\n'+INTRO+' baseline.\n\n'+PROVENANCE+'\n'
merged = merge_reference(baseline, section)
assert merge_reference(merged, section) == merged
assert merged.count(START) == merged.count(END) == 1
assert 'additional historical D1 releases' in merged
rejected(merge_reference, baseline, 'invalid section')
rejected(merge_reference, merged+START, section)
rejected(merge_reference, baseline.replace(PROVENANCE, ''), section)

print('PASS: historical D1 HOG parsing, declaration semantics, packed bounds and idempotent merge')
