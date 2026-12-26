#!/usr/bin/env python3
"""Project pinned #294 actual events into bounded, field-qualified scopes.

Research-only offline adapter. It neither runs DOS nor changes a game
checkout, native observer, save format or observation-v1.
"""
import argparse
import json
from pathlib import Path
import tempfile
from verify_d1_inner_fvi import (
    WIN_FILES, DOS_FILES, WIN_ANCHORS, DOS_ANCHORS, run_pair, parse,
    public_records, validate, rejection_controls,
)
from verify_d1_input_time_state import require, source_check

LIMIT = 8192  # existing detached sink's event slots, not a game limit
HITS = {"object_selected", "wall_selected", "child_selected", "visit_result",
        "child_result", "first", "located", "retry_result", "retry_applied",
        "final", "point_first"}
ARITY = {**{k: 14 for k in HITS}, "robot_caller": 2, "robot_guard": 0,
         "query": 15, "point_query": 7, "bad_start": 1, "invalid_result": 2,
         "visit": 5, "masks": 5, "object": 6, "face": 8, "gate": 4,
         "descend": 3, "exhausted": 3, "visit_abort": 2, "retry": 3}
NATIVE_KINDS = {0: "None", 1: "Wall", 2: "Invalid", 3: "Object"}
# Additional exact source anchors for the field contract.
EXTRA_DOS = {
    "MAIN/FVI.C": [(676, "mag_d == 0"), (678, "*intp = *p0"),
        (685, "return 0"), (707, "*intp = *p0"), (711, "vm_vec_scale_add"),
        (857, "fvi_nest_count"), (863, "fvi_hit_side_seg"), (864, "wall_norm"),
        (890, "fvi_hit_seg = -1"), (891, "fvi_hit_side = -1"),
        (893, "fvi_hit_object = -1"), (901, "HIT_BAD_P0"), (902, "hit_pnt"),
        (903, "hit_seg"), (904, "hit_side = hit_data->hit_object = 0"),
        (905, "hit_side_seg = -1"), (914, "fvi_nest_count = 0"),
        (940, "new_hit_seg2 != -1"), (994, "fvi_hit_side_seg"),
        (995, "fvi_hit_object"), (1037, "cur_nest_level = fvi_nest_count"),
        (1047, "FQ_GET_SEGLIST"), (1048, "*seglist = startseg"),
        (1049, "*n_segs=1"), (1053, "fvi_nest_count++"),
        (1086, "fvi_hit_object = objnum"), (1169, "save_wall_norm"),
        (1170, "save_hit_objnum"), (1182, "n_segs_visited++"),
        (1211, "fvi_hit_object = save_hit_objnum"),
        (1216, "wall_norm = save_wall_norm"), (1217, "hit_none_seg"),
        (1222, "hit_none_seglist[ii]"), (1224, "hit_none_n_segs"),
        (1242, "wall_norm ="), (1249, "fvi_hit_seg2 = startseg"),
        (1258, "fvi_hit_side"), (1259, "fvi_hit_side_seg"),
        (1279, "*intp = *p1"), (1287, "hit_none_n_segs"),
        (1291, "cur_nest_level!=0"), (1292, "*n_segs=0"),
        (1296, "*intp = closest_hit_point"), (1299, "*ints = fvi_hit_seg2"),
        (1303, "*ints = hit_seg"), (1308, "return hit_type")],
    "MAIN/FVI.H": [(93, "hit_wallnorm"), (94, "n_segs"), (95, "seglist")],
    "MAIN/PHYSICS.C": [(749, "find_vector_intersection"), (752, "hit_info.hit_object"),
        (765, "OBJ_PLAYER"), (768, "seglist[0]"), (771, "hit_info.n_segs"),
        (780, "hit_info.hit_pnt"), (781, "hit_info.hit_seg"),
        (782, "hit_info.hit_side"), (783, "hit_info.hit_side_seg")],
    "MAIN/AI.C": [(1018, "Hit_data.hit_pnt"), (1019, "Hit_data.hit_seg")],
}
EXTRA_WIN = {"src/core/d1_collision.cpp": [(388, "path->assign"),
    (391, "HitType::None"), (406, "HitType::Object"),
    (427, "exhausted=true"), (449, "clear_path=std::move"),
    (464, "path->clear"), (508, "HitType::Invalid"),
    (512, "HitType::Invalid"), (577, "path->clear"), (583, "hit.segment=-1"),
    (614, "hit.position=point_hit.position"), (615, "HitType::Wall"),
    (616, "hit.normal=point_hit.normal"), (627, "path->push_back"),
    (629, "path->erase")]}


