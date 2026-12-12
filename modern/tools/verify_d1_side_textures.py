#!/usr/bin/env python3
"""Reproduce private geometry/texture tests with the compiled C89 geometry and AI helpers."""
import argparse
import ctypes as C
import hashlib
import os
from pathlib import Path
import struct
import tempfile

from inspect_d1_side_textures import mine_sides, inspect, u32, take


class Geometry(C.Structure):
    _fields_ = [('segments', C.c_uint), ('boundary', C.c_ubyte * 900),
                ('external', C.c_ubyte * 900), ('children', (C.c_ushort * 6) * 900),
                ('stations', C.c_uint), ('robot_centers', C.c_uint),
                ('station_segment', C.c_ushort * 50), ('robot_station', C.c_ushort * 20),
                ('station_type', C.c_ubyte * 50), ('robot_original_segment', C.c_ushort * 20)]


class StructureReport(C.Structure):
    _fields_ = [('section', C.c_char_p), ('offset', C.c_ulong), ('between_levels', C.c_int)]


class AiReferences(C.Structure):
    _fields_ = [('objects', C.c_ubyte * 44), ('points', C.c_ubyte * 313),
                ('steps', C.c_ubyte * 313)]


def check_ai(lib, g, save, pos, objects, name):
    refs = AiReferences()
    paths = 0
    for i in range(objects):
        record = take(save, 5187 + i * 264, 264)
        if not lib.dms_d1_ai_object(C.byref(refs), i, record):
            raise ValueError(f'{name}: AI object {i} rejected')
        if record[4] != 255 and record[10] == 1:
            start, length = struct.unpack_from('<HH', record, 172)
            paths += start != 65535 and length != 0
    # Reactor timer, robot centers, reactor links, fuel centers, reactor state.
    pos += 8
    pos += 4 + u32(save, pos) * 16
    pos += 42
    pos += 4 + u32(save, pos) * 40
    pos += 20 + 8 + 350 * 184
    points = take(save, pos, 2500 * 16)
    steps = same = negative = 0
    mutation = None
    previous = 0
    for i in range(2500):
        record = points[i*16:(i+1)*16]
        if not lib.dms_d1_ai_point(C.byref(refs), i, record, g.segments):
            raise ValueError(f'{name}: AI point {i} rejected')
        current = struct.unpack_from('<I', record)[0]
        if lib.dms_d1_ai_step_required(C.byref(refs), i):
            if not lib.dms_d1_geometry_path_step(C.byref(g), previous, current):
                raise ValueError(f'{name}: disconnected AI step {i}: {previous}->{current}')
            steps += 1
            same += previous == current
            if not negative:
                # An in-range point in a nonadjacent segment must pass the
                # point-index check but fail the topological transition.
                for candidate in range(g.segments):
                    if candidate == previous or candidate in g.children[previous]:
                        continue
                    damaged = struct.pack('<I', candidate) + record[4:]
                    if (not lib.dms_d1_ai_point(C.byref(refs), i, damaged, g.segments) or
                            lib.dms_d1_geometry_path_step(C.byref(g), previous, candidate)):
                        raise ValueError(f'{name}: invalid transition test failed')
                    negative += 1
                    mutation = (pos + i * 16, candidate)
                    break
        previous = current
    return paths, steps, same, negative, mutation


def describe_centers(save, pos):
    pos += 8
    count = u32(save, pos)
    pos += 4
    robots = [struct.unpack_from('<hh', take(save, pos + i*16, 16), 12)
              for i in range(count)]
    pos += count * 16 + 42
    count = u32(save, pos)
    pos += 4
    stations = [struct.unpack_from('<ii', take(save, pos + i*40, 40))
                for i in range(count)]
    print(f'  robot center (segment, station): {robots}')
    print(f'  station (type, segment): {stations}')


def check_integrated(lib, save_path, pig, level, save, mutation):
    report = StructureReport()
    status = lib.dms_check_d1_geometry(os.fsencode(save_path), os.fsencode(pig),
                                      os.fsencode(level), None, C.byref(report))
    if status or report.offset != len(save):
        raise ValueError(f'{save_path.name}: integrated status {status}, {report.section}, offset {report.offset}')
    if mutation is None:
        return 0
    offset, candidate = mutation
    damaged = bytearray(save)
    struct.pack_into('<I', damaged, offset, candidate)
    with tempfile.TemporaryDirectory() as tmp:
        bad = Path(tmp) / 'invalid.sg'
        bad.write_bytes(damaged)
        status = lib.dms_check_d1_geometry(os.fsencode(bad), os.fsencode(pig),
                                          os.fsencode(level), None, C.byref(report))
        if status != 7 or report.section != b'AI path adjacency':
            raise ValueError(f'{save_path.name}: integrated mutation status {status}, {report.section}')
    return 1


