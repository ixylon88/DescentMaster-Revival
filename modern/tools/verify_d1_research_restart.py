#!/usr/bin/env python3
"""Externally terminate isolated research workers, then reconstruct from disk.

POSIX fixture moves are not native Windows authorization or durability tests.
The Windows public lane uses the real guarded namespace-only scope; optional
private evidence exercises the actual native semantic offer/action path.
"""
import argparse
import collections
from contextlib import ExitStack
import os
from pathlib import Path
import queue
import signal
import subprocess
import sys
import tempfile
import threading

from verify_d1_research_forward import (
    reference_cases, build, wire, layout, NAMES, EDITS, BEFORE, GAP, COMPLETE,
    OBSERVED, SEMANTICS, OFFERED, state, setup, contents, call, fp, need,
    real_id, trial, native_step, MOVED, HELD_STATE,
)

TRIPLES = {2: BEFORE, 3: GAP, 4: COMPLETE}


def identity(path):
    if os.name == "nt":
        return real_id(path)
    st = path.stat()
    return st.st_dev, st.st_ino


def snapshot(d):
    return {name: (identity(d/name), data) for name, data in contents(d).items()}


def route(st):
    return (0, 1) if st == 2 else (2, 0)


def named_move_snapshot(before, src, dst):
    result = dict(before)
    need(dst not in result, "destination not absent")
    result[dst] = result.pop(src)
    return result


def moved_snapshot(before, st):
    src, dst = (NAMES[i] for i in route(st))
    return named_move_snapshot(before,src,dst)


def ids_for(st, hist):
    return tuple({0: 0, 1: 2, 2: 3}[i] for i in TRIPLES[st]) + (4, 6, 5 if hist is not None else 0)


def fixture_worker_move(d, src, dst, point):
    # This subprocess is only called on a parent-owned isolated test fixture.
    # No production authorization; POSIX rename is not a no-replace API.
    def mark(i):
        if i == point:
            print(f"checkpoint {i}", flush=True)
            sys.stdin.readline()
            sys.exit(77)
    mark(1)
    before = snapshot(d)
    with ExitStack() as stack:
        streams = {n: stack.enter_context((d/n).open("rb")) for n in before}
        need(dst not in before and src in before, "fixture route")
        mark(2)
        (d/src).rename(d/dst)
        mark(3)
        for n, f in streams.items():
            ident, data = before[n]
            stat = os.fstat(f.fileno())
            need((stat.st_dev,stat.st_ino)==ident and f.read()==data,"held fixture identity/bytes")
        need(snapshot(d)==named_move_snapshot(before,src,dst),"fixture post-move verification")
        mark(4)
    mark(5)


def fixture_worker(d, st, point):
    src,dst=(NAMES[i] for i in route(st))
    fixture_worker_move(d,src,dst,point)


def read_line(p):
    q = queue.Queue()
    def read():
        try: q.put(p.stdout.readline())
        except OSError as exc: q.put(exc)
    threading.Thread(target=read,daemon=True).start()
    try: line = q.get(timeout=60)
    except queue.Empty as exc: raise ValueError("checkpoint timed out") from exc
    need(isinstance(line,str) and line, "child exited before checkpoint")
    return line.strip()


def send(p, value):
    p.stdin.write(value+"\n")
    p.stdin.flush()


def kill_at(command, point, handshake=lambda p:None, before_kill=lambda:None):
    with subprocess.Popen([str(x) for x in command],stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True) as p:
        try:
            handshake(p)
            need(read_line(p)==f"checkpoint {point}", "wrong checkpoint")
            need(p.poll() is None,"child did not remain alive")
            before_kill()
            need(p.poll() is None,"child exited before external termination")
            p.kill()
            need(p.wait(timeout=60)==(1 if os.name=="nt" else -signal.SIGKILL),
                 "wrong external termination status")
            need(not p.stdout.read() and not p.stderr.read(),"unexpected child output")
        finally:
            if p.poll() is None:
                p.kill()
                p.wait(timeout=60)