def joined_anchors(old, new):
    return {p: sorted(set(old.get(p, []) + new.get(p, [])))
            for p in set(old) | set(new)}


def field(raw, seq, meaning, source=None):
    """The actual raw member and its semantic use are distinct facts."""
    return {"availability": "observed", "meaning": meaning,
            "raw": raw, "observed_at": seq,
            "source_event": seq if source is None else source}


def absent(availability, meaning):
    return {"availability": availability, "meaning": meaning}


def hit_fields(v, seq, stage, sources=None):
    require(len(v) == 14 and v[0] in NATIVE_KINDS, "invalid hit width/type")
    require(v[11] >= 1 and v[12] in (0,1) and -1 <= v[13] <= 99,
            "invalid hit counters")
    k = v[0]
    sources = sources or {}
    fields = {}
    raw = {"kind": v[0], "point": list(v[1:4]), "normal": list(v[4:7]),
           "segment": v[7], "side_segment": v[8], "side": v[9], "object": v[10],
           "visited_count": v[11], "exhausted": v[12], "path_count": v[13]}
    for name, val in raw.items():
        meaning = "reported"
        if name == "point" and k == 2:
            meaning = "inactive"
        if name == "segment":
            if k == 2:
                meaning = "inactive"
            elif val == -1:
                meaning = "unresolved"
            elif stage in ("located", "retry_applied", "final"):
                meaning = "located"
        if name in ("normal", "side", "side_segment") and k != 1:
            meaning = "inactive"
        if name == "object" and k != 3:
            meaning = "inactive"
        if name == "path_count" and val == -1:
            meaning = "inactive"
        fields[name] = field(val, seq, meaning, sources.get(name))
    # No actual inner list values are present in #294's events.
    fields["path_entries"] = absent("not_captured",
        "inactive" if v[13] == -1 else "unknown")
    return {"native_kind": NATIVE_KINDS[k], "fields": fields,
            "split_sources": len({sources[n] for n in
                ("kind","point","normal","side","side_segment","object")
                if n in sources}) > 1}


def public_fields(row, seq, path_requested):
    """Fixture output is separately observed, never synthesized from a trace."""
    kind, v = row
    if kind == "value":
        require(len(v) == 3, "public scalar width")
        return {"value": field(v[0], seq, "reported"),
                "transparent_calls": field(v[1], seq, "reported"),
                "texel_calls": field(v[2], seq, "reported")}
    require(kind == "hit" and len(v) >= 14 and len(v) == 14+v[13],
            "public hit width/path")
    require(v[0] in NATIVE_KINDS and 0 <= v[13] <= 99, "public hit kind/path")
    result = {"native_kind": NATIVE_KINDS[v[0]],
              "kind": field(v[0], seq, "reported"),
              "point": field(list(v[1:4]), seq, "fallback" if v[0]==2 else "reported"),
              "segment": field(v[7], seq, "claimed" if v[0]==2 else
                  "unresolved" if v[7]==-1 else "reported"),
              "normal": field(list(v[4:7]), seq, "reported" if v[0]==1 else "inactive"),
              "side_segment": field(v[8], seq, "reported" if v[0]==1 else "inactive"),
              "side": field(v[9], seq, "reported" if v[0]==1 else "inactive"),
              "object": field(v[10], seq, "reported" if v[0]==3 else "inactive"),
              "transparent_calls": field(v[11], seq, "reported"),
              "texel_calls": field(v[12], seq, "reported"),
              "path_count": field(v[13], seq, "reported" if path_requested else "inactive"),
              "path_entries": field(list(v[14:]), seq, "reported" if path_requested else "inactive")}
    return result


