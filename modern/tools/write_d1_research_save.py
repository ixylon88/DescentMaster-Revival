#!/usr/bin/env python3
"""Generate and safely stage the narrow version-1 A/P research archives.

The standard-library ZIP writer and earlier logical-delta model are not
used by the independent envelope/operation decoder. This tool is not an
editor or a production save API.
"""
import argparse
import copy
import hashlib
import io
import json
import os
from pathlib import Path
import tempfile
import zipfile

import read_d1_research_save as reader
import verify_d1_three_room_projection as v

PIN = "9e5f9c170830d58f0566a850b975109b0a899019"


def canonical(value):
    return json.dumps(value, sort_keys=True, ensure_ascii=True, separators=(",", ":"), allow_nan=False).encode("ascii")


def digest(data):
    return hashlib.sha256(data).hexdigest()


def make_zip(entries):
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", compression=zipfile.ZIP_STORED, allowZip64=False) as archive:
        for name, data in entries:
            info = zipfile.ZipInfo(name, (1980,1,1,0,0,0))
            info.create_system = 0
            info.create_version = info.extract_version = 20
            info.external_attr = 0x20
            archive.writestr(info, data, compress_type=zipfile.ZIP_STORED)
    return buf.getvalue()


def envelope(profile, anchor, basis_digest, delta_raw, /, **overrides):
    manifest = dict(format="d1-three-room-research", version=1, rules=PIN,
                    basis_sha256=basis_digest, profile=profile, anchor=anchor,
                    delta_sha256=digest(delta_raw))
    manifest.update(overrides)
    return canonical(manifest), delta_raw


def archive_bytes(profile, anchor, basis_digest, delta_raw, /, **overrides):
    m, d = envelope(profile, anchor, basis_digest, delta_raw, **overrides)
    return make_zip((("manifest.json", m), ("delta.json", d)))


def basis_bytes(profile, rows):
    lines = [f"D1-RESEARCH-BASIS\t1\t{profile}\n"]
    for k,(t,x) in sorted(rows.items()):
        value = str(x).lower() if t=="bool" else str(x)
        lines.append(f"F\t{k}\t{t}\t{value}\n")
    return ("".join(lines)+"END\n").encode("ascii")


def delta_object(base, state):
    scalars, collections = v.make_delta(base, state)
    return dict(set=scalars, replace={p: {k[len(p)+1:]: value for k,value in rows.items()}
                                      for p,rows in collections.items()})


