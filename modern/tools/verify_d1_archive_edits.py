#!/usr/bin/env python3
"""Private fixed-length edit verification; never activate or publish saves."""
import argparse
from collections import Counter
import ctypes as C
from pathlib import Path, PurePosixPath
import struct
import subprocess
import tempfile

from verify_d1_archive_positions import key, resolve, scan, sha

BASE = 0x13BD


class Intent(C.Structure):
    _fields_ = [('groups', C.c_uint), ('lives', C.c_uint),
                ('energy', C.c_long), ('shields', C.c_long),
                ('primary', C.c_uint), ('secondary', C.c_uint),
                ('inventory', C.c_ulong), ('vulcan', C.c_ulong),
                ('secondary_ammo', C.c_ulong * 5), ('cloak', C.c_uint),
                ('invulnerable', C.c_uint), ('laser', C.c_uint)]


class Patch(C.Structure):
    _fields_ = [('file_offset', C.c_long), ('original_value', C.c_ubyte),
                ('new_value', C.c_ubyte)]


class Verifier:
    def __init__(self, library):
        self.lib = C.CDLL(str(library.resolve()))
        self.crt = C.CDLL(None)
        self.crt.fopen.argtypes = [C.c_char_p, C.c_char_p]
        self.crt.fopen.restype = C.c_void_p
        self.crt.fclose.argtypes = [C.c_void_p]
        self.crt.fclose.restype = C.c_int
        self.lib.dms_d1_verify_edit_plan.argtypes = [C.c_void_p, C.POINTER(Intent), C.POINTER(Patch), C.c_uint]
        self.lib.dms_d1_verify_edit_plan.restype = C.c_int
        self.lib.dms_d1_verify_edit_output.argtypes = [C.c_void_p, C.c_void_p, C.POINTER(Intent)]
        self.lib.dms_d1_verify_edit_output.restype = C.c_int

    def check(self, source, output, intent, patches, expected_plan, expected_output):
        handles = []
        try:
            for path in (source, output):
                handle = self.crt.fopen(bytes(path), b'rb')
                if not handle:
                    raise OSError('cannot open private working copy')
                handles.append(handle)
            arr = (Patch * len(patches))(*patches)
            if self.lib.dms_d1_verify_edit_plan(handles[0], C.byref(intent), arr, len(arr)) != expected_plan:
                raise ValueError('unexpected independent plan decision')
            if self.lib.dms_d1_verify_edit_output(*handles, C.byref(intent)) != expected_output:
                raise ValueError('unexpected independent output decision')
        finally:
            for handle in handles:
                if self.crt.fclose(handle):
                    raise OSError('close failed')


def edit(data, groups, noop=False):
    p = BASE
    r = Intent()
    r.groups = groups
    r.lives = data[p+40] if noop else data[p+40] ^ 1
    r.energy, r.shields = 150*65536, 175*65536
    r.primary, r.secondary = data[p+46] | 30, data[p+47] | 31
    r.inventory = struct.unpack_from('<I', data, p+28)[0] ^ 0x44e
    r.vulcan = 777
    r.secondary_ammo[:] = (11, 22, 33, 44, 55)
    time = struct.unpack_from('<i', data, p-4)[0]
    r.cloak = 2 if 0 <= time <= 32136*65536 else 1
    r.invulnerable = 1
    r.laser = data[p+42] ^ 1
    out = bytearray(data)
    out[p+40] = r.lives
    if groups & 1:
        struct.pack_into('<ii', out, p+32, r.energy, r.shields)
    if groups & 2:
        out[p+46] = r.primary
    if groups & 4:
        out[p+47] = r.secondary
        struct.pack_into('<H', out, p+50, r.vulcan)
        struct.pack_into('<5H', out, p+58, *r.secondary_ammo)
        flags = r.inventory
        if groups & 8:
            flags &= ~1
            if r.cloak == 2:
                flags |= 2048
                struct.pack_into('<i', out, p+84, time)
            else:
                flags &= ~2048
        struct.pack_into('<I', out, p+28, flags)
    if groups & 16:
        out[p+42] = r.laser
    patches = [Patch(i, a, b) for i, (a, b) in enumerate(zip(data, out)) if a != b]
    return r, bytes(out), patches