class Projection:
    """One explicit fixture case. Flat scopes represent a nested tree.

    Scope IDs are diagnostic ordinals, not addresses, object IDs or native
    FVI counters. No recursive parser, all storage bounded by event limit.
    """
    def __init__(self):
        self.scopes = []
        self.events = []
        self.stack = []
        self.query = None
        self.pass_scope = None
        self.mode = None
        self.phase = "start"
        self.root_entry = None
        self.radius = None
        self.requested_path = None
        self.visited = 0
        self.visited_rooms = set()
        self.expected = None
        self.root_result = None
        self.root_reason = None
        self.first = None
        self.located = None
        self.retry_result = None
        self.applied = None
        self.pending_child = {}
        self.open_scope("case", None, None)

    def open_scope(self, kind, parent, seq, **data):
        sid = len(self.scopes)
        self.scopes.append({"id":sid,"parent":parent,"kind":kind,
            "begin":seq,"end":None,"termination":None,**data})
        self.stack.append(sid)
        return sid

    def close(self, sid, seq, reason):
        require(self.stack[-1]==sid and self.scopes[sid]["end"] is None,
                "unbalanced scope close")
        self.scopes[sid].update(end=seq, termination=reason)
        self.stack.pop()

    def top(self, kind):
        s = self.scopes[self.stack[-1]]
        require(s["kind"]==kind, f"expected {kind} scope")
        return s

    def log(self, name, v, scope, **extra):
        seq = len(self.events)
        self.events.append({"seq":seq,"scope":scope,"name":name,
                            "raw":list(v),**extra})
        return seq

    def start_visit(self, v, seq):
        room, entry, radius, count, path = v
        require(room>=0 and count>=1 and path in (0,1), "visit fields")
        if self.pass_scope is None:
            require(self.phase in ("first_pending","point_pending","retry_pending")
                    and entry==-2 and room==self.root_entry and radius==self.radius
                    and count==self.visited and path==self.requested_path,
                    "bad root visit/pass")
            label = self.phase.removesuffix("_pending")
            self.pass_scope = self.open_scope("pass",self.query,seq,label=label,
                                             starting_visited=count,radius=radius)
            self.phase = "pass"
        else:
            parent = self.top("visit")
            expected = self.pending_child.get(parent["id"])
            require(expected is not None and expected["phase"]=="enter"
                    and (room,entry,count)==(expected["child"],parent["room"],self.visited)
                    and radius==self.radius and path==self.requested_path,
                    "child visit does not match descent")
            expected["phase"] = "active"
        sid = self.open_scope("visit",self.stack[-1],seq,room=room,entry=entry,
                              radius=radius,visited_at_entry=count)
        self.log("visit",v,sid)
        self.expected = "masks"

    def end_visit(self, name, v, seq):
        frame = self.top("visit")
        sid = frame["id"]
        require(sid not in self.pending_child, "return before child result")
        reason = "result"
        if name == "visit_result":
            require(v[11]==self.visited, "visit result visited count")
            self.log(name,v,sid,hit=hit_fields(v,seq,name))
            result = (seq,v)
        else:
            require(v[0]==frame["room"], "abort/cap room mismatch")
            reason = "algorithm_cap" if name=="exhausted" else "child_abort"
            if name=="exhausted":
                require(v[2]==self.visited and self.visited==99
                        and v[1] not in self.visited_rooms
                        and self.events[-1]["name"]=="gate"
                        and self.events[-1]["scope"]==sid
                        and self.events[-1]["raw"][3]==v[1], "native cap witness")
            else:
                require(self.events[-1]["name"]=="child_result"
                        and self.events[-1]["scope"]==sid
                        and self.events[-1]["raw"][12]==1
                        and self.scopes[self.events[-1]["child_scope"]]["room"]==v[1],
                        "abort lacks exhausted child")
            self.log(name,v,sid)
            result = None
        self.close(sid,seq,reason)
        parent = self.scopes[self.stack[-1]]
        if parent["kind"]=="visit":
            pending = self.pending_child[parent["id"]]
            require(pending["phase"]=="active" and pending["child"]==frame["room"],
                    "unmatched child return")
            pending.update(phase="returned",result=result,reason=reason,scope=sid)
            self.expected = "child_result"
        else:
            require(parent["id"]==self.pass_scope, "root return without pass")
            self.root_result, self.root_reason = result, reason
            self.expected = {"first":"first","point":"point_first","retry":"retry_result"}[parent["label"]]

    def pass_end(self, name, v, seq):
        p = self.top("pass")
        require(v[11]==self.visited, "pass result visited count")
        if self.root_result:
            rseq, rv = self.root_result
            require(v==rv, "pass result contradicts root return")
        else:
            require(self.root_reason in ("algorithm_cap","child_abort")
                    and v[0]==2 and v[12]==1, "aborted pass lacks exhausted result")
        self.log(name,v,p["id"],hit=hit_fields(v,seq,name),
                 root_result_event=self.root_result[0] if self.root_result else None)
        self.close(p["id"],seq,"pass_result")
        self.pass_scope = None
        if name=="first":
            self.first = (seq,v)
            self.phase = "first_returned"
            self.expected = "located"
        elif name=="retry_result":
            self.retry_result = (seq,v)
            self.phase = "retry_returned"
        else:
            self.phase = "point_returned"  # only public observation closes wrapper
        self.root_result = self.root_reason = None

    def query_hit(self, name, v, seq):
        require(self.top("query")["id"]==self.query, "outer result within live pass")
        sources = {}
        names = ("kind","point","normal","segment","side_segment","side","object")
        if name=="located":
            require(self.phase=="first_returned", "located before first")
            fseq, fv = self.first
            require(v[:7]==fv[:7] and v[8:]==fv[8:], "membership changed unrelated field")
            sources = {n:fseq for n in names if n!="segment"}
            self.located = (seq,v)
            self.phase = "located"
        elif name=="retry_applied":
            require(self.phase=="retry_returned", "retry applied without pass")
            lseq, lv = self.located
            rseq, rv = self.retry_result
            require(rv[7]>=0 and not rv[12] and lv[7]==-1, "retry not resolved")
            require(v[0]==lv[0] and v[1:4]==rv[1:4] and v[7]==rv[7]
                    and v[10]==lv[10], "retry field source contradiction")
            source = rv if rv[0]==1 else lv
            require(v[4:7]==source[4:7] and v[8:10]==source[8:10],
                    "retry wall-field source contradiction")
            wall_seq = rseq if rv[0]==1 else lseq
            sources = dict(kind=lseq,object=lseq,point=rseq,segment=rseq,
                           normal=wall_seq,side=wall_seq,side_segment=wall_seq)
            self.applied = (seq,v,sources)
            self.phase = "applied"
        else:
            require(self.phase in ("located","applied"), "final without located result")
            prior = self.applied[:2] if self.applied else self.located
            aseq,av = prior
            require(v[:13]==av[:13], "final changed hit data")
            sources = self.applied[2] if self.applied else {}
            sources = {n:sources.get(n,aseq) for n in names}
            self.phase = "query_closed"
        self.log(name,v,self.query,hit=hit_fields(v,seq,name,sources))
        if name=="final":
            self.close(self.query,seq,"final_result")

    def add(self, name, v):
        seq = len(self.events)
        require(seq<LIMIT and name in ARITY and len(v)==ARITY[name]
                and all(type(x) is int for x in v),
                "unknown/oversized event")
        if self.expected:
            require(name==self.expected, f"expected {self.expected}, got {name}")
            self.expected = None
        require(self.phase not in ("query_closed","guarded","point_returned"),
                "event after completed query")
        if name=="robot_caller":
            require(self.phase=="start" and seq==0, "duplicate caller")
            self.log(name,v,0)
            self.phase = "caller"
        elif name=="robot_guard":
            require(self.phase=="caller", "guard outside caller")
            self.log(name,v,0)
            self.phase = "guarded"
        elif name in ("query","point_query"):
            require(self.phase in ("start","caller"), "duplicate query")
            self.mode = "point" if name=="point_query" else "intersect"
            self.query = self.open_scope("query",0,seq,mode=self.mode)
            self.log(name,v,self.query)
            self.root_entry, self.radius = v[0],0 if self.mode=="point" else v[7]
            self.requested_path = 0 if self.mode=="point" else v[9]
            self.visited = 1
            self.visited_rooms = {self.root_entry}
            self.phase = "point_pending" if self.mode=="point" else "first_pending"
        elif name=="bad_start":
            require(self.phase=="first_pending" and v==(self.root_entry,),
                    "bad-start after descent")
            self.log(name,v,self.query)
            self.close(self.query,seq,"bad_start")
            self.phase = "query_closed"
        elif name=="retry":
            require(self.phase=="located" and self.located[1][7]==-1
                    and v[0]==0 and v[1]==self.visited and not self.located[1][12],
                    "retry without unresolved first pass")
            self.log(name,v,self.query)
            self.phase = "retry_pending"
            self.radius = 0
            self.expected = "visit"
        elif name=="visit":
            self.start_visit(v,seq)
        elif name in ("visit_result","exhausted","visit_abort"):
            self.end_visit(name,v,seq)
        elif name in ("first","point_first","retry_result"):
            self.pass_end(name,v,seq)
        elif name in ("located","retry_applied","final"):
            self.query_hit(name,v,seq)
        elif name=="invalid_result":
            require(self.phase in ("located","retry_returned"), "invalid result before pass")
            self.log(name,v,self.query)
            self.close(self.query,seq,"invalid_result")
            self.phase = "query_closed"
        else:
            frame = self.top("visit")
            sid = frame["id"]
            prev = self.events[-1]
            if name in ("masks","object","face","gate","descend"):
                require(v[0]==frame["room"], "local event assigned to wrong visit")
            if name=="masks":
                require(prev["name"]=="visit" and prev["scope"]==sid,
                        "masks not at entry")
            elif name=="face":
                self.expected = "gate"
            elif name=="gate":
                require(prev["name"]=="face" and prev["scope"]==sid
                        and list(v[:3])==prev["raw"][:3], "gate detached from face")
            elif name=="descend":
                require(prev["name"]=="gate" and prev["scope"]==sid
                        and v[1]==prev["raw"][3] and v[1]>=0 and v[2]==self.visited+1
                        and v[1] not in self.visited_rooms
                        and sid not in self.pending_child, "invalid descent")
                self.visited = v[2]
                self.visited_rooms.add(v[1])
                self.pending_child[sid] = {"child":v[1],"phase":"enter"}
                self.expected = "visit"
            elif name=="child_result":
                p = self.pending_child.pop(sid,None)
                require(p is not None and p["phase"]=="returned" and v[11]==self.visited,
                        "child result without observed return")
                if p["result"]:
                    require(v==p["result"][1], "child result changed after return")
                else:
                    require(v[0]==2 and v[12]==1, "aborted child result not exhausted")
                self.log(name,v,sid,child_scope=p["scope"],hit=hit_fields(v,seq,name))
                return
            elif name=="object_selected":
                require(prev["name"]=="object" and prev["scope"]==sid
                        and prev["raw"][4]!=0 and prev["raw"][4]<prev["raw"][5]
                        and v[10]==prev["raw"][1], "selection without candidate")
            elif name=="child_selected":
                require(prev["name"]=="child_result" and prev["scope"]==sid
                        and v[:11]==tuple(prev["raw"][:11]), "selection not child result")
            elif name=="wall_selected":
                require(prev["name"]=="gate" and prev["scope"]==sid
                        and prev["raw"][3]==-1 and v[0]==1, "wall without blocked gate")
            else:
                require(name=="object", "unexpected visit event")
            self.log(name,v,sid,**({"hit":hit_fields(v,seq,name)} if name in HITS else {}))

    def finish(self, complete, row):
        seq = len(self.events)
        if complete:
            require(row is not None and self.expected is None and not self.pending_child
                    and self.phase in ("query_closed","guarded","point_returned"),
                    "complete claim with unfinished observed scopes")
            if self.phase=="query_closed" and self.events[-1]["name"]=="final" and row[0]=="hit":
                require(tuple(self.events[-1]["raw"][:11])==row[1][:11],
                        "public hit differs from observed final result")
            if self.phase=="point_returned":
                self.close(self.query,seq,"public_boundary")
            require(self.stack==[0], "case not balanced")
            self.close(0,seq,"public_boundary")
        else:
            require(row is None, "lost suffix cannot certify public completion")
        return {"coverage":"complete_fixture" if complete else "prefix_only",
                "retained":seq, "scopes":self.scopes,"events":self.events,
                "public":public_fields(row,seq,self.requested_path) if complete else None,
                "open_scopes":list(self.stack)}


