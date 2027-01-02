#include "dms_research_candidate.h"
#include "dms_research_candidate_internal.h"
#include "dms_research_delta_internal.h"

#include <limits.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define ROW_LIMIT 4096U
#define ONE 65536L

#if UINT_MAX == 4294967295UL
typedef unsigned int Word32;
#elif ULONG_MAX == 4294967295UL
typedef unsigned long Word32;
#else
#error an exact 32-bit unsigned integer is required
#endif

/* Strings occupy only their actual length after the row header; never
   allocate a contiguous 4096-record arena (16-bit segment concern).
   Two sorted streams are linked by a stable merge, not a row resort. */
typedef struct Row {
    struct Row *next;
    unsigned short key_bytes,type_bytes;
} Row;
typedef struct Chain {
    Row *first,*last;
} Chain;
struct DmsResearchCandidate {
    Chain chain[2];
    DmsResearchDeltaInfo info;
    unsigned count,references;
    unsigned long allocated;
    int overflow;
};

static const char *key(const Row *r) { return (const char *)(r+1); }
static const char *type(const Row *r) { return key(r)+r->key_bytes; }
static const char *value(const Row *r) { return type(r)+r->type_bytes; }

static int collect(void *context,int replacement,const char *k,const char *t,const char *v)
{
    DmsResearchCandidate *c=(DmsResearchCandidate *)context;
    Chain *a=&c->chain[replacement];
    Row *r;
    char *bytes;
    size_t nk=strlen(k)+1,nt=strlen(t)+1,nv=strlen(v)+1,total;
    /* Let the grammar finish and give EXTENT, not an allocation error,
       when the reconstructed count is too large. No extra storage. */
    if (c->count==ROW_LIMIT) { c->overflow=1; return 1; }
    total=sizeof *r+nk+nt+nv;
    r=(Row *)malloc(total);
    if (!r) return 0;
    r->next=NULL; r->key_bytes=(unsigned short)nk; r->type_bytes=(unsigned short)nt;
    bytes=(char *)(r+1);
    memcpy(bytes,k,nk); memcpy(bytes+nk,t,nt); memcpy(bytes+nk+nt,v,nv);
    if (a->last) a->last->next=r; else a->first=r;
    a->last=r; ++c->count; c->allocated+=(unsigned long)total;
    return 1;
}

void dms_research_free_candidate(DmsResearchCandidate *c)
{
    unsigned i;
    Row *p,*n;
    if (!c||--c->references) return;
    for (i=0;i<2;++i)
        for (p=c->chain[i].first;p;p=n) { n=p->next; free(p); }
    free(c);
}

/* The immutable rows may be shared by separately owned plans.
   Ownership bookkeeping only; single-threaded contract. */
int dms_research_candidate_retain(DmsResearchCandidate *c)
{
    if (!c||c->references==UINT_MAX) return 0;
    ++c->references;
    return 1;
}

/* Both lists contain full keys, individually sorted by the existing
   grammar. Validate the merge ordering too, without modifying rows
   until after the merge succeeds. Equal names must never occur. */
static int merge(DmsResearchCandidate *c)
{
    Row *a=c->chain[0].first,*b=c->chain[1].first,*prev=NULL,*r,*head=NULL;
    unsigned n=0;
    /* Check distinct globally sorted positions before relinking. */
    while (a||b) {
        if (!b||(a&&strcmp(key(a),key(b))<0)) { r=a; a=a->next; }
        else { r=b; b=b->next; }
        if (prev&&strcmp(key(prev),key(r))>=0) return 0;
        prev=r; ++n;
    }
    if (n!=c->count) return 0;
    a=c->chain[0].first; b=c->chain[1].first; prev=NULL;
    while (a||b) {
        if (!b||(a&&strcmp(key(a),key(b))<0)) { r=a; a=a->next; }
        else { r=b; b=b->next; }
        if (prev) prev->next=r; else head=r;
        prev=r;
    }
    if (prev) prev->next=NULL;
    c->chain[0].first=head; c->chain[0].last=prev;
    c->chain[1].first=c->chain[1].last=NULL;
    return 1;
}

