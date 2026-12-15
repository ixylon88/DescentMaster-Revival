#!/usr/bin/env python3
"""Old/new C89 reader comparison for potential wall and explosion sounds."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import tempfile

from audit_d1_assets import archive_entries
from verify_d1_eclip_basics import fixture, REFERENCE
from verify_d1_sound_directory import check, run

NORMAL, ALT = 22408, 22658
ECLIP, ESTRIDE = 28656, 130
VCLIP, VSTRIDE = 22912, 82
TMAP, TSTRIDE = 1608, 26


def sound_safe(s, normal, alternate):
    if s < 0:
        return True
    if s >= len(normal):
        return False
    # Compare both paths, including the normal path when low-memory omits.
    p = normal[s]
    a = alternate[s]
    if p >= len(normal):
        return False
    if a == 255:
        return True
    return a < len(normal) and normal[a] < len(normal)


def oracle(data):
    normal = data[NORMAL:NORMAL+250]
    alternate = data[ALT:ALT+250]
    if any(250 <= a < 255 for a in alternate):
        return False
    textures, = struct.unpack_from('<I', data, 4)
    effects, = struct.unpack_from('<I', data, ECLIP-4)
    if textures > 800 or effects > 60:
        return False
    linked = {struct.unpack_from('<i', data, TMAP+TSTRIDE*t+22)[0]
              for t in range(textures)} - {-1}
    for e in linked:
        if not 0 <= e < effects:
            return False
        o = ECLIP+ESTRIDE*e
        s, = struct.unpack_from('<i', data, o+118)
        if not sound_safe(s, normal, alternate):
            return False
        dest, v = struct.unpack_from('<ii', data, o+102)
        if dest != -1:
            if not 0 <= v < 70:
                return False
            s, = struct.unpack_from('<h', data, VCLIP+VSTRIDE*v+16)
            if not sound_safe(s, normal, alternate):
                return False
    return True


def synthetic():
    data = fixture()
    # Two texture-linked effects share the last physical Vclip, regardless
    # of the declared Vclip count. Third effect and embedded sounds unused.
    struct.pack_into('<I', data, 4, 3)
    struct.pack_into('<I', data, ECLIP-4, 3)
    for i in range(3):
        o = ECLIP+ESTRIDE*i
        struct.pack_into('<hh', data, o+90, -1, -1)
        struct.pack_into('<iii', data, o+102, 2, 69, -1)
        struct.pack_into('<i', data, o+118, i*249 if i != 1 else 1)
        struct.pack_into('<h', data, o+16, 32767)
    for t in range(2):
        struct.pack_into('<i', data, TMAP+TSTRIDE*t+22, t)
    struct.pack_into('<ii', data, VCLIP+69*VSTRIDE, 1, 1)
    struct.pack_into('<h', data, VCLIP+69*VSTRIDE+16, 249)
    data[ALT:ALT+250] = bytes([255])*250
    data[NORMAL+1] = 249
    data[NORMAL+249] = 249
    data[ALT+1] = 249
    # No registered sounds; 249 is nevertheless inside the physical array.
    return data


def matrix(old, new, original, synthetic_case=False):
    data = bytearray(original)
    stats = Counter()
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'copy.pig'
        path.write_bytes(data)
        assert oracle(data) and run(old, path)[0]
        check(old, new, path, True, 'original', stats)

        def trial(label, *patches):
            undo = []
            with path.open('r+b') as f:
                for offset, fmt, value in patches:
                    raw = struct.pack(fmt, value)
                    undo.append((offset, bytes(data[offset:offset+len(raw)])))
                    data[offset:offset+len(raw)] = raw
                    f.seek(offset)
                    f.write(raw)
            try:
                check(old, new, path, oracle(data), label, stats)
            finally:
                with path.open('r+b') as f:
                    for offset, raw in reversed(undo):
                        data[offset:offset+len(raw)] = raw
                        f.seek(offset)
                        f.write(raw)

        for i in range(250):
            for value in (0, 97, 98, 249, 250, 254, 255):
                trial(('normal', i, value), (NORMAL+i, '<B', value))
            for value in (0, 249, 250, 254, 255):
                trial(('alternate', i, value), (ALT+i, '<B', value))
        for i in range(60):
            for value in (-2147483648, -2, -1, 0, 1, 249, 250, 255, 2147483647):
                trial(('Eclip sound', i, value), (ECLIP+ESTRIDE*i+118, '<i', value))
            # Embedded Vclip sound is a different, unconsumed field here.
            trial(('embedded sound', i), (ECLIP+ESTRIDE*i+16, '<h', 32767))
        for i in range(70):
            for value in (-32768, -2, -1, 0, 1, 249, 250, 255, 32767):
                trial(('Vclip sound', i, value), (VCLIP+VSTRIDE*i+16, '<h', value))

        if synthetic_case:
            es, vs = ECLIP+118, VCLIP+69*VSTRIDE+16
            for o, fmt in ((es, '<i'), (vs, '<h')):
                for s in (0, 1, 249):
                    for p in (0, 249, 250, 255):
                        # Distinct alternate ensures the second mapping
                        # does not inadvertently recheck S[s].
                        a = (s+1) % 250
                        for b in (0, 249, 250, 255):
                            trial(('both modes', o, s, p, a, b),
                                  (o, fmt, s), (NORMAL+s, '<B', p),
                                  (ALT+s, '<B', a), (NORMAL+a, '<B', b),
                                  (ALT+a, '<B', 255))
                        trial(('omit only low mode', o, s, p),
                              (o, fmt, s), (NORMAL+s, '<B', p),
                              (ALT+s, '<B', 255))
            # Removing one link cannot hide a shared Vclip consumer.
            trial('one source left', (TMAP+22, '<i', -1), (vs, '<h', 250))
            trial('no remaining source', (TMAP+22, '<i', -1),
                  (TMAP+TSTRIDE+22, '<i', -1), (vs, '<h', 250))
            trial('both nondestructible', (ECLIP+102, '<i', -1),
                  (ECLIP+ESTRIDE+102, '<i', -1), (vs, '<h', 250))
            trial('unlinked becomes linked', (TMAP+2*TSTRIDE+22, '<i', 2))
            # A direct wall effect with a paged Vclip but no linked texture
            # does not make a positional sound consumer reachable.
            trial('wall paging only', (ECLIP+2*ESTRIDE+90, '<h', 1),
                  (ECLIP+2*ESTRIDE+4, '<i', 1), (ECLIP+2*ESTRIDE+8, '<i', 1),
                  (TMAP+22, '<i', -1), (TMAP+TSTRIDE+22, '<i', -1),
                  (vs, '<h', 250))

        if path.read_bytes() != original or data != original:
            raise AssertionError('temporary copy changed')
    print(f'{sum(stats.values())} trials: {stats[True]} accepted, {stats[False]} rejected')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('baseline', type=Path)
    p.add_argument('reader', type=Path)
    p.add_argument('--archive', type=Path)
    args = p.parse_args()
    old, new = args.baseline.resolve(), args.reader.resolve()
    print('Synthetic PIG:')
    matrix(old, new, synthetic(), True)
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                print('Fingerprint-matched PIG:')
                matrix(old, new, data)
        if not matches or hashlib.sha256(args.archive.read_bytes()).digest() != before:
            raise AssertionError('missing reference or changed archive')
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')


if __name__ == '__main__':
    main()