def project(records, complete, row=None):
    require(len(records)<=LIMIT, "capture size exceeds producer bound")
    p = Projection()
    for name,v in records:
        p.add(name,v)
    return p.finish(complete,row)


def dos_return_contract(kind, requested):
    """Source-only destination-write contract, NOT an executed DOS result.

    Raw values are deliberately absent. A statically guaranteed write does not
    establish that its value refers to the current accepted contact.
    """
    require(kind in ("BadP0","None","Wall","Object") and type(requested) is bool,
            "unsupported DOS result contract")
    bad = kind=="BadP0"

    def rule(write, meaning, site):
        return {**absent("not_written" if write=="no" else "not_captured", meaning),
                "destination_write":write, "source_lines":site}

    return {
        "kind": rule("yes","reported","901 or 990"),
        "point": rule("yes","fallback" if bad else "needs_lineage","902 or 918–944,991"),
        "segment": rule("yes","claimed" if bad else "needs_location_proof","903 or 920–944,992"),
        "side": rule("yes","needs_lineage" if kind=="Wall" else "inactive","904 or 993"),
        "side_segment": rule("yes","needs_lineage" if kind=="Wall" else "inactive","905 or 994"),
        "object": rule("yes","needs_lineage" if kind=="Object" else "inactive","904 or 995"),
        "normal": rule("no" if bad else "yes","needs_lineage" if kind=="Wall" else "inactive",
                       "bad-start 907 or 996"),
        "path_count": rule("no" if bad else "yes",
            "unknown" if bad and requested else "needs_extent_proof" if requested else "inactive",
            "bad-start 907 or 1049,1292,947–955"),
        "path_entries": rule("no" if bad or not requested else "partial",
            "unknown" if requested else "inactive","1047–1049,1203–1204,1287–1288,947–955"),
    }