def compare_original_centers(save, rdl, pos):
    # Independent evidence: read the original packed v25 matcen records.
    game = u32(rdl, 12)
    offset, count, width = struct.unpack_from('<III', rdl, game + 107)
    robots = u32(save, pos + 8)
    if count != robots or width != 16:
        raise ValueError('original and saved robot center table shape differ')
    robot_start = pos + 12
    station_count = robot_start + robots * 16 + 42
    stations = u32(save, station_count)
    station_start = station_count + 4
    differences = []
    for i in range(count):
        original = struct.unpack_from('<H', rdl, offset + i * width + 12)[0]
        saved, station = struct.unpack_from('<HH', save, robot_start + i * 16 + 12)
        if original != saved or station >= stations:
            raise ValueError('saved robot center differs from original segment or station range')
        actual = u32(save, station_start + station * 40 + 4)
        if saved != actual:
            differences.append((i, original, actual))
    return differences


def check_center_mutations(lib, pig, level, save, pos, segments):
    # Change valid, in-range values without modifying the record lengths.
    robots = u32(save, pos + 8)
    robot_start = pos + 12
    station_count = robot_start + robots * 16 + 42
    stations = u32(save, station_count)
    station_start = station_count + 4
    changes = []
    if robots:
        original, station = struct.unpack_from('<HH', save, robot_start + 12)
        changes.append((robot_start + 12, '<H', (original + 1) % segments, b'robot centers'))
        if stations > 1:
            changes.append((robot_start + 14, '<H', (station + 1) % stations, b'robot centers'))
    if stations:
        kind, segment = struct.unpack_from('<II', save, station_start)
        changes.append((station_start, '<I', kind % 4 + 1, b'fuel centers'))
        changes.append((station_start + 4, '<I', (segment + 1) % segments, b'fuel centers'))
    with tempfile.TemporaryDirectory() as tmp:
        bad = Path(tmp) / 'invalid.sg'
        for offset, fmt, value, section in changes:
            damaged = bytearray(save)
            struct.pack_into(fmt, damaged, offset, value)
            bad.write_bytes(damaged)
            report = StructureReport()
            status = lib.dms_check_d1_geometry(os.fsencode(bad), os.fsencode(pig),
                                              os.fsencode(level), None, C.byref(report))
            if status != 7 or report.section != section:
                raise ValueError(f'{level.name}: center mutation status {status}, {report.section}')
    return len(changes)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('library', type=Path, help='compiled geometry and AI helper shared library')
    p.add_argument('saves', type=Path, help='directory of anonymized save copies')
    p.add_argument('levels', type=Path, help='directory of matching stem.rdl files')
    p.add_argument('--textures', type=int, required=True, choices=range(1, 801), metavar='1..800')
    p.add_argument('--pig', type=Path, help='matching PIG; also run the full integrated validator')
    args = p.parse_args()
    lib = C.CDLL(str(args.library.resolve()))
    libc = C.CDLL(None)
    libc.fopen.argtypes = [C.c_char_p, C.c_char_p]
    libc.fopen.restype = C.c_void_p
    libc.fclose.argtypes = [C.c_void_p]
    libc.fclose.restype = C.c_int
    lib.dms_d1_geometry_read.argtypes = [C.c_void_p, C.c_long, C.c_long,
                                         C.c_uint, C.c_uint, C.POINTER(Geometry)]
    lib.dms_d1_geometry_texture.argtypes = [C.POINTER(Geometry)] + [C.c_uint] * 6
    lib.dms_d1_ai_object.argtypes = [C.POINTER(AiReferences), C.c_uint, C.c_char_p]
    lib.dms_d1_ai_point.argtypes = [C.POINTER(AiReferences), C.c_uint, C.c_char_p, C.c_uint]
    lib.dms_d1_ai_step_required.argtypes = [C.POINTER(AiReferences), C.c_uint]
    lib.dms_d1_geometry_path_step.argtypes = [C.POINTER(Geometry), C.c_uint, C.c_uint]
    if args.pig is not None:
        lib.dms_check_d1_geometry.argtypes = [C.c_char_p] * 4 + [C.POINTER(StructureReport)]
        pig_hash = hashlib.sha256(args.pig.read_bytes()).digest()
    checked = mutations = ignored = topology_mutations = connections = 0
    integrated = integrated_negatives = integrated_failures = center_negatives = 0
    paths = steps = same = ai_negatives = legacy_centers = 0
    files = sorted(f for f in args.saves.iterdir() if f.is_file())
    if not files:
        raise ValueError('no save copies supplied')
    for f in files:
        level = args.levels / (f.stem + '.rdl')
        save, rdl = f.read_bytes(), level.read_bytes()
        child_offsets = []
        sides = mine_sides(rdl, child_offsets)
        connections += len(child_offsets)
        _, differences, outliers = inspect(save, rdl, args.textures)
        if differences:
            raise ValueError(f'{f.name}: wall index differences')
        mine = u32(rdl, 8)
        vertices = struct.unpack_from('<H', rdl, mine + 1)[0]
        g = Geometry()
        stream = libc.fopen(os.fsencode(level), b'rb')
        if not stream:
            raise OSError(f'cannot open {level}')
        try:
            if not lib.dms_d1_geometry_read(stream, mine + 5 + vertices * 12,
                                            u32(rdl, 12), vertices, len(sides)//6, C.byref(g)):
                raise ValueError(f'{f.name}: C89 geometry rejected')
        finally:
            libc.fclose(stream)
        if not child_offsets:
            raise ValueError(f'{f.name}: no internal link to mutate')
        # Replace one internal link by the external sentinel. The serialized
        # record length stays identical, so only topology should reject it.
        damaged = bytearray(rdl)
        struct.pack_into('<H', damaged, child_offsets[0], 65534)
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / 'invalid.rdl'
            bad.write_bytes(damaged)
            stream = libc.fopen(os.fsencode(bad), b'rb')
            if not stream:
                raise OSError('cannot open temporary topology fixture')
            try:
                invalid = Geometry()
                if lib.dms_d1_geometry_read(stream, mine + 5 + vertices * 12,
                        u32(rdl, 12), vertices, len(sides)//6, C.byref(invalid)) or invalid.segments:
                    raise ValueError(f'{f.name}: missing reciprocal link accepted')
            finally:
                libc.fclose(stream)
        topology_mutations += 1
        pos = 5183
        walls = []
        for width in (264, 24, 16, 54):
            count = u32(save, pos)
            pos += 4
            block = take(save, pos, count * width)
            if width == 24:
                walls = [block[i * width + 16] for i in range(count)]
            pos += count * width
        mutated = False
        for i, (child, _, _, _) in enumerate(sides):
            wall, primary, secondary = struct.unpack('<HHH', take(save, pos, 6))
            pos += 6
            wall_type = 255 if wall == 65535 else walls[wall]
            prefix = (C.byref(g), i//6, i%6, wall_type, args.textures)
            if not lib.dms_d1_geometry_texture(*prefix, primary, secondary):
                raise ValueError(f'{f.name}: resource rejected at side {i}')
            checked += 1
            if not mutated and child == 65535:
                if (lib.dms_d1_geometry_texture(*prefix, args.textures, secondary) or
                        lib.dms_d1_geometry_texture(*prefix, primary, 49152 | args.textures)):
                    raise ValueError(f'{f.name}: invalid boundary texture accepted')
                mutations += 2
                mutated = True
        differences = compare_original_centers(save, rdl, pos)
        legacy_centers += len(differences)
        if differences:
            print(f'{f.name}: original/saved matcen segment vs station segment {differences}')
        p_count, s_count, same_count, neg_count, mutation = check_ai(lib, g, save, pos, u32(save, 5183), f.name)
        paths += p_count
        steps += s_count
        same += same_count
        ai_negatives += neg_count
        if args.pig is not None:
            try:
                integrated_negatives += check_integrated(lib, f, args.pig, level, save, mutation)
                center_negatives += check_center_mutations(lib, args.pig, level, save, pos, g.segments)
                integrated += 1
            except ValueError as exc:
                print(f'INTEGRATED FAILURE: {exc}')
                if "b'fuel centers'" in str(exc):
                    describe_centers(save, pos)
                integrated_failures += 1
        ignored += len(outliers)
        for seg, side, child, wt, original, original2, primary, secondary in outliers:
            if (primary, secondary) != (original, original2):
                raise ValueError(f'{f.name}: outlier differs from original RDL at {seg}/{side}')
        if hashlib.sha256(f.read_bytes()).digest() != hashlib.sha256(save).digest():
            raise ValueError(f'{f.name}: save changed during test')
        if hashlib.sha256(level.read_bytes()).digest() != hashlib.sha256(rdl).digest():
            raise ValueError(f'{level.name}: level changed during test')
        print(f'{f.name}: {len(sides)} sides, {len(outliers)} original outliers')
    print(f'{len(files)} save/level pairs; {checked} sides; {mutations} negative checks; {ignored} outliers')
    print(f'{connections} directed internal links; {topology_mutations} broken return links rejected')
    print(f'{legacy_centers} legacy center segment discrepancies confirmed in original RDL records')
    print(f'{paths} allocated AI paths; {steps} steps ({same} same-segment); {ai_negatives} invalid in-range transitions rejected')
    if args.pig is not None:
        if hashlib.sha256(args.pig.read_bytes()).digest() != pig_hash:
            raise ValueError('PIG changed during test')
        print(f'{integrated} integrated saves passed; {integrated_failures} integrated failures; '
              f'{integrated_negatives} integrated AI mutations rejected; '
              f'{center_negatives} center mutations rejected')
    return int(integrated_failures != 0)


if __name__ == '__main__':
    raise SystemExit(main())
