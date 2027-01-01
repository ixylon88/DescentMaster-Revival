#!/usr/bin/env python3
"""Independent bounded pilot/placement research projection for Registered D1."""
import argparse
from dataclasses import dataclass, replace
import json
from pathlib import Path
import re
import struct
import zipfile

from verify_d1_stock_placement_diff import (
    NAMES, DIGEST_FIELDS, canonical, unique, require, reject, sha,
    read_hog, read_mine, gameplay_digest, decode as decode_placements,
    encode as encode_placements, SCHEMA as PLACEMENT_SCHEMA
)

RULES = "d1-stock-probe-pilot-r1"
FORMAT = "d1-stock-pilot-placement-research"
ONE = 65536
MAX_KILLS = (1 << 32)-1
PIN = "646b77547db36059791852702eb2c3c03190b715"
SOURCE = "checks/Pilot-36/"
PROBE_HASH = "11a8d4d8d2f51f9979fae5e6189d703f6c63fb7dbd2b2989061b2861cc7f44e3"
REVISION_HASH = "7bc8c7c40be6d3ce6ab6abbaa08ba2173f5396f37b6da19e8a05fd940cad41dd"
TEXTURE_HASH = "2e32c55ff710a62da9d82bc3577cb95024773a344cef98dc8c9163e806449948"

FIELDS = {
    "energy": "i32", "shields": "i32", "lives": "u8", "flags": "u32",
    "score": "i32", "hostages_on_board": "u8", "cloak_time": "i64",
    "invulnerable_time": "i64",
    **{"inventory."+k: "u8" for k in ("primary", "secondary", "laser_level",
                                     "primary_flags", "secondary_flags")},
    **{f"inventory.{bank}_ammo.{i}": "u16"
       for bank in ("primary", "secondary") for i in range(5)}
}
BOUNDS = {"i32": (-(1<<31), (1<<31)-1), "i64": (-(1<<63), (1<<63)-1),
          "u8": (0, 255), "u16": (0, 65535), "u32": (0, MAX_KILLS)}
SECONDARY_CAPACITY = (20, 10, 10, 5, 5)


def field_values(values):
    require(set(values) == set(FIELDS), "incomplete pilot fields")
    for key, width in FIELDS.items():
        val = values[key]
        lo, hi = BOUNDS[width]
        require(type(val) is int and lo <= val <= hi, f"invalid {key} width")
    for key in ("energy", "shields"):
        require(0 <= values[key] <= 200*ONE, "resource range")
    require(values["inventory.laser_level"] < 4, "laser level")
    for bank in ("primary", "secondary"):
        mask, selection = (values[f"inventory.{bank}_flags"],
                           values[f"inventory.{bank}"])
        require(mask < 32 and mask & 1 and selection < 5
                and mask & (1 << selection), "unavailable selection")
        for i in range(5):
            n = values[f"inventory.{bank}_ammo.{i}"]
            cap = (784 if i == 1 else 0) if bank == "primary" else SECONDARY_CAPACITY[i]
            require(n <= cap and (bank == "primary" or n == 0 or mask & (1 << i)),
                    "ammunition domain")
    return values


@dataclass(frozen=True)
class Entry:
    fields: tuple
    difficulty: int = 2
    signature: int = 0
    kills: int = 0

    @property
    def values(self):
        return field_values(dict(self.fields))

    @property
    def digest(self):
        require(type(self.difficulty) is int and 0 <= self.difficulty <= 4 and
                type(self.signature) is int and 0 <= self.signature <= MAX_KILLS and
                type(self.kills) is int and 0 <= self.kills <= MAX_KILLS, "entry identity")
        return sha(canonical(dict(rules=RULES, difficulty=self.difficulty,
                                  pilot=self.values, signature=self.signature,
                                  total_kills=self.kills, dead=False, ghost=False,
                                  endlevel=False)))