def path_witness(requested, count, writes, tainted=()):
    """Abstract logical-prefix policy for supplied, already-known writes.

    A count or a physical slot containing bytes is not a logical path.
    No uninitialized DOS memory is read. Model values only, no source output.
    """
    if not requested:
        return {"meaning":"inactive","prefix":[],"complete":False}
    if count is None:
        return {"meaning":"unknown","prefix":[],"complete":False}
    require(type(count) is int and 0<=count<=99, "unqualified path count")
    require(all(type(k) is int and 0<=k<100 and type(v) is int and v>=0
                for k,v in writes.items()), "unqualified path witness")
    require(all(type(i) is int and 0<=i<100 for i in tainted), "tainted slot index")
    prefix = []
    for i in range(count):
        if i not in writes or i in tainted:
            break
        prefix.append(writes[i])
    return {"meaning":"reported" if len(prefix)==count else "unknown_suffix",
            "prefix":prefix,"complete":len(prefix)==count}


def dos_entry_model(ops):
    """Model the source's monotonically increasing entry counter vs depth.

    Reset at one outer query only. The supplied enter/leave schedule is
    abstract, not simulated collision geometry.
    """
    count=depth=0
    values=[]
    for op in ops:
        if op=="enter":
            values.append((count,depth))
            count+=1
            depth+=1
        elif op=="leave":
            require(depth>0,"abstract leave without enter")
            depth-=1
        else:
            raise ValueError("unknown abstract operation")
    require(depth==0,"abstract stack not closed")
    return values


