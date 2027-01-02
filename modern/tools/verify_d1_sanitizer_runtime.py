#!/usr/bin/env python3
"""Prove the Linux ASan/UBSan/LSan runtime actually detects known errors."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from verify_d1_research_envelope import ROOT, need


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--no-lsan", action="store_true", help="explicit local ASan/UBSan-only check; no leak claim")
    args = parser.parse_args()
    # Do not inherit suppression files or an accidental detect_leaks=0.
    env = dict(os.environ, ASAN_OPTIONS=("detect_leaks=0:halt_on_error=1" if args.no_lsan else
                             "detect_leaks=1:halt_on_error=1"),
               UBSAN_OPTIONS="halt_on_error=1:print_stacktrace=1",
               LSAN_OPTIONS="exitcode=23")
    with tempfile.TemporaryDirectory() as work:
        probe = Path(work) / "sanitizer-control"
        subprocess.run([args.cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra",
                        "-Werror", "-O0", "-g", "-fsanitize=address,undefined",
                        "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
                        str(ROOT / "modern/tests/research_sanitizer_control.c"),
                        "-o", str(probe)], check=True)
        for case, marker in (("bounds", b"heap-buffer-overflow"),
                             ("overflow", b"signed integer overflow"),
                             ("clean", None),
                             ("leak", b"LeakSanitizer: detected memory leaks")):
            if args.no_lsan and case == "leak":
                print("Sanitizer runtime control: leak NOT RUN (explicit local mode)", flush=True)
                continue
            result = subprocess.run([str(probe), case], env=env, capture_output=True, timeout=30)
            if marker is None:
                ok = result.returncode == 0 and not result.stdout and not result.stderr
            else:
                ok = result.returncode != 0 and marker in result.stderr
                if case == "leak":
                    ok = ok and result.returncode == 23 and b"8 byte(s)" in result.stderr
            need(ok, f"sanitizer control {case}: exit={result.returncode}, stderr={result.stderr!r}")
            print(f"Sanitizer runtime control: {case} PASS", flush=True)


if __name__ == "__main__":
    main()
