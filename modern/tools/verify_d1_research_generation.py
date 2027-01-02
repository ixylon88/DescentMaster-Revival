#!/usr/bin/env python3
"""D1GL prospective generation edge; independent wire oracle and fresh file readers.

Only fixture code writes or renames files. No native production recording,
no receipt identity claim for a not-yet-created successor, no slot authority.
"""
import argparse
import collections
import hashlib
import os
from pathlib import Path
import tempfile

from verify_d1_research_successor import (
    NEXT, ACTIVE, ARCHIVE, NAMES, REVIEWED, PREDECESSOR, BINDING, request_args,
    setup_case, reference_cases, build, snapshot, EDITS, fp, need, run, wire,
    oracle, ENERGY, SHIELDS, MAX, request, archive, canon, manifest, independent_diff,
)
from verify_d1_research_reopen import real_id
from verify_d1_research_archive import examine, ARCHIVED_DONE, OBS_HELD
from verify_d1_research_receipt import u32, leaf, seal

LINK="generation2.d1gl"
SIZE=1488
P=316
N=900


def identity(path, native, index):
    return real_id(path) if native else (9,0,index)


def edge(d, prior, following, native):
    obj=u32(*identity(d/ARCHIVE,native,6),0,len(prior))+hashlib.sha256(prior).digest()
    return seal(b"D1GL\x01\0\0\0"+leaf(ACTIVE)+leaf(ARCHIVE)+leaf(NEXT[4])+leaf(LINK)+obj+prior+following)


def read(exe, d, expected, native, result, *, link=LINK, archived=ARCHIVE, following=NEXT[4], ident=None):
    before=snapshot(d)
    source=d/ARCHIVE
    if ident is None:
        ident=identity(source,native,6) if source.exists() else (9,0,6)
    size=source.stat().st_size if source.exists() else 0
    values=run(exe,"link-check",d/LINK,link,d/ARCHIVE,archived,d/NEXT[4],following,
               expected,*ident,size)
    need(values==list(map(str,result)),f"{d.name}: {values} expected {result}")
    need(snapshot(d)==before,"read-only generation check modified files")


def persist(d, data, expected, expectation):
    # Exclusive fixture creation, NOT a recording API. Reopens in a new
    # process; the expectation is separately built, never decoded from link.
    with (d/LINK).open("xb") as f: f.write(data)
    expected.write_bytes(expectation)


def recompute_receipt(w, offset):
    w[offset+324:offset+328]=seal(bytes(w[offset+8:offset+324]))[-4:]
    w[offset+580:offset+584]=seal(bytes(w[offset:offset+580]))[-4:]
    if offset==P: w[284:316]=hashlib.sha256(w[P:P+584]).digest()


