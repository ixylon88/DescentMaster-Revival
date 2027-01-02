#!/usr/bin/env python3
"""Independent synthetic wire oracle and read-only recovery matrix."""
import argparse
import hashlib
import itertools
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

from research_evidence import ROOT, need


def u32(*words):
    return struct.pack("<" + "I"*len(words), *words)


def leaf(name):
    return name.encode("ascii").ljust(64, b"\0")


def obj(index, content, volume=9):
    return u32(volume, 0, index, 0, len(content)) + hashlib.sha256(content).digest()


def seal(data):
    return data + u32(zlib.crc32(data))


def fixture(operation, mask=1, old=70*65536, new=80*65536):
    original, stage = b"artificial original", b"different artificial stage"
    pair = seal(b"DMSR" + bytes((1,operation,0,0)) +
                leaf("slot.zip")+leaf("slot.bak")+leaf("next.tmp") +
                u32(9,0,1)+obj(2,original)+obj(3,stage))
    basis = leaf("basis.tsv")+obj(4,b"artificial basis")
    if operation==1:
        restore=bytes(116)
        words=(mask,old if mask&1 else 0,new if mask&1 else 0,
               old if mask&2 else 0,new if mask&2 else 0)
    else:
        restore=leaf("history.zip")+obj(5,stage)
        words=(0,0,0,0,0)
    return seal(b"D1RX\x01\0\0\0"+pair+basis+restore+u32(*words))


def mutate(data, offset, replacement, inner=False):
    altered=bytearray(data[:-4])
    altered[offset:offset+len(replacement)]=replacement
    if inner:
        altered[324:328]=u32(zlib.crc32(altered[8:324]))
    return seal(bytes(altered))


def state(s,b,t):
    if 4 in (s,b,t): return 1
    return {(1,0,2):2,(0,1,2):3,(2,1,0):4,(3,1,2):5}.get((s,b,t),6)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="gcc")
    parser.add_argument("--sanitize",action="store_true")
    args=parser.parse_args()
    save,restore=fixture(1),fixture(2)
    positive=[save,fixture(1,2),fixture(1,3),fixture(1,1,0xffffffff,0),
              fixture(1,1,0,6553600),restore]
    negative=[save[:n] for n in range(len(save))]+[save+b"\0",save[8:328]]
    # Each byte (including both CRCs) must be covered.
    for i in range(len(save)):
        d=bytearray(save); d[i]^=1; negative.append(bytes(d))
    # Correctly resealed structural/semantic contradictions.
    for offset,value in [(4,b"\x02"),(5,b"\x01"),(328,leaf("SLOT.ZIP")),
                         (328,leaf("COM0.tsv")),(328,leaf("NUL.tsv")),
                         (328,leaf("../bad")),(328,b"x"*64),
                         (328,leaf("x\0y")),(392,u32(8)),(400,u32(1)),
                         (400,u32(2)),(400,u32(3)),(400,u32(0)),
                         (404,u32(0,0)),(444,leaf("history.zip")),
                         (508,u32(9)),(560,u32(0)),(560,u32(4)),
                         (568,u32(6553601)),(568,u32(70*65536)),
                         (572,u32(1))]:
        negative.append(mutate(save,offset,value))
    for offset,value in [(16,leaf("slot.bak")),(80,leaf("slot.zip")),
                         (80,leaf("backup.zip")),(144,leaf("next.zip")),
                         (220,u32(8)),(228,u32(1)),(272,u32(8)),
                         (280,u32(2)),(288,u32(0))]:
        negative.append(mutate(save,offset,value,inner=True))
    for offset,value in [(444,leaf("BASIS.TSV")),(444,leaf("slot.zip")),
                         (516,u32(4)),(508,u32(8)),(528,b"\x01"),
                         (524,u32(1)),(560,u32(1)),(564,u32(1))]:
        negative.append(mutate(restore,offset,value))
    expected="".join(str(state(*triple)) for triple in itertools.product(range(5),repeat=3))
    with tempfile.TemporaryDirectory() as work:
        exe=Path(work)/"receipt"
        cmd=[args.cc,"-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror","-O0"]
        if args.sanitize:
            cmd+=["-fsanitize=address,undefined","-fno-sanitize-recover=all",
                  "-fno-omit-frame-pointer","-fno-pie","-no-pie"]
        cmd += [str(ROOT/p) for p in ("modern/platform/dms_activation_receipt.c",
                 "modern/platform/dms_activation_sequence.c","modern/platform/dms_research_receipt.c",
                 "modern/tests/research_receipt_probe.c")]
        subprocess.run(cmd+["-o",str(exe)],check=True)
        cases=positive+negative
        result=subprocess.run([exe],input=b"".join(struct.pack("<H",len(d))+d for d in cases),
                              capture_output=True,timeout=60)
        need(result.returncode==0 and not result.stderr,f"receipt probe failed: {result.stderr!r}")
        actual=result.stdout.decode("ascii").splitlines()
        wanted=[expected]*len(positive)+["REJECT"]*len(negative)
        need(len(actual)==len(wanted),"response extent")
        for i,(a,b) in enumerate(zip(actual,wanted)):
            need(a==b,f"case {i}: expected {b}, got {a}")
    print(f"PASS {len(positive)} canonical receipts, {len(negative)} rejected receipts, "
          f"{len(positive)*125*6} recovery checks")


if __name__=="__main__":
    main()