const DmsResearchDeltaInfo *dms_research_candidate_info(const DmsResearchCandidate *c)
{ return c?&c->info:NULL; }
unsigned dms_research_candidate_count(const DmsResearchCandidate *c)
{ return c?c->count:0; }
unsigned long dms_research_candidate_allocated(const DmsResearchCandidate *c)
{ return c?c->allocated:0; }
typedef struct View {
    const DmsResearchCandidate *source;
    const DmsResearchOverride *overrides;
    unsigned count;
} View;
static const char *overridden(const View *view,const char *name,const char *original)
{
    unsigned i;
    for (i=0;i<view->count;++i)
        if (!strcmp(view->overrides[i].key,name)) return view->overrides[i].value;
    return original;
}
static DmsResearchDeltaStatus overlay_shape(const DmsResearchCandidate *c,
    const DmsResearchOverride *overrides,unsigned count);
int dms_research_candidate_overlay_rows(const DmsResearchCandidate *c,
    const DmsResearchOverride *overrides,unsigned count,
    DmsResearchCandidateRow visit,void *context)
{
    const Row *p;
    View view;
    if (!visit||overlay_shape(c,overrides,count)!=DMS_DELTA_FIELDS_ONLY) return 0;
    view.source=c; view.overrides=overrides; view.count=count;
    for (p=c->chain[0].first;p;p=p->next)
        if (!visit(context,key(p),type(p),overridden(&view,key(p),value(p)))) return 0;
    return 1;
}
int dms_research_candidate_rows(const DmsResearchCandidate *c,DmsResearchCandidateRow visit,void *context)
{
    return dms_research_candidate_overlay_rows(c,NULL,0,visit,context);
}
typedef struct MatchRows {
    const Row *next;
    unsigned count;
} MatchRows;
static int match_row(void *context,const char *k,const char *t,const char *v)
{
    MatchRows *m=(MatchRows *)context;
    const Row *r=m->next;
    if (!r||strcmp(k,key(r))||strcmp(t,type(r))||strcmp(v,value(r))) return 0;
    m->next=r->next;
    ++m->count;
    return 1;
}
int dms_research_candidate_matches_rows(const DmsResearchCandidate *candidate,
    DmsResearchRowsProducer produce,const void *source,unsigned *matched)
{
    MatchRows m;
    if (!candidate||!produce||!source||!matched) return 0;
    m.next=candidate->chain[0].first; m.count=0;
    if (!produce(source,match_row,&m)||m.next||m.count!=candidate->count) return 0;
    *matched=m.count;
    return 1;
}
static const Row *find(const DmsResearchCandidate *c,const char *name)
{
    const Row *p;
    int cmp;
    for (p=c->chain[0].first;p;p=p->next) {
        cmp=strcmp(key(p),name);
        if (!cmp) return p;
        if (cmp>0) break;
    }
    return NULL;
}
static DmsResearchDeltaStatus overlay_shape(const DmsResearchCandidate *c,
    const DmsResearchOverride *overrides,unsigned count)
{
    unsigned i,j;
    if (!c||(count&&!overrides)) return DMS_DELTA_IO;
    if (count>DMS_RESEARCH_OVERRIDE_LIMIT) return DMS_DELTA_EXTENT;
    for (i=0;i<count;++i) {
        if (!overrides[i].key||!overrides[i].value) return DMS_DELTA_IO;
        if (!find(c,overrides[i].key)) return DMS_DELTA_FIELD;
        for (j=0;j<i;++j)
            if (!strcmp(overrides[j].key,overrides[i].key)) return DMS_DELTA_FIELD;
    }
    return DMS_DELTA_FIELDS_ONLY;
}
int dms_research_candidate_lookup(const DmsResearchCandidate *c,const char *name,
                                 const char **k,const char **t,const char **v)
{
    const Row *p;
    if (!c||!name||!k||!t||!v) return 0;
    p=find(c,name);
    if (!p) return 0;
    *k=key(p); *t=type(p); *v=value(p);
    return 1;
}
static const char *get(const View *c,const char *name)
{
    const Row *p=find(c->source,name);
    return p?overridden(c,name,value(p)):NULL;
}
static int eq(const View *c,const char *name,const char *expected)
{
    const char *v=get(c,name);
    return v&&!strcmp(v,expected);
}
/* Every name and integer kind/width has already been checked by the
   field gate against B or the owner descriptor. Only bounded signed
   domains are converted here; all u64 identities remain decimal. */