def public(exe, reopen, work):
    c=collections.Counter()
    native=os.name=="nt"
    old,basis,current,stage=b"synthetic old",b"synthetic basis",b"synthetic current",b"synthetic next"
    for pr in (False,True):
        for nr in (False,True):
            hist=current if pr else None; nh=stage if nr else None
            edits=() if pr else EDITS; ne=() if nr else EDITS
            d=work/f"public-{pr}-{nr}"
            ids=setup_case(reopen,d,old,basis,current,hist,edits,stage,nh,native)
            # Semantically invalid synthetic game data must never generate a link.
            before=snapshot(d)
            raw=run(exe,"native-link" if native else "model-link",d,
                    *request_args(old,basis,edits,hist),*request_args(current,basis,ne,nh),*ids,0)
            need(len(raw)==7 and int(raw[0])==PREDECESSOR and bytes.fromhex(raw[6])==bytes(SIZE),"synthetic link exposure")
            need(snapshot(d)==before,"refused handover changed bytes")
            c["semantic_refusals"]+=1
            prev=(d/ARCHIVE).read_bytes()
            following=wire(d,current,basis,stage,ne,nh,native,NEXT,(3,7,4,8))
            v=edge(d,prev,following,native)
            need(len(v)==SIZE,"oracle size")
            expected=work/f"expected-{pr}-{nr}.d1gl"
            persist(d,v,expected,v)
            read(exe,d,expected,native,(1,1,1,0))
            (d/NEXT[4]).write_bytes(following)
            read(exe,d,expected,native,(1,1,1,1))
            c["public_exact_edges"]+=1
            c["missing_next_not_completed"]+=1
            # A matching wire does not assert the next receipt's creation identity.
            read(exe,d,expected,native,(0,0,0,0),link="GENERATION2.d1gl")
            read(exe,d,expected,native,(1,1,0,1),archived=ACTIVE)
            read(exe,d,expected,native,(1,1,1,0),following="other.d1rx")
            ident=identity(d/ARCHIVE,native,6)
            read(exe,d,expected,native,(1,1,0,1),ident=(ident[0],ident[1],ident[2]^1))
            c["selection_refusals"]+=4
            if not pr and not nr:
                need(run(exe,"link-mutations",d/LINK)==[str(SIZE)],"CRC mutation sweep")
                c["single_byte_mutations"]=SIZE
                # Re-seal the outer CRC; relational and canonical checks, not
                # a checksum accident, must reject these records.
                cases=[]
                def field(offset,value,inner=None):
                    w=bytearray(v); w[offset:offset+len(value)]=value
                    if inner is not None: recompute_receipt(w,inner)
                    return seal(bytes(w[:-4]))
                def flip(offset,inner=None):
                    return field(offset,bytes((v[offset]^1,)),inner)
                cases += [field(0,b"D1RX"),field(4,b"\x02"),field(5,b"\x01"),
                          field(8,leaf(ARCHIVE)),field(72,leaf(ACTIVE)),field(136,leaf(ACTIVE)),
                          field(200,leaf("COM0.d1gl")),field(200,leaf("other.tmp")),
                          field(200,b"X"*64),field(200+len(LINK)+1,b"X"),
                          field(276,u32(1)),field(280,u32(583)),flip(284),flip(264),
                          field(N+16,leaf("other.zip"),N),
                          field(N+80,leaf("SLOT.bak"),N),
                          flip(N+212,N),flip(N+228,N),flip(N+240,N),
                          field(264,prev[220:232]),
                          field(N+272,prev[220:232],N),
                          field(N+392,prev[220:232],N)]
                # Even if both receipts independently accept the .d1gl
                # basis name, the additional link may not alias it.
                w=bytearray(v)
                w[P+328:P+392]=leaf(LINK); w[N+328:N+392]=leaf(LINK)
                recompute_receipt(w,P); recompute_receipt(w,N)
                cases.append(seal(bytes(w[:-4])))
                for index,w in enumerate(cases):
                    need(w!=v,f"no-op mutation {index}")
                    (d/LINK).write_bytes(w)
                    try: read(exe,d,expected,native,(0,0,0,0))
                    except ValueError as exc: raise ValueError(f"mutation {index}: {exc}") from exc
                    c["resealed_refusals"]+=1
                for w in (v[:-1],v+b"X",b"",prev):
                    (d/LINK).write_bytes(w); read(exe,d,expected,native,(0,0,0,0))
                    c["extent_or_format_refusals"]+=1
                # A consistently resealed, structurally admissible alternate
                # archive ID is still NOT the independent expectation.
                w=bytearray(v); w[272:276]=u32(ident[2]^0x40000000)
                (d/LINK).write_bytes(seal(bytes(w[:-4])))
                read(exe,d,expected,native,(1,0,0,1))
                c["coherent_substitution_refused_by_expectation"]+=1
                (d/LINK).write_bytes(v)
            (d/ARCHIVE).write_bytes(prev[:-1]); read(exe,d,expected,native,(1,1,0,1))
            (d/ARCHIVE).write_bytes(bytes((prev[0]^1,))+prev[1:]); read(exe,d,expected,native,(1,1,0,1))
            (d/ARCHIVE).write_bytes(prev)
            orig=snapshot(d)[ARCHIVE][0]
            (d/ARCHIVE).rename(d/"fixture-retained-archive")
            (d/ARCHIVE).write_bytes(prev)
            need(snapshot(d)[ARCHIVE][0]!=orig,"replacement must be a distinct file")
            read(exe,d,expected,native,(1,1,0,1),ident=identity(d/ARCHIVE,native,11))
            (d/ARCHIVE).unlink(); (d/"fixture-retained-archive").rename(d/ARCHIVE)
            (d/NEXT[4]).write_bytes(following+b"X"); read(exe,d,expected,native,(1,1,1,0))
            (d/NEXT[4]).write_bytes(bytes((following[0]^1,))+following[1:]); read(exe,d,expected,native,(1,1,1,0))
            c["changed_receipt_refusals"]+=4
            c["same_bytes_replaced_archive_refusals"]+=1
    return c


