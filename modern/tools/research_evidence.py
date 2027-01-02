#!/usr/bin/env python3
"""Offline source identity, scratch inventory and exclusive evidence bundling."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[2]
CODE_EXTENSIONS = {".c", ".h", ".py", ".sh", ".ps1", ".bat", ".cmd", ".js", ".cmake"}
SKIP = {".git", ".codex", "__pycache__", "node_modules", ".venv", "venv"}


def need(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def blob_id(data):
    # GitHub's SHA-1 blob identity, not a substitute for SHA-256.
    return hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()


def safe_name(name):
    p = PurePosixPath(name)
    return bool(p.parts) and not p.is_absolute() and p.as_posix() == name and not any(
        part in (".", "..") for part in p.parts) and "\\" not in name and ":" not in name and all(ord(c) >= 32 and ord(c) != 127 for c in name)


def load_tree(root, ref=None, tree_json=None):
    if tree_json is not None:
        obj = json.loads(tree_json.read_bytes())
        need(isinstance(obj, dict) and not obj.get("truncated"), "complete tree JSON required")
        records = [(x["path"], x["sha"]) for x in obj["tree"] if x["type"] == "blob"]
        identity = obj.get("sha")
    else:
        ref = ref or "HEAD"
        identity = subprocess.check_output(["git", "-C", str(root), "rev-parse",
                                           "--verify", ref+"^{commit}"], text=True).strip()
        raw = subprocess.check_output(["git", "-C", str(root), "ls-tree", "-r", "-z", identity])
        records = []
        for record in raw.split(b"\0"):
            if not record: continue
            meta, path = record.split(b"\t", 1)
            _, typ, sha = meta.decode("ascii").split()
            if typ == "blob":
                records.append((path.decode("utf-8"), sha))
    result = {}
    for path, sha in records:
        need(safe_name(path) and len(sha) == 40 and all(c in "0123456789abcdef" for c in sha)
             and path not in result, "invalid or repeated tree entry")
        result[path] = sha
    need(result, "empty tree")
    return identity, result


def file_entry(root, path):
    need(safe_name(path), "out-of-root source path")
    f = root / path
    need(f.is_file() and all(not (root / Path(*PurePosixPath(path).parts[:i])).is_symlink()
                             for i in range(1,len(PurePosixPath(path).parts)+1))
         and f.resolve().is_relative_to(root.resolve()),
         f"missing or aliased source: {path}")
    data = f.read_bytes()
    return {"path": path, "blob": blob_id(data), "sha256": digest(data), "bytes": len(data)}


def snapshot(root, paths, tree=None):
    rows = []
    for path in sorted(set(paths)):
        row = file_entry(root, path)
        row["expected"] = None if tree is None else tree.get(path)
        row["match"] = None if tree is None else row["blob"] == row["expected"]
        rows.append(row)
    need(rows, "no sources selected")
    return rows


def inventory(root, trees):
    by_blob = {}
    for label, tree in trees:
        for path, sha in tree.items():
            by_blob.setdefault(sha, []).append({"tree": label, "path": path})
    entries = []
    for file in sorted(root.rglob("*")):
        relative = file.relative_to(root)
        if any(part in SKIP for part in relative.parts) or file.is_symlink():
            continue
        if not file.is_file() or file.suffix.lower() not in CODE_EXTENSIONS: continue
        row = file_entry(root, relative.as_posix())
        row["matches"] = by_blob.get(row["blob"], [])
        entries.append(row)
    return entries


def exclusive_json(path, value):
    with path.open("x", encoding="utf-8", newline="\n") as f:
        json.dump(value, f, indent=2, sort_keys=True)
        f.write("\n")


def bundle(directory, destination):
    need(directory.is_dir() and not directory.is_symlink(), "evidence directory required")
    need(not destination.resolve().is_relative_to(directory.resolve()),
         "bundle must be outside its input directory")
    entries = {}
    for f in sorted(directory.rglob("*")):
        need(not f.is_symlink() and f.resolve().is_relative_to(directory.resolve()),
             "evidence aliases refused")
        if f.is_dir(): continue
        name = f.relative_to(directory).as_posix()
        need(f.is_file() and safe_name(name) and name != "SHA256SUMS.txt",
             "invalid evidence member")
        entries[name] = f.read_bytes()
    need(entries, "empty evidence")
    entries["SHA256SUMS.txt"] = "".join(digest(data)+"  "+name+"\n"
                                       for name, data in sorted(entries.items())).encode("utf-8")
    # Exclusive creation; no implicit removal or replacement on error.
    with zipfile.ZipFile(destination, "x", compression=zipfile.ZIP_DEFLATED,
                         compresslevel=9) as z:
        for name, data in sorted(entries.items()):
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.create_system = 3
            info.external_attr = (0o100600 << 16)
            z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(destination) as z:
        need(z.testzip() is None and set(z.namelist()) == set(entries), "bundle integrity")
        need(all(z.read(name) == data for name, data in entries.items()), "bundle readback")
    return digest(destination.read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    snap = sub.add_parser("snapshot")
    snap.add_argument("--root", type=Path, default=ROOT)
    snap.add_argument("--ref")
    snap.add_argument("--tree-json", type=Path)
    snap.add_argument("--paths", type=Path, required=True,
                      help="JSON array of repository-relative files to verify")
    snap.add_argument("--report", type=Path, required=True)
    inv = sub.add_parser("inventory")
    inv.add_argument("--workspace", type=Path, required=True)
    inv.add_argument("--checkout", type=Path, default=ROOT)
    inv.add_argument("--ref", action="append", default=[])
    inv.add_argument("--tree-json", type=Path, action="append", default=[])
    inv.add_argument("--report", type=Path, required=True)
    pack = sub.add_parser("bundle")
    pack.add_argument("--directory", type=Path, required=True)
    pack.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.command == "bundle":
        print(bundle(args.directory, args.output))
    elif args.command == "snapshot":
        need(not(args.ref and args.tree_json), "choose Git ref or tree JSON")
        identity, tree = load_tree(args.root, args.ref, args.tree_json)
        rows = snapshot(args.root, json.loads(args.paths.read_bytes()), tree)
        exclusive_json(args.report, {"tree": identity, "files": rows})
        need(all(x["match"] for x in rows), "source mismatch (report retained)")
        print(f"Verified {len(rows)} Git blob identities")
    else:
        trees = [load_tree(args.checkout, ref) for ref in args.ref]
        trees.extend(load_tree(args.checkout, tree_json=path) for path in args.tree_json)
        if not trees: trees.append(load_tree(args.checkout))
        rows = inventory(args.workspace, trees)
        exclusive_json(args.report, {"files": rows, "matched": sum(bool(x["matches"]) for x in rows)})
        print(f"{len(rows)} code files, {sum(bool(x['matches']) for x in rows)} matched")


if __name__ == "__main__":
    main()
