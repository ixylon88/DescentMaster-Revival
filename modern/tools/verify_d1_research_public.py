#!/usr/bin/env python3
"""Exercise public C89 codec primitives and rejection gates with NEW data.

Never loads retained evidence, original game files, or a registered basis.
The positive registered A/P plan and staging tests remain private.
"""
import argparse
import collections
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zlib

from verify_d1_research_envelope import ROOT, archive, canon, manifest, need

CORE = ("envelope", "delta", "candidate", "edit", "encode", "stage")


def cases():
    # Entirely artificial inputs; neither a registered basis nor a game save.
    basis = b"D1-RESEARCH-BASIS\t1\tA\nF\tsynthetic.test\ti32\t0\nEND\n"
    delta = canon({"set": {"synthetic.test": 1}, "replace": {}})
    m = manifest("A", basis, delta)
    good = archive(canon(m), delta)
    yield "unregistered-basis", good, basis, "BASIS"
    yield "empty-basis", good, b"", "BASIS"
    yield "oversized-basis", good, b"x" * (262144 + 1), "BASIS"
    for label, change in (
        ("profile", {"profile": "X"}), ("version", {"version": 2}),
        ("anchor", {"anchor": "invented"}), ("format", {"format": "synthetic"}),
        ("rules", {"rules": "0"*40}), ("basis-syntax", {"basis_sha256": "oops"}),
        ("delta-syntax", {"delta_sha256": "oops"}),
    ):
        yield label, archive(canon(dict(m, **change)), delta), basis, "MANIFEST"
    yield "wrong-digest", archive(canon(dict(m, delta_sha256="0"*64)), delta), basis, "DELTA_DIGEST"
    yield "pretty-manifest", archive(json.dumps(m).encode("ascii"), delta), basis, "MANIFEST"
    yield "trailing", good+b"x", basis, "ZIP"
    yield "leading", b"x"+good, basis, "ZIP"
    yield "archive-limit", b"x"*(524288+1), basis, "ZIP"
    yield "member-limit", archive(canon(m), b"x"*(262144+1)), basis, "ZIP"
    # Every truncation and representative single-byte header corruption.
    for n in range(len(good)):
        yield f"truncate-{n}", good[:n], basis, "ZIP"
    for offset in (0, 4, 6, 8, 10, 12, 14, 18, 22, 26, 28, 30, 43,
                   len(good)-22, len(good)-18, len(good)-14, len(good)-10,
                   len(good)-6, len(good)-2):
        bad = bytearray(good)
        bad[offset] ^= 1
        yield f"corrupt-{offset}", bytes(bad), basis, "ZIP"
    # Fresh and canonically rehashed malformed JSON: transport refuses the
    # unregistered basis, even if the provisional logical visitor parses it.
    for n, body in enumerate((b"", b"{", b"[]", b"{}",
            b'{"replace":{},"set":{}}',
            b'{"replace":{},"set":{"synthetic.test":999999999999999999999}}',
            b'{"replace":{},"set":{"synthetic.test":true}}',
            b'{"replace":{},"set":{"synthetic.test":"'+b"x"*4096+b'"}}',
            b'{"replace":{},"set":{"synthetic.test":1,"synthetic.test":2}}')):
        # Zero-length member is not admitted by the transport.
        if not body:
            continue
        yield f"unregistered-json-{n}", archive(canon(manifest("A", basis, body)), body), basis, "BASIS"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    flags = [args.cc, "-std=c89", "-pedantic-errors", "-Wall", "-Wextra", "-Werror", "-O2"]
    if args.sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                  "-fno-omit-frame-pointer", "-fno-pie", "-no-pie"]
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        exe, a, b = tmp/"probe", tmp/"archive", tmp/"basis"
        subprocess.run(flags+[str(ROOT/f"modern/core/dms_research_{name}.c") for name in CORE]+
                       [str(ROOT/"modern/tests/research_public_probe.c"), "-o", str(exe)], check=True)
        counts = collections.Counter()
        for label, data, basis, status in cases():
            a.write_bytes(data); b.write_bytes(basis)
            p = subprocess.run([str(exe), "reject", str(a), str(b)], capture_output=True, timeout=15)
            expected = ((" ".join([status]*3))+"\n").encode("ascii")
            need(p.returncode == 0 and not p.stderr and p.stdout == expected,
                 f"{label}: expected {expected!r}, got {p.returncode} {p.stdout!r} {p.stderr!r}")
            need(a.read_bytes() == data and b.read_bytes() == basis, "input mutation")
            counts[status] += 1
        for size in (0, 1, 55, 56, 63, 64, 65, 127, 128, 129, 4096, 262144, 262145):
            data = bytes((i*37+11) % 256 for i in range(size))
            expected = (b"HASH_LIMIT\n" if size > 262144 else
                        f"{hashlib.sha256(data).hexdigest()} {zlib.crc32(data):08x}\n".encode())
            a.write_bytes(data)
            for chunk in (1, 63, 128):
                p = subprocess.run([str(exe), "hash", str(a), str(chunk)], capture_output=True, timeout=15)
                need(p.returncode==0 and not p.stderr and p.stdout==expected, f"hash {size}/{chunk}: {p}")
                counts["HASH"] += 1
        need(dict(counts) == {"BASIS": 11, "MANIFEST": 8, "DELTA_DIGEST": 1,
                              "ZIP": 577, "HASH": 39}, "public coverage changed")
        print(json.dumps({"sanitizers": args.sanitize, "counts": dict(counts),
                          "total": sum(counts.values())}, indent=2))


if __name__ == "__main__":
    main()
