#!/usr/bin/env python3
"""Build a narrow native observer against an independently pinned Win64 tree."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import shlex
import subprocess

HERE=Path(__file__).resolve().parent
FLAGS=["-std=c++17","-O1","-g0","-ffunction-sections","-fdata-sections",
       "-Wall","-Wextra","-Wpedantic","-Werror","-Wshadow"]


def require(ok,message):
    if not ok:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def blob(data):
    return hashlib.sha1(f"blob {len(data)}\0".encode()+data).hexdigest()


def build(root,output,compiler,jobs,adapter=None):
    pin=json.loads((HERE/"d1_stock_owner_source_pin.json").read_text())
    for name,digest in pin["files"].items():
        require(blob((root/name).read_bytes())==digest,f"wrong pinned file {name}")
    adapter=(adapter or HERE/"d1_stock_owner_capture.cpp").resolve()
    sources=[root/name for name in pin["sources"]]+[adapter]
    objects=output/"objects"
    objects.mkdir()

    def compile_one(source):
        name=source.relative_to(root).as_posix().replace("/","_") if source.is_relative_to(root) else "adapter.cpp"
        obj=objects/(name+".o")
        dep=obj.with_suffix(".d")
        command=[compiler,*FLAGS,"-I",str(root/"src"),"-I",str(root),
                 "-I",str(root/"tests"),"-MMD","-MF",str(dep),"-c",str(source),"-o",str(obj)]
        result=subprocess.run(command,cwd=root,capture_output=True,text=True)
        return obj,dep,command,result

    with (output/"build.log").open("w") as log:
        log.write(subprocess.check_output([compiler,"--version"],text=True))
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            compiled=list(pool.map(compile_one,sources))
        for _,_,command,result in compiled:
            log.write(shlex.join(command)+"\n"+result.stdout+result.stderr+f"exit={result.returncode}\n")
        require(all(r.returncode==0 for _,_,_,r in compiled),"native compilation failed; see build.log")
        binary=output/"stock-owner-capture"
        command=[compiler,"-Wl,--gc-sections",*(str(o) for o,_,_,_ in compiled),
                 "-lcrypto","-o",str(binary)]
        log.write(shlex.join(command)+"\n")
        log.flush()
        subprocess.run(command,cwd=root,stdout=log,stderr=subprocess.STDOUT,check=True)
    actual={}
    for _,dep,_,_ in compiled:
        tokens=shlex.split(dep.read_text().replace("\\\n"," ").split(":",1)[1])
        for token in tokens:
            path=(root/token).resolve()
            if path==adapter:
                continue
            name=path.relative_to(root).as_posix()
            digest=blob(path.read_bytes())
            require(name in pin["files"] and pin["files"][name]==digest,f"unpinned dependency {name}")
            actual[name]=digest
    return binary,actual,pin["win64_commit"]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("win64-root","hog","pig","output"):
        parser.add_argument("--"+name,type=Path,required=True)
    parser.add_argument("--compiler",default="g++")
    parser.add_argument("--jobs",type=int,default=6)
    args=parser.parse_args()
    require(1<=args.jobs<=16,"jobs must be 1..16")
    root,output=args.win64_root.resolve(),args.output.resolve()
    require(not output.is_relative_to(root),"output outside checkout")
    output.mkdir()
    hog,pig=args.hog.resolve(),args.pig.resolve()
    original={str(p.name):sha(p.read_bytes()) for p in (hog,pig)}
    binary,deps,commit=build(root,output,args.compiler,args.jobs)
    result=subprocess.run([str(binary),str(hog),str(pig)],cwd=root,capture_output=True,text=True,timeout=300)
    (output/"observations.jsonl").write_text(result.stdout)
    (output/"native-stderr.log").write_text(result.stderr)
    require(result.returncode==0 and json.loads(result.stdout.splitlines()[-1])=={"status":"PASS"},
            "native owner capture failed; see observations.jsonl and native-stderr.log")
    require(original=={str(p.name):sha(p.read_bytes()) for p in (hog,pig)},"resource changed")
    report=dict(status="PASS",compiler=subprocess.check_output([args.compiler,"--version"],text=True).splitlines()[0],
                win64_commit=commit,source_blobs=deps,adapter_sha256=sha((HERE/"d1_stock_owner_capture.cpp").read_bytes()),
                observations_sha256=sha((output/"observations.jsonl").read_bytes()),inputs=original)
    (output/"native-run.json").write_text(json.dumps(report,indent=2,sort_keys=True)+"\n")
    print(f"OWNER CAPTURE PASS: {len(deps)} pinned dependencies")


if __name__=="__main__":
    main()
