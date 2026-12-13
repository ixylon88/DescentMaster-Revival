#!/usr/bin/env python3
"""Read-only EXE banner inventory; no executable is loaded or run."""
import argparse
import csv
import hashlib
from pathlib import Path
import re
import sys
import unittest

from audit_d1_assets import archive_entries, entries

DATE = rb'(?:[0-9]{1,2}/[0-9]{1,2}/[0-9]{2,4}|(?:Jan|Feb|Mar|Apr|May|Jun|Jul|Aug|Sep|Oct|Nov|Dec)[a-z]* +[0-9]{1,2},? +[0-9]{4})'
VERSION = rb'[12]\.[0-9]+[a-z]?'
D1 = re.compile(rb'(?:(?:Descent +Shareware +)?Version +|Registered +v|v)'+VERSION+rb' +(?:\([0-9]+-Level\) +)?'+DATE+rb'(?=\x00|\r|\n)', re.I)
D2 = re.compile(rb'DESCENT 2 %s v%d\.%d')
EDITION = re.compile(rb'Full Version|Interactive Demo|Vertigo Enhanced|Destination Saturn|Descent Levels of the World(?: 1)?', re.I)
UTILITY = re.compile(rb'Descent II (?:Install|Setup) v'+VERSION, re.I)
TIME = re.compile(rb'[0-9]{2}:[0-9]{2}:[0-9]{2}(?=\x00)')


def banner_fragments(data):
    """Return exact matched bytes with offsets; never infer version from path."""
    hits = set()

    def add(label, match, base=0):
        hits.add((base+match.start(), label, match.group().decode('ascii')))

    for m in D1.finditer(data):
        add('version/date candidate', m)
    for m in EDITION.finditer(data):
        # Only preserve edition strings adjacent to a game banner, or
        # the explicit title of the Levels of the World launcher.
        if m.group().lower().startswith(b'descent levels of the world'):
            add('launcher title', m)
        elif b'DESCENT   %s' in data[m.end():m.end()+32] or b'DESCENT  %s' in data[m.end():m.end()+32]:
            add('edition', m)
    for m in D2.finditer(data):
        add('formatted game banner', m)
        start, end = max(0, m.start()-64), m.end()+128
        for e in EDITION.finditer(data[start:end]):
            add('edition', e, start)
        for t in TIME.finditer(data[m.end():end]):
            add('build time candidate', t, m.end())
        for dt in re.finditer(DATE+rb'(?=\x00)', data[m.end():end]):
            add('build date candidate', dt, m.end())
    for m in UTILITY.finditer(data):
        add('utility banner', m)
    return sorted(hits)


def exe_entries(path):
    if path.is_dir():
        yield from ((name, data) for name, data in entries(path) if Path(name).suffix.lower() == '.exe')
    else:
        yield from archive_entries(path, lambda name: Path(name).suffix.lower() == '.exe')


class Tests(unittest.TestCase):
    def test_shareware(self):
        data = b'junk\x00Descent  Shareware   Version 1.5   (3-Level)  7/5/95\x00'
        self.assertEqual(banner_fragments(data), [(5, 'version/date candidate', 'Descent  Shareware   Version 1.5   (3-Level)  7/5/95')])

    def test_registered(self):
        self.assertEqual(banner_fragments(b'-Registered v1.4a May 2, 1995\x00'), [(1, 'version/date candidate', 'Registered v1.4a May 2, 1995')])

    def test_d2_fragments(self):
        data = b'ndFull Version\x00 to\nDESCENT 2 %s v%d.%d\x00and  Vertigo Enhanced\x00c11:46:00\x00 erOct 30 1996\x00'
        self.assertEqual([value for _, _, value in banner_fragments(data)], ['Full Version', 'DESCENT 2 %s v%d.%d', 'Vertigo Enhanced', '11:46:00', 'Oct 30 1996'])

    def test_no_guess(self):
        self.assertEqual(banner_fragments(b'Warning: version 2.0 or later drivers\x00'), [])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('inputs', nargs='*', type=Path)
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        return int(not unittest.TextTestRunner().run(unittest.defaultTestLoader.loadTestsFromTestCase(Tests)).wasSuccessful())
    if not args.inputs:
        p.error('provide at least one directory or 7z archive')
    writer = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    writer.writerow(('input', 'member', 'bytes', 'sha256', 'offset_hex', 'kind', 'fragment'))
    total, unique = 0, set()
    for path in args.inputs:
        before = hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None
        for member, data in exe_entries(path):
            digest = hashlib.sha256(data).hexdigest()
            total += 1
            unique.add(digest)
            for at, kind, fragment in banner_fragments(data) or [(None, 'no matching banner', '')]:
                writer.writerow((path.name, member, len(data), digest, '' if at is None else hex(at), kind, fragment))
        if before is not None and hashlib.sha256(path.read_bytes()).hexdigest() != before:
            raise ValueError('input archive changed')
    print(f'{total} EXE occurrences, {len(unique)} unique SHA-256 hashes', file=sys.stderr)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
