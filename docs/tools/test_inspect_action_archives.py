#!/usr/bin/env python3
"""Synthetic regression checks; no original binaries required."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
from tempfile import TemporaryDirectory
import zipfile

from inspect_action_archives import inspect


def check(path, entries):
    with zipfile.ZipFile(path, 'w') as archive:
        for name, data in entries:
            archive.writestr(name, data)
    with redirect_stdout(StringIO()):
        return inspect(path)


with TemporaryDirectory() as folder:
    path = Path(folder) / 'fixture.zip'
    assert not check(path, [('DmsEditor32.exe', b'MZfixture')])
    assert check(path, [('DESCENT.HOG', b'DHFfixture')])
    assert check(path, [('DmsEditor32.exe', b'not an executable')])
    assert check(path, [('../DmsEditor32.exe', b'MZfixture')])
    assert check(path, [])
print('PASS: known member, unexpected member, invalid executable, path, empty archive')
