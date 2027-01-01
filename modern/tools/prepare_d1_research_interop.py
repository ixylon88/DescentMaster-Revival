#!/usr/bin/env python3
"""Export neutral fixture inputs and actual revision-1 malformed archive cases.

The receiving C++ project needs only these data files, not this checkout.
No production editor admission, game assets or external sources.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import read_d1_research_save as reader
import write_d1_research_save as writer
import verify_d1_three_room_projection as fields


def row_hash(rows):
    out=[]
    for k,(t,v) in sorted(rows.items()):
        text=("true" if v else "false") if t=="bool" else str(v)
        out.append(f"F\t{k}\t{t}\t{text}\n")
    return hashlib.sha256(("".join(out)+"END\n").encode("ascii")).hexdigest()


def prepare(source, output):
    output.mkdir()
    for profile in "AP":
        src=source/f"disk-{profile}"
        target=output/profile
        target.mkdir()
        shutil.copyfile(src/"basis.tsv",target/"basis.tsv")
        shutil.copyfile(source/f"authority-{profile}.tsv",target/"authority.tsv")
        base=reader.read_basis(target/"basis.tsv",profile)
        archives,objects={},{}
        (target/"archives").mkdir()
        for phase in fields.itinerary(profile)[0]:
            path=src/(phase+".d1research.zip")
            data=reader.bounded(path,reader.LIMIT)
            _,rows=reader.decode_bytes(data,base,profile,phase)
            # Rebuild neutral expected values through the already qualified
            # Python reader; original per-anchor file bytes remain unchanged.
            archives[phase]=data
            objects[phase]=reader.read_json(reader.unzip(data)[1])
            (target/"archives"/path.name).write_bytes(data)
        # Compare actual input authority with independent disk reads.
        check=target/"decoded.tsv"
        reader.write_authority(check,profile,[(p,reader.decode_bytes(archives[p],base,profile,p)[1]) for p in archives])
        fields.require(check.read_bytes()==(target/"authority.tsv").read_bytes(),"authority mismatch")
        check.unlink()
        cases=[]
        cases_dir=target/"cases"
        cases_dir.mkdir()
        def observe(label,data,phase,rows):
            filename=f"{len(cases):03}.zip"
            (cases_dir/filename).write_bytes(data)
            cases.append(dict(file=filename,description=label,phase=phase,accept=rows is not None,
                              authority_sha256=row_hash(rows) if rows is not None else None,
                              file_sha256=hashlib.sha256(data).hexdigest()))
        n=writer.controls(profile,target,base,objects,archives,observe=observe)
        fields.require(n==sum(not c["accept"] for c in cases),"case extent")
        (target/"cases.json").write_text(json.dumps(cases,indent=2)+"\n",encoding="ascii")
        print(f"NEUTRAL CASES {profile}: {len(archives)} valid files, {n} rejected, {len(cases)-n} legal differences")


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,required=True,help="qualified research disk output")
    parser.add_argument("--output",type=Path,required=True,help="new neutral fixture directory")
    args=parser.parse_args()
    prepare(args.source,args.output)


if __name__=="__main__":
    main()
