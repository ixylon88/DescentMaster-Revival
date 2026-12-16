#!/usr/bin/env python3
"""Inventory private game archives and run the C89 v7 position diagnostic.

Explicit installation roots are supplied by the maintainer. All paths and
archive members stay private; original archive bytes are never modified.
"""
import argparse
from collections import Counter
import hashlib
from pathlib import Path, PurePosixPath
import re
import struct
import subprocess
import tempfile

from audit_d1_assets import archive_entries, hog_status
from inspect_d1_layout import position_records

SLOT = re.compile(r'\.sg[0-9]$', re.I)
PILOT = re.compile(r'\.plr$', re.I)
LEVEL = re.compile(r'[a-z0-9_-]{1,8}\.rdl', re.I)
RESULT = re.compile(r'(\d+): ([^\n]+) at (\d+)\nobjects=(\d+) outside=(\d+) ai=(\d+) outside=(\d+) object_offset=(\d+) object_mask=(\d+) ai_offset=(\d+) ai_mask=(\d+)\n?')

LOCATION = re.compile(r'object_alternative=(\d+) object_unmatched=(\d+) ai_alternative=(\d+) ai_unmatched=(\d+) object_alternative_offset=(\d+) object_alternative_segment=(\d+) ai_alternative_offset=(\d+) ai_alternative_segment=(\d+) ai_portal_witness=(\d+)\n?')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def key(name):
    return name.replace('\\', '/').casefold()


def scan(path, roots, description=None):
    wanted = tuple(key(r).rstrip('/') + '/' for r in roots)
    counts, assets, saves = Counter(), {}, []
    def selected(name):
        name = key(name)
        return (SLOT.search(name) or PILOT.search(name) or
                (description and name == key(description)) or
                (name.startswith(wanted) and name.endswith(('.hog', '.pig', '.msn', '.rdl'))))
    for name, data in archive_entries(path, selected):
        k = key(name)
        if SLOT.search(k) or PILOT.search(k):
            pilot = bool(PILOT.search(k))
            width = 2 if pilot else 4
            if len(data) < 4+width:
                raise ValueError('truncated pilot/save header')
            magic = data[:4].decode('ascii', errors='replace')
            version = int.from_bytes(data[4:4+width], 'little')
            root = str(PurePosixPath(name).parent)
            counts[root, 'pilot' if pilot else 'save', magic, version] += 1
            if not pilot and magic == 'DGSS' and version == 7:
                saves.append((name, data))
        elif description and k == key(description):
            print('Private archive description:')
            print(data.decode('cp1252', errors='replace'))
        else:
            if k in assets:
                raise ValueError('duplicate case-insensitive resource member')
            assets[k] = data
    print('Inventory:')
    for group, n in sorted(counts.items()):
        print(*group, n, sep=' | ')
    print('Pilot/save occurrences:', sum(n for g,n in counts.items() if g[1] == 'pilot'),
          sum(n for g,n in counts.items() if g[1] == 'save'))
    return assets, saves, counts


def mission_level(data, level):
    # The current private custom-mission subset has positive level numbers.
    # Do not infer secret-level mappings or malformed mission lists.
    lines = [line.split(';', 1)[0].strip() for line in data.decode('ascii').splitlines()]
    lines = [line for line in lines if line]
    indices = [i for i, line in enumerate(lines) if re.fullmatch(r'num_levels\s*=\s*\d+', line, re.I)]
    if len(indices) != 1:
        raise ValueError('missing or ambiguous num_levels')
    index = indices[0]
    count = int(lines[index].split('=')[1])
    levels = lines[index+1:index+1+count]
    if not 1 <= count <= 100 or len(levels) != count or not all(LEVEL.fullmatch(x) for x in levels):
        raise ValueError('malformed mission level list')
    if not 1 <= level <= count:
        raise ValueError('unsupported custom level index')
    return levels[level-1].casefold()


