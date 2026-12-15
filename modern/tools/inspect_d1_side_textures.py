#!/usr/bin/env python3
"""Research-only cross-check of DGSS v7 side textures against a loose DOS RDL."""
import argparse
from pathlib import Path
import struct


def take(data, pos, size):
    if pos < 0 or size < 0 or pos + size > len(data):
        raise ValueError('truncated record')
    return data[pos:pos + size]


def u16(data, pos):
    return struct.unpack('<H', take(data, pos, 2))[0]


def u32(data, pos):
    return struct.unpack('<I', take(data, pos, 4))[0]


def mine_sides(data, child_offsets=None, segment_vertices=None, uvls=None):
    if data[:8] != b'LVLP\x01\x00\x00\x00':
        raise ValueError('unsupported RDL')
    mine, end = u32(data, 8), u32(data, 12)
    if not 20 <= mine <= end <= len(data):
        raise ValueError('invalid mine boundaries')
    data = data[:end]
    if take(data, mine, 1) != b'\0':
        raise ValueError('unsupported compiled mine version')
    vertices, segments = u16(data, mine + 1), u16(data, mine + 3)
    if not 1 <= vertices <= 3600 or not 1 <= segments <= 900:
        raise ValueError('invalid mine counts')
    pos = mine + 5 + vertices * 12
    result = []
    for _ in range(segments):
        mask = take(data, pos, 1)[0]
        pos += 1
        children = []
        for bit in range(6):
            child = 65535
            if mask & (1 << bit):
                if child_offsets is not None and u16(data, pos) < segments:
                    child_offsets.append(pos)
                child = u16(data, pos)
                pos += 2
            children.append(child)
        if segment_vertices is not None:
            segment_vertices.append(struct.unpack("<8H", take(data, pos, 16)))
        pos += 16 + (4 if mask & 64 else 0) + 2
        mask = take(data, pos, 1)[0]
        pos += 1
        walls = []
        for bit in range(6):
            wall = 255
            if mask & (1 << bit):
                wall = take(data, pos, 1)[0]
                pos += 1
            walls.append(wall)
        for child, wall in zip(children, walls):
            primary = secondary = 0
            if child == 65535 or wall != 255:
                primary = u16(data, pos)
                pos += 2
                if primary & 32768:
                    secondary = u16(data, pos)
                    pos += 2
                primary &= 32767
                raw_uvls = take(data, pos, 24)
                if uvls is not None:
                    uvls.append(tuple(struct.iter_unpack('<hhH', raw_uvls)))
                pos += 24
            elif uvls is not None:
                uvls.append(None)
            result.append((child, wall, primary, secondary))
    if pos != end:
        raise ValueError('mine length mismatch')
    return result


def inspect(save, rdl, textures):
    if save[:8] != b'DGSS\x07\x00\x00\x00' or u32(save, 5028) != 0:
        raise ValueError('unsupported save header or between-level state')
    sides = mine_sides(rdl)
    pos = 5183
    walls = []
    for width, maximum in [(264, 350), (24, 175), (16, 50), (54, 100)]:
        count = u32(save, pos)
        if count > maximum or (width == 264 and not count):
            raise ValueError('invalid count')
        pos += 4
        block = take(save, pos, count * width)
        if width == 24:
            walls = [block[i * width + 16] for i in range(count)]
        pos += count * width
    outliers = []
    wall_differences = 0
    for index, (child, wall, original, original2) in enumerate(sides):
        saved_wall, primary, secondary = struct.unpack('<HHH', take(save, pos, 6))
        pos += 6
        if saved_wall != 65535 and saved_wall >= len(walls):
            raise ValueError('invalid wall reference')
        wall_differences += saved_wall != (65535 if wall == 255 else wall)
        if primary >= textures or (secondary & 16383) >= textures:
            wall_type = 255 if saved_wall == 65535 else walls[saved_wall]
            outliers.append((index // 6, index % 6, child, wall_type,
                             original, original2, primary, secondary))
    return len(sides), wall_differences, outliers


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('save', type=Path)
    parser.add_argument('rdl', type=Path)
    parser.add_argument('--textures', type=int, required=True, choices=range(1, 801),
                        metavar='1..800')
    args = parser.parse_args()
    try:
        count, differences, outliers = inspect(args.save.read_bytes(),
                                               args.rdl.read_bytes(), args.textures)
    except (OSError, ValueError, struct.error) as exc:
        print(f'probe failed: {exc}')
        return 1
    print(f'sides={count}; wall index differences={differences}; texture outliers={len(outliers)}')
    for seg, side, child, wall_type, t1, t2, s1, s2 in outliers:
        print(f'segment={seg} side={side} child={child} wall_type={wall_type} '
              f'RDL={t1},{t2} save={s1},{s2}')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
