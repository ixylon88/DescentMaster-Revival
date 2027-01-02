#!/usr/bin/env python3
"""Public self-test for identity and evidence packaging; no game data."""
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile

from research_evidence import blob_id, bundle, digest, exclusive_json, file_entry, inventory, load_tree, need, safe_name, snapshot


def refused(call):
    try:
        call()
    except (ValueError, OSError):
        return
    raise AssertionError("expected refusal")


def main():
    with tempfile.TemporaryDirectory() as work:
        root=Path(work)/"tree"
        root.mkdir()
        (root/"a.py").write_bytes(b"# artificial\n")
        data=(root/"a.py").read_bytes()
        expected=subprocess.check_output(["git","hash-object",str(root/"a.py")],text=True).strip()
        need(expected==blob_id(data),"Git identity")
        tree_path=Path(work)/"tree.json"
        exclusive_json(tree_path,{"sha":"synthetic","truncated":False,"tree":[
            {"type":"blob","path":"a.py","sha":expected}]})
        identity,tree=load_tree(root,tree_json=tree_path)
        need(identity=="synthetic" and snapshot(root,["a.py"],tree)[0]["match"],"snapshot")
        need(len(inventory(root,[(identity,tree)])[0]["matches"])==1,"inventory")
        (root/"a.py").write_bytes(b"changed")
        need(not snapshot(root,["a.py"],tree)[0]["match"],"changed bytes")
        for invalid in ("",".","..","../a","/absolute","a//b","a/./b","a\\b","a\nb","a\rb","a\0b","C:bad"):
            need(not safe_name(invalid),f"bad path {invalid!r}")
        (root/"alias.py").symlink_to(root/"a.py")
        refused(lambda:file_entry(root,"alias.py"))
        (root/"real").mkdir()
        (root/"real"/"x.py").write_bytes(b"test")
        (root/"alias").symlink_to(root/"real",target_is_directory=True)
        refused(lambda:file_entry(root,"alias/x.py"))
        output=Path(work)/"one.zip"
        refused(lambda:bundle(root,output))
        (root/"alias.py").unlink(); (root/"alias").unlink()
        first=bundle(root,output)
        second=bundle(root,Path(work)/"two.zip")
        need(first==second,"deterministic bundle")
        refused(lambda:bundle(root,output))
        refused(lambda:bundle(root,root/"nested.zip"))
        refused(lambda:exclusive_json(tree_path,{}))
        with zipfile.ZipFile(output) as z:
            hashes=z.read("SHA256SUMS.txt").decode().splitlines()
            for row in hashes:
                sha,name=row.split("  ",1)
                need(digest(z.read(name))==sha,"manifest")
        bad=Path(work)/"bad.json"
        bad.write_text(json.dumps({"truncated":True,"tree":[]}))
        refused(lambda:load_tree(root,tree_json=bad))
    print("PASS source identity, scratch inventory, alias refusal, exclusive deterministic evidence ZIP")


if __name__=="__main__":
    main()