def hog_entry(data, entry):
    if not hog_status(data).startswith('OK'):
        raise ValueError('malformed HOG directory')
    pos, hits = 3, []
    while pos < len(data):
        name = data[pos:pos+13].split(b'\0', 1)[0].decode('ascii').casefold()
        size, = struct.unpack_from('<I', data, pos+13)
        pos += 17
        if name == entry.casefold():
            hits.append(data[pos:pos+size])
        pos += size
    if len(hits) > 1:
        raise ValueError('ambiguous HOG level entry')
    return hits[0] if hits else None


def resolve(assets, root, fallback, save):
    if len(save) < 5183 or save[:8] != b'DGSS\x07\0\0\0':
        raise ValueError('unsupported save header')
    between, = struct.unpack_from('<I', save, 5028)
    if between != 0:
        raise ValueError('not an in-level save')
    field = save[5032:5041]
    if b'\0' not in field:
        raise ValueError('unterminated mission identifier')
    mission = field.split(b'\0', 1)[0].decode('ascii').casefold()
    level, = struct.unpack_from('<i', save, 5041)
    root = key(root).rstrip('/')
    pig = assets.get(root+'/descent.pig')
    builtin = assets.get(root+'/descent.hog')
    if pig is None or builtin is None:
        raise ValueError('missing installation PIG/HOG')
    if not mission:
        if 1 <= level <= 27:
            entry = f'level{level:02}.rdl'
        elif -3 <= level <= -1:
            entry = f'levels{-level}.rdl'
        else:
            raise ValueError('unsupported built-in level index')
        if hog_entry(builtin, entry) is None:
            raise ValueError('missing built-in level')
        return pig, builtin, entry, 'campaign', level
    if not re.fullmatch(r'[a-z0-9_-]{1,8}', mission):
        raise ValueError('unsupported mission identifier')
    # A separately supplied collection is permitted only when explicitly
    # selected, and only if the installation lacks the mission definition.
    source = root
    if root+'/'+mission+'.msn' not in assets and fallback:
        source = key(fallback).rstrip('/')
    msn = assets.get(source+'/'+mission+'.msn')
    if msn is None:
        raise ValueError('missing mission definition')
    entry = mission_level(msn, level)
    custom = assets.get(source+'/'+mission+'.hog')
    if custom is not None and hog_entry(custom, entry) is not None:
        return pig, custom, entry, mission, level
    loose = assets.get(source+'/'+entry)
    if loose is not None:
        return pig, loose, None, mission, level
    if hog_entry(builtin, entry) is not None:
        return pig, builtin, entry, mission, level
    raise ValueError('mission level missing')


def run(exe, save, pig, level, entry=None, locate=False, assess=False):
    command = [str(exe), '--locate-positions' if locate else '--check-positions',
               str(save), str(pig), str(level)]
    if entry is not None:
        command.append(entry)
    result = subprocess.run(command, capture_output=True, text=True, check=False)
    lines = result.stdout.splitlines(keepends=True)
    extra = ()
    if locate:
        location = LOCATION.fullmatch(lines.pop()) if len(lines) == 3 else None
        if not location:
            raise ValueError('missing alternative lookup report')
        extra = tuple(int(x) for x in location.groups())
    m = RESULT.fullmatch(''.join(lines))
    if not m or result.returncode != (1 if int(m[1]) else 0):
        raise ValueError('unexpected diagnostic output/exit status')
    report = tuple(int(x) for x in m.groups()[3:]) + extra
    if locate and (report[1] != report[8]+report[9] or report[3] != report[10]+report[11] or report[16] > report[10]):
        raise ValueError('outside counts do not partition into location states')
    if assess:
        if not locate:
            raise ValueError('assessment requires location lookup')
        decision = 0 if int(m[1]) else 3 if report[9] or report[11] else 2 if report[8] or report[10] != report[16] else 1
        command[1] = '--assess-positions'
        q = subprocess.run(command, capture_output=True, text=True, check=False)
        expected_exit = 0 if decision == 1 else 1 if decision == 0 else 3
        if q.returncode != expected_exit or q.stdout != result.stdout + f'position_decision={decision}\n':
            raise ValueError('spatial assessment disagrees with complete lookup report')
    return int(m[1]), m[2], int(m[3]), report