def probe_entry():
    # The native probe constructs LevelEntry{name, {}, 2}; the forwarded
    # default PlayerResources uses six Concussions, NOT NewShipInventory(2).
    v = dict.fromkeys(FIELDS, 0)
    v.update(energy=100*ONE, shields=100*ONE, lives=3)
    v.update({"inventory.primary_flags": 1, "inventory.secondary_flags": 1,
              "inventory.secondary_ammo.0": 6})
    return Entry(tuple(sorted(v.items())))


def typed(values):
    return {"flight.pilot."+key: [FIELDS[key], str(value)] for key, value in values.items()}


def project(entry, current):
    current = field_values(current)
    base = entry.values
    return typed({k: v for k, v in current.items() if base[k] != v})


def expand_pilot(entry, changes):
    require(type(changes) is dict and len(changes) <= len(FIELDS), "pilot field count")
    result = entry.values
    for path, leaf in changes.items():
        require(path.startswith("flight.pilot.") and path[13:] in FIELDS, "unknown pilot path")
        k = path[13:]
        require(type(leaf) is list and len(leaf) == 2 and leaf[0] == FIELDS[k]
                and type(leaf[1]) is str and len(leaf[1]) <= 20
                and re.fullmatch(r"0|-?[1-9][0-9]*", leaf[1]), "noncanonical pilot leaf")
        value = int(leaf[1])
        require(value != result[k], "redundant baseline value")
        result[k] = value
    return field_values(result)


def basis_status(expected, actual):
    """Distinguish semantic equivalence from permission to write."""
    keys = {"name", *DIGEST_FIELDS}
    for b in (expected, actual):
        if (type(b) is not dict or set(b) != keys or b["name"] not in NAMES or
                any(type(b[k]) is not str or not re.fullmatch(r"[a-f0-9]{64}", b[k])
                    for k in DIGEST_FIELDS)):
            return "unverified"
    if any(expected[k] != actual[k] for k in ("name", *DIGEST_FIELDS[:3])):
        return "incompatible"
    return "exact" if expected == actual else "equivalent-inputs"


def write_gate(expected, actual, full_candidate_validated):
    # This is a policy model, not an actual save/editor writer.
    return basis_status(expected, actual) == "exact" and full_candidate_validated is True


def envelope(entry, mine, removed, changes):
    return dict(format=FORMAT, revision=1, basis=mine.basis, rules=RULES,
                difficulty=entry.difficulty, entry_sha256=entry.digest,
                removed=removed, pilot=changes)


def decode(raw, mine, entry, deaths=0):
    """Return detached projection only; never publish a complete flight."""
    require(len(raw) <= 16384, "fragment byte limit")
    obj = json.loads(raw.decode("ascii"), object_pairs_hook=unique)
    require(type(obj) is dict and set(obj) == {"format", "revision", "basis", "rules",
            "difficulty", "entry_sha256", "removed", "pilot"}, "fragment fields")
    require(obj["format"] == FORMAT and type(obj["revision"]) is int and obj["revision"] == 1
            and obj["rules"] == RULES and type(obj["difficulty"]) is int
            and obj["difficulty"] == entry.difficulty and obj["entry_sha256"] == entry.digest,
            "wrong schema or entry recipe")
    require(basis_status(obj["basis"], mine.basis) == "exact", "unverified exact resource basis")
    placement = canonical(dict(format=PLACEMENT_SCHEMA, revision=1,
                               basis=obj["basis"], removed=obj["removed"]))
    presence = decode_placements(placement, mine)
    pilot = expand_pilot(entry, obj["pilot"])
    require(type(deaths) is int and 0 <= deaths <= MAX_KILLS, "invalid external death count")
    require(raw == canonical(obj), "noncanonical fragment")
    return dict(presence=presence, pilot=pilot, signature=entry.signature,
                total_kills=min(MAX_KILLS, entry.kills+deaths),
                launcher=(pilot["inventory.primary"], pilot["inventory.secondary"]))


def encode(mine, entry, observed, current, deaths=0):
    placement = json.loads(encode_placements(mine, observed))
    raw = canonical(envelope(entry, mine, placement["removed"], project(entry, current)))
    result = decode(raw, mine, entry, deaths)
    require(result["presence"] == observed and result["pilot"] == current,
            "projection roundtrip")
    return raw