def fixture_command(d, st, point):
    return [sys.executable, Path(__file__).resolve(), "--fixture-worker", d, st, point]


def step_fixture(d, st):
    subprocess.run([str(x) for x in fixture_command(d,st,0)],check=True,timeout=60)


def native_handshake(st,point,collision,d):
    def handshake(p):
        need(read_line(p)=="1","native scope handoff")
        if collision: (d/NAMES[route(st)[1]]).write_bytes(b"late foreign target")
        send(p,"1")
        if point>=4:
            need(read_line(p)=="1","native rename did not succeed")
            send(p,"1")
    return handshake


def native_semantic_command(exe,d,st,point,original,basis,edits,hist):
    ids=ids_for(st,hist)
    args=[exe,"native-crash-forward",point,d,int(hist is not None),len(edits),
          *ids,*fp(original),*fp(basis),*fp(hist or b""),*(x for e in edits for x in e)]
    def handshake(p):
        need(read_line(p)==f"{OFFERED} {st} {OBSERVED}","private offer missing")
        if point!=1: send(p," ".join(map(str,(st,0,*ids))))
    return args,handshake


def public(exe,work):
    counts=collections.Counter()
    native=os.name=="nt"
    for st in (2,3):
        for point in (range(2,6) if native else range(1,6)):
            d=work/f"public-{st}-{point}"
            original,basis,stage=b"synthetic original",b"synthetic basis",b"synthetic stage"
            setup(d,original,basis,stage)
            (d/NAMES[4]).write_bytes(wire(d,original,basis,stage,EDITS,None,native))
            layout(d,TRIPLES[st])
            before=snapshot(d)
            if native:
                kill_at([exe,"native-crash-step",d,st,point],point,native_handshake(st,point,False,d))
            else: kill_at(fixture_command(d,st,point),point)
            observed=st+(point>=3)
            need(snapshot(d)==(moved_snapshot(before,st) if point>=3 else before),"interrupted layout")
            counts["native_namespace_kills" if native else "portable_fixture_kills"]+=1
            while True:
                # A separate C process reads the closed receipt. Synthetic
                # bytes must NEVER become semantic authority.
                before=snapshot(d)
                report=call(exe,d,"native" if native else "streams",original,basis,EDITS,
                            ids=ids_for(observed,None))
                need(report[0]==SEMANTICS and report[3:6]==list(TRIPLES[observed])
                     and report[8]==0,"synthetic semantic gate")
                need(snapshot(d)==before,"read-only reconstruction changed fixture")
                counts["public_fresh_semantic_refusals"]+=1
                if observed==4: break
                if native: native_step(exe,d,observed,"normal")
                else: step_fixture(d,observed)
                need(snapshot(d)==moved_snapshot(before,observed),"fresh fixture continuation")
                observed+=1
                counts["public_fixture_continuations"]+=1
    if native:
        # Interrupt after the unsuccessful no-replace syscall, or after a
        # successful move followed by a foreign source occupation. No retry.
        for st in (2,3):
            for collision in (True,False):
                d=work/f"native-abnormal-{st}-{collision}"
                setup(d,b"synthetic original",b"synthetic basis",b"synthetic stage")
                (d/NAMES[4]).write_bytes(wire(d,b"synthetic original",b"synthetic basis",
                                              b"synthetic stage",EDITS,None,True))
                layout(d,TRIPLES[st])
                before=snapshot(d)
                src,dst=(NAMES[i] for i in route(st))
                def reoccupy():
                    if not collision: (d/src).write_bytes(b"late foreign source")
                kill_at([exe,"native-crash-step",d,st,3],3,
                        native_handshake(st,3,collision,d),reoccupy)
                foreign=dst if collision else src
                expected=before if collision else moved_snapshot(before,st)
                actual=snapshot(d)
                need(actual.pop(foreign)[1]==(b"late foreign target" if collision else b"late foreign source"),
                     "foreign file lost")
                need(actual==expected,"abnormal interruption lost dependency")
                before=snapshot(d)
                v=call(exe,d,"native",b"synthetic original",b"synthetic basis",EDITS)
                need(v[0]!=OBSERVED and v[8]==0,"abnormal public state granted authority")
                need(snapshot(d)==before,"abnormal observation changed fixture")
                counts["native_failed_call_kills" if collision else "native_reoccupied_source_kills"]+=1
    return counts