def check_positions(exe, s, p, l, entry, data, level, report, locate=False, assess=False):
    rdl = hog_entry(level, entry) if entry is not None else level
    mine, = struct.unpack_from('<I', rdl, 8)
    vertex_count, segments = struct.unpack_from('<HH', rdl, mine+1)
    coords = struct.iter_unpack('<iii', rdl[mine+5:mine+5+12*vertex_count])
    target_x = max(v[0] for v in coords) + 65536
    records = list(position_records(data, segments))
    counts = Counter(record[0] for record in records)
    if (counts['object'], counts['ai']) != (report[0], report[2]):
        raise ValueError('independent live record count differs')
    results = Counter()
    if report[1] or report[3]:
        return results  # first-outside report would be ambiguous
    for kind in ('object', 'ai'):
        record = next((r for r in records if r[0] == kind), None)
        if record is None:
            continue
        offset = record[5]
        changed = bytearray(data)
        struct.pack_into('<i', changed, offset, target_x)
        if (changed[:offset] != data[:offset] or changed[offset+12:] != data[offset+12:] or
                len(changed) != len(data)):
            raise ValueError('mutation changed non-position bytes')
        s.write_bytes(changed)
        status, section, end, actual = run(exe, s, p, l, entry, locate, assess)
        pos = 4 if kind == 'object' else 6
        expected = (report[0], int(kind == 'object'), report[2], int(kind == 'ai'))
        if (status or section != 'end of file' or end != len(data) or
                actual[:4] != expected or actual[pos] != offset or not actual[pos+1]):
            raise ValueError(f'coordinate mutation was not diagnosed: {kind}, {status}, {section}, {actual}')
        if s.read_bytes() != changed:
            raise ValueError('mutated working copy changed')
        if locate:
            expected_location = (0, int(kind == 'object'), 0, int(kind == 'ai'))
            if actual[8:12] != expected_location or any(actual[12:]):
                raise ValueError(f'outside-level mutation found unexpected alternative: {kind}, {actual}')
            results[kind + ' unmatched mutations'] += 1
            if assess:
                results[kind + ' policy holds'] += 1
        results[kind + ' mutations'] += 1
    s.write_bytes(data)
    return results


def check_saves(exe, assets, cases, fallback, locate=False, assess=False):
    totals = Counter()
    with tempfile.TemporaryDirectory() as tmp:
        s, p, l = (Path(tmp)/n for n in ('save.sg0', 'assets.pig', 'level.bin'))
        for index, (root, data) in enumerate(cases, 1):
            try:
                pig, level, entry, mission, number = resolve(assets, root, fallback, data)
            except (ValueError, UnicodeError) as exc:
                print(f'case {index}: {root}: unresolved: {exc}')
                totals['unresolved'] += 1
                continue
            s.write_bytes(data); p.write_bytes(pig); l.write_bytes(level)
            status, section, offset, report = run(exe, s, p, l, entry, locate, assess)
            if (s.read_bytes(), p.read_bytes(), l.read_bytes()) != (data, pig, level):
                raise ValueError('private working copy modified')
            if status:
                if any(report):
                    raise ValueError('failure retained a partial position report')
                totals['rejected'] += 1
                totals['status '+str(status)+': '+section] += 1
            else:
                if offset != len(data):
                    raise ValueError('successful parse did not reach exact EOF')
                totals['success'] += 1
                for k, v in zip(('objects','objects outside','AI points','AI outside'), report[:4]):
                    totals[k] += v
                if locate:
                    for k, v in zip(('objects alternative', 'objects unmatched', 'AI alternative', 'AI unmatched'), report[8:12]):
                        totals[k] += v
                if assess:
                    totals['policy held' if report[1] or report[3] != report[16] else 'policy accepted'] += 1
                    totals['AI portal witnesses'] += report[16]
                totals.update(check_positions(exe, s, p, l, entry, data, level, report, locate, assess))
                if (s.read_bytes(), p.read_bytes(), l.read_bytes()) != (data, pig, level):
                    raise ValueError('private working copy modified by mutation tests')
            # Deliberately omit pilot names, private descriptions and paths.
            print(f'case {index}: {root} / {mission} level {number}: {status} {section}; {offset}/{len(data)}; {report}', flush=True)
    return totals


