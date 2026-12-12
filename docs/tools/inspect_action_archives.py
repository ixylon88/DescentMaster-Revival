#!/usr/bin/env python3
"""Read-only inventory of downloaded GitHub Actions ZIP archives.

Checks member names, CRC and basic executable signatures, not executable
provenance or embedded strings. No extraction or execution.
"""
import argparse
from pathlib import Path, PurePosixPath
import sys
import zipfile

KNOWN = {
    'DmsEditor32.exe', 'DmsEditorLegacy32.exe', 'DmsEditorWin9x32.exe',
    'DmsEditor_w2k.exe', 'DmsEditor_w9xnt4.exe', 'DmsEditor_xp.exe',
    'DmsReplaceProbe_modern.exe', 'DmsReplaceProbe_w2k.exe',
    'DmsReplaceProbe_xp.exe', 'dms-save-copy-tests.exe',
    'dms-d1-normal-tests.exe', 'dms-d1-vertices-tests.exe',
    'dms-d1-spatial-tests.exe', 'BUILD-INFO.txt', 'WEAPONS.md', 'WEAPONS.txt',
    'PE-imports.txt', 'PE-imports-Win9x.txt', 'PE-imports-XP.txt',
}
MAX_TOTAL = 64 * 1024 * 1024


def inspect(path):
    findings = []
    with zipfile.ZipFile(path) as archive:
        members = archive.infolist()
        if sum(m.file_size for m in members) > MAX_TOTAL:
            raise ValueError('uncompressed size exceeds audit limit')
        if archive.testzip() is not None:
            raise ValueError('CRC check failed')
        names = set()
        for member in members:
            name = member.filename
            if member.is_dir():
                continue
            if (name not in KNOWN or name != PurePosixPath(name).name or
                    name in names):
                findings.append('unexpected or duplicate member: ' + repr(name))
            names.add(name)
            if name.lower().endswith('.exe'):
                with archive.open(member) as stream:
                    if stream.read(2) != b'MZ':
                        findings.append('missing executable signature: ' + repr(name))
            print('  ' + repr(name) + ': ' + str(member.file_size) + ' bytes')
        if not names:
            findings.append('empty archive')
    return findings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archives', nargs='+', type=Path)
    args = parser.parse_args()
    status = 0
    for path in args.archives:
        print(path.name)
        try:
            findings = inspect(path)
            for finding in findings:
                print('REVIEW ' + finding)
            status = max(status, int(bool(findings)))
        except (OSError, ValueError, RuntimeError, zipfile.BadZipFile) as exc:
            print('INCOMPLETE: ' + str(exc), file=sys.stderr)
            status = 2
    print('Scope: ZIP names, CRC and MZ prefix only; no rights clearance.')
    return status


if __name__ == '__main__':
    sys.exit(main())