def signed32(n):
    return ((n+(1<<31)) % (1<<32))-(1<<31)


def trunc_div(n, d):
    return (abs(n)//d) * (-1 if n < 0 else 1)


def award(v, points):
    before = v["score"]
    after = signed32(before+points)
    v["score"] = after
    v["lives"] = (v["lives"] + trunc_div(after, 50000)-trunc_div(before, 50000)) % 256


def contact_values(entry, records):
    """Independent model restricted to the three controlled contacts."""
    v = entry.values
    amount = (3+3*(5-entry.difficulty))*ONE
    for r in records:
        require(r.admitted, "unsupported contact")
        if r.type == 3:
            v["hostages_on_board"] += 1
            award(v, 1000)
        else:
            key = "energy" if r.id == 1 else "shields"
            require(v[key] < 200*ONE, "contact would not consume")
            v[key] = min(200*ONE, v[key]+amount)
    return v


def contact_check(result, entry, mine, removed):
    # This equation is ONLY valid in the contact-only lane. A general editor
    # must not infer pilot values from removals: damage, refuelling, deaths,
    # bonuses and generated objects can change the same leaves.
    selected = [r for r in mine.prefix if r.ordinal in removed]
    require(result["pilot"] == contact_values(entry, selected), "wrong controlled contact authority")
    require(result["presence"] == tuple(r.present and r.ordinal not in removed for r in mine.prefix),
            "wrong controlled removal projection")


def reference(package):
    with zipfile.ZipFile(package) as z:
        names = z.namelist()
        require(len(names) == len(set(names)), "duplicate archive member")
        manifest = {}
        require(z.getinfo("SHA256SUMS.txt").file_size <= 1024*1024, "manifest limit")
        for line in z.read("SHA256SUMS.txt").decode("utf-8").splitlines():
            digest, name = line.split("  ", 1)
            require(name not in manifest and re.fullmatch(r"[a-f0-9]{64}", digest),
                    "malformed package manifest")
            manifest[name] = digest
        selected = {}
        for name, pin in (("stock.log", PROBE_HASH), ("stock-san.log", PROBE_HASH),
                          ("revision.json", REVISION_HASH), ("texture.log", TEXTURE_HASH)):
            key = SOURCE+name
            require(z.getinfo(key).file_size <= 16384, "reference member limit")
            data = z.read(key)
            require(sha(data) == manifest.get(key) == pin, "reference member identity")
            selected[name] = data
    require(selected["stock.log"] == selected["stock-san.log"], "sanitizer reference divergence")
    revision = json.loads(selected["revision.json"])
    require(revision["pr"] == 317 and revision["commit"] == PIN, "reference revision")
    require(b"PILOT DELTA PASS:" in selected["texture.log"] and
            b"PLACEMENT DELTA PASS:" in selected["texture.log"], "reference missing tests")
    return selected


def mines_from(hog, pig):
    levels = read_hog(hog)
    mission = sha(("D1-stock-v1\n" + "".join(f"{n} {sha(levels[n])}\n" for n in NAMES)).encode())
    gameplay, masks = gameplay_digest(pig)
    common = mission, gameplay, sha(hog), sha(pig)
    return {n: read_mine(n, levels[n], common) for n in NAMES}, masks


def check_log(raw, mines):
    catalog, flights, contacts, common = {}, {}, {}, {}
    markers = set()
    for line in raw.decode("ascii").splitlines():
        p = re.fullmatch(r"(\S+) ([a-f0-9]{64})", line)
        if p:
            name, digest = p.groups()
            require(name in mines and name not in catalog and mines[name].digests[0] == digest,
                    "catalog mismatch")
            catalog[name] = digest
            continue
        p = re.fullmatch(r"(Mission|Gameplay|HOG|PIG) SHA-256 ([a-f0-9]{64})", line)
        if p:
            key, digest = p.groups()
            require(key not in common, "duplicate digest")
            common[key] = digest
            continue
        p = re.fullmatch(r"(\S+) PASS segments=(\d+) robots=(\d+) hostages=(\d+) pickups=(\d+) removed=(\d+) pilot=(\S+)", line)
        if p:
            name = p[1]
            require(name in mines and name not in flights, "flight identity")
            mine = mines[name]
            expected = (mine.segments, sum(r.type == 2 for r in mine.records),
                        sum(r.type == 3 for r in mine.records), len(mine.prefix))
            actual = tuple(map(int, p.groups()[1:6]))
            require(actual[:4] == expected, "flight count mismatch")
            require((actual[4], p[7]) == ((1,"shields") if name == "levels1.rdl" else (0,"-")),
                    "first tick delta mismatch")
            flights[name] = (actual[4], p[7])
            continue
        p = re.fullmatch(r"PLACEMENT PASS (shield|hostage|shield\+energy) (.+) pilot=(\S+)", line)
        if p:
            kind, body, paths = p.groups()
            tokens = body.split()
            indices = tuple(int(t[7:]) for t in tokens if re.fullmatch(r"record=\d+",t))
            slots = tuple(int(t[5:]) for t in tokens if re.fullmatch(r"slot=\d+",t))
            require(kind not in contacts and len(indices) == len(slots) and
                    len(tokens) == 2*len(slots), "contact shape")
            contacts[kind] = (indices, slots, tuple(paths.split(",")))
            continue
        require(line in ("SAVE CATALOG PASS: 30 registered levels, mission, unchanged HOG and PIG.",
                         "STOCK MINE PASS: 27 regular and 3 secret mines, independent loads, ticks 1 through 4.",
                         "FLIGHT BASIS PASS: 30 unique flights matched the catalog and inspector.") and
                line not in markers, "unexpected reference line")
        markers.add(line)
    require(set(catalog) == set(flights) == set(mines) and len(markers)==3,
            "incomplete reference")
    require(tuple(common.get(k) for k in ("Mission","Gameplay","HOG","PIG")) ==
            mines["level01.rdl"].digests[1:], "common identity mismatch")
    require(set(contacts) == {"shield","hostage","shield+energy"}, "missing contact")
    return contacts


def mutations(mine, other_mine, entry, raw, hostage_raw):
    obj = json.loads(raw)
    baseline = decode(raw,mine,entry)
    tests = []
    for key in ("name", *DIGEST_FIELDS):
        altered = dict(obj["basis"], **{key: "x" if key == "name" else "0"*64})
        tests.append(canonical(dict(obj,basis=altered)))
    for k,v in (("revision",True),("difficulty",3),("entry_sha256","0"*64),
                ("rules","different"),("removed",[13,13]),("removed",[True]),
                ("removed",[next(r.ordinal for r in mine.records if r.type==2)])):
        tests.append(canonical(dict(obj,**{k:v})))
    for path,width,value in (
        ("energy","i32","6553600"), ("energy","u32","7340032"),
        ("energy","i32","07340032"), ("energy","i32","13107201"),
        ("energy","i32",True), ("energy","i32","-1"), ("lives","u8","256"),
        ("score","i32","2147483648"), ("cloak_time","i64","9223372036854775808"),
        ("inventory.laser_level","u8","4"), ("inventory.primary","u8","3"),
        ("inventory.secondary_flags","u8","0"), ("inventory.primary_ammo.1","u16","785"),
        ("inventory.primary_ammo.0","u16","1"),
        ("inventory.secondary_ammo.2","u16","1"), ("inventory.secondary_ammo.0","u16","21"),
        ("signature","u32","7"), ("total_kills","u32","1"), ("dead","bool","false"),
        ("inventory.primary_ammo.5","u16","1")):
        changes = dict(obj["pilot"], **{"flight.pilot."+path:[width,value]})
        tests.append(canonical(dict(obj,pilot=changes)))
    tests += [raw[:-1], raw.replace(b'"revision":1',b'"revision":1,"revision":1'),
              b" "*16385]
    for bad in tests:
        reject(lambda: decode(bad,mine,entry))
        require(decode(raw,mine,entry)==baseline, "valid retry differs")
    changed = entry.values
    changed["score"] = 1
    other = replace(entry,fields=tuple(sorted(changed.items())))
    reject(lambda: decode(raw,mine,other))
    require(decode(raw,mine,entry)==baseline,"entry retry differs")
    # Structurally valid field omission and arbitrary energy change have
    # different meanings. The contact-only check catches the former; the
    # independent edit model below admits the latter without replaying pickup.
    missing = canonical(dict(obj,pilot={}))
    reject(lambda: contact_check(decode(missing,mine,entry),entry,mine,obj["removed"]))
    reject(lambda: decode(raw,other_mine,entry))
    reject(lambda: decode(raw,mine,replace(entry,difficulty=3)))
    reject(lambda: decode(raw,mine,replace(entry,signature=7)))
    future = canonical(dict(obj,pilot=dict(obj["pilot"], **{"flight.pilot.cloak_time":["i64","65536"]})))
    reject(lambda: contact_check(decode(future,mine,entry),entry,mine,obj["removed"]))
    hostage = json.loads(hostage_raw)
    del hostage["pilot"]["flight.pilot.hostages_on_board"]
    reject(lambda: contact_check(decode(canonical(hostage),mine,entry),entry,mine,hostage["removed"]))
    require(decode(raw,mine,entry)==baseline,"contact controls changed retry")
    return len(tests)+7


def model_checks(mine, entry):
    initial = entry.values
    model = dict(initial, energy=101*ONE+17)
    raw = encode(mine,entry,mine.initial,model)
    proof = decode(raw,mine,entry)
    require(proof["pilot"]["energy"]==101*ONE+17 and proof["presence"]==mine.initial
            and entry.values==initial, "independent fractional edit")
    nondefault = dict(initial, score=49000, lives=255, energy=130*ONE)
    nondefault["inventory.primary_ammo.1"]=100
    later = replace(entry,fields=tuple(sorted(nondefault.items())),signature=7,kills=10)
    final = later.values
    award(final,1000)
    final.update(shields=0, flags=2049, cloak_time=4294967296,invulnerable_time=4295032832)
    final.update({"inventory.primary_flags":9,"inventory.primary":3,"inventory.laser_level":3,
                  "inventory.secondary_flags":3,"inventory.secondary":1,
                  "inventory.primary_ammo.1":784,"inventory.secondary_ammo.0":4})
    # This is deliberately detached field-domain testing; these huge clocks
    # are not asserted to belong to the actual level-one contact time.
    r = decode(encode(mine,later,mine.initial,final,1),mine,later,1)
    require(r["pilot"]["lives"]==0 and r["pilot"]["score"]==50000 and
            r["pilot"]["energy"]==130*ONE and r["signature"]==7 and
            r["total_kills"]==11 and r["launcher"]==(3,1) and later.values==nondefault,
            "nondefault entry model")
    maxed = replace(later,kills=MAX_KILLS,fields=tuple(sorted(dict(nondefault,score=(1<<31)-1).items())))
    after = maxed.values
    award(after,1)
    r = decode(encode(mine,maxed,mine.initial,after,1),mine,maxed,1)
    require(r["pilot"]["score"]==-(1<<31) and r["total_kills"]==MAX_KILLS,"wrap/saturation")
    return 3


def policy_checks(hog,pig,mine):
    # Actual resource buffers, no changed commercial file is written out.
    # Swapping two complete HOG entries preserves lookup/mission but changes
    # provenance. PIG tail mutation is merely a fingerprint control, not a
    # claim of a sound or playable alternative PIG.
    size, = struct.unpack_from("<I",hog,16)
    cut=20+size
    size2, = struct.unpack_from("<I",hog,cut+13)
    end=cut+17+size2
    require(end<=len(hog),"repack boundaries")
    repack = hog[:3]+hog[cut:end]+hog[3:cut]+hog[end:]
    require(read_hog(repack)==read_hog(hog) and sha(repack)!=sha(hog),"repack control")
    h = dict(mine.basis,hog_sha256=sha(repack))
    altered = pig[:-1]+bytes([pig[-1]^1])
    require(gameplay_digest(altered)==gameplay_digest(pig) and sha(altered)!=sha(pig),"PIG control")
    p = dict(mine.basis,pig_sha256=sha(altered))
    for variant in (h,p):
        require(basis_status(mine.basis,variant)=="equivalent-inputs"
                and not write_gate(mine.basis,variant,True),"equivalent inputs allowed for write")
    require(not write_gate(mine.basis,mine.basis,False) and
            write_gate(mine.basis,mine.basis,True) and
            not write_gate(mine.basis,{},True) and
            not write_gate(mine.basis,dict(mine.basis,level_sha256="0"*64),True),"write gate model")
    return 6


def run(hog_path,pig_path,package,output):
    hog,pig=hog_path.read_bytes(),pig_path.read_bytes()
    package_hash=sha(package.read_bytes())
    ref=reference(package)
    mines,masks=mines_from(hog,pig)
    contacts=check_log(ref["stock.log"],mines)
    mine,entry=mines["level01.rdl"],probe_entry()
    # Expected raw numbers are explicitly asserted by the pinned C++ probe,
    # whereas the log itself exports only the changed names.
    asserted = {"unchanged":{}, "shield":{"shields":7340032},
                "hostage":{"hostages_on_board":1,"score":1000},
                "shield+energy":{"energy":7340032,"shields":7340032}}
    expected_contact={"shield":(13,), "hostage":(34,), "shield+energy":(2,6)}
    output.mkdir(parents=True,exist_ok=False)
    results={}
    for label,(ordinals,slots,paths) in ({"unchanged":((),(),())}|contacts).items():
        require(ordinals==expected_contact.get(label,()),"reference ordinals")
        records=[mine.prefix[i] for i in slots]
        require(tuple(r.ordinal for r in records)==ordinals,"ordinal/slot binding")
        current=contact_values(entry,records)
        changes=project(entry,current)
        require(changes==typed(asserted[label]) and
                tuple(sorted(p[13:] for p in changes))==paths,"asserted pilot delta")
        observed=tuple(False if i in slots else p for i,p in enumerate(mine.initial))
        raw=encode(mine,entry,observed,current)
        dest=output/(label+".json")
        dest.write_bytes(raw)
        decoded=decode(dest.read_bytes(),mine,entry)
        contact_check(decoded,entry,mine,ordinals)
        results[label]=dict(bytes=len(raw),removed=list(ordinals),slots=list(slots),
                            pilot=changes,sha256=sha(raw))
    rejects=mutations(mine,mines["level02.rdl"],entry,(output/"shield.json").read_bytes(),
                      (output/"hostage.json").read_bytes())
    models=model_checks(mine,entry)
    policies=policy_checks(hog,pig,mine)
    require(hog_path.read_bytes()==hog and pig_path.read_bytes()==pig and
            sha(package.read_bytes())==package_hash,"source inputs changed")
    result=dict(status="PASS",mine_count=len(mines),wall_masks=masks,entry_fields=len(FIELDS),
                entry_sha256=entry.digest,reference_commit=PIN,reference_probe_sha256=PROBE_HASH,
                package_sha256=package_hash,fragments=results,rejections=rejects,
                detached_models=models,write_policy_checks=policies,
                secret_ordinal_known=False,new_native_runs=0)
    (output/"summary.json").write_bytes(canonical(result))
    for key,data in ref.items():
        (output/key).write_bytes(data)
    print(json.dumps(result,indent=2,sort_keys=True))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("hog","pig","package","output"):
        parser.add_argument("--"+name,type=Path,required=True)
    args=parser.parse_args()
    run(args.hog,args.pig,args.package,args.output)


if __name__=="__main__":
    main()