def self_test():
    assert mission_level(b'name=x\nnum_levels=2\na.rdl\nb.rdl ;comment\n', 2) == 'b.rdl'
    for data, number in ((b'num_levels=1\na.rdl', -1), (b'num_levels=2\na.rdl', 1),
                         (b'num_levels=1\na.rdl\nnum_levels=1\na.rdl', 1)):
        try:
            mission_level(data, number)
        except ValueError:
            pass
        else:
            raise AssertionError('unsupported mission accepted')
    entry = b'LEVEL01.RDL\0\0' + struct.pack('<I', 3) + b'abc'
    assert hog_entry(b'DHF'+entry, 'level01.rdl') == b'abc'
    assert hog_entry(b'DHF'+entry, 'level02.rdl') is None
    for invalid in (b'DHF'+entry+entry, b'DHF'+entry[:-1]):
        try:
            hog_entry(invalid, 'level01.rdl')
        except ValueError:
            pass
        else:
            raise AssertionError('bad HOG accepted')
    print('8 synthetic archive-mapping checks passed')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--archive', type=Path)
    p.add_argument('--root', action='append', default=[], help='explicit v7 installation root')
    p.add_argument('--fallback', help='separately supplied custom mission collection root')
    p.add_argument('--special', type=Path)
    p.add_argument('--special-root', help='explicit assumed installation for the special saves')
    p.add_argument('--description-member', help='optional private description to display locally')
    p.add_argument('--executable', type=Path)
    p.add_argument('--locate', action='store_true', help='also verify alternative/no-match diagnostics')
    p.add_argument('--assess', action='store_true', help='verify spatial prerequisite decision; implies --locate')
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if not args.archive:
        if not args.self_test:
            p.error('provide --archive or --self-test')
        return 0
    if args.special and not args.special_root:
        p.error('--special requires --special-root')
    if args.executable and not args.root and not args.special:
        p.error('specify explicit installation roots')
    paths = [args.archive] + ([args.special] if args.special else [])
    hashes = {p: sha(p.read_bytes()) for p in paths}
    roots = args.root + ([args.fallback] if args.fallback else []) + ([args.special_root] if args.special_root else [])
    assets, saves, _ = scan(args.archive, roots, args.description_member)
    chosen = {key(r): r for r in args.root}
    cases = [(chosen[key(str(PurePosixPath(n).parent))], d) for n,d in saves if key(str(PurePosixPath(n).parent)) in chosen]
    if args.special:
        _, special, _ = scan(args.special, [])
        cases.extend((args.special_root, d) for _,d in special)
    failed = False
    if args.executable:
        totals = check_saves(args.executable.resolve(), assets, cases, args.fallback, args.locate or args.assess, args.assess)
        print('Diagnostic totals:', dict(totals))
        failed = not cases or totals['success'] != len(cases) or (args.assess and totals['policy accepted'] != len(cases))
    if any(sha(p.read_bytes()) != digest for p,digest in hashes.items()):
        raise ValueError('original archive changed')
    print('Original archive SHA-256 unchanged:', *hashes.values())
    return int(failed)


if __name__ == '__main__':
    raise SystemExit(main())