def activate(path, data, basis, profile, expected, inject=None):
    """Same-directory staged file; preserve last good bytes on failure.

    The failpoints simulate aborts rather than OS error return codes.
    No directory fsync/power-loss guarantee is asserted.
    """
    def fault(point):
        if inject == point:
            raise OSError("injected "+point)
    # Check the proposed bytes before touching a slot.
    v.require(reader.decode_bytes(data, basis, profile) == expected, "planned bytes differ")
    previous = reader.bounded(path, reader.LIMIT) if path.exists() else None
    if previous is not None:
        reader.decode_bytes(previous, basis, profile)
    tmp = None
    try:
        fault("open")
        with tempfile.NamedTemporaryFile(dir=path.parent, prefix=".d1-stage-", delete=False) as f:
            tmp = Path(f.name)
            if inject == "write":
                f.write(data[:len(data)//2])
                fault("write")
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        fault("close")
        if inject == "validate":
            # Actual corruption of the on-disk staged file, not just a
            # synthetic pre-validation exception.
            with tmp.open("r+b") as f:
                f.truncate(len(data)-1)
        v.require(reader.decode(tmp, basis, profile) == expected, "staged readback differs")
        fault("replace")
        # Narrow single-writer guard; not a lock or a concurrent-writer
        # guarantee. Never replace a target known to have changed.
        now = reader.bounded(path, reader.LIMIT) if path.exists() else None
        v.require(now == previous, "slot changed during staging")
        os.replace(tmp, path)
        tmp = None
    finally:
        if tmp is not None:
            tmp.unlink(missing_ok=True)


def rejected(label, fn):
    try:
        fn()
    except (ValueError, OSError):
        return
    raise ValueError("unexpected acceptance: "+label)


def controls(profile, directory, basis, objects, archives, observe=None):
    anchor = "first"
    valid = archives[anchor]
    d = objects[anchor]
    b = basis[1]
    count = 0

    def bad(label, data, expect=anchor, check_basis=basis):
        nonlocal count
        rejected(label, lambda: reader.decode_bytes(data, check_basis, profile, expect))
        count += 1
        if observe is not None:
            observe(label, data, expect, None)

    def invalid_delta(label, change):
        altered = copy.deepcopy(d)
        change(altered)
        bad(label, archive_bytes(profile, anchor, b, canonical(altered)))

    # Container failures; exact local/central headers, CRC, offsets and length.
    bad("truncation", valid[:-1])
    bad("trailing", valid+b"junk")
    bad("CRC", valid[:46]+bytes([valid[46]^1])+valid[47:])
    q=bytearray(valid); q[8]=8; bad("compression", bytes(q))
    q=bytearray(valid); q[6]=1; bad("encryption", bytes(q))
    q=bytearray(valid); q[18:22]=(reader.MEMBER_LIMIT+1).to_bytes(4,"little"); bad("size bomb",bytes(q))
    q=bytearray(valid); q[valid.index(b"PK\x01\x02")+42]^=1; bad("central offset",bytes(q))
    m, payload = envelope(profile, anchor, b, canonical(d))
    bad("duplicate member",make_zip((("manifest.json",m),("manifest.json",m))))
    bad("unsafe member",make_zip((("../manifest.json",m),("delta.json",payload))))
    bad("third member",make_zip((("manifest.json",m),("delta.json",payload),("extra",b""))))
    bad("outer size",b"x"*(reader.LIMIT+1))

    # JSON controls with valid ZIP CRCs and, for delta mutations, valid SHA.
    for field,value in (("version",2),("version",True),("format","wrong"),
                        ("rules","wrong"),("basis_sha256","0"*64),
                        ("profile","P" if profile=="A" else "A"),
                        ("anchor","tick0"),("anchor","buffered"),("delta_sha256","0"*64),
                        ("extra",1)):
        bad("manifest "+field, archive_bytes(profile,anchor,b,payload,**{field:value}))
    bad("duplicate JSON",archive_bytes(profile,anchor,b,b'{"replace":{},"set":{},"set":{}}'))
    bad("decimal",archive_bytes(profile,anchor,b,b'{"replace":{},"set":{"flight.ticks":["u64",1.0]}}'))
    bad("NaN",archive_bytes(profile,anchor,b,b'{"replace":{},"set":{"flight.ticks":["u64",NaN]}}'))
    bad("deep",archive_bytes(profile,anchor,b,b"["*10+b"0"+b"]"*10))
    bad("space",archive_bytes(profile,anchor,b,payload+b"\n"))
    bad("non-ASCII",archive_bytes(profile,anchor,b,b'{"replace":{},"set":{"x":"\xff"}}'))
    invalid_delta("unknown op",lambda x:x.update(add={}))
    invalid_delta("missing anchor",lambda x:x["set"].pop("flight.ticks"))
    invalid_delta("wrong integer width",lambda x:x["set"].update({"flight.ticks":["u64",-1]}))
    invalid_delta("bool as int",lambda x:x["set"].update({"flight.ticks":["u64",True]}))
    invalid_delta("wrong tick",lambda x:x["set"].update({"flight.ticks":["u64",2]}))
    invalid_delta("remainder overflow",lambda x:x["set"].update({"flight.remainder":["u64",1000000000]}))
    invalid_delta("in-range wrong remainder",lambda x:x["set"].update({"flight.remainder":["u64",200000001]}))
    invalid_delta("wrong pending phase",lambda x:x["set"].update({"launcher.appearance_sound_pending":["bool",False]}))
    invalid_delta("cache injection",lambda x:x["set"].update({"observation.pilot_radius":["i32",65536]}))
    invalid_delta("redundant mirror",lambda x:x["set"].update({"launcher.primary":["u32",0]}))
    invalid_delta("immutable entry",lambda x:x["set"].update({"flight.entry.energy":["i32",0]}))
    invalid_delta("unknown sequence",lambda x:x["replace"].update({"wrong":{"count":["u32",0]}}))
    invalid_delta("split pool",lambda x:x["set"].update({"launcher.free_slots.0":["u32",0]}))
    invalid_delta("missing pool extent",lambda x:x["replace"]["launcher.free_slots"].pop("count"))
    invalid_delta("duplicated pool slot",lambda x:x["replace"]["launcher.free_slots"].update({"0":x["replace"]["launcher.free_slots"]["1"]}))
    invalid_delta("redundant scalar",lambda x:x["set"].update({"flight.difficulty":["u32",2]}))
    if profile == "P":
        invalid_delta("wrong tombstone",lambda x:x["replace"]["items.removed"].update({"0.id":["u32",5]}))
        invalid_delta("wrong pickup flag",lambda x:x["set"].update({"flight.pilot.flags":["u32",0]}))
        invalid_delta("missing pending cue",lambda x:x["replace"].pop("feedback.sounds"))
    # Well-typed but different state may be structurally readable. Compare
    # actual reconstructed values, never conflate integrity with equivalence.
    changed = copy.deepcopy(d)
    current = reader.decode_bytes(valid,basis,profile,anchor)
    energy=current[1]["flight.pilot.energy"][1]
    changed["set"]["flight.pilot.energy"]=["i32",energy-1]
    changed_bytes=archive_bytes(profile,anchor,b,canonical(changed))
    altered=reader.decode_bytes(changed_bytes,basis,profile,anchor)
    v.require(altered != current, "legal difference not detected")
    if observe is not None:
        observe("energy difference", changed_bytes, anchor, altered[1])

    reordered=copy.deepcopy(d)
    pool=reordered["replace"]["launcher.free_slots"]
    pool["0"],pool["1"]=pool["1"],pool["0"]
    reordered_bytes=archive_bytes(profile,anchor,b,canonical(reordered))
    reordered_state=reader.decode_bytes(reordered_bytes,basis,profile,anchor)
    v.require(reordered_state != current,"legal pool ordering difference not detected")
    if observe is not None:
        observe("pool order difference", reordered_bytes, anchor, reordered_state[1])

    # Actual staged failures against an existing valid slot.
    slot = directory/"transaction-trial.zip"
    slot.write_bytes(valid)
    candidate=archives["buffered"]
    expected=reader.decode_bytes(candidate,basis,profile,"buffered")
    for step in ("open","write","close","validate","replace"):
        rejected(step, lambda: activate(slot,candidate,basis,profile,expected,inject=step))
        v.require(slot.read_bytes()==valid and not list(directory.glob(".d1-stage-*")), "old slot/staging changed")
    # Refuse to overwrite an already damaged previous slot.
    slot.write_bytes(valid[:-1])
    rejected("invalid existing slot",lambda:activate(slot,candidate,basis,profile,expected))
    v.require(slot.read_bytes()==valid[:-1] and not list(directory.glob(".d1-stage-*")), "invalid slot overwritten")
    slot.write_bytes(valid)
    activate(slot,candidate,basis,profile,expected)
    v.require(slot.read_bytes()==candidate and reader.decode(slot,basis,profile)==expected, "valid retry")
    slot.unlink()
    return count


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile",choices=("A","P"),required=True)
    parser.add_argument("--projection",type=Path,required=True)
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    args.output.mkdir()
    profile=args.profile
    snapshots=v.parse(args.projection,profile)
    v.validate_anchors(snapshots,profile)
    base=snapshots["base","unplayed"]
    v.validate(base,0,profile)
    bp=args.output/"basis.tsv"
    bp.write_bytes(basis_bytes(profile,base))
    basis=reader.read_basis(bp,profile)
    other="P" if profile=="A" else "A"
    rejected("wrong registered basis profile",lambda:reader.read_basis(bp,other))
    altered_basis=args.output/"altered-basis.tsv"
    altered_basis.write_bytes(bp.read_bytes().replace(b"F\tflight.difficulty\tu32\t2",b"F\tflight.difficulty\tu32\t3",1))
    v.require(altered_basis.read_bytes()!=bp.read_bytes(),"basis mutation ineffective")
    rejected("changed registered basis",lambda:reader.read_basis(altered_basis,profile))
    altered_basis.unlink()
    print(f"BASIS NEGATIVE PASS {profile}: wrong profile and changed basis rejected")
    objects, archives, measured={}, {}, []
    for phase in v.itinerary(profile)[0]:
        state=snapshots["control",phase]
        v.validate(state,v.tick_for(("control",phase)),profile)
        if profile=="P":
            v.pickup_phase(state,("control",phase))
        d=delta_object(base,state)
        raw=canonical(d)
        data=archive_bytes(profile,phase,basis[1],raw)
        # Compare against full logical snapshot of identical authority, with
        # identical ZIP method and envelope. Full maps are measurement-only.
        full=canonical({"full":v.logical(state)})
        full_size=len(archive_bytes(profile,phase,basis[1],full))
        v.require(data==archive_bytes(profile,phase,basis[1],raw), "nondeterministic bytes")
        activate(args.output/(phase+".d1research.zip"),data,basis,profile,(phase,v.logical(state)))
        objects[phase],archives[phase]=d,data
        measured.append(dict(anchor=phase,delta_json=len(raw),full_json=len(full),
                             archive=len(data),full_archive=full_size,sha256=digest(data),
                             scalars=len(d["set"]),sequences=len(d["replace"]),
                             explicit_rows=len(d["set"])+sum(map(len,d["replace"].values()))))
    count=controls(profile,args.output,basis,objects,archives)
    with (args.output/"measurements.json").open("x",encoding="ascii") as f:
        json.dump(measured,f,indent=2); f.write("\n")
    print(f"DISK WRITE PASS {profile}: {len(archives)} deterministic staged ZIP files")
    print(f"DISK NEGATIVE PASS {profile}: {count} rejected archive/JSON/semantic cases; 2 legal differences detected; 5 failed replacements preserve old bytes; damaged-slot overwrite refused; valid retry")
    print(f"DISK SIZE {profile}: delta ZIP {min(x['archive'] for x in measured)}..{max(x['archive'] for x in measured)} bytes; full ZIP {min(x['full_archive'] for x in measured)}..{max(x['full_archive'] for x in measured)} bytes; sum {sum(x['archive'] for x in measured)} vs {sum(x['full_archive'] for x in measured)}")


if __name__=="__main__":
    main()
