#!/usr/bin/env python3
"""Independent, bounded read-only decoder for the A/P research ZIP subset.

Does not import the writer or the abstract delta implementation. The
existing independent field-contract oracle is reused for semantic checks.
No archive extraction, native linkage or editor write admission.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import zlib

import verify_d1_three_room_projection as fields

FORMAT = "d1-three-room-research"
RULES = "9e5f9c170830d58f0566a850b975109b0a899019"
LIMIT = 512 * 1024
MEMBER_LIMIT = 256 * 1024
NAMES = (b"manifest.json", b"delta.json")
COLLECTIONS = frozenset((
    "launcher.bolts", "launcher.free_slots", "launcher.alerts",
    "launcher.rendered.candidates", "launcher.rendered.drawn", "launcher.sounds",
    "feedback.messages", "feedback.sounds", "feedback.selections",
    "palette.mixed", "items.removed",
))
FIXED_ANCHORS = frozenset((
    "flight.ticks", "flight.remainder", "launcher.frame", "launcher.side_port",
    "launcher.shot_sequence", "launcher.pending_warning", "launcher.cloak.random",
    "launcher.factories.random", "launcher.debris.random",
))
# Exact canonical unplayed basis from the pinned synthetic native recipe.
# The separate input file must match this registry, not merely the archive.
BASE_DIGEST = {
    "A": "0d5b7e94664cd1e0545db0c82e665c8f615559f7e017a94ba7e0f37e46e3684c",
    "P": "903ee735cbf7f51f55b5bc3731ef1d12f66a806e1b0294bfc72740935ec5ddef",
}


def need(condition, message):
    if not condition:
        raise ValueError(message)


def bounded(path, limit):
    with path.open("rb") as stream:
        data = stream.read(limit + 1)
    need(len(data) <= limit, "file size limit")
    return data


def unzip(data):
    """Read the exact two-member ZIP32/STORED grammar, independently of zipfile.

    Verify local/central agreement, CRC, offsets, version, lengths, contiguous
    layout, and a single canonical EOCD. No extraction or decompression.
    """
    need(len(data) <= LIMIT, "archive size")
    cursor = 0

    def take(n):
        nonlocal cursor
        need(0 <= n <= len(data) - cursor, "truncated archive")
        out = data[cursor:cursor+n]
        cursor += n
        return out

    records, payloads = [], []
    for name in NAMES:
        off = cursor
        sig, ver, flags, method, time, date, crc, packed, size, nl, xl = struct.unpack(
            "<4s5H3I2H", take(30))
        need(sig == b"PK\x03\x04" and (ver, flags, method, time, date, xl) == (20, 0, 0, 0, 33, 0),
             "unsupported local ZIP header")
        need(nl == len(name) and take(nl) == name and packed == size <= MEMBER_LIMIT,
             "member name/size")
        raw = take(size)
        need(zlib.crc32(raw) == crc, "member CRC")
        records.append((off, crc, size))
        payloads.append(raw)
    central = cursor
    for name, (off, crc, size) in zip(NAMES, records):
        sig, made, ver, flags, method, time, date, actual_crc, packed, actual_size, nl, xl, cl, disk, internal, external, offset = struct.unpack(
            "<4s6H3I5H2I", take(46))
        need(sig == b"PK\x01\x02" and
             (made, ver, flags, method, time, date, xl, cl, disk, internal, external) ==
             (20, 20, 0, 0, 0, 33, 0, 0, 0, 0, 0x20), "unsupported central ZIP header")
        need((actual_crc, packed, actual_size, offset) == (crc, size, size, off)
             and nl == len(name) and take(nl) == name, "central/local mismatch")
    central_size = cursor - central
    sig, disk, c_disk, entries, total, size, offset, comment = struct.unpack("<4s4H2IH", take(22))
    need(sig == b"PK\x05\x06" and (disk, c_disk, entries, total, size, offset, comment) ==
         (0, 0, 2, 2, central_size, central, 0) and cursor == len(data), "ZIP directory/trailing data")
    return payloads


def read_json(raw):
    need(len(raw) <= MEMBER_LIMIT, "JSON extent")
    try:
        text = raw.decode("ascii")
    except UnicodeError as exc:
        raise ValueError("JSON ASCII required") from exc
    # Limit nesting before the general parser is invoked; quoted strings do
    # not count towards structural depth.
    depth, quoted, escape = 0, False, False
    for ch in text:
        if quoted:
            if escape:
                escape = False
            elif ch == "\\":
                escape = True
            elif ch == '"':
                quoted = False
        elif ch == '"':
            quoted = True
        elif ch in "[{":
            depth += 1
            need(depth <= 8, "JSON depth")
        elif ch in "]}":
            depth -= 1
            need(depth >= 0, "JSON structure")
    need(depth == 0 and not quoted, "JSON incomplete")

    def pairs(items):
        result = {}
        for k, v in items:
            need(k not in result, "duplicate JSON key")
            result[k] = v
        return result

    def integer(s):
        need(len(s) <= 21, "JSON integer length")
        return int(s)

    def illegal(_):
        raise ValueError("JSON floats/constants not supported")

    value = json.loads(text, object_pairs_hook=pairs, parse_int=integer,
                       parse_float=illegal, parse_constant=illegal)
    need(json.dumps(value, ensure_ascii=True, sort_keys=True, separators=(",", ":")).encode("ascii") == raw,
         "noncanonical JSON bytes")
    return value


def exact(obj, names):
    need(type(obj) is dict and obj.keys() == set(names), "unknown/missing JSON member")


def typed(entry):
    need(type(entry) is list and len(entry) == 2 and type(entry[0]) is str, "typed field")
    t, v = entry
    if t in fields.BOUNDS:
        need(type(v) is int and fields.BOUNDS[t][0] <= v <= fields.BOUNDS[t][1], "integer type/width")
    elif t == "bool":
        need(type(v) is bool, "boolean type")
    else:
        need(t in ("enum", "robot-ref", "owner") and type(v) is str
             and re.fullmatch(r"[A-Za-z0-9:]{1,48}", v), "symbolic type")
    return t, v


def name_ok(k):
    return type(k) is str and len(k) <= 128 and re.fullmatch(r"[A-Za-z0-9_]+(?:\.[A-Za-z0-9_]+)*", k)


def authority(rows):
    # Independent selection rule, not fields.logical()/make_delta()/rebuild().
    return {k:v for k,v in rows.items() if k.split(".", 1)[0] not in
            {"recipe", "gate", "derived", "observation"} and
            k not in {"launcher.primary", "launcher.secondary"}}


def read_basis(path, profile):
    data = bounded(path, MEMBER_LIMIT)
    digest = hashlib.sha256(data).hexdigest()
    need(profile in BASE_DIGEST and digest == BASE_DIGEST[profile], "unregistered/wrong basis")
    stream = io.StringIO(data.decode("ascii"), newline="")
    need(stream.readline() == f"D1-RESEARCH-BASIS\t1\t{profile}\n", "basis header")
    rows = fields.read_fields(stream)
    need(not stream.read(1), "basis trailing data")
    fields.validate(rows, 0, profile)
    return rows, digest


def required(k):
    return k.startswith("flight.entry.") or k.endswith("_random") or k in FIXED_ANCHORS


def collection(k):
    return next((p for p in COLLECTIONS if k.startswith(p+".")), None)


def apply(base, delta):
    exact(delta, ("set", "replace"))
    changes, replacements = delta["set"], delta["replace"]
    need(type(changes) is dict and type(replacements) is dict, "delta operation types")
    initial = authority(base)
    need({k for k in initial if required(k)} <= changes.keys(), "missing required anchor")
    result = initial.copy()
    for k, entry in changes.items():
        need(name_ok(k) and k in initial and collection(k) is None, "unknown/split scalar")
        val = typed(entry)
        need(val[0] == initial[k][0], "scalar type mismatch")
        need(required(k) or val != initial[k], "redundant scalar")
        if k.startswith("flight.entry."):
            need(val == initial[k], "changed registered mine entry")
        result[k] = val
    for prefix, rows in replacements.items():
        need(prefix in COLLECTIONS and type(rows) is dict and len(rows) <= 4096, "sequence operation")
        new = {}
        for key, entry in rows.items():
            need(name_ok(key), "invalid relative key")
            new[prefix+"."+key] = typed(entry)
        old = {k:v for k,v in initial.items() if k.startswith(prefix+".")}
        need(new != old, "redundant sequence")
        need(prefix+(".present" if prefix=="palette.mixed" else ".count") in new, "missing sequence extent")
        for key in old:
            del result[key]
        result.update(new)
    need(len(result) <= 4096, "authority extent")
    return result


def semantic(base, rows, profile, anchor):
    # Reconstitute separately validated diagnostic views from the authority.
    # No played reference fields are supplied here.
    base_authority = authority(base)
    projected = {k:v for k,v in base.items() if k not in base_authority}
    projected.update(rows)
    def val(k):
        need(k in rows, f"missing {k}")
        return rows[k][1]
    n = fields.tick_for(("control", anchor))
    remainder = (200000000 if anchor in ("first","cue-consumed") else
                 999999980 if anchor=="buffered" else ((n*1000000000+59)//60)*60-n*1000000000)
    need(val("flight.remainder")==remainder and val("launcher.frame")==n
         and val("launcher.appearance_sound_pending")==(anchor=="first")
         and val("flight.secondary")==(anchor=="buffered"), "fixture phase/clock mismatch")
    for k in ("flight_time","pickup_time"):
        projected["derived."+k] = ("i64", n*65536//60)
    projected["derived.used_slots"] = ("u32", val("launcher.bolts.count"))
    for i in range(3):
        projected[f"derived.hulls.1.position.{i}"] = rows[f"launcher.targets.1.motion.position.{i}"]
    projected["derived.hulls.1.segment"] = rows["launcher.targets.1.motion.segment"]
    for weapon in ("primary","secondary"):
        projected["launcher."+weapon] = ("u32", val("flight.pilot.inventory."+weapon))
    if profile == "P":
        removed = val("items.removed.count")
        for i in range(2):
            present = not (i == 0 and removed == 1)
            for k in ("present","active"):
                projected[f"derived.pickups.{i}.{k}"] = ("bool", present)
    fields.validate(projected, n, profile)
    if profile == "P":
        fields.pickup_phase(projected, ("control", anchor))


def decode_bytes(data, basis, profile, anchor=None):
    base, digest = basis
    manifest_raw, delta_raw = unzip(data)
    manifest, delta = read_json(manifest_raw), read_json(delta_raw)
    exact(manifest, ("format","version","rules","basis_sha256","profile","anchor","delta_sha256"))
    need(manifest["format"] == FORMAT and type(manifest["version"]) is int and manifest["version"] == 1
         and manifest["rules"] == RULES, "unsupported format/version/rules")
    need(manifest["profile"] == profile and manifest["basis_sha256"] == digest, "incompatible profile/basis")
    phase = manifest["anchor"]
    need(type(phase) is str and phase in fields.itinerary(profile)[0] and (anchor is None or anchor == phase),
         "unsupported/mismatched phase")
    need(manifest["delta_sha256"] == hashlib.sha256(delta_raw).hexdigest(), "delta digest")
    rows = apply(base, delta)
    semantic(base, rows, profile, phase)
    return phase, rows


def decode(path, basis, profile, anchor=None):
    return decode_bytes(bounded(path, LIMIT), basis, profile, anchor)


def write_authority(output, profile, records):
    with output.open("x", encoding="ascii", newline="\n") as f:
        f.write(f"D1-RECONSTRUCT\t1\t{profile}\n")
        for phase, rows in records:
            f.write(f"SNAP\t{phase}\n")
            for key, (t, value) in sorted(rows.items()):
                s = ("true" if value else "false") if t == "bool" else str(value)
                f.write(f"F\t{key}\t{t}\t{s}\n")
            f.write("END\n")
        f.write("DONE\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=("A","P"), required=True)
    parser.add_argument("--basis", type=Path, required=True)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--directory", type=Path)
    source.add_argument("--file", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    base = read_basis(args.basis, args.profile)
    if args.file is not None:
        need(args.output is None, "single-file inspection is read-only")
        phase, rows = decode(args.file, base, args.profile)
        print(f"RESEARCH READ PASS {args.profile}/{phase}: {len(rows)} typed authority fields; no editor write admission")
        return
    need(args.output is not None, "series requires output")
    records = []
    for anchor in fields.itinerary(args.profile)[0]:
        path = args.directory/(anchor+".d1research.zip")
        first = decode(path, base, args.profile, anchor)
        need(first == decode(path, base, args.profile, anchor), "repeated read differed")
        records.append(first)
    write_authority(args.output, args.profile, records)
    print(f"INDEPENDENT DISK READ PASS {args.profile}: {len(records)} archives; two independent reads each; {sum(len(r) for _,r in records)} authority rows")


if __name__ == "__main__":
    main()