static int num(const View *c,const char *name,long lo,long hi,long *out)
{
    const char *v=get(c,name);
    char *end;
    long n;
    if (!v) return 0;
    errno=0; n=strtol(v,&end,10);
    if (errno||end==v||*end||n<lo||n>hi) return 0;
    if (out) *out=n;
    return 1;
}
static int at(const View *c,const char *name,long n)
{ return num(c,name,n,n,NULL); }
static int between(const View *c,const char *name,long lo,long hi)
{ return num(c,name,lo,hi,NULL); }
static int decimal_cmp(const char *a,const char *b)
{
    size_t na=strlen(a),nb=strlen(b);
    if (na!=nb) return na<nb?-1:1;
    return strcmp(a,b);
}
/* All constructed names have fixed registered prefixes and small
   numeric indices (<350), not externally supplied strings. */
static void field(char out[129],const char *base,const char *leaf)
{
    if (strlen(base)+1+strlen(leaf)>128) { out[0]='\0'; return; }
    strcpy(out,base); strcat(out,"."); strcat(out,leaf);
}
static void index_key(char out[129],const char *base,unsigned i)
{
    char digits[12];
    if (i>350U) { out[0]='\0'; return; }
    sprintf(digits,"%u",i); field(out,base,digits);
}
static int subrange(const View *c,const char *base,const char *leaf,long lo,long hi,long *n)
{
    char k[129]; field(k,base,leaf); return num(c,k,lo,hi,n);
}
static int subeq(const View *c,const char *base,const char *leaf,const char *v)
{
    char k[129]; field(k,base,leaf); return eq(c,k,v);
}
static int arr(const View *c,const char *base,long lo,long hi,long out[3])
{
    unsigned i;
    char k[129];
    for (i=0;i<3;++i) {
        index_key(k,base,i);
        if (!num(c,k,lo,hi,&out[i])) return 0;
    }
    return 1;
}

/* Signed exact products in radix 65536, not a host-width long long.
   Input coordinates of each basis vector are bounded to +/-2*ONE.
   high is small signed, low is normalized to [0,ONE). */
