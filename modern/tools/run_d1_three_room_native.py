#!/usr/bin/env python3
"""Build a read-only native projection in an isolated, verified research copy.

No regular Win64 checkout modifications, game resources or platform build.
Optional isolated research disk path; no production save codec.
Requires authorized source files from the exact pinned Win64 revision and g++/clang++.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT / "modern/tools/d1_three_room_native_inputs.json"
PROBE = ROOT / "modern/tools/native/d1_three_room_projection.cpp"
FRIENDS = {
    "src/core/flight_simulation.h": ["FlightSimulation"],
    "src/core/d1_laser.h": ["D1Laser", "HomingWarning"],
    "src/core/d1_flash.h": ["D1Flash"],
    "src/core/d1_death_effects.h": ["D1Debris"],
    "src/core/d1_pickups.h": ["D1Pickups"],
}


def blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(root, pins):
    for name, expected in pins.items():
        p = Path(name)
        require(not p.is_absolute() and ".." not in p.parts, "invalid manifest path")
        data = (root / p).read_bytes()
        require(blob(data) == expected, f"source mismatch: {name}")


def research_copy(source, stage, pins):
    """Only copy pinned files; grant read access and parameterize the test fixture."""
    for name in pins:
        src = source / name
        dst = stage / name
        dst.parent.mkdir(parents=True, exist_ok=True)
        data = src.read_bytes()
        require(blob(data) == pins[name], f"source changed while copying: {name}")
        if name in FRIENDS:
            text = data.decode("utf-8")
            pragma = "#pragma once"
            require(text.count(pragma) == 1, f"unexpected pragma in {name}")
            text = text.replace(pragma, pragma+"\nstruct D1ResearchProjection;", 1)
            for cls in FRIENDS[name]:
                anchor = f"class {cls} final {{"
                require(text.count(anchor) == 1, f"unexpected class declaration: {cls}")
                text = text.replace(anchor, anchor+"\n    friend struct ::D1ResearchProjection;", 1)
            data = text.encode("utf-8")
        if name == "tests/flight_continuation_tests.cpp":
            # Only the synthetic fixture constructor is parameterized. Default
            # arguments preserve all existing A tests. Neither Contact nor any
            # production dispatch is modified.
            text = data.decode("utf-8")
            anchor = "explicit Run(Fixed target_x=6*one)"
            require(text.count(anchor) == 1, "unexpected fixture constructor")
            text = text.replace(anchor,
                "explicit Run(Fixed target_x=6*one, std::vector<PickupDefinition> placements={}, DropTypes types={})"
                "\n        : items(std::make_shared<D1Pickups>(std::move(placements),Pilot(),2,types))", 1)
            data = text.encode("utf-8")
        dst.write_bytes(data)


def run_command(argv, **kwargs):
    return subprocess.run(argv, check=False, **kwargs)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win64", required=True, type=Path, help="authorized pinned source tree")
    parser.add_argument("--output", required=True, type=Path, help="new directory, outside both source trees")
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--jobs", default=4, type=int)
    parser.add_argument("--profile", choices=("A","P","both"), default="A")
    parser.add_argument("--reconstruct", action="store_true", help="independently rebuild logical A/P authorities and restore them natively")
    parser.add_argument("--disk", action="store_true", help="restore only from the independently read committed research ZIPs")
    parser.add_argument("--disk-input", type=Path, help="directory with independently encoded disk-A and disk-P; no Python encoding")
    args = parser.parse_args()
    require(1 <= args.jobs <= 16, "jobs must be 1..16")
    require(not args.reconstruct or args.profile=="both","reconstruction requires paired A/P")
    require(not args.disk or args.reconstruct, "disk requires --reconstruct and paired A/P")
    require(args.disk_input is None or args.disk, "external disk input requires --disk")
    src = args.win64.resolve()
    out = args.output.resolve()
    require(not out.exists(), "output directory already exists")
    require(not out.is_relative_to(src) and not out.is_relative_to(ROOT), "output must be outside source trees")
    compiler = shutil.which(args.compiler)
    require(compiler is not None, "compiler not found")
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    native = manifest["win64"]
    verify(src, native["files"])
    verify(ROOT, manifest["research"]["files"])
    sources = native["core_sources"]
    require(len(sources) == len(set(sources)) and all(s in native["files"] and s.startswith("src/core/") and s.endswith(".cpp") for s in sources),
            "invalid build list")
    out.mkdir(parents=True)
    metadata = {
        "native_commit": native["commit"],
        "profiles": args.profile,
        "reconstruction": args.reconstruct, "research_disk": args.disk, "external_disk": args.disk_input is not None, "native_source_files": len(native["files"]),
        "research_input_commit": manifest["research"]["commit"],
        "compiler_version": subprocess.check_output([compiler,"--version"],text=True).splitlines()[0],
        "build_flags": ["-std=c++20","-O0","-g0","-ffunction-sections","-fdata-sections"],
        "extractor_sha256": hashlib.sha256(PROBE.read_bytes()).hexdigest(),
        "inverse_sha256": hashlib.sha256(PROBE.with_name("d1_three_room_reconstruction.h").read_bytes()).hexdigest(),
        "independent_preparer_sha256": hashlib.sha256((PROBE.parent.parent/"prepare_d1_three_room_reconstruction.py").read_bytes()).hexdigest(),
        "manifest_sha256": hashlib.sha256(MANIFEST.read_bytes()).hexdigest(),
        "status": "incomplete",
    }
    if args.disk:
        metadata["disk_tool_sha256"] = {name: hashlib.sha256((PROBE.parent.parent/name).read_bytes()).hexdigest()
            for name in ("write_d1_research_save.py","read_d1_research_save.py","verify_d1_three_room_projection.py","verify_d1_three_room_reconstruction.py")}
    meta = out / "run.json"
    meta.write_text(json.dumps(metadata,indent=2)+"\n",encoding="utf-8")
    with tempfile.TemporaryDirectory(prefix="d1-native-research-") as work:
        stage = Path(work) / "source"
        stage.mkdir()
        research_copy(src, stage, native["files"])
        # The probe itself belongs to DescentMaster. It includes the pinned
        # Win64 fixture in its own translation unit, not a reconstructed mine.
        probe = stage / "tests/dm_native_projection.cpp"
        shutil.copyfile(PROBE, probe)
        shutil.copyfile(PROBE.with_name("d1_three_room_reconstruction.h"),probe.with_name("d1_three_room_reconstruction.h"))
        flags = [compiler,*metadata["build_flags"],"-I",str(stage/"src"),"-I",str(stage/"tests")]
        objects = Path(work) / "objects"; objects.mkdir()
        files = [stage / name for name in sources] + [probe]

        def compile_one(job):
            i, p = job
            object_path = objects / f"{i}.o"
            proc = run_command([*flags,"-c",str(p),"-o",str(object_path)],capture_output=True,text=True)
            return p.relative_to(stage).as_posix(), object_path, proc

        with (out / "build.log").open("w",encoding="utf-8") as log:
            log.write(metadata["compiler_version"]+"\n")
            log.write("flags: "+" ".join(metadata["build_flags"])+"; isolated source copy\n")
            with ThreadPoolExecutor(max_workers=args.jobs) as executor:
                results = list(executor.map(compile_one,enumerate(files)))
            for name, _, proc in results:
                log.write(f"{name}: {proc.returncode}\n")
                # Compiler diagnostics may contain temporary paths; never publish
                # raw local logs to the public source repository.
                log.write(proc.stdout+proc.stderr)
            require(all(proc.returncode==0 for _,_,proc in results),"compile failed; see build.log")
            binary = Path(work)/"projection"
            proc = run_command([compiler,"-Wl,--gc-sections",*[str(obj) for _,obj,_ in results],"-o",str(binary)],
                               capture_output=True,text=True)
            log.write(f"link: {proc.returncode}\n"+proc.stdout+proc.stderr)
            require(proc.returncode==0,"link failed; see build.log")
            print("native probe compiled and linked",flush=True)
        with (out/"existing-tests.log").open("w",encoding="utf-8") as log:
            result = run_command([str(binary),"--existing-test"],stdout=log,stderr=subprocess.STDOUT,text=True,timeout=60)
        require(result.returncode==0,"existing native fixture failed; see existing-tests.log")
        print("existing continuation fixture passed",flush=True)
        runs = []
        if args.profile in ("A","both"):
            runs.append(("native-projection.tsv","projection.log",[]))
        if args.profile in ("P","both"):
            runs.append(("pickup-projection.tsv","pickup-projection.log",["--pickup"]))
        for filename,logfile,options in runs:
            with (out / filename).open("w",encoding="utf-8") as target, (out / logfile).open("w",encoding="utf-8") as log:
                result = run_command([str(binary),*options],stdout=target,stderr=log,text=True,timeout=60)
            require(result.returncode==0,f"projection failed; see {logfile}")
            print(f"{filename} completed",flush=True)
        if args.reconstruct:
            # Python is an independent process and receives only diagnostic
            # projections; the native recipient receives only rebuilt authority.
            for profile,capture in (("A","native-projection.tsv"),("P","pickup-projection.tsv")):
                options=[] if profile=="A" else ["--profile","P","--control-a",str(out/"native-projection.tsv")]
                tools_dir=PROBE.parent.parent
                with (out / f"validation-{profile}.log").open("w",encoding="utf-8") as log:
                    result=run_command([sys.executable,str(tools_dir/"verify_d1_three_room_projection.py"),
                                        str(out/capture),*options],stdout=log,stderr=subprocess.STDOUT,text=True,timeout=60)
                require(result.returncode==0,f"independent {profile} projection validation failed")
                authority=out/f"authority-{profile}.tsv"
                if args.disk:
                    disk_dir=out/f"disk-{profile}"
                    if args.disk_input is not None:
                        # Accept only the named neutral research archives and
                        # basis. No Python writer or prior authority input.
                        source=args.disk_input.resolve()/f"disk-{profile}"
                        disk_dir.mkdir()
                        names=sorted(p.name for p in source.glob("*.d1research.zip"))
                        require(len(names)==(41 if profile=="A" else 42),"external disk file count")
                        for name in ["basis.tsv",*names]:
                            with (source/name).open("rb") as f:
                                data=f.read(512*1024+1)
                            require(len(data)<=512*1024,"external disk limit")
                            (disk_dir/name).write_bytes(data)
                            with (source/name).open("rb") as f:
                                require(f.read(512*1024+1)==(disk_dir/name).read_bytes(),"external input changed")
                        (out/f"disk-write-{profile}.log").write_text(
                            f"EXTERNAL DISK INPUT {profile}: {len(names)} files copied without encoding\n",encoding="ascii")
                    else:
                        with (out/f"disk-write-{profile}.log").open("w",encoding="utf-8") as log:
                            result=run_command([sys.executable,str(tools_dir/"write_d1_research_save.py"),
                                                "--profile",profile,"--projection",str(out/capture),"--output",str(disk_dir)],
                                               stdout=log,stderr=subprocess.STDOUT,text=True,timeout=120)
                        require(result.returncode==0,f"staged disk write {profile} failed")
                    # Different process; reader gets the registered unplayed
                    # basis and committed archive paths only, no played trace.
                    with (out/f"disk-read-{profile}.log").open("w",encoding="utf-8") as log:
                        result=run_command([sys.executable,str(tools_dir/"read_d1_research_save.py"),
                                            "--profile",profile,"--basis",str(disk_dir/"basis.tsv"),
                                            "--directory",str(disk_dir),"--output",str(authority)],
                                           stdout=log,stderr=subprocess.STDOUT,text=True,timeout=120)
                    require(result.returncode==0,f"independent disk read {profile} failed")
                else:
                    with (out / f"prepare-{profile}.log").open("w",encoding="utf-8") as log:
                        result=run_command([sys.executable,str(tools_dir/"prepare_d1_three_room_reconstruction.py"),
                                            "--profile",profile,str(out/capture),str(authority)],
                                           stdout=log,stderr=subprocess.STDOUT,text=True,timeout=60)
                    require(result.returncode==0,f"independent {profile} authority reconstruction failed")
                with (out / f"restored-{profile}.tsv").open("w",encoding="utf-8") as target, (out/f"restore-{profile}.log").open("w",encoding="utf-8") as log:
                    result=run_command([str(binary),"--reconstruct-"+profile,str(authority)],stdout=target,stderr=log,text=True,timeout=120)
                require(result.returncode==0,f"native inverse {profile} failed; see restore-{profile}.log")
                print(f"{profile} native overlay restoration complete",flush=True)
                if args.disk:
                    with (out/f"readback-{profile}.log").open("w",encoding="utf-8") as log:
                        result=run_command([sys.executable,str(tools_dir/"verify_d1_three_room_reconstruction.py"),
                                            "--profile",profile,str(out/capture),str(out/f"restored-{profile}.tsv")],
                                           stdout=log,stderr=subprocess.STDOUT,text=True,timeout=120)
                    require(result.returncode==0,f"independent native readback {profile} failed")
                    print(f"{profile} independently checked disk continuation complete",flush=True)
    verify(src,native["files"]) # prove original source unchanged
    metadata["projection_sha256"] = {filename: hashlib.sha256((out/filename).read_bytes()).hexdigest()
                                     for filename,_,_ in runs}
    if args.reconstruct:
        metadata["reconstructed_sha256"] = {name: hashlib.sha256((out/name).read_bytes()).hexdigest()
            for profile in ("A","P") for name in (f"authority-{profile}.tsv",f"restored-{profile}.tsv")}
    if args.disk:
        for name,expected in metadata["disk_tool_sha256"].items():
            require(hashlib.sha256((PROBE.parent.parent/name).read_bytes()).hexdigest()==expected,
                    "disk tool changed during run: "+name)
        metadata["disk_sha256"] = {p.relative_to(out).as_posix():hashlib.sha256(p.read_bytes()).hexdigest()
            for profile in ("A","P") for p in sorted((out/f"disk-{profile}").iterdir()) if p.is_file()}
    metadata["status"]=("external disk input, independent read, native reconstruction and readback completed" if args.disk_input is not None
                        else "disk write/read, native reconstruction and independent output checks completed" if args.disk
                        else "native extraction and requested restoration completed; independent output check required")
    meta.write_text(json.dumps(metadata,indent=2)+"\n",encoding="utf-8")
    print("NATIVE PROJECTION COMPLETE",flush=True)


if __name__=="__main__":
    main()
