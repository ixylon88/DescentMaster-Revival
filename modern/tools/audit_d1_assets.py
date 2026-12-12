#!/usr/bin/env python3
"""Read-only inventory of private Descent assets (directory or 7z archive)."""
import argparse
import ctypes as C
import ctypes.util
import hashlib
import os
from pathlib import Path
import re
import struct

MAX_BYTES = 100_000_000
ASSET = re.compile(r'\.(exe|hog|pig|plr|sg[0-9]|msn|rdl|sdl)$', re.I)


def archive_entries(path, select=None):
    name = ctypes.util.find_library('archive')
    if not name:
        raise ValueError('libarchive is required for 7z input; use an extracted directory instead')
    lib = C.CDLL(name)
    P = C.c_void_p
    for name, args, result in [
        ('archive_read_new', [], P), ('archive_read_support_filter_all', [P], C.c_int),
        ('archive_read_support_format_7zip', [P], C.c_int),
        ('archive_read_open_filename', [P, C.c_char_p, C.c_size_t], C.c_int),
        ('archive_read_next_header', [P, C.POINTER(P)], C.c_int),
        ('archive_entry_pathname', [P], C.c_char_p), ('archive_entry_size', [P], C.c_longlong),
        ('archive_read_data', [P, P, C.c_size_t], C.c_ssize_t),
        ('archive_read_data_skip', [P], C.c_int), ('archive_read_free', [P], C.c_int),
        ('archive_error_string', [P], C.c_char_p),
    ]:
        fn = getattr(lib, name)
        fn.argtypes, fn.restype = args, result
    a = lib.archive_read_new()
    if not a:
        raise ValueError('cannot allocate archive reader')
    try:
        def require(ok):
            if not ok:
                raise ValueError(lib.archive_error_string(a))
        require(lib.archive_read_support_filter_all(a) == 0)
        require(lib.archive_read_support_format_7zip(a) == 0)
        require(lib.archive_read_open_filename(a, os.fsencode(path), 65536) == 0)
        e = P()
        while True:
            status = lib.archive_read_next_header(a, C.byref(e))
            if status == 1:
                break
            require(status == 0)
            name = os.fsdecode(lib.archive_entry_pathname(e))
            size = lib.archive_entry_size(e)
            if not (select or ASSET.search)(name):
                require(lib.archive_read_data_skip(a) == 0)
                continue
            if not 0 <= size <= MAX_BYTES:
                raise ValueError(f'{name}: invalid asset size {size}')
            buf = C.create_string_buffer(size)
            pos = 0
            while pos < size:
                n = lib.archive_read_data(a, C.byref(buf, pos), size - pos)
                require(n > 0)
                pos += n
            yield name, buf.raw
    finally:
        lib.archive_read_free(a)


def entries(path):
    if path.is_dir():
        for f in sorted(path.rglob('*')):
            if f.is_file() and not f.is_symlink() and ASSET.search(f.name):
                with f.open('rb') as stream:
                    data = stream.read(MAX_BYTES + 1)
                if len(data) > MAX_BYTES:
                    raise ValueError(f'{f}: asset too large')
                yield str(f.relative_to(path)), data
    else:
        yield from archive_entries(path)


def hog_status(data):
    if data[:3] != b'DHF':
        return f'invalid DHF signature ({data[:3].hex()})'
    pos, count = 3, 0
    while pos < len(data):
        if len(data) - pos < 17:
            return f'partial directory header at {pos}'
        name = data[pos:pos + 13]
        if not name[0] or b'\0' not in name:
            return f'invalid entry name at {pos}'
        size = struct.unpack_from('<I', data, pos + 13)[0]
        pos += 17
        if size > len(data) - pos:
            return (f'{name.split(bytes(1))[0]!r}: declared {size} bytes, '
                    f'available {len(data) - pos}')
        pos += size
        count += 1
    return f'OK ({count} entries)'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('inputs', nargs='+', type=Path)
    p.add_argument('--bad-hogs-only', action='store_true')
    args = p.parse_args()
    bad = False
    try:
        for path in args.inputs:
            print(f'## {path.name}')
            for name, data in entries(path):
                suffix = Path(name).suffix.lower()
                detail = ''
                if suffix == '.hog':
                    detail = hog_status(data)
                    bad |= not detail.startswith('OK')
                elif suffix == '.plr' or re.fullmatch(r'\.sg[0-9]', suffix):
                    width = 2 if suffix == '.plr' else 4
                    detail = (f'{data[:4]!r} v{int.from_bytes(data[4:4+width], "little")}'
                              if len(data) >= 4 + width else 'short header')
                elif suffix == '.exe':
                    hits = [s.decode('ascii') for s in re.findall(rb'[ -~]{6,}', data)
                            if re.search(rb'(registered|shareware|version|saturn)', s, re.I)
                            and re.search(rb'1\.[0-9]', s)]
                    detail = '; '.join(hits[:5])
                if args.bad_hogs_only and (suffix != '.hog' or detail.startswith('OK')):
                    continue
                print(f'{name}: {len(data)} bytes; SHA-256 {hashlib.sha256(data).hexdigest()}; {detail}')
    except (OSError, ValueError) as exc:
        print(f'audit failed: {exc}')
        return 2
    return int(bad)


if __name__ == '__main__':
    raise SystemExit(main())
