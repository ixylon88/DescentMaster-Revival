#!/usr/bin/env python3
"""Independent, read-only D1 Registered stock-placement research, not a save reader."""
import argparse
from dataclasses import dataclass, replace
import hashlib
import json
from pathlib import Path
import re
import struct

from inspect_d1_side_textures import mine_sides

NAMES = tuple(f"levels{i}.rdl" for i in (3, 2, 1)) + tuple(
    f"level{i:02}.rdl" for i in range(1, 28))
SCHEMA = "d1-stock-placement-research"
DIGEST_FIELDS = ("level_sha256", "mission_sha256", "gameplay_sha256",
                 "hog_sha256", "pig_sha256")
PROBE_HASH = "58d9773875d5168aa34f22a74b4a04c69fab7dd8ffb62c6d69cb8539c1201084"
MOVEMENT = {0: 0, 1: 64, 3: 12}
CONTROL = {0: 0, 1: 24, 2: 10, 4: 0, 5: 0, 9: 8, 12: 0,
           13: 4, 14: 4, 16: 0}
RENDER = {0: 0, 1: 72, 2: 9, 3: 0, 4: 9, 5: 9, 6: 72, 7: 9}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def take(data, offset, size):
    require(0 <= offset <= len(data) and 0 <= size <= len(data)-offset,
            "truncated data")
    return data[offset:offset+size]


def unpack(fmt, data, offset):
    return struct.unpack(fmt, take(data, offset, struct.calcsize(fmt)))


def read_hog(data):
    require(data[:3] == b"DHF", "not a D1 HOG")
    pos, mines = 3, {}
    while pos < len(data):
        field, size = unpack("<13sI", data, pos)
        require(b"\0" in field, "unterminated HOG name")
        name = field.split(b"\0", 1)[0].decode("ascii").lower()
        pos += 17
        entry = take(data, pos, size)
        if name in NAMES:
            require(name not in mines and size, "duplicate/empty stock mine")
            mines[name] = entry
        pos += size
    require(set(mines) == set(NAMES), "incomplete registered mission")
    return mines


def decode_row(data):
    pos, pixels = 0, bytearray()
    while pos < len(data):
        token = data[pos]
        pos += 1
        if token == 224:
            require(pos == len(data) and len(pixels) == 64, "invalid RLE end")
            return bytes(pixels)
        if token >= 225:
            operand = take(data, pos, 1)
            pos += 1
            pixels.extend(operand * (token & 31))
        else:
            pixels.append(token)
        require(len(pixels) <= 64, "RLE overflow")
    raise ValueError("missing RLE end")


def gameplay_digest(data):
    directory, = unpack("<I", data, 0)
    require(4 <= directory <= len(data), "PIG directory")
    bitmap_count, sound_count = unpack("<II", data, directory)
    require(0 < bitmap_count <= 1800 and sound_count <= 255, "PIG counts")
    start = directory + 8 + bitmap_count*17 + sound_count*20
    require(start <= len(data), "PIG header bounds")
    digest = hashlib.sha256(("D1-gameplay-v1\n" + sha(data[:directory]) + "\n").encode())
    mask_count = 0
    for i in range(bitmap_count):
        h = take(data, directory+8+i*17, 17)
        if h[9] + (256 if h[8] & 128 else 0) != 64 or h[10] != 64:
            continue
        flags = h[11]
        offset = start + unpack("<I", h, 13)[0]
        if flags & 8:
            size, = unpack("<I", data, offset)
            image = take(data, offset, size)
            sizes = take(image, 4, 64)
            pos, rows = 68, []
            for n in sizes:
                rows.append(decode_row(take(image, pos, n)))
                pos += n
            require(pos == len(image), "RLE size mismatch")
            pixels = b"".join(rows)
        else:
            pixels = take(data, offset, 4096)
        mask = bytes(ord("T") if x == 255 else ord("H")
                     if x == 254 and flags & 2 else ord(".") for x in pixels)
        digest.update(f"{i+1} {flags&3} ".encode() + mask + b"\n")
        mask_count += 1
    return digest.hexdigest(), mask_count