def retained(exe,work,evidence):
    counts=collections.Counter()
    native=os.name=="nt"
    for profile,restore,original,basis,stage,hist,edits in reference_cases(work,evidence):
        for st in (2,3):
            for point in range(1,6):
                d=work/f"private-{profile}-{restore}-{st}-{point}"
                setup(d,original,basis,stage,hist)
                expected_wire=wire(d,original,basis,stage,edits,hist,native)
                if native:
                    need(call(exe,d,"record",original,basis,edits,hist)==[8,9,1,1,1,1],"native record")
                    need((d/NAMES[4]).read_bytes()==expected_wire,"native receipt bytes")
                else: (d/NAMES[4]).write_bytes(expected_wire)
                layout(d,TRIPLES[st]); before=snapshot(d)
                if native:
                    cmd,handshake=native_semantic_command(exe,d,st,point,original,basis,edits,hist)
                    kill_at(cmd,point,handshake)
                else: kill_at(fixture_command(d,st,point),point)
                observed=st+(point>=3)
                need(snapshot(d)==(moved_snapshot(before,st) if point>=3 else before),"private interrupted layout")
                prefix=f"private_{'native' if native else 'portable'}_{'restore' if restore else 'save'}"
                counts[prefix+"_kills"]+=1
                while True:
                    before=snapshot(d)
                    ids=ids_for(observed,hist)
                    report=call(exe,d,"native" if native else "streams",original,basis,edits,hist,ids)
                    triple=TRIPLES[observed]
                    need(report[:3]==[OBSERVED,observed,9] and report[3:6]==list(triple)
                         and report[6:8]==[triple.index(1),triple.index(2)] and report[8]>0,
                         "fresh private reconstruction")
                    need(snapshot(d)==before,"fresh observation changed fixture")
                    counts[prefix+"_fresh_observations"]+=1
                    if observed==4:
                        trial(exe,d,"native-forward" if native else "model-forward",original,basis,
                              edits,hist,ids,[OFFERED,4,OBSERVED],[HELD_STATE,0,0,0,0] if native else [HELD_STATE,4])
                        need(snapshot(d)==before,"terminal continuation changed fixture")
                        counts[prefix+"_terminal_holds"]+=1
                        break
                    src,dst=route(observed)
                    if native:
                        trial(exe,d,"native-forward",original,basis,edits,hist,ids,
                              [OFFERED,observed,OBSERVED],[MOVED,observed,observed+1,1,1],
                              native_move=(src,dst))
                    else:
                        trial(exe,d,"model-forward",original,basis,edits,hist,ids,
                              [OFFERED,observed,OBSERVED],[MOVED,observed+1],
                              mutation=lambda:step_fixture(d,observed),second_ids=ids_for(observed+1,hist))
                    need(snapshot(d)==moved_snapshot(before,observed),"fresh private continuation")
                    observed+=1
                    counts[prefix+"_continuations"]+=1
    return counts


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="cl" if os.name=="nt" else "gcc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--evidence",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp).resolve()
        exe=build(work,args.cc,args.sanitize,checkpoints=True)
        counts=public(exe,work)
        if args.evidence: counts.update(retained(exe,work,args.evidence))
        print(dict(counts))


if __name__=="__main__":
    if len(sys.argv)==5 and sys.argv[1]=="--fixture-worker":
        need(os.name!="nt","portable fixture worker is POSIX only")
        fixture_worker(Path(sys.argv[2]),int(sys.argv[3]),int(sys.argv[4]))
    else: main()