def dos_controls():
    n=0
    def check(ok,text):
        nonlocal n
        require(ok,text)
        n+=1
    for requested in (False,True):
        b=dos_return_contract("BadP0",requested)
        check(b["point"]["meaning"]=="fallback" and b["segment"]["meaning"]=="claimed",
              "bad-start fallback vs resolved segment")
        check(all(b[k]["availability"]=="not_written" and "raw" not in b[k]
                  for k in ("normal","path_count","path_entries")), "bad-start unwritten fields")
        check(b["side"]["meaning"]==b["object"]["meaning"]=="inactive",
              "bad-start zero cannot be treated as identity")
        for kind in ("None","Wall","Object"):
            row=dos_return_contract(kind,requested)
            check(row["path_count"]["destination_write"]=="yes"
                  and row["path_entries"]["destination_write"]==("partial" if requested else "no"),
                  "unconditional count, conditional list")
            check(row["normal"]["meaning"]==("needs_lineage" if kind=="Wall" else "inactive")
                  and row["object"]["meaning"]==("needs_lineage" if kind=="Object" else "inactive"),
                  "current hit type alone is insufficient")
            check(all("raw" not in f for f in row.values()), "source-only contract is not observation")
    check(path_witness(True,None,{0:3})=={"meaning":"unknown","prefix":[],"complete":False},
          "unwritten count not an empty list")
    check(path_witness(False,1,{0:3})=={"meaning":"inactive","prefix":[],"complete":False},
          "count without request does not authorize entries")
    check(path_witness(True,0,{0:3})=={"meaning":"reported","prefix":[],"complete":True},
          "written physical slot outside logical length")
    check(path_witness(True,3,{0:0,1:1,2:2})=={"meaning":"reported","prefix":[0,1,2],"complete":True},
          "complete independently supplied prefix")
    check(path_witness(True,3,{0:0,2:2})=={"meaning":"unknown_suffix","prefix":[0],"complete":False},
          "hole is not zero")
    check(path_witness(True,3,{0:0,1:1,2:2},(1,))==
          {"meaning":"unknown_suffix","prefix":[0],"complete":False},"tainted copy is not valid")
    check(dos_entry_model(("enter","enter","leave","enter","leave","leave","enter","leave"))
          ==[(0,0),(1,1),(2,1),(3,0)], "first root, siblings and retry-root counter vs depth")
    return n