def assess(exe, save, pig, level, entry):
    cmd = [str(exe), '--assess-positions', str(save), str(pig), str(level)]
    if entry is not None:
        cmd.append(entry)
    result = subprocess.run(cmd, capture_output=True, text=True, check=False)
    if (result.returncode or not result.stdout.startswith(f'0: end of file at {save.stat().st_size}\n') or
            not result.stdout.endswith('position_decision=1\n')):
        raise ValueError('spatial prerequisite failed: ' + result.stdout)
    return result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library', type=Path)
    parser.add_argument('executable', type=Path)
    parser.add_argument('--archive', required=True, type=Path)
    parser.add_argument('--root', required=True, action='append')
    parser.add_argument('--fallback')
    parser.add_argument('--special', type=Path)
    parser.add_argument('--special-root')
    args = parser.parse_args()
    if args.special and not args.special_root:
        parser.error('--special requires --special-root')
    paths = [args.archive] + ([args.special] if args.special else [])
    hashes = {p: sha(p.read_bytes()) for p in paths}
    roots = args.root + [r for r in (args.fallback, args.special_root) if r]
    assets, saves, _ = scan(args.archive, roots)
    chosen = {key(r): r for r in args.root}
    cases = [(chosen[key(str(PurePosixPath(n).parent))], d) for n,d in saves
             if key(str(PurePosixPath(n).parent)) in chosen]
    if args.special:
        _, saves, _ = scan(args.special, [])
        cases.extend((args.special_root, d) for _,d in saves)
    if not cases:
        raise ValueError('no selected v7 saves')
    verifier, totals = Verifier(args.library), Counter()
    exe = args.executable.resolve()
    with tempfile.TemporaryDirectory() as directory:
        src, dst, pig, level = (Path(directory)/n for n in ('original.sg0','staged.sg0','assets.pig','level.bin'))
        for index, (root, data) in enumerate(cases, 1):
            p, l, entry, _, _ = resolve(assets, root, args.fallback, data)
            src.write_bytes(data); pig.write_bytes(p); level.write_bytes(l)
            baseline = assess(exe, src, pig, level, entry)
            totals['originals'] += 1
            for groups, noop in ((0, True), (0, False), (1, False), (3, False),
                                 (7, False), (15, False), (23, False), (31, False)):
                intent, staged, patches = edit(data, groups, noop)
                dst.write_bytes(staged)
                verifier.check(src, dst, intent, patches, 0, 0)
                if assess(exe, dst, pig, level, entry) != baseline:
                    raise ValueError('staged spatial report changed')
                if dst.read_bytes() != staged:
                    raise ValueError('staged copy modified')
                totals['accepted copies'] += 1
                totals['noop copies' if noop else 'edited copies'] += 1
                if groups == 31:
                    totals['renewal' if intent.cloak == 2 else 'off fallback'] += 1
                    # Independent plan omission, protected byte change, truncation, trailing byte.
                    verifier.check(src, dst, intent, patches[:-1], 5, 0)
                    totals['omitted plan rejected'] += 1
                    bad = bytearray(staged); bad[-1] ^= 1
                    for damaged in (bad, staged[:-1], staged+b'\0'):
                        dst.write_bytes(damaged)
                        verifier.check(src, dst, intent, patches, 0, 6)
                        if dst.read_bytes() != damaged:
                            raise ValueError('negative copy modified')
                        totals['bad output rejected'] += 1
            if (src.read_bytes(), pig.read_bytes(), level.read_bytes()) != (data, p, l):
                raise ValueError('private working input changed')
            print(f'case {index}: 8 accepted copies; 4 negative checks', flush=True)
    if any(sha(p.read_bytes()) != digest for p,digest in hashes.items()):
        raise ValueError('original archive changed')
    print('Totals:', dict(totals))
    print('Original archive hashes unchanged:', *hashes.values())


if __name__ == '__main__':
    main()