@dataclass(frozen=True)
class Record:
    ordinal: int
    type: int
    id: int
    flags: int
    render: int

    @property
    def present(self):
        return not self.flags & 2

    @property
    def admitted(self):
        return self.present and (
            (self.type == 7 and self.id in (1, 2) and self.render == 5)
            or (self.type == 3 and self.render == 4))


@dataclass(frozen=True)
class Mine:
    name: str
    digests: tuple
    segments: int
    records: tuple

    @property
    def basis(self):
        return dict(name=self.name, **dict(zip(DIGEST_FIELDS, self.digests)))

    @property
    def prefix(self):
        return tuple(r for kind in (7, 3) for r in self.records if r.type == kind)

    @property
    def initial(self):
        return tuple(r.present for r in self.prefix)


def read_mine(name, data, other_digests):
    require(data[:8] == b"LVLP\x01\x00\x00\x00", "not registered RDL v1")
    mine, game, _ = unpack("<III", data, 8)
    require(20 <= mine < game < len(data), "RDL offsets")
    segments = len(mine_sides(data)) // 6
    signature, version, size = unpack("<HHI", data, game)
    require((signature, version, size) == (0x6705, 25, 119), "game directory")
    offset, count, _ = unpack("<iii", data, game+35)
    require(game+size <= offset < len(data) and 1 <= count <= 350, "object directory")
    limits = [len(data)]
    for field in (47, 59, 71, 83, 95, 107):
        section, = unpack("<i", data, game+field)
        require(section == -1 or 0 <= section <= len(data), "section offset")
        if section > offset:
            limits.append(section)
    end = min(limits)
    pos, records = offset, []
    for ordinal in range(count):
        obj = take(data[:end], pos, 79)
        kind, ident, control, motion, render, flags, segment = unpack("<6Bh", obj, 0)
        require(0 <= segment < segments, "invalid object segment")
        require(motion in MOVEMENT and control in CONTROL and render in RENDER,
                "unknown object variant")
        pos += 79 + MOVEMENT[motion] + CONTROL[control] + RENDER[render]
        require(pos <= end, "object crosses section boundary")
        records.append(Record(ordinal, kind, ident, flags, render))
    require(pos == end, f"{name}: object end {pos} != section {end}")
    return Mine(name, (sha(data), *other_digests), segments, tuple(records))


def canonical(obj):
    return (json.dumps(obj, sort_keys=True, separators=(",", ":"), ensure_ascii=True)
            + "\n").encode("ascii")


def unique(pairs):
    result = {}
    for key, value in pairs:
        require(key not in result, "duplicate JSON key")
        result[key] = value
    return result


def decode(raw, mine):
    """Pure reconstruction; returns a detached fixed-prefix presence vector."""
    require(len(raw) <= 16384, "fragment too large")
    obj = json.loads(raw.decode("ascii"), object_pairs_hook=unique)
    require(type(obj) is dict and set(obj) == {"format", "revision", "basis", "removed"},
            "unexpected fragment fields")
    require(obj["format"] == SCHEMA and type(obj["revision"]) is int
            and obj["revision"] == 1, "unsupported fragment")
    require(type(obj["basis"]) is dict and obj["basis"] == mine.basis, "wrong basis")
    removed = obj["removed"]
    require(type(removed) is list and len(removed) <= len(mine.prefix)
            and all(type(x) is int for x in removed), "invalid removal list")
    require(removed == sorted(set(removed)), "removals not strictly increasing")
    admitted = {r.ordinal for r in mine.prefix if r.admitted}
    require(set(removed) <= admitted, "removal outside admitted placement scope")
    require(raw == canonical(obj), "noncanonical fragment")
    return tuple(r.present and r.ordinal not in removed for r in mine.prefix)


def encode(mine, observed):
    require(len(observed) == len(mine.prefix) and all(type(x) is bool for x in observed),
            "invalid observed presence")
    require(all(was or not now for was, now in zip(mine.initial, observed)),
            "initially absent placement revived")
    removed = sorted(r.ordinal for r, now in zip(mine.prefix, observed) if r.present and not now)
    raw = canonical(dict(format=SCHEMA, revision=1, basis=mine.basis, removed=removed))
    require(decode(raw, mine) == observed, "unrepresentable projection")
    return raw


