#!/usr/bin/env python3
"""Prepare a private, disposable D1 Registered v1.5 load-test ZIP.

Never changes the source, installation or editor gate. No executable,
resource, pilot or archive is included in the output ZIP.
"""
import argparse
import hashlib
import io
import json
import re
import struct
import tempfile
from pathlib import Path, PurePosixPath
from zipfile import ZipFile, ZIP_DEFLATED

from audit_d1_assets import archive_entries
from inspect_descent_exe_versions import banner_fragments
from verify_d1_archive_edits import BASE, Intent, Patch
from verify_d1_installation_review import review
from verify_d1_stage_preparation import prepare as prepare_stage

BANNER = "Registered v1.5 Jan 5, 1996"
U = 65536
PILOT = "DMTEST"
SLOT_NAMES = ("CONTROL", "LIVES", "ENERGY-SHIELDS", "WEAPONS", "EFFECTS")
MAX_BYTES = 1_000_000
RESOURCE = re.compile(r"^(DESCENT\.(PIG|HOG)|LEVEL[0-9]{2}\.RDL)$", re.I)


def require(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def file_digest(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def registered(data):
    return data[:2] == b"MZ" and any(v == BANNER for _, _, v in banner_fragments(data))


def eligible(data):
    return (0x143f <= len(data) <= MAX_BYTES and data[:8] == b"DGSS\x07\0\0\0"
            and struct.unpack_from("<I", data, 5028)[0] == 0
            and data[5032] == 0
            and 1 <= struct.unpack_from("<i", data, 0x13b1)[0] <= 27)


def player(data):
    p = BASE
    return {
        "level": struct.unpack_from("<i", data, 0x13b1)[0],
        "game_time": struct.unpack_from("<i", data, p-4)[0],
        "lives_raw": data[p+40], "energy_raw": struct.unpack_from("<i", data, p+32)[0],
        "shields_raw": struct.unpack_from("<i", data, p+36)[0],
        "primary_mask": data[p+46], "secondary_mask": data[p+47],
        "inventory": struct.unpack_from("<I", data, p+28)[0],
        "vulcan_raw": struct.unpack_from("<H", data, p+50)[0],
        "secondary_ammo": list(struct.unpack_from("<5H", data, p+58)),
        "laser_raw": data[p+42],
        "cloak_time": struct.unpack_from("<i", data, p+84)[0],
        "invulnerable_time": struct.unpack_from("<i", data, p+88)[0],
        "selected_primary": data[p+116], "selected_secondary": data[p+117],
    }


def variants(data):
    require(eligible(data), "round one requires a built-in in-level DGSS v7 save")
    v = player(data)
    require(0 < v["lives_raw"] and 0 <= v["laser_raw"] <= 3,
            "round one requires ordinary positive lives and laser level")
    require(0 <= v["game_time"] <= 32136 * U, "cannot safely renew timed effects")
    require(not v["inventory"] & 2049, "round one requires inactive initial timed effects")
    for index, name in enumerate(SLOT_NAMES):
        i = Intent()
        i.groups = (0, 0, 1, 23, 15)[index]
        i.lives = v["lives_raw"]
        i.energy, i.shields = v["energy_raw"], v["shields_raw"]
        i.primary, i.secondary = v["primary_mask"], v["secondary_mask"]
        i.inventory, i.vulcan = v["inventory"], v["vulcan_raw"]
        i.secondary_ammo[:] = v["secondary_ammo"]
        i.laser = v["laser_raw"]
        if index == 1:
            i.lives = 5 if i.lives != 5 else 6
        elif index == 2:
            i.energy, i.shields = 75*U, 90*U
            if (i.energy, i.shields) == (v["energy_raw"], v["shields_raw"]):
                i.energy, i.shields = 100*U, 100*U
        elif index == 3:
            i.primary |= 2  # Vulcan
            i.secondary |= 3  # Concussion and Homing
            i.vulcan = 100 if i.vulcan != 100 else 120
            i.secondary_ammo[0], i.secondary_ammo[1] = 5, 3
            i.laser = 2 if i.laser != 2 else 1
        elif index == 4:
            i.cloak, i.invulnerable = 2, 2  # renew both at saved GameTime

        out = bytearray(data)
        p = BASE
        out[p+40] = i.lives
        if i.groups & 1:
            struct.pack_into("<ii", out, p+32, i.energy, i.shields)
        if i.groups & 2:
            out[p+46] = i.primary
        if i.groups & 4:
            out[p+47] = i.secondary
            struct.pack_into("<H", out, p+50, i.vulcan)
            struct.pack_into("<5H", out, p+58, *i.secondary_ammo)
            flags = i.inventory
            if i.groups & 8:
                flags |= 2049
                struct.pack_into("<ii", out, p+84, v["game_time"], v["game_time"])
            struct.pack_into("<I", out, p+28, flags)
        if i.groups & 16:
            out[p+42] = i.laser
        patches = [Patch(j, a, b) for j, (a, b) in enumerate(zip(data, out)) if a != b]
        require((index == 0) == (not patches), "a non-control case must actually change bytes")
        yield name, i, bytes(out), patches


def expected_ui(v):
    return {
        "HUD_lives": v["lives_raw"] - 1,
        "energy_units": v["energy_raw"] / U,
        "HUD_energy": (v["energy_raw"] + U//2) // U,
        "shield_units": v["shields_raw"] / U,
        "HUD_shields": (v["shields_raw"] + U//2) // U,
        "laser_level": v["laser_raw"] + 1,
        "vulcan_HUD_ammo": v["vulcan_raw"] * (0x198300 // 2) // U,
        "concussion": v["secondary_ammo"][0], "homing": v["secondary_ammo"][1],
        "cloaked": bool(v["inventory"] & 2048),
        "invulnerable": bool(v["inventory"] & 1),
    }


def passed(report, staged):
    return all(report.get(k) == value for k, value in {
        "scope": "1", "review": "1", "source": "1", "source_pending": "3",
        "plan": "1/0", "checked": "1/1" if staged else "1/0",
        "output": "1/0" if staged else "0/0", "staged": "1" if staged else "0",
        "staged_pending": "3" if staged else "0", "context": "1" if staged else "0",
    }.items())


def checked_cases(diagnostic, resources, data):
    """Materialize only explicitly selected resources, never source paths."""
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        game = root / "game"
        game.mkdir()
        for name, content in resources.items():
            (game / name).write_bytes(content)
        src, dst = root / "source.sg0", root / "staged.sg0"
        src.write_bytes(data)
        cases = []
        for slot, (name, intent, output, patches) in enumerate(variants(data)):
            plan = review(diagnostic, src, None, game, intent, patches, guarded=True)
            require(passed(plan, False), f"{name}: guarded plan held")
            dst.write_bytes(output)
            actual = review(diagnostic, src, dst, game, intent, patches, guarded=True)
            require(passed(actual, True), f"{name}: guarded staged review held")
            require(src.read_bytes() == data and dst.read_bytes() == output, "review modified input")
            # Exercise creation and verification through the continuously
            # held stage stream as well as independent guarded review.
            stage = root / "stage.tmp"
            native = prepare_stage(diagnostic, src, stage, game, intent, patches)
            require(all(native.get(k) == v for k, v in {
                "prepare": 5, "scope": 1, "created": 1, "retained": 1,
                "plan_review": 1, "staged_review": 1,
                "source_pending": 3, "staged_pending": 3,
            }.items()), f"{name}: retained stage held")
            require(stage.read_bytes() == output and src.read_bytes() == data,
                    "retained stage differs from independent expected bytes")
            stage.unlink()
            cases.append(({
                "slot": slot + 1, "file": f"{PILOT}.SG{slot}", "case": name,
                "sha256": digest(output), "changed_bytes": len(patches),
                "patch_offsets": [p.file_offset for p in patches],
                "raw": player(output), "expected_ui": expected_ui(player(output)),
                "review": "INCOMPLETE", "pending": 3, "scope": "STABLE_OBSERVED",
            }, output))
        require(all((game/name).read_bytes() == b for name,b in resources.items()),
                "review modified resources")
        return cases


def resources_for(data, files):
    wanted = {"DESCENT.PIG", "DESCENT.HOG"}
    loose = f"LEVEL{player(data)['level']:02d}.RDL"
    if loose in files:
        wanted.add(loose)
    require(wanted <= files.keys(), "required same-directory game resources missing")
    return {name: files[name] for name in sorted(wanted)}, loose


def archive_inputs(archive):
    # A banner is version evidence, not proof of historical save origin.
    roots = {}
    for name, data in archive_entries(archive, lambda n: n.lower().endswith(".exe")):
        if registered(data):
            key = str(PurePosixPath(name.replace("\\", "/")).parent)
            roots.setdefault(key, set()).add(digest(data))
    require(len(roots) == 1, "need one same-directory v1.5 banner root; use explicit game-dir/save otherwise")
    root, hashes = next(iter(roots.items()))
    require(len(hashes) == 1, "ambiguous registered executable bytes")
    files, saves = {}, []
    def selected(name):
        p = PurePosixPath(name.replace("\\", "/"))
        return str(p.parent) == root and (RESOURCE.fullmatch(p.name) or re.search(r"\.sg[0-9]$", p.name, re.I))
    for name, data in archive_entries(archive, selected):
        p = PurePosixPath(name.replace("\\", "/"))
        if RESOURCE.fullmatch(p.name):
            k = p.name.upper()
            require(k not in files or files[k] == data, "ambiguous resource spelling")
            files[k] = data
        elif eligible(data):
            saves.append(data)
    # Prefer ordinary stock (3 lives), early levels and inactive effects.
    # Do not infer that a candidate was never previously edited.
    unique = {digest(b): b for b in saves}
    def rank(b):
        v = player(b)
        return (not 0 < v["lives_raw"] <= 6, abs(v["lives_raw"]-3),
                v["level"], digest(b))
    return files, sorted(unique.values(), key=rank), next(iter(hashes))


def directory_inputs(game, source):
    game, source = game.resolve(strict=True), source.resolve(strict=True)
    require(source.parent == game and source.is_file(), "source must be in selected game directory")
    files, hashes = {}, set()
    for p in game.iterdir():
        if p.is_symlink() or not p.is_file():
            continue
        if p.suffix.lower() == ".exe":
            b = p.read_bytes()
            if registered(b):
                hashes.add(digest(b))
        elif RESOURCE.fullmatch(p.name):
            k = p.name.upper()
            b = p.read_bytes()
            require(k not in files or files[k] == b, "ambiguous resource spelling")
            files[k] = b
    require(len(hashes) == 1, "exact v1.5 banner executable not uniquely identified")
    return files, [source.read_bytes()], next(iter(hashes))


def prepare(diagnostic, files, saves, exe_hash):
    held = 0
    for data in saves:
        try:
            require(eligible(data), "unsupported source")
            resources, loose = resources_for(data, files)
            cases = checked_cases(diagnostic, resources, data)
        except ValueError:
            held += 1
            continue
        manifest = {
            "protocol": 1, "version_banner": BANNER, "pilot": PILOT,
            "executable_sha256": exe_hash, "resources_sha256": {k: digest(b) for k,b in resources.items()},
            "loose_level_required_absent": None if loose in resources else loose,
            "source_sha256": digest(data), "source_screened": held+1, "source_holds": held,
            "cases": [row for row, _ in cases],
            "warning": "Private disposable test copies; not write authorization or original-game proof.",
        }
        return manifest, cases
    raise ValueError(f"no source produced all five guarded cases ({held} candidates held)")


def readme(manifest):
    lines = [
        "D1 Registered v1.5 - Ladetests Runde 1",
        "NUR in einer separat kopierten DOS-Spielinstallation / VM-Snapshot testen!",
        "Version: " + manifest["version_banner"],
        "Nicht in den Originalordner kopieren. Spiel beenden, Testpilot DMTEST neu anlegen,",
        "Spiel wieder beenden. Nur die 5 DMTEST.SG0-SG4 in die Testinstallation kopieren.",
        "Keine vorhandenen Slots überschreiben. Falls DMTEST/Slots schon existieren: frische Kopie verwenden.",
        "Alle Slots haben absichtlich dieselbe alte Beschreibung und dasselbe Vorschaubild.",
        "Im Ladebildschirm nach Slotnummer (erste Zeile = SG0) auswählen.",
        "Zuerst Slot 1. Bei Ladefehler/Crash des Kontrollslots STOP und Rückmeldung.",
        "Jeden weiteren Slot unabhängig laden; bei einem Fehler notieren, Spiel neu starten.",
        "Nach Laden sofort HUD beobachten (Gegner/Spielzeit können Werte ändern).",
        "Slot 4: Laser/Vulcan und Concussion/Homing auswählen, ggf. einen Schuss abgeben.",
        "Slot 5: Cloak/Invulnerability beobachten; Erneuerung bei gespeicherter GameTime",
        "entspricht ca. 30 Sekunden Spielzeit, nicht garantiert 30 Sekunden Wandzeit.",
        "Optional: jeden geladenen Stand im Spiel einmal in Slot 10 (SG9) speichern.",
        "Slot 10 einmal wieder laden, Ergebnis notieren und Spiel beenden.",
        "Nach Beenden DMTEST.SG9 getrennt als RETURN-01.SG9 bis RETURN-05.SG9 kopieren",
        "(vor dem nächsten Test), nie einen Eingabeslot überschreiben. Private Rückgabe.",
        "RESULTS.tsv ausfüllen. Keine Installationsdateien oder Hashes öffentlich posten.",
        "MANIFEST.json enthält private Prüfsummen und genaue erwartete Rohwerte.",
        "Prüfe vorab, dass EXE, DESCENT.PIG/HOG und lose RDL-Existenz mit Manifest übereinstimmen.",
        "Auf dem Windows-Host z. B. Get-FileHash -Algorithm SHA256 für jede Datei verwenden.",
        "Die Prüfung ist INCOMPLETE; erst das Originalspiel liefert Laufzeitbelege.",
        "", "Erwartete UI-Werte direkt nach dem Laden (vor Schaden/Schüssen):",
    ]
    for row in manifest["cases"]:
        ui = row["expected_ui"]
        lines.append(
            f"Slot {row['slot']} / {row['case']}: Level {row['raw']['level']}; "
            f"Leben x{ui['HUD_lives']}; Energie {ui['HUD_energy']}; "
            f"Schild {ui['HUD_shields']}; Laserlevel {ui['laser_level']}; "
            f"Vulcan HUD {ui['vulcan_HUD_ammo']}; Concussion {ui['concussion']}; "
            f"Homing {ui['homing']}; Cloak {'an' if ui['cloaked'] else 'aus'}; "
            f"Invulnerability {'an' if ui['invulnerable'] else 'aus'}")
    return "\r\n".join(lines)+"\r\n"


def package(path, manifest, cases):
    # Prepare complete ZIP in memory (five bounded saves), then exclusive create.
    blob = io.BytesIO()
    with ZipFile(blob, "w", compression=ZIP_DEFLATED) as z:
        for row, data in cases:
            z.writestr(row["file"], data)
        z.writestr("README.txt", readme(manifest))
        z.writestr("MANIFEST.json", json.dumps(manifest, indent=2)+"\n")
        z.writestr("RESULTS.tsv", "slot\tcase\tload (PASS/FAIL)\tHUD\tinteraction\tresave/reload\tnotes\n"+
                   "".join(f"{r['slot']}\t{r['case']}\t\t\t\t\t\n" for r,_ in cases))
    with path.open("xb") as f:
        f.write(blob.getvalue())


def self_test(diagnostic):
    from verify_d1_installation import header, hog
    from verify_d1_integrated_resources import valid_pig
    from verify_d1_streaming_positions import fixture
    raw, _, rdl, _, _, _ = fixture()
    raw = bytearray(header(raw))
    raw[BASE+40], raw[BASE+42] = 3, 0
    struct.pack_into("<I", raw, BASE+28, 0)
    struct.pack_into("<ii", raw, BASE+32, 100*U, 100*U)
    raw = bytes(raw)
    files = {"DESCENT.PIG": valid_pig(), "DESCENT.HOG": hog("LEVEL01.RDL", rdl)}
    manifest,cases = prepare(diagnostic, files, [b"DGSS", raw], "synthetic")
    require(manifest["source_holds"]==1 and len(cases)==5, "source screening")
    require(cases[0][1]==raw and all(b!=raw for _,b in cases[1:]), "no-op/edit split")
    require(cases[1][0]["expected_ui"]["HUD_lives"]==4, "raw lives mapping")
    require(cases[2][0]["expected_ui"]["HUD_energy"]==75 and cases[2][0]["expected_ui"]["HUD_shields"]==90, "fixed point HUD mapping")
    require(cases[3][0]["expected_ui"]["laser_level"]==3, "laser mapping")
    require(cases[4][0]["expected_ui"]["cloaked"] and cases[4][0]["expected_ui"]["invulnerable"], "effect renewal")
    with tempfile.TemporaryDirectory() as temp:
        path=Path(temp)/"test.zip"
        package(path,manifest,cases)
        original=path.read_bytes()
        with ZipFile(path) as z:
            require(len(z.namelist())==8 and z.testzip() is None, "ZIP membership/CRC")
            for row,data in cases:
                require(z.read(row["file"])==data, "output bytes")
        try:
            package(path,manifest,cases)
            raise AssertionError("existing package overwritten")
        except FileExistsError:
            require(path.read_bytes()==original, "existing package changed")
    print("Synthetic load-test preparation: 5 guarded and retained-stage cases, invalid source held, ZIP and overwrite refusal passed")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("diagnostic", type=Path)
    p.add_argument("--archive", type=Path)
    p.add_argument("--game-dir", type=Path)
    p.add_argument("--save", type=Path)
    p.add_argument("--out", type=Path)
    p.add_argument("--self-test", action="store_true")
    a=p.parse_args()
    if not __debug__:
        p.error("run Python without -O")
    exe=a.diagnostic.resolve(strict=True)
    if a.self_test:
        self_test(exe)
        return
    if not a.out or bool(a.archive)==bool(a.game_dir and a.save) or (a.archive and (a.game_dir or a.save)):
        p.error("provide --out NEW.zip and either --archive or --game-dir and --save")
    out=a.out.resolve()
    require(not out.exists(), "output must not exist")
    if a.archive:
        before=file_digest(a.archive)
        files,saves,h=archive_inputs(a.archive)
        manifest,cases=prepare(exe,files,saves,h)
        require(file_digest(a.archive)==before, "archive changed during preparation")
    else:
        require(a.game_dir.resolve() not in out.parents, "output must be outside game directory")
        files,saves,h=directory_inputs(a.game_dir,a.save)
        manifest,cases=prepare(exe,files,saves,h)
        require(directory_inputs(a.game_dir,a.save)==(files,saves,h), "installation changed")
    package(out,manifest,cases)
    print(f"Prepared {len(cases)} guarded incomplete cases (1 control, 4 edits); "
          f"source trials={manifest['source_screened']}, holds={manifest['source_holds']}; "
          "actual game tests pending.")


if __name__=="__main__":
    main()