typedef struct Wide { long high,low; } Wide;
static void product_add(Wide *sum,long a,long b)
{
    unsigned long x=(unsigned long)(a<0?-a:a),y=(unsigned long)(b<0?-b:b);
    unsigned long low=(x%65536UL)*(y%65536UL);
    long hi=(long)(low/65536UL+(x/65536UL)*(y%65536UL)+
                 (y/65536UL)*(x%65536UL)+(x/65536UL)*(y/65536UL)*65536UL);
    long lo=(long)(low%65536UL);
    if ((a<0)!=(b<0)) { sum->high-=hi; sum->low-=lo; }
    else { sum->high+=hi; sum->low+=lo; }
    if (sum->low<0) { --sum->high; sum->low+=ONE; }
    if (sum->low>=ONE) { ++sum->high; sum->low-=ONE; }
}
static int wide_cmp(Wide a,long hi,long lo)
{
    if (a.high!=hi) return a.high<hi?-1:1;
    return a.low==lo?0:(a.low<lo?-1:1);
}
static int orientation(const View *c,const char *base)
{
    long a[3][3];
    unsigned i,j,k;
    char name[129];
    Wide w;
    for (i=0;i<3;++i) {
        index_key(name,base,i);
        if (!arr(c,name,-2*ONE,2*ONE,a[i])) return 0;
    }
    for (i=0;i<3;++i) {
        w.high=w.low=0;
        for (k=0;k<3;++k) product_add(&w,a[i][k],a[i][k]);
        /* ceil(0.9*ONE^2), floor(1.1*ONE^2) */
        if (wide_cmp(w,58982L,26215L)<0||wide_cmp(w,72089L,39321L)>0) return 0;
        for (j=0;j<i;++j) {
            w.high=w.low=0;
            for (k=0;k<3;++k) product_add(&w,a[i][k],a[j][k]);
            /* +/- floor(ONE^2/10) */
            if (wide_cmp(w,-6554L,26215L)<0||wide_cmp(w,6553L,39321L)>0) return 0;
        }
    }
    return 1;
}
static int contained(const View *c,const char *base,long seg)
{
    long p[3];
    return seg>=0&&seg<=2&&arr(c,base,-100*ONE,100*ONE,p)&&
        p[0]>=-20*ONE&&p[0]<=20*ONE&&p[1]>=-20*ONE&&p[1]<=20*ONE&&
        p[2]>=(40*seg-20)*ONE&&p[2]<=(40*seg+20)*ONE;
}
static int motion(const View *c,const char *base)
{
    char name[129];
    long seg;
    if (!subrange(c,base,"segment",0,2,&seg)) return 0;
    field(name,base,"position"); if (!contained(c,name,seg)) return 0;
    field(name,base,"orientation"); return orientation(c,name);
}

/* Fixed and bounded authority clauses not handled by type/name syntax.
   Immutable recipe/gate projections are already bound by the exact B
   digest; derived/cache/selection mirrors are not authority rows. */