def log_check(raw, mines):
    require(sha(raw) == PROBE_HASH, "unexpected reference probe SHA-256")
    counts, ids, contacts = {}, {}, {}
    for line in raw.decode("ascii").splitlines():
        p = re.fullmatch(r"(\S+) PASS segments=(\d+) robots=(\d+) hostages=(\d+) pickups=(\d+) removed=(\d+)", line)
        if p:
            name = p[1]
            require(name not in counts and name in mines, "duplicate/unknown probe mine")
            mine = mines[name]
            expected = (mine.segments, sum(r.type == 2 for r in mine.records),
                        sum(r.type == 3 for r in mine.records), len(mine.prefix))
            actual = tuple(map(int, p.groups()[1:]))
            require(actual[:4] == expected, f"{name}: count mismatch {actual[:4]} != {expected}")
            counts[name] = actual
            continue
        if line.startswith("BASIS "):
            _, name, *digests = line.split()
            require(name not in ids and name in mines and tuple(digests) == mines[name].digests,
                    f"{name}: identity mismatch")
            ids[name] = digests
            continue
        if line.startswith("PLACEMENT PASS "):
            _, _, kind, *items = line.split()
            require(kind not in contacts, "duplicate contact")
            ordinals = tuple(int(x[7:]) for x in items if x.startswith("record="))
            slots = tuple(int(x[5:]) for x in items if x.startswith("slot="))
            require(len(ordinals) == len(slots) and len(items) == 2*len(slots), "probe contact")
            contacts[kind] = (ordinals, slots)
            continue
        require(line == "STOCK MINE PASS: 27 regular and 3 secret mines, independent loads, ticks 1 through 4.",
                "unknown probe line")
    require(set(counts) == set(ids) == set(mines), "incomplete probe")
    require(set(contacts) == {"shield", "hostage", "shield+energy"}, "missing contact")
    return counts, contacts


def reject(action):
    try:
        action()
    except (ValueError, UnicodeError, RecursionError):
        return
    raise AssertionError("invalid input admitted")


def fragment_tests(mine, other, raw):
    obj = json.loads(raw)
    before = decode(raw, mine)
    tests = []
    for key in mine.basis:
        changed = dict(obj, basis=dict(obj["basis"], **{key: "x"}))
        tests.append(canonical(changed))
    tests += [canonical(dict(obj, revision=2)), canonical(dict(obj, revision=True)),
              canonical(dict(obj, extra=0)), raw[:-1], raw.replace(b'"revision":1', b'"revision":1,"revision":1'),
              b" " * 16385, b"\xff", canonical(dict(obj, removed=[True])),
              canonical(dict(obj, removed=[-1])), canonical(dict(obj, removed=[350])),
              canonical(dict(obj, removed=[13, 13])), canonical(dict(obj, removed=[13, 2])),
              canonical(dict(obj, removed=[next(r.ordinal for r in mine.records if r.type == 2)])),
              canonical(dict(obj, removed=[next(r.ordinal for r in mine.prefix if not r.admitted)]))]
    for bad in tests:
        reject(lambda: decode(bad, mine))
        require(decode(raw, mine) == before, "valid retry changed after rejection")
    reject(lambda: decode(raw, other))
    require(decode(raw, mine) == before, "valid retry changed")
    # Same RDL digest under a different logical name is still another basis.
    reject(lambda: decode(raw, replace(mine, name="level02.rdl")))
    # Model an initially dead placement; it is absent without a tombstone.
    changed = tuple(replace(r, flags=r.flags | 2) if r.ordinal == 13 else r
                    for r in mine.records)
    dead = replace(mine, records=changed)
    require(decode(encode(dead, dead.initial), dead) == dead.initial,
            "initially absent baseline mismatch")
    reject(lambda: decode(raw, dead))
    revived = tuple(True if r.ordinal == 13 else p for r, p in zip(dead.prefix, dead.initial))
    reject(lambda: encode(dead, revived))
    # A nonadmitted disappearance cannot be silently reduced to an empty delta.
    unsupported = next(i for i, r in enumerate(mine.prefix) if r.present and not r.admitted)
    reject(lambda: encode(mine, tuple(False if i == unsupported else p
                                      for i, p in enumerate(mine.initial))))
    return len(tests)+5


