#!/usr/bin/env python3
"""Native synthetic probe; never receives a game directory."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from verify_d1_bound_recovery import api, identity, open_handle

DELETE = 0x00010000
LIST_DIRECTORY = 1
SHARE_ALL = 7


def fields(line):
    return {key: int(value) for key, value in
            (item.split('=', 1) for item in line.split())}


def probe(exe, path, expected, acquired):
    p = subprocess.run([str(exe), str(path)], input='c\n', text=True,
                       capture_output=True, timeout=30)
    lines = p.stdout.splitlines()
    assert not p.stderr, p.stderr
    assert fields(lines[0]) == {'status': expected, 'acquired': acquired}, p.stdout
    if expected == 2:
        assert p.returncode == 0 and len(lines) == 2, p
        assert fields(lines[1]) == {'matched': 1, 'closed': 1}, p
    else:
        assert p.returncode == (2 if expected == 0 else 1) and len(lines) == 1, p


def held_probe(exe, path, k, fixture_dirs):
    before = [identity(k, d) for d in fixture_dirs]
    # Positive controls: each directory allows DELETE access before and
    # after the probe. Never request deletion of the object itself.
    for d in fixture_dirs:
        assert k.CloseHandle(open_handle(k, d, DELETE, SHARE_ALL))
    with subprocess.Popen([str(exe), str(path)], text=True,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE) as p:
        try:
            line = p.stdout.readline()
            assert fields(line) == {'status': 2, 'acquired': len(path.parts)}, line
            for d in fixture_dirs:
                assert k.CloseHandle(open_handle(k, d, LIST_DIRECTORY, SHARE_ALL))
                try:
                    h = open_handle(k, d, DELETE, SHARE_ALL)
                except OSError as error:
                    assert error.winerror == 32, error
                else:
                    assert k.CloseHandle(h)
                    raise AssertionError("competing DELETE acquisition allowed")
            out, err = p.communicate('c\n', timeout=30)
            assert p.returncode == 0 and not err, (out, err)
            assert fields(out) == {'matched': 1, 'closed': 1}, out
        finally:
            if p.poll() is None:
                p.kill()
                p.wait(timeout=10)
    for d in fixture_dirs:
        assert k.CloseHandle(open_handle(k, d, DELETE, SHARE_ALL))
    assert before == [identity(k, d) for d in fixture_dirs]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('diagnostic', type=Path)
    args = parser.parse_args()
    exe = args.diagnostic.resolve()
    k = api()
    with tempfile.TemporaryDirectory(prefix='dms-directory-chain-') as temp:
        root = Path(temp).absolute()
        parent, leaf = root / 'parent', root / 'parent' / 'leaf'
        leaf.mkdir(parents=True)
        marker = leaf / 'marker.bin'
        marker.write_bytes(b'synthetic marker')
        marker_id = identity(k, marker)
        dirs = (root, parent, leaf)
        probe(exe, root.anchor, 2, 1)
        probe(exe, root, 2, len(root.parts))
        probe(exe, leaf, 2, len(leaf.parts))
        probe(exe, parent / 'missing', 1, len(parent.parts))
        probe(exe, marker, 1, len(leaf.parts))
        for invalid in ('C:relative', r'\\server\share', str(root) + r'\parent\..\parent',
                        str(root) + '\\', str(root) + r'\parent.'):
            probe(exe, invalid, 0, 0)
        held_probe(exe, leaf, k, dirs)
        for d in dirs:
            h = open_handle(k, d, DELETE, SHARE_ALL)
            try:
                probe(exe, leaf, 1, len(d.parts)-1)
            finally:
                assert k.CloseHandle(h)
            probe(exe, leaf, 2, len(leaf.parts))
        # A directory junction is a reparse point, even though its
        # nested target is an ordinary directory. The shell command
        # contains fixed synthetic leaf names only.
        subprocess.run(['cmd.exe', '/d', '/c', 'mklink /J junction parent'],
                       cwd=root, check=True, capture_output=True, timeout=30)
        junction = root / 'junction'
        try:
            assert identity(k, junction / 'leaf') == identity(k, leaf)
            probe(exe, junction, 1, len(root.parts))
            probe(exe, junction / 'leaf', 1, len(root.parts))
        finally:
            os.rmdir(junction)
        assert marker.read_bytes() == b'synthetic marker'
        assert identity(k, marker) == marker_id
    print('Directory chain: 19 probe observations, 3 competing DELETE holds, '
          '3 compatible directory readers; synthetic bytes/ID unchanged')


if __name__ == '__main__':
    main()