static int domains(const View *c)
{
    static const char * const fixed[][2]={
        {"flight.pilot.lives","3"},{"flight.pilot.signature","0"},{"flight.pilot.total_kills","0"},
        {"flight.pilot.score","0"},{"flight.pilot.hostages_on_board","0"},{"flight.pilot.cloak_time","0"},
        {"flight.pilot.invulnerable_time","0"},{"flight.pilot.dead","false"},{"flight.pilot.ghost","false"},
        {"flight.pilot.endlevel","false"},{"flight.pilot.inventory.primary_flags","1"},
        {"flight.pilot.inventory.secondary_flags","3"},{"flight.pilot.inventory.laser_level","0"},
        {"flight.pilot.inventory.primary","0"},{"flight.pilot.inventory.secondary_ammo.0","6"},
        {"palette.pending_fusion_draw","false"},{"items.last_rescue.present","false"},
        {"items.slots","0"},{"items.live.count","0"},{"launcher.level_slots","2"},
        {"launcher.spread_horizontal","false"},{"launcher.proximity","false"},{"launcher.smart","false"},
        {"launcher.mega","false"},{"launcher.cloak.active.present","false"},{"launcher.robot_fire","true"},
        {"launcher.impacts.count","0"},{"launcher.fusion.present","false"},{"launcher.reactor.present","false"},
        {"launcher.targets.count","1"},{"launcher.targets.1.slot","1"},{"launcher.targets.1.segment","2"},
        {"launcher.targets.1.position.0","393216"},{"launcher.targets.1.position.1","0"},
        {"launcher.targets.1.position.2","5177344"},{"launcher.targets.1.type","0"},
        {"launcher.targets.1.mounts","0"},{"launcher.targets.1.weapon","0"},{"launcher.targets.1.animated","false"},
        {"launcher.targets.1.movable","false"},{"launcher.targets.1.awareness.gun","0"},
        {"launcher.targets.1.awareness.rapid","0"},{"launcher.bosses.count","0"},
        {"launcher.generated.count","0"},{"launcher.deaths.count","0"},{"launcher.factories.changed.count","0"},
        {"launcher.debris.pieces.count","0"},{"launcher.factories.count","0"},{"launcher.factories.duration","0"},
        {"launcher.debris.random","1"},{"launcher.warning.distance","-1"},{"launcher.warning.pending","false"},
        {"launcher.wall_sounds.count","0"}
    };
    static const struct { const char *k; long lo,hi; } ranges[]={
        {"flight.pilot.energy",0,100*ONE},{"flight.pilot.shields",0,100*ONE},
        {"flight.pilot.inventory.secondary_ammo.1",0,2},{"flight.pilot.inventory.secondary",0,1},
        {"feedback.score_time",0,4*ONE},{"feedback.message_time",0,3*ONE},
        {"launcher.targets.1.shields",0,1000*ONE},
        {"launcher.targets.1.awareness.goal_side",-1,5},
        {"launcher.targets.1.awareness.visibility",0,2},{"launcher.targets.1.awareness.previous_visibility",0,2},
        {"launcher.targets.1.awareness.since_check",-1639,2*ONE},
        {"launcher.targets.1.awareness.memory",0,8*ONE},{"launcher.targets.1.awareness.alert",0,3*ONE},
        {"launcher.targets.1.awareness.skip",0,2},{"launcher.targets.1.awareness.next_fire",-9*ONE,5*ONE},
        {"launcher.appearance.remaining",0,ONE},{"launcher.appearance.left",0,ONE},
        {"launcher.appearance.right",0,ONE},{"launcher.appearance.segment",-1,2}
    };
    unsigned i; char k[129]; long v[3];
    for (i=0;i<sizeof fixed/sizeof fixed[0];++i)
        if (!eq(c,fixed[i][0],fixed[i][1])) return 0;
    for (i=0;i<sizeof ranges/sizeof ranges[0];++i)
        if (!between(c,ranges[i].k,ranges[i].lo,ranges[i].hi)) return 0;
    for (i=0;i<5;++i) {
        index_key(k,"flight.pilot.inventory.primary_ammo",i); if (!at(c,k,0)) return 0;
        if (i>=2) { index_key(k,"flight.pilot.inventory.secondary_ammo",i); if (!at(c,k,0)) return 0; }
    }
    return arr(c,"palette.palette",-30,30,v);
}

static int geometry(const View *c)
{
    unsigned i;
    long count,idx,direction,submode,seg,remaining;
    char base[129],k[129];
    const char *path="launcher.targets.1.awareness.path";
    if (!motion(c,"flight.ship")||!motion(c,"launcher.targets.1.motion")) return 0;
    if (!subrange(c,path,"count",0,31,&count)||
        !subrange(c,path,"index",0,count?count-1:0,&idx)||
        !subrange(c,path,"direction",-1,1,&direction)||!direction||
        !subrange(c,path,"submode",-1,255,&submode)||(submode!=-1&&submode!=0&&submode!=255)) return 0;
    for (i=0;i<(unsigned)count;++i) {
        index_key(k,"launcher.targets.1.awareness.path.segments",i);
        if (!num(c,k,0,2,&seg)) return 0;
        index_key(k,"launcher.targets.1.awareness.path.points",i);
        if (!contained(c,k,seg)) return 0;
    }
    for (i=0;i<8;++i) {
        index_key(base,"launcher.muzzle_lights",i);
        if (!subrange(c,base,"segment",-1,2,&seg)||!subrange(c,base,"remaining",0,ONE/3,&remaining)) return 0;
        if (remaining) { field(k,base,"position"); if (!contained(c,k,seg)) return 0; }
    }
    if (!num(c,"launcher.bolts.count",0,128,&count)) return 0;
    for (i=0;i<(unsigned)count;++i) {
        index_key(base,"launcher.bolts",i);
        if (!subrange(c,base,"segment",0,2,&seg)) return 0;
        field(k,base,"position"); if (!contained(c,k,seg)) return 0;
        field(k,base,"orientation"); if (!orientation(c,k)) return 0;
    }
    return 1;
}

