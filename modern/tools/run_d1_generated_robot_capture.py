#!/usr/bin/env python3
"""Build a native synthetic creature observer from the #378 source pin."""
import argparse
import json
from pathlib import Path
import subprocess

from run_d1_stock_owner_capture import HERE, build, require, sha


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win64-root",type=Path,required=True)
    parser.add_argument("--output",type=Path,required=True)
    parser.add_argument("--scenario",choices=("release","lineage","factory","gate","boss-cycle","reactor-escape","campaign-settlement","campaign-chain"),default="release")
    parser.add_argument("--compiler",default="g++")
    parser.add_argument("--jobs",type=int,default=6)
    args=parser.parse_args()
    require(1<=args.jobs<=16,"jobs must be 1..16")
    root,output=args.win64_root.resolve(),args.output.resolve()
    require(not output.is_relative_to(root),"output outside checkout")
    output.mkdir()
    adapter=HERE/{"release":"d1_generated_robot_capture.cpp",
                  "lineage":"d1_robot_lineage_capture.cpp",
                  "factory":"d1_factory_morph_capture.cpp",
                  "gate":"d1_boss_gate_capture.cpp",
                  "boss-cycle":"d1_boss_cycle_capture.cpp",
                  "reactor-escape":"d1_reactor_escape_capture.cpp",
                  "campaign-settlement":"d1_campaign_settlement_capture.cpp",
                  "campaign-chain":"d1_campaign_settlement_capture.cpp"}[args.scenario]
    binary,deps,commit=build(root,output,args.compiler,args.jobs,adapter)
    command=[str(binary)]+(["campaign-chain"] if args.scenario=="campaign-chain" else [])
    result=subprocess.run(command,cwd=root,capture_output=True,text=True,timeout=300)
    (output/"observations.jsonl").write_text(result.stdout)
    (output/"native-stderr.log").write_text(result.stderr)
    require(result.returncode==0 and json.loads(result.stdout.splitlines()[-1])=={"status":"PASS"},
            "generated robot capture failed; see observations.jsonl and native-stderr.log")
    report=dict(status="PASS",compiler=subprocess.check_output([args.compiler,"--version"],text=True).splitlines()[0],
                win64_commit=commit,source_blobs=deps,adapter_sha256=sha(adapter.read_bytes()),
                observations_sha256=sha((output/"observations.jsonl").read_bytes()))
    (output/"native-run.json").write_text(json.dumps(report,indent=2,sort_keys=True)+"\n")
    label={"release":"GENERATED ROBOT","lineage":"ROBOT LINEAGE","factory":"FACTORY MORPH","gate":"BOSS GATE","boss-cycle":"BOSS CYCLE","reactor-escape":"REACTOR ESCAPE","campaign-settlement":"CAMPAIGN SETTLEMENT","campaign-chain":"CAMPAIGN CHAIN"}[args.scenario]
    print(f"{label} CAPTURE PASS: {len(deps)} pinned dependencies")


if __name__=="__main__":
    main()
