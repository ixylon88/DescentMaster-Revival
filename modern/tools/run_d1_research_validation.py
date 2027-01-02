#!/usr/bin/env python3
"""Reproduce the D1 research verification chain independently from a checkout.

Public fixtures are generated. Optional registered reference evidence is read
only from the explicitly provided private input; outputs are local evidence.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from research_evidence import ROOT, bundle, digest, exclusive_json, load_tree, need, snapshot
from verify_d1_research_files import DGSS

TOOLS = ROOT / "modern/tools"
PRIVATE = ("envelope", "delta", "candidate", "edit", "encode", "stage")


def sources():
    paths = []
    for folder, pattern in (("modern/core", "*.c"), ("modern/core", "*.h"),
                            ("modern/platform", "*.c"), ("modern/platform", "*.h"),
                            ("modern/tests", "research_*.c"), ("modern/tools", "d1_research_*.c"),
                            ("modern/tools", "verify_d1_research*.py")):
        paths.extend(p.relative_to(ROOT).as_posix() for p in (ROOT/folder).glob(pattern))
    paths.extend("modern/tools/"+p for p in (
        "read_d1_research_save.py", "verify_d1_three_room_projection.py",
        "research_evidence.py", "test_research_evidence.py", "run_d1_research_validation.py",
        "verify_d1_sanitizer_runtime.py", "verify_d1_receipt_regression.py"))
    paths.extend("modern/tests/"+p for p in (
        "test_read_scope.c", "test_d1_structure.c", "test_d1_intent_args.h",
        "test_activation_sequence.c", "test_activation_receipt.c",
        "test_activation_receipt_v2.c", "test_activation_receipt_v3.c"))
    paths.extend((".github/workflows/research-sanitizers.yml", ".github/workflows/modern-win32.yml"))
    return sorted(set(paths))


def environment(sanitize, no_lsan):
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1")
    if sanitize:
        env.update(ASAN_OPTIONS=f"detect_leaks={0 if no_lsan else 1}:halt_on_error=1",
                   UBSAN_OPTIONS="halt_on_error=1:print_stacktrace=1", LSAN_OPTIONS="exitcode=23")
    return env


def run(label, cmd, out, env, cwd=ROOT, timeout=900):
    print(f"Running {label}", flush=True)
    with (out / (label+".log")).open("xb") as log:
        proc = subprocess.run([str(x) for x in cmd], cwd=cwd, env=env,
                              stdout=log, stderr=subprocess.STDOUT, timeout=timeout)
    need(proc.returncode == 0, f"{label} failed; see retained log")
    if label == "sanitizer-runtime" or "legacy-receipt-" in label or "receipt-" in label or label.startswith("dgss-"):
        print((out / (label+".log")).read_text(errors="replace").strip(), flush=True)
    return label


def dgss_regression(cc, out, env):
    # Exact Linux guarded-scope regression from the established native scope
    # workflow; UBSan is enabled independently of the research codec lanes.
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        exe = tmp / "structure"
        cmd = [cc,"-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror",
               "-fsanitize=undefined","-fno-sanitize-recover=all","-DDMS_NATIVE_READ_SCOPE",
               *[ROOT/f"modern/core/dms_{name}.c" for name in DGSS],
               ROOT/"modern/platform/dms_read_scope.c",ROOT/"modern/tests/test_read_scope.c",
               ROOT/"modern/tests/test_d1_structure.c","-o",exe]
        labels = [run("dgss-build",cmd,out,env,cwd=tmp)]
        labels.append(run("dgss-scope",[exe,"--scope-self-test"],out,env,cwd=tmp))
        labels.append(run("dgss-structure",[exe],out,env,cwd=tmp))
        return labels


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out",type=Path,required=True,help="new local evidence directory")
    parser.add_argument("--bundle",type=Path,help="new ZIP outside evidence directory")
    parser.add_argument("--cc",default="gcc")
    parser.add_argument("--mode",choices=("strict","sanitized","both"),default="both")
    parser.add_argument("--no-lsan",action="store_true",help="explicit ASan/UBSan-only local mode")
    parser.add_argument("--evidence",type=Path,help="separately supplied registered reference archive")
    parser.add_argument("--ref",help="compare executed source bytes against this local Git ref (default HEAD)")
    parser.add_argument("--tree-json",type=Path,help="complete offline GitHub tree JSON instead of Git ref")
    parser.add_argument("--uncommitted",action="store_true",help="development only: record hashes without reference claim")
    args = parser.parse_args()
    need(os.name!="nt","full C89/GCC sanitizer chain is Linux-only; see standalone MSVC file probe")
    need(sum(bool(x) for x in (args.ref,args.tree_json,args.uncommitted))<=1,"choose one source identity mode")
    root = args.out.resolve()
    need(not args.bundle or not args.bundle.resolve().is_relative_to(root),"bundle must be outside output")
    if args.bundle: need(not args.bundle.exists(),"bundle already exists")
    evidence = args.evidence.resolve() if args.evidence else None
    original_hash = digest(evidence.read_bytes()) if evidence else None
    identity, tree = (None,None) if args.uncommitted else load_tree(ROOT,args.ref,args.tree_json)
    rows = snapshot(ROOT,sources(),tree)
    root.mkdir(mode=0o700,parents=False,exist_ok=False)
    exclusive_json(root/"source-paths.json",[x["path"] for x in rows])
    exclusive_json(root/"source-snapshot.json",{"tree":identity,"files":rows})
    if tree is not None: need(all(x["match"] for x in rows),"source differs from reference")
    meta = {"source_tree":identity,"source_verified":tree is not None,
            "python":sys.version.split()[0],
            "compiler":subprocess.check_output([args.cc,"--version"],text=True).splitlines()[0],
            "mode":args.mode,"lsan_requested":args.mode!="strict" and not args.no_lsan,
            "private_input_sha256":original_hash,"passed":[]}
    labels=meta["passed"]
    try:
        labels.append(run("evidence-selftest",[sys.executable,TOOLS/"test_research_evidence.py"],root,environment(False,False)))
        for sanitize in (False,True):
            if (args.mode=="strict" and sanitize) or (args.mode=="sanitized" and not sanitize): continue
            suffix="sanitized" if sanitize else "strict"
            env=environment(sanitize,args.no_lsan)
            flags=["--cc",args.cc]+(["--sanitize"] if sanitize else [])
            if sanitize:
                labels.append(run("sanitizer-runtime",[sys.executable,TOOLS/"verify_d1_sanitizer_runtime.py",
                    "--cc",args.cc]+(["--no-lsan"] if args.no_lsan else []),root,env))
            for name in ("public","files","receipt","review","record","reopen","confirm","forward","restart","archive","successor","generation"):
                extra=["--evidence",evidence] if evidence and name in ("files","review","reopen","confirm","forward","restart","archive","successor","generation") else []
                labels.append(run(f"{name}-{suffix}",[sys.executable,TOOLS/f"verify_d1_research_{name}.py",
                    *flags,*extra],root,env))
            labels.append(run(f"legacy-receipt-{suffix}",[sys.executable,TOOLS/"verify_d1_receipt_regression.py",*flags],root,env))
            if evidence:
                for name in PRIVATE:
                    label=f"{name}-{suffix}"
                    labels.append(run(label,[sys.executable,TOOLS/f"verify_d1_research_{name}.py",
                        *flags,"--evidence",evidence,"--report",root/(label+".json")],root,env))
        labels.extend(dgss_regression(args.cc,root,environment(True,args.no_lsan)))
        need(snapshot(ROOT,sources(),tree)==rows,"source bytes changed during run")
        if evidence: need(digest(evidence.read_bytes())==original_hash,"retained input changed")
        meta["result"]="PASS"
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        meta["result"]="FAIL"
        meta["error"]=str(error)
        raise
    finally:
        exclusive_json(root/"run.json",meta)
    if args.bundle: print("Evidence ZIP SHA-256:",bundle(root,args.bundle))
    print(f"PASS {len(labels)} executed commands; source verified={tree is not None}")


if __name__=="__main__":
    main()