static int claim_slot(unsigned char seen[32],long slot)
{
    unsigned i=(unsigned)slot;
    if (seen[i/8]&(1U<<(i%8))) return 0;
    seen[i/8]|=(unsigned char)(1U<<(i%8)); return 1;
}
static int relations(const View *c)
{
    unsigned i;
    long count,free_count,slot,room,side,life,previous=-1,pending,drawn,candidates;
    unsigned char seen[32];
    char base[129],k[129];
    const char *frontier=get(c,"launcher.shot_sequence"),*shot,*last="0",*v;
    memset(seen,0,sizeof seen);
    if (!frontier) return 0;
    v=get(c,"launcher.pending_warning"); if (!v||decimal_cmp(v,frontier)>0) return 0;
    v=get(c,"launcher.targets.1.awareness.danger_shot"); if (!v||decimal_cmp(v,frontier)>0) return 0;
    if (!num(c,"launcher.bolts.count",0,128,&count)||
        !num(c,"launcher.free_slots.count",0,256,&free_count)||count+free_count!=256) return 0;
    for (i=0;i<(unsigned)count;++i) {
        index_key(base,"launcher.bolts",i);
        field(k,base,"pilot_shot"); shot=get(c,k);
        if (!shot||decimal_cmp(shot,last)<=0||decimal_cmp(shot,frontier)>0) return 0;
        last=shot;
        if (!subrange(c,base,"slot",0,255,&slot)||!claim_slot(seen,slot)) return 0;
        if (!subrange(c,base,"stuck_segment",-1,2,&room)||
            !subrange(c,base,"stuck_side",-1,5,&side)||
            !subrange(c,base,"life",0,10*ONE,&life)) return 0;
        if (side==-1) { if (room!=-1) return 0; }
        else {
            if (!subeq(c,base,"weapon","Flare")||(room<0&&life>ONE/4)) return 0;
            if (room>=0&&((side==4&&room!=2)||(side==5&&room!=0))) return 0;
        }
    }
    for (i=0;i<(unsigned)free_count;++i) {
        index_key(k,"launcher.free_slots",i);
        if (!num(c,k,0,255,&slot)||!claim_slot(seen,slot)) return 0;
    }
    for (i=0;i<32;++i) if (seen[i]!=255U) return 0;
    if (!num(c,"launcher.pending_alerts",0,64,&pending)||!num(c,"launcher.alerts.count",0,3,&count)||
        (!!pending!=!!count)) return 0;
    for (i=0;i<(unsigned)count;++i) {
        index_key(base,"launcher.alerts",i);
        if (!subrange(c,base,"room",0,2,&room)||room<=previous) return 0;
        previous=room;
    }
    if (!num(c,"launcher.rendered.drawn.count",0,1,&drawn)||
        !num(c,"launcher.rendered.candidates.count",0,1,&candidates)||candidates>drawn) return 0;
    return 1;
}

/* P's independently reviewed narrow causal recipe: blue-key removal,
   owned cue, private palette RNG and timed feedback. The red placement
   remains B, never renumbered. A is not subject to P's feedback rules. */
