#!/usr/bin/env python3
"""Read-only, fingerprint-specific DOS v1.5 normal-storage investigation."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from audit_d1_assets import entries

REFERENCE = '7940375a9e5ed4d097842290523b14edff984235d43f1f71a6db6e223bcf940e'


def u32(data, offset):
    if not 0 <= offset <= len(data) - 4:
        raise ValueError('truncated LE field')
    return struct.unpack_from('<I', data, offset)[0]


def code_object(data):
    """Locate a bound MZ/LE image and its contiguous first code object."""
    matches = []
    for m in re.finditer(b'MZ', data):
        base = m.start()
        if base + 64 > len(data):
            continue
        le = base + u32(data, base + 60)
        if le < base + 64 or data[le:le+4] != b'LE\0\0':
            continue
        if le + 0xc4 > len(data):
            raise ValueError('truncated LE header')
        page_size = u32(data, le + 0x28)
        table = le + u32(data, le + 0x40)
        count = u32(data, le + 0x44)
        mapping = le + u32(data, le + 0x48)
        start = base + u32(data, le + 0x80)
        total = u32(data, le + 0x14)
        if (not count or not total or page_size != 4096 or
                table < le + 0xc4 or table + 24 * count > mapping or
                mapping + 4 * total > start or start > len(data)):
            raise ValueError('unsupported LE object/page layout')
        size, _, flags, first, pages, _ = struct.unpack_from('<6I', data, table)
        if (not flags & 4 or first != 1 or not size or
                pages != (size + page_size - 1) // page_size or pages > total or
                start + size > len(data)):
            raise ValueError('unsupported first code object')
        for i in range(pages):
            entry = data[mapping+4*i:mapping+4*i+4]
            if int.from_bytes(entry[:3], 'big') != i+1 or entry[3] != 0:
                raise ValueError('non-contiguous or nonphysical code page')
        matches.append((base, le, start, data[start:start+size]))
    if len(matches) != 1:
        raise ValueError('expected exactly one supported bound MZ/LE image')
    return matches[0]


def disassemble(path, objdump, start=None, stop=None):
    args = [objdump, '-D', '-b', 'binary', '-m', 'i386', '-M', 'intel']
    if start is not None:
        args += [f'--start-address={start}', f'--stop-address={stop}']
    return subprocess.check_output(args + [str(path)], text=True)


def investigate(data, objdump):
    digest = hashlib.sha256(data).hexdigest()
    print(f'EXE: {len(data)} bytes; SHA-256 {digest}')
    if digest != REFERENCE:
        raise ValueError('unknown executable; fixed reference offsets are not applicable')
    base, le, start, code = code_object(data)
    print(f'MZ base {base:#x}; LE {le:#x}; code file offset {start:#x}; size {len(code):#x}')
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder) / 'code.bin'
        path.write_bytes(code)
        for low, high, required in [
            (0x182bc, 0x18305, ('imul   ebx,DWORD PTR [esp+0x3c],0x208',
                                 'imul   eax,edi,0x50', '[ebx+eax*2+0x1de]')),
            (0x27be2, 0x27c39, ('shl    eax,0x4', 'lea    edi,[edi+0x38]',
                                 'lea    edi,[edi+0x44]', 'mov    ebx,0x208')),
            (0x27d12, 0x27d3c, ('lea    edi,[eax+ebp*1+0x38]',
                                 'lea    edi,[eax+ebp*1+0x44]')),
        ]:
            output = disassemble(path, objdump, low, high)
            if not all(item in output for item in required):
                raise ValueError('expected instruction evidence not reproduced')
            # Only print object-relative instruction text locally, no raw bytes.
            print(f'Code range {low:#x}..{high:#x}:')
            for line in output.splitlines():
                fields = line.split('\t')
                if len(fields) >= 3 and fields[2].strip():
                    print(fields[0].strip(), fields[2].strip())
        output = disassemble(path, objdump)
        for stride in (0x178, 0x208, 0x38, 0x50):
            hits = len(re.findall(r'\bimul\s+[^\n]*,0x%x\s*$' % stride,
                                  output, re.M))
            print(f'Linear-sweep IMUL immediate {stride}: {hits} (diagnostic only)')
    print('REFERENCE PROFILE: stored normals (side 80, segment 520 bytes)')


def self_test():
    # Minimal synthetic bound image; no game code or data.
    data = bytearray(0x2000)
    base, le, start = 0x80, 0x100, 0x1000
    data[base:base+2] = b'MZ'
    struct.pack_into('<I', data, base+60, le-base)
    data[le:le+4] = b'LE\0\0'
    for offset, value in [(0x14, 1), (0x28, 4096), (0x40, 0xc4),
                          (0x44, 1), (0x48, 0xdc), (0x80, start-base)]:
        struct.pack_into('<I', data, le+offset, value)
    struct.pack_into('<6I', data, le+0xc4, 3, 0, 4, 1, 1, 0)
    data[le+0xdc:le+0xe0] = b'\0\0\1\0'
    data[start:start+3] = b'abc'
    assert code_object(data) == (base, le, start, b'abc')
    for bad in (data[:le+10], data[:start+2], bytearray(data)):
        if len(bad) == len(data):
            bad[le+0xdf] = 1
        try:
            code_object(bad)
        except ValueError:
            pass
        else:
            raise AssertionError('invalid layout accepted')
    try:
        investigate(b'not reference', 'unused')
    except ValueError:
        pass
    else:
        raise AssertionError('unknown fingerprint accepted')
    print('PASS: bound image, three malformed layouts, unknown fingerprint')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('input', nargs='?', type=Path)
    p.add_argument('--member', help='exact EXE member in private 7z archive')
    p.add_argument('--objdump', default='objdump')
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if args.input:
        before = hashlib.sha256(args.input.read_bytes()).digest()
        if args.member:
            matches = [d for n, d in entries(args.input) if n == args.member]
            if len(matches) != 1:
                raise ValueError('expected exactly one archive member')
            data = matches[0]
        else:
            data = args.input.read_bytes()
        investigate(data, args.objdump)
        if hashlib.sha256(args.input.read_bytes()).digest() != before:
            raise ValueError('input changed')
        print('Input SHA-256 unchanged')
    elif not args.self_test:
        p.error('provide EXE or --self-test')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