def projection_controls(rows, traces, complete):
    # Every cut is a supplied diagnostic prefix (simulated missing suffix).
    # All actual events and scope IDs already emitted must remain unchanged.
    cuts=0
    for name, records in traces.items():
        finished=complete[name]
        for cut in range(len(records)+1):
            partial=project(records[:cut],False)
            require(partial["events"]==finished["events"][:cut]
                    and partial["public"] is None and partial["retained"]==cut,
                    f"{name}: truncated prefix changed or invented evidence")
            prior_scopes={s["id"]:s for s in finished["scopes"]}
            for s in partial["scopes"]:
                expected=prior_scopes[s["id"]]
                if expected["end"]<cut:
                    require(s==expected, "lost already observed scope end")
                else:
                    require(s["end"] is None and s["termination"] is None,
                            "invented scope end after cut")
            require(partial["open_scopes"]==[s["id"] for s in partial["scopes"] if s["end"] is None],
                    "open scope inventory mismatch")
            cuts+=1

    def event(name, tag):
        return next(e for e in complete[name]["events"] if e["name"]==tag)

    # Targeted semantics (separate from the 111 previous fixture checks).
    checks=0
    def check(ok,label):
        nonlocal checks
        require(ok,label)
        checks+=1
    check(len(complete["empty_contacts"]["scopes"])==1 and
          complete["empty_contacts"]["scopes"][0]["termination"]=="public_boundary",
          "guard is really observed, no query")
    check(len(complete["invalid_start"]["scopes"])==2 and
          complete["invalid_start"]["scopes"][1]["termination"]=="bad_start",
          "bad-start no fictitious pass")
    check(complete["invalid_physical_path"]["public"]["segment"]["meaning"]=="claimed"
          and complete["invalid_physical_path"]["public"]["path_entries"]["raw"]==[],
          "invalid claimed segment, actual cleared public path")
    free=event("clear_guess","final")["hit"]["fields"]
    check(free["normal"]["availability"]=="observed" and free["normal"]["raw"]==[0,0,0]
          and free["normal"]["meaning"]=="inactive" and free["point"]["meaning"]=="reported",
          "initialized numeric zero vs semantic inactivity")
    check(free["object"]["raw"]==-1 and free["object"]["meaning"]=="inactive",
          "unused contact sentinel")
    pilot=event("pilot_hit","first")["hit"]["fields"]
    check(pilot["object"]["raw"]==0 and pilot["object"]["meaning"]=="reported"
          and pilot["segment"]["meaning"]=="unresolved", "index zero legitimate, location unresolved")
    located=event("pilot_hit","located")["hit"]["fields"]
    check(located["segment"]["raw"]==1 and located["segment"]["meaning"]=="located",
          "later membership resolution")
    for case in ("mixed_retry","large_radius_retry"):
        rec=event(case,"retry_applied")
        old=event(case,"located")["seq"]
        retry=event(case,"retry_result")["seq"]
        f=rec["hit"]["fields"]
        check(rec["hit"]["split_sources"] and f["kind"]["source_event"]==old
              and f["point"]["source_event"]==retry and f["segment"]["source_event"]==retry,
              "per-field split between actual passes")
        check(f["normal"]["source_event"]==(old if case=="mixed_retry" else retry),
              "wall metadata selected independently")
        check(event(case,"final")["hit"]["fields"]["point"]["source_event"]==retry,
              "final preserves retry source")
    path=complete["physical_wall_path"]
    check([s["room"] for s in path["scopes"] if s["kind"]=="visit"]==[0,1,2]
          and path["public"]["path_entries"]["raw"]==[0,2]
          and event("physical_wall_path","final")["hit"]["fields"]["path_entries"]["availability"]=="not_captured",
          "visit path and returned path not conflated")
    check(complete["transparent_pixel"]["public"]["path_entries"]["meaning"]=="inactive",
          "fixture's empty path not a requested path")
    cap=complete["visit_cap"]
    check(cap["coverage"]=="complete_fixture" and len(cap["open_scopes"])==0
          and sum(s["termination"]=="algorithm_cap" for s in cap["scopes"])==1
          and sum(s["termination"]=="child_abort" for s in cap["scopes"])==98,
          "actual algorithmic cap with complete capture")
    check(event("visit_cap","point_first")["hit"]["fields"]["point"]["meaning"]=="inactive",
          "inner abort default point is not a geometric result")
    check(cap["public"]["point"]["meaning"]=="fallback",
          "actual outer fallback distinct from default inner point")
    return checks,cuts


