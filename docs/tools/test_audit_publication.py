#!/usr/bin/env python3
"""Synthetic regression checks for the read-only Git history audit."""
from contextlib import redirect_stdout
import io
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from audit_publication import audit


def git(repo, *args):
    subprocess.run(['git', '-C', str(repo), *args], check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def run(repo):
    out = io.StringIO()
    with redirect_stdout(out):
        status = audit(repo)
    return status, out.getvalue()


with TemporaryDirectory() as temp:
    repo = Path(temp)
    git(repo, 'init')
    git(repo, 'config', 'user.name', 'Audit fixture')
    git(repo, 'config', 'user.email', 'fixture@users.noreply.github.com')
    (repo / 'README.md').write_text('synthetic\n', encoding='utf-8')
    git(repo, 'add', '.')
    git(repo, 'commit', '-m', 'clean')
    status, report = run(repo)
    assert status == 0 and '0 review candidates' in report
    (repo / 'renamed.txt').write_bytes(b'MZ\0fixture')
    fake_value = 'synthetic-example-value'
    (repo / 'example.py').write_text('api_key = "'+fake_value+'"\n', encoding='utf-8')
    git(repo, 'add', '.')
    git(repo, 'commit', '-m', 'historical fixture')
    git(repo, 'rm', 'renamed.txt', 'example.py')
    git(repo, 'commit', '-m', 'remove fixture')
    status, report = run(repo)
    assert status == 1
    assert 'binary-signature:' in report and 'renamed.txt' in report
    assert 'credential-assignment:' in report and 'example.py' in report
    assert fake_value not in report
    assert '3 commits; 2 trees; 3 unique blobs' in report
    nested = repo / 'nested'
    nested.mkdir()
    (nested / 'notes.txt').write_text('nested fixture\n', encoding='utf-8')
    git(repo, 'add', '.')
    git(repo, 'commit', '-m', 'nested fixture')
    root_result = run(repo)
    assert root_result[0] == 1
    assert '4 commits; 3 trees; 4 unique blobs' in root_result[1]
    assert run(nested) == root_result
    with TemporaryDirectory() as mirror_dir:
        mirror = Path(mirror_dir) / 'audit.git'
        git(repo, 'clone', '--mirror', str(repo), str(mirror))
        assert run(mirror) == root_result
print('PASS: history, redacted findings, nested checkout and bare mirror')
