#!/usr/bin/env python3
"""Repeat the existing DGSS activation and receipt tests outside CI."""
import argparse
from pathlib import Path
import subprocess
import tempfile

from research_evidence import ROOT

PLATFORM = "modern/platform/"
TESTS = "modern/tests/"
SUITES = {
    "activation_sequence": [PLATFORM+"dms_activation_sequence.c"],
    "activation_receipt": [PLATFORM+"dms_activation_receipt.c"],
    "activation_receipt_v2": [PLATFORM+"dms_activation_receipt.c",
                              "modern/core/dms_d1_edit_integrity.c"],
    "activation_receipt_v3": [PLATFORM+"dms_activation_receipt.c"],
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    flags = ["-std=c89","-pedantic-errors","-Wall","-Wextra","-Werror"]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined","-fno-sanitize-recover=all",
                  "-fno-omit-frame-pointer","-fno-pie","-no-pie"]
    with tempfile.TemporaryDirectory() as work:
        for name,sources in SUITES.items():
            exe = Path(work)/name
            subprocess.run([args.cc,*flags,*[str(ROOT/p) for p in sources],
                            str(ROOT/(TESTS+"test_"+name+".c")),"-o",str(exe)],check=True)
            subprocess.run([exe],check=True)
    print("PASS existing activation and DGSS receipt schemas 1-3")


if __name__=="__main__":
    main()