def retained(exe,reopen,work,evidence):
    native=os.name=="nt"
    c=collections.Counter()
    for profile,pr,old,basis,current,hist,edits in reference_cases(work,evidence):
        base=oracle.read_basis(work/f"confirm-{profile}.tsv",profile)
        phase,rows=oracle.decode_bytes(current,base,profile)
        changes=(request(rows,ENERGY,0 if rows[ENERGY][1] else MAX),
                 request(rows,SHIELDS,0 if rows[SHIELDS][1] else MAX))
        target=dict(rows)
        for k,typ,o,n in changes: target[k]=(typ,int(n))
        delta=canon(independent_diff(base[0],target))
        candidate=archive(canon(manifest(profile,basis,delta,phase)),delta)
        for nr in (False,True):
            d=work/f"private-{profile}-{pr}-{nr}"
            n_hist=old if nr else None; n_stage=old if nr else candidate
            ne=() if nr else changes
            ids=setup_case(reopen,d,old,basis,current,hist,edits,n_stage,n_hist,native,real_record=native)
            args=[d,*request_args(old,basis,edits,hist),*request_args(current,basis,ne,n_hist),*ids,0]
            before=snapshot(d)
            raw=run(exe,"native-link" if native else "model-link",*args)
            need(len(raw)==7 and int(raw[0])==REVIEWED,"registered link preparation failed")
            prev=(d/ARCHIVE).read_bytes()
            following=wire(d,current,basis,n_stage,ne,n_hist,native,NEXT,(3,7,4,8))
            expected_wire=edge(d,prev,following,native)
            need(bytes.fromhex(raw[5])==following and bytes.fromhex(raw[6])==expected_wire,
                 "C and independent Python link differ")
            need(snapshot(d)==before,"link preparation modified files")
            expected=work/f"private-expect-{profile}-{pr}-{nr}.d1gl"
            persist(d,bytes.fromhex(raw[6]),expected,expected_wire)
            read(exe,d,expected,native,(1,1,1,0))
            (d/NEXT[4]).write_bytes(following); read(exe,d,expected,native,(1,1,1,1))
            examine(reopen,d,old,basis,edits,hist,native,ARCHIVED_DONE,ids)
            # Arrange second terminal fixture. D1GL retains the original
            # relation while first receipt's original slot becomes stale.
            (d/NAMES[0]).rename(d/NEXT[1]); (d/NEXT[2]).rename(d/NAMES[0])
            read(exe,d,expected,native,(1,1,1,1))
            examine(reopen,d,old,basis,edits,hist,native,OBS_HELD,(7,*ids[1:]))
            c["private_stale_old_archive_refusals"]+=1
            c["private_edges_after_fixture_rotation"]+=1
            c["private_exact_edges"]+=1
            # Existing successor review must not treat a persisted next receipt
            # as a fresh handover; suppress every D1GL byte on refusal.
            raw=run(exe,"native-link" if native else "model-link",*args)
            need(int(raw[0])==BINDING and bytes.fromhex(raw[6])==bytes(SIZE),"stale handover emitted link")
            c["private_stale_handover_refusals"]+=1
    return c


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc",default="cl" if os.name=="nt" else "gcc")
    parser.add_argument("--sanitize",action="store_true")
    parser.add_argument("--evidence",type=Path)
    args=parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        work=Path(tmp).resolve()
        exe=build(work,args.cc,args.sanitize,successor=True)
        reopen=build(work,args.cc,args.sanitize) if args.evidence else exe
        counts=public(exe,reopen,work)
        if args.evidence: counts.update(retained(exe,reopen,work,args.evidence))
        print(dict(counts))


if __name__=="__main__": main()