def negative_controls(rows,traces):
    tests=[]
    def change(case,tag,fn):
        records=list(traces[case])
        i=next(i for i,(name,_) in enumerate(records) if name==tag)
        replacement=fn(records[i])
        if replacement is None:
            del records[i]
        else:
            records[i]=replacement
        tests.append((records,True,rows[case]))
    def remove(_):
        return None
    def set_arg(index,value):
        def modify(record):
            name,args=record
            a=list(args)
            a[index]=value
            return name,tuple(a)
        return modify
    change("pilot_hit","query",remove)
    change("pilot_hit","masks",remove)
    change("pilot_hit","gate",set_arg(2,8))
    change("pilot_hit","descend",set_arg(1,0))
    change("pilot_hit","child_result",set_arg(10,9))
    change("pilot_hit","visit_result",remove)
    change("pilot_hit","first",set_arg(0,0))
    change("pilot_hit","located",set_arg(1,123))
    change("pilot_hit","final",remove)
    change("mixed_retry","retry",remove)
    change("mixed_retry","retry",set_arg(0,1))
    change("mixed_retry","retry_applied",set_arg(3,0))
    change("mixed_retry","final",set_arg(0,0))
    change("visit_cap","exhausted",remove)
    change("visit_cap","visit_abort",set_arg(1,501))
    change("invalid_start","bad_start",set_arg(0,1))
    change("empty_contacts","robot_guard",lambda _:("unknown_event",()))
    change("closed","face",lambda rec:(rec[0],rec[1][:-1]))
    tests.append((traces["physical_wall_path"],True,rows["physical_clear_path"]))
    tests.append((traces["pilot_hit"][:2],True,rows["pilot_hit"]))
    tests.append((traces["pilot_hit"][:2],False,rows["pilot_hit"]))
    tests.append(([("robot_caller",(1,0))]*(LIMIT+1),False,None))
    for records,status,row in tests:
        try:
            project(records,status,row)
        except (ValueError,KeyError,IndexError):
            continue
        raise ValueError("malformed nested stream accepted")
    return len(tests)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--win64",required=True,type=Path)
    parser.add_argument("--dos",required=True,type=Path)
    parser.add_argument("--compiler",default="g++")
    parser.add_argument("--prior-export",type=Path,
                        help="read retained #294 public.tsv and trace.tsv, no new native run")
    parser.add_argument("--output",type=Path,help="new output directory for fixture records")
    args=parser.parse_args()
    win,dos=args.win64.resolve(),args.dos.resolve()
    wf,wa=source_check(win,WIN_FILES,joined_anchors(WIN_ANCHORS,EXTRA_WIN))
    df,da=source_check(dos,DOS_FILES,joined_anchors(DOS_ANCHORS,EXTRA_DOS))
    print(f"PASS {wf+df} exact blobs, {wa+da} source anchors")
    if args.prior_export:
        public=(args.prior_export/"public.tsv").read_text()
        trace=(args.prior_export/"trace.tsv").read_text()
        print("Retained fixture export; no native execution")
    else:
        with tempfile.TemporaryDirectory(prefix="dmr-fvi-nested-") as directory:
            public,trace=run_pair(win,args.compiler,Path(directory))
        print("PASS fresh ordinary/diagnostic C++ fixture pair")
    rows,traces=public_records(public),parse(trace)
    print(f"PASS prior fixture {validate(rows,traces)} checks + {rejection_controls(rows,traces)} rejection controls")
    complete={name:project(records,True,rows[name]) for name,records in traces.items()}
    checks,cuts=projection_controls(rows,traces,complete)
    rejected=negative_controls(rows,traces)
    print(f"PASS {len(complete)} complete projections, {sum(len(p['scopes']) for p in complete.values())} nested scopes, "
          f"{sum(len(p['events']) for p in complete.values())} actual retained events")
    print(f"PASS {checks} field/scope checks, {cuts} prefix cuts, {rejected} malformed stream controls")
    print(f"PASS {dos_controls()} source-only DOS validity/path/counter model checks")
    if args.output:
        args.output.mkdir(parents=True,exist_ok=False)
        (args.output/"public.tsv").write_text(public)
        (args.output/"trace.tsv").write_text(trace)
        (args.output/"nested.json").write_text(json.dumps(complete,indent=2)+"\n")
        contract={kind:{str(requested):dos_return_contract(kind,requested)
                    for requested in (False,True)} for kind in ("BadP0","None","Wall","Object")}
        (args.output/"dos_contract.json").write_text(json.dumps(contract,indent=2)+"\n")


if __name__=="__main__":
    main()