def run(hog, pig, probe, output):
    original = (hog.read_bytes(), pig.read_bytes(), probe.read_bytes())
    hog_data, pig_data, probe_data = original
    levels = read_hog(hog_data)
    mission = sha(("D1-stock-v1\n" + "".join(f"{n} {sha(levels[n])}\n" for n in NAMES)).encode())
    gameplay, masks = gameplay_digest(pig_data)
    common = mission, gameplay, sha(hog_data), sha(pig_data)
    mines = {n: read_mine(n, levels[n], common) for n in NAMES}
    counts, contacts = log_check(probe_data, mines)
    mine = mines["level01.rdl"]
    observed = {"unchanged": ((), ())} | contacts
    kinds = {"shield": [(7, 2)], "hostage": [(3, None)],
             "shield+energy": [(7, 2), (7, 1)]}
    output.mkdir(parents=True, exist_ok=False)
    results = {}
    for label, (ordinals, slots) in observed.items():
        require(len(slots) == len(kinds.get(label, [])), "wrong contact count")
        for i, (ordinal, slot) in enumerate(zip(ordinals, slots)):
            r = mine.prefix[slot]
            kind, ident = kinds[label][i]
            require(r.ordinal == ordinal and r.admitted and r.type == kind
                    and (ident is None or r.id == ident), "actual contact mismatch")
        expected = tuple(False if i in slots else p for i, p in enumerate(mine.initial))
        raw = encode(mine, expected)
        path = output / (label + ".json")
        path.write_bytes(raw)
        require(decode(path.read_bytes(), mine) == expected, "persisted roundtrip mismatch")
        require(tuple(json.loads(raw)["removed"]) == ordinals, "wrong original ordinals")
        results[label] = dict(removed=list(ordinals), slots=list(slots), bytes=len(raw), sha256=sha(raw))
    rejected = fragment_tests(mine, mines["level02.rdl"], (output/"shield.json").read_bytes())
    require(all(path.read_bytes() == initial for path, initial in zip((hog,pig,probe), original)),
            "input changed")
    result = dict(status="PASS", basis=mine.basis, wall_masks=masks, mines=len(mines),
                  total_robots=sum(c[1] for c in counts.values()),
                  total_hostages=sum(c[2] for c in counts.values()),
                  total_prefix=sum(c[3] for c in counts.values()),
                  level01_records=len(mine.records), level01_prefix=len(mine.prefix),
                  reference_probe_sha256=sha(probe_data), fragments=results,
                  rejected_fragments=rejected, secret_first_tick_removals=counts["levels1.rdl"][-1],
                  new_game_runs=0)
    (output/"summary.json").write_bytes(canonical(result))
    print(json.dumps(result, indent=2, sort_keys=True))


def self_test():
    require(decode_row(bytes([255, 224, 255, 255, 226, 254, 224]))
            == bytes([224])*31 + bytes([255])*31 + bytes([254])*2, "RLE operand")
    for row in (b"", bytes([224]), bytes([255, 2, 224]),
                bytes([255, 2, 255, 2, 227, 2, 224])):
        reject(lambda: decode_row(row))
    print("RLE synthetic checks PASS")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    for arg in ("hog", "pig", "probe", "output"):
        parser.add_argument("--"+arg, type=Path)
    args = parser.parse_args()
    if args.self_test:
        self_test()
    if any((args.hog, args.pig, args.probe, args.output)):
        if not all((args.hog, args.pig, args.probe, args.output)):
            parser.error("hog, pig, probe, output must all be supplied")
        run(args.hog, args.pig, args.probe, args.output)
    elif not args.self_test:
        parser.error("supply inputs or --self-test")


if __name__ == "__main__":
    main()
