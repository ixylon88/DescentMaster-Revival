#!/usr/bin/env python3
"""Read-only pre-publication triage of a complete local Git clone.

Review all findings locally; do not publish the report or secret values.
A clean scan is not legal clearance, nor a review of GitHub-hosted data.
"""
import argparse
from collections import defaultdict
import re
from pathlib import Path
import subprocess
import sys

TEXT_SUFFIXES = {'.md', '.txt', '.c', '.h', '.py', '.js', '.ps1', '.yml',
                 '.yaml', '.svg', '.manifest', '.rc'}
TEXT_NAMES = {'.gitignore', '.gitattributes', 'LICENSE', 'NOTICE', 'COPYING'}
MAX_TEXT = 2_000_000
SIGNATURES = (b'MZ', b'PK\x03\x04', b'7z\xbc\xaf\x27\x1c', b'DGSS', b'DSSS',
              b'RLPD', b'DHF', b'HAM!', b'LVLP', b'\x7fELF')
PATTERNS = {
    'credential-like': re.compile(
        rb'\b(?:gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{30,}|'
        rb'AKIA[A-Z0-9]{16}|sk-[A-Za-z0-9_-]{25,})\b|'
        rb'-----BEGIN (?:RSA |OPENSSH |EC |DSA )?PRIVATE KEY-----'),
    'credential-assignment': re.compile(
        rb'''(?i)\b(?:password|passwd|api[_-]?key|access[_-]?token|client[_-]?secret)\s*[:=]\s*["'][^"'\r\n]{8,}["']'''),
    'local-path': re.compile(
        rb'(?i)(?:[A-Z]:\\Users\\(?!runneradmin\b|runner\b|user\b|example\b|test\b)[^\\\s]+|'
        rb'/(?:mnt/data|home/oai|Users/[^/\s]+)/)'),
    'attachment-link': re.compile(
        rb'(?i)(?:github\.com/user-attachments/|user-images\.githubusercontent\.com/|'
        rb'github\.com/[^/\s]+/[^/\s]+/files/|sandbox:/mnt/data/)'),
    'email-address': re.compile(
        rb'(?i)\b[A-Z0-9._%+-]+@(?!users\.noreply\.github\.com\b|noreply\.github\.com\b)'
        rb'[A-Z0-9.-]+\.[A-Z]{2,}\b'),
}


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args])


def audit(repo):
    if git(repo, 'rev-parse', '--is-shallow-repository').strip() != b'false':
        raise ValueError('shallow clone: history is incomplete')
    refs = git(repo, 'for-each-ref', '--format=%(refname)').splitlines()
    commits = set(git(repo, 'rev-list', '--all').splitlines())
    trees = set(git(repo, 'log', '--all', '--format=%T').splitlines())
    if not commits or not trees:
        raise ValueError('no reachable commit history')
    blobs = defaultdict(set)
    findings = set()
    for tree in sorted(trees):
        for entry in git(repo, 'ls-tree', '--full-tree', '-r', '-z', '-l', tree.decode('ascii')).split(b'\0'):
            if not entry:
                continue
            meta, raw_path = entry.split(b'\t', 1)
            mode, kind, oid, size = meta.split()
            path = raw_path.decode('utf-8', errors='backslashreplace')
            if kind != b'blob' or mode not in (b'100644', b'100755'):
                findings.add(('non-regular-entry', oid.decode(), path))
                continue
            blobs[oid].add(path)
            if (Path(path).suffix.lower() not in TEXT_SUFFIXES and
                    Path(path).name not in TEXT_NAMES):
                findings.add(('unexpected-path', oid.decode(), path))
            if path.lower().startswith('reconstruction/') and not path.endswith('/README.md'):
                findings.add(('reconstruction-content', oid.decode(), path))
            if int(size) > MAX_TEXT:
                findings.add(('large-uninspected-blob', oid.decode(), path))
    skipped = {oid for kind, oid, path in findings if kind == 'large-uninspected-blob'}
    for oid, paths in sorted(blobs.items()):
        key = oid.decode('ascii')
        if key in skipped:
            continue
        data = git(repo, 'cat-file', 'blob', key)
        kinds = set()
        if data.startswith(SIGNATURES) and (b'\0' in data or data.startswith((b'MZ', b'PK\x03\x04', b'7z'))):
            kinds.add('binary-signature')
        if b'\0' in data:
            kinds.add('binary-content')
        try:
            data.decode('utf-8')
        except UnicodeDecodeError:
            kinds.add('non-utf8-content')
        if data.startswith(b'version https://git-lfs.github.com/spec/v1'):
            kinds.add('uninspected-lfs-object')
        for label, pattern in PATTERNS.items():
            if pattern.search(data):
                kinds.add(label)
        for label in kinds:
            for path in paths:
                findings.add((label, key, path))
    # Git commit messages and author/committer addresses are separate from blobs.
    meta = git(repo, 'log', '--all', '-z', '--format=%H%x00%ae%x00%ce%x00%B')
    fields = meta.split(b'\0')
    if fields[-1] == b'':
        fields.pop()
    if len(fields) % 4:
        raise ValueError('unexpected commit metadata framing')
    for i in range(0, len(fields), 4):
        oid, author, committer, message = fields[i:i+4]
        key = oid.decode('ascii')
        for label, address in [('author-address', author), ('committer-address', committer)]:
            if address and not address.lower().endswith((b'@users.noreply.github.com', b'@noreply.github.com')):
                findings.add((label, key, '<commit metadata>'))
        for label, pattern in PATTERNS.items():
            if pattern.search(message):
                findings.add(('commit-'+label, key, '<commit message>'))
    print(f'{len(refs)} local refs; {len(commits)} commits; {len(trees)} trees; {len(blobs)} unique blobs')
    for kind, oid, path in sorted(findings):
        print(f'REVIEW {kind}: {oid} {path!r}')
    print(f'{len(findings)} review candidates. No matched secret values printed.')
    print('Scope: reachable local Git objects only; review GitHub issues, PRs, logs, artifacts and rights separately.')
    return int(bool(findings))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('repository', type=Path, help='complete local clone or mirror, including fetched PR refs')
    args = p.parse_args()
    try:
        return audit(args.repository)
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f'Audit incomplete: {exc}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