static int pickup(const View *c)
{
    long n,t,color=15,dt,actual,score_time,base_tick;
    Word32 random=1;
    int mixed=1,pending,auto_switch;
    char expected[24];
    if (c->source->info.envelope.profile=='A')
        return at(c,"items.placed",0)&&at(c,"items.removed.count",0)&&at(c,"flight.pilot.flags",0);
    if (!at(c,"items.placed",2)||!at(c,"items.removed.count",1)||!at(c,"flight.pilot.flags",2)||
        !at(c,"items.removed.0.id",4)||!at(c,"items.removed.0.slot",0)||
        !eq(c,"items.removed.0.kind","Powerup")||
        !num(c,"flight.ticks",1,40,&n)||
        !at(c,"palette.palette.0",0)||!at(c,"palette.palette.1",0)||!at(c,"palette.palette.2",0)) return 0;
    for (t=2;t<=n;++t) {
        if (!mixed) break;
        if (!color) mixed=0;
        else {
            random=(Word32)(1103515245UL*random+12345UL);
            dt=t*ONE/60-(t-1)*ONE/60;
            if (((unsigned long)random/65536UL)%32768UL<(unsigned long)(8*dt)) --color;
        }
    }
    sprintf(expected,"%lu",(unsigned long)random);
    if (!eq(c,"palette.pickup_random",expected)||
        !eq(c,"palette.mixed.present",mixed?"true":"false")) return 0;
    if (mixed&&(!at(c,"palette.mixed.0",0)||!at(c,"palette.mixed.1",0)||!at(c,"palette.mixed.2",color))) return 0;
    pending=!strcmp(c->source->info.envelope.anchor,"first"); auto_switch=n>=32;
    score_time=2*ONE;
    if (!at(c,"feedback.sounds.count",pending)||(pending&&!at(c,"feedback.sounds.0",74))||
        !at(c,"feedback.added",0)||!at(c,"feedback.score_time",score_time)||
        !at(c,"feedback.messages.count",1+auto_switch)||
        !at(c,"feedback.messages.0.id",4)||!eq(c,"feedback.messages.0.kind","Powerup")||
        !eq(c,"feedback.messages.0.used","true")||!at(c,"feedback.messages.0.value",0)) return 0;
    if (auto_switch&&(!at(c,"feedback.messages.1.id",0)||!eq(c,"feedback.messages.1.kind","SecondarySelection")||
        !eq(c,"feedback.messages.1.used","true")||!at(c,"feedback.messages.1.value",0)||
        !at(c,"feedback.selections.0.id",154)||!eq(c,"feedback.selections.0.restart","true"))) return 0;
    base_tick=auto_switch?31:1; actual=3*ONE-(n*ONE/60-base_tick*ONE/60);
    return at(c,"feedback.selections.count",auto_switch)&&at(c,"feedback.message_time",actual);
}

/* The source has already passed authentication, canonical grammar,
   identity and phase checks. The edit-policy caller supplies only
   same-type authorized scalar overrides; recheck every absolute
   predicate using the prospective view rather than only changed rows. */
DmsResearchDeltaStatus dms_research_candidate_validate_overlay(
    const DmsResearchCandidate *source,const DmsResearchOverride *overrides,unsigned count)
{
    View view;
    DmsResearchDeltaStatus s=overlay_shape(source,overrides,count);
    if (s) return s;
    view.source=source; view.overrides=overrides; view.count=count;
    if (!domains(&view)) return DMS_DELTA_DOMAIN;
    if (!geometry(&view)) return DMS_DELTA_GEOMETRY;
    if (!relations(&view)) return DMS_DELTA_RELATION;
    if (!pickup(&view)) return DMS_DELTA_PICKUP;
    return DMS_DELTA_CANDIDATE_ONLY;
}

DmsResearchDeltaStatus dms_research_build_candidate(FILE *archive,FILE *basis,DmsResearchCandidate **out)
{
    DmsResearchCandidate *c;
    DmsResearchDeltaStatus s;
    if (!out) return DMS_DELTA_IO;
    c=(DmsResearchCandidate *)malloc(sizeof *c);
    if (!c) return DMS_DELTA_MEMORY;
    memset(c,0,sizeof *c); c->allocated=sizeof *c; c->references=1;
    s=dms_research_collect_delta(archive,basis,&c->info,collect,c);
    if (!s) {
        if (c->overflow||!merge(c)) s=DMS_DELTA_EXTENT;
        else {
            s=dms_research_candidate_validate_overlay(c,NULL,0);
            if (s==DMS_DELTA_CANDIDATE_ONLY) s=DMS_DELTA_FIELDS_ONLY;
        }
    }
    if (s) { dms_research_free_candidate(c); return s; }
    *out=c; return DMS_DELTA_CANDIDATE_ONLY;
}
