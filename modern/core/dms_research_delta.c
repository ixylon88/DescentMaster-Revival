#include "dms_research_delta.h"
#include "dms_research_stream.h"
#include "dms_research_delta_internal.h"

#include <string.h>

#define KEY_LIMIT 128
#define SYMBOL_LIMIT 48
#define ROW_LIMIT 4096U

typedef struct Cursor {
    DmsResearchStream *stream;
    int c;
} Cursor;

static void next(Cursor *p) { p->c=dms_research_stream_get(p->stream); }
static void start(Cursor *p,DmsResearchStream *s) { p->stream=s; next(p); }
static int take(Cursor *p,int c)
{
    if (p->c!=c) return 0;
    next(p);
    return 1;
}
static int literal(Cursor *p,const char *s)
{
    while (*s) if (!take(p,(unsigned char)*s++)) return 0;
    return 1;
}
static int digit(int c) { return c>='0' && c<='9'; }
static int alpha(int c)
{
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z');
}
static int namechar(int c) { return alpha(c)||digit(c)||c=='_'; }
static int valid_name(const char *s)
{
    if (!namechar((unsigned char)*s)) return 0;
    while (*s) {
        if (*s=='.') {
            if (!namechar((unsigned char)s[1])) return 0;
        } else if (!namechar((unsigned char)*s)) return 0;
        ++s;
    }
    return 1;
}

/* Restricted strings have no escapes: all registered names/types/
   symbols use these literal ASCII characters. No general JSON DOM. */
static int quoted(Cursor *p,char *out,unsigned cap)
{
    unsigned n=0;
    if (!take(p,'"')) return 0;
    while (namechar(p->c)||p->c=='.'||p->c==':'||p->c=='-') {
        if (n+1>=cap) return 0;
        out[n++]=(char)p->c;
        next(p);
    }
    out[n]='\0';
    return n && take(p,'"');
}

static int integer(Cursor *p,char out[SYMBOL_LIMIT+1])
{
    unsigned n=0;
    if (p->c=='-') {
        out[n++]='-'; next(p);
        if (p->c=='0') return 0; /* canonical JSON never emits -0 */
    }
    if (!digit(p->c)) return 0;
    if (p->c=='0') {
        out[n++]='0'; next(p);
        if (digit(p->c)) return 0;
    } else {
        do {
            if (n==21) return 0;
            out[n++]=(char)p->c; next(p);
        } while (digit(p->c));
    }
    out[n]='\0';
    return 1;
}

/* Canonical decimal text permits width checks without native 64-bit
   integers, floating conversion, overflow or signed narrowing. */
static int magnitude(const char *a,const char *b)
{
    size_t x=strlen(a),y=strlen(b);
    if (x!=y) return x<y?-1:1;
    return strcmp(a,b);
}
static int number_compare(const char *a,const char *b)
{
    int na=*a=='-',nb=*b=='-';
    if (na!=nb) return na?-1:1;
    if (na) return -magnitude(a+1,b+1);
    return magnitude(a,b);
}
static int range(const char *v,const char *lo,const char *hi)
{
    return number_compare(v,lo)>=0&&number_compare(v,hi)<=0;
}

typedef struct Value {
    char type[12],raw[SYMBOL_LIMIT+1];
} Value;

static int numeric_width(const Value *v)
{
    static const char * const limits[][3]={
        {"u8","0","255"},{"u16","0","65535"},{"u32","0","4294967295"},
        {"u64","0","18446744073709551615"},{"i8","-128","127"},
        {"i16","-32768","32767"},{"i32","-2147483648","2147483647"},
        {"i64","-9223372036854775808","9223372036854775807"}
    };
    unsigned i;
    for (i=0;i<sizeof limits/sizeof limits[0];++i)
        if (!strcmp(v->type,limits[i][0]))
            return range(v->raw,limits[i][1],limits[i][2]);
    return 0;
}

static int symbol(const char *s)
{
    while (*s) {
        if (!alpha((unsigned char)*s)&&!digit((unsigned char)*s)&&*s!=':') return 0;
        ++s;
    }
    return 1;
}

static DmsResearchDeltaStatus typed(Cursor *p,Value *v)
{
    int kind;
    if (!take(p,'[')||!quoted(p,v->type,sizeof v->type)||!take(p,','))
        return DMS_DELTA_SYNTAX;
    if (p->c=='"') {
        kind=1;
        if (!quoted(p,v->raw,sizeof v->raw)) return DMS_DELTA_SYNTAX;
    } else if (p->c=='t'||p->c=='f') {
        kind=2;
        if (p->c=='t') {
            if (!literal(p,"true")) return DMS_DELTA_SYNTAX;
            strcpy(v->raw,"true");
        } else {
            if (!literal(p,"false")) return DMS_DELTA_SYNTAX;
            strcpy(v->raw,"false");
        }
    } else {
        kind=3;
        if (!integer(p,v->raw)) return DMS_DELTA_SYNTAX;
    }
    if (!take(p,']')) return DMS_DELTA_SYNTAX;
    if (!strcmp(v->type,"bool"))
        return kind==2?DMS_DELTA_FIELDS_ONLY:DMS_DELTA_TYPE;
    if (!strcmp(v->type,"enum")||!strcmp(v->type,"robot-ref")||!strcmp(v->type,"owner"))
        return kind==1&&symbol(v->raw)?DMS_DELTA_FIELDS_ONLY:DMS_DELTA_TYPE;
    return kind==3&&numeric_width(v)?DMS_DELTA_FIELDS_ONLY:DMS_DELTA_TYPE;
}

static int one_of(const char *value,const char *words)
{
    size_t n=strlen(value);
    const char *end;
    while (*words) {
        end=strchr(words,' ');
        if (!end) end=words+strlen(words);
        if ((size_t)(end-words)==n&&!memcmp(value,words,n)) return 1;
        words=*end?end+1:end;
    }
    return 0;
}
static int prefix(const char *s,const char *p)
{
    return !strncmp(s,p,strlen(p));
}
static int suffix(const char *s,const char *p)
{
    size_t a=strlen(s),b=strlen(p);
    return a>=b&&!strcmp(s+a-b,p);
}

/* Exact owner and member descriptors from the pin's independently
   reviewed A/P field contract; maxima constrain indices before any
   arithmetic or lookup. Record leaves are relative to one index. */
typedef struct Leaf {
    const char *name,*type,*words,*lo,*hi;
} Leaf;
#define L(n,t) {n,t,NULL,NULL,NULL}
#define E(n,t,w) {n,t,w,NULL,NULL}
#define N(n,t,a,b) {n,t,NULL,a,b}
static const Leaf bolt[]={
    N("age","i32","0","655360"),L("bouncing","bool"),L("damage_multiplier","i32"),
    E("goal","robot-ref","none placed:1"),E("last_hit","robot-ref","none placed:1"),
    N("level","u32","0","0"),
    N("life","i32","0","655360"),
    L("orientation.0.0","i32"),L("orientation.0.1","i32"),L("orientation.0.2","i32"),
    L("orientation.1.0","i32"),L("orientation.1.1","i32"),L("orientation.1.2","i32"),
    L("orientation.2.0","i32"),L("orientation.2.1","i32"),L("orientation.2.2","i32"),
    E("owner_robot","owner","pilot"),N("pilot_distance","i32","-1","-1"),
    N("pilot_shot","u64","1","18446744073709551615"),
    L("position.0","i32"),L("position.1","i32"),L("position.2","i32"),
    N("radius","i32","0","1310720"),N("segment","i32","0","2"),
    L("shields","i32"),L("silent","bool"),N("slot","u32","0","255"),
    N("stuck_segment","i32","-1","2"),N("stuck_side","i32","-1","5"),
    E("tracking","robot-ref","none placed:1"),
    L("velocity.0","i32"),L("velocity.1","i32"),L("velocity.2","i32"),
    E("weapon","enum","Laser Concussion Homing Flare")
};
static const Leaf messages[]={
    L("id","u32"),E("kind","enum","Powerup Hostage PrimarySelection SecondarySelection NoAmmo NoPrimary CockpitHint"),
    L("used","bool"),L("value","i32")
};
static const Leaf selections[]={N("id","i32","153","156"),L("restart","bool")};
static const Leaf feedback_sounds[]={N("","i32","0","2147483647")};
static const Leaf removed[]={N("id","u32","4","4"),E("kind","enum","Powerup"),N("slot","u32","0","0")};
static const Leaf alerts[]={N("room","u32","0","2"),E("strength","enum","Shot Wall Contact Hit")};
static const Leaf free_slots[]={N("","u32","0","255")};
static const Leaf drawn[]={E("","robot-ref","placed:1")};
static const Leaf sounds[]={
    E("cue","enum","Weapon RobotHit RobotDeath PilotHit Contact Claw Wall DoorOpen DoorClose Monitor Lava ShipExplosion ShipFireball"),
    N("id","i32","0","2147483647"),N("left","i32","0","65536"),
    L("position.0","i32"),L("position.1","i32"),L("position.2","i32"),
    N("right","i32","0","65536"),N("segment","i32","-1","2")
};
static const Leaf mixed[]={N("","i32","-30","30")};
#define LEN(x) ((unsigned)(sizeof(x)/sizeof((x)[0])))
typedef struct Owner {
    const char *name;
    const Leaf *leaves;
    unsigned fields,max_count;
    int palette,free_pool,bolt_pool;
} Owner;
static const Owner owners[]={
    {"feedback.messages",messages,LEN(messages),3,0,0,0},
    {"feedback.selections",selections,LEN(selections),350,0,0,0},
    {"feedback.sounds",feedback_sounds,LEN(feedback_sounds),350,0,0,0},
    {"items.removed",removed,LEN(removed),1,0,0,0},
    {"launcher.alerts",alerts,LEN(alerts),3,0,0,0},
    {"launcher.bolts",bolt,LEN(bolt),128,0,0,1},
    {"launcher.free_slots",free_slots,LEN(free_slots),256,0,1,0},
    {"launcher.rendered.candidates",drawn,LEN(drawn),1,0,0,0},
    {"launcher.rendered.drawn",drawn,LEN(drawn),1,0,0,0},
    {"launcher.sounds",sounds,LEN(sounds),128,0,0,0},
    {"palette.mixed",mixed,LEN(mixed),3,1,0,0}
};

static DmsResearchDeltaStatus leaf_check(const Leaf *l,const Value *v)
{
    if (strcmp(l->type,v->type)) return DMS_DELTA_TYPE;
    if (l->words&&!one_of(v->raw,l->words)) return DMS_DELTA_VALUE;
    if (l->lo&&!range(v->raw,l->lo,l->hi)) return DMS_DELTA_VALUE;
    return DMS_DELTA_FIELDS_ONLY;
}
static const Owner *owner_named(const char *name)
{
    unsigned i;
    for (i=0;i<LEN(owners);++i)
        if (!strcmp(name,owners[i].name)) return owners+i;
    return NULL;
}
int dms_research_owner_index(const char *name)
{
    unsigned i;
    size_t n;
    for (i=0;i<LEN(owners);++i) {
        n=strlen(owners[i].name);
        if (!strncmp(name,owners[i].name,n)&&name[n]=='.') return (int)i;
    }
    return -1;
}
const char *dms_research_owner_name(unsigned index)
{ return index<LEN(owners)?owners[index].name:NULL; }

static unsigned collection_mask(const char *name)
{
    int i=dms_research_owner_index(name);
    return i<0?0U:1U<<(unsigned)i;
}

static int required(const char *k)
{
    return prefix(k,"flight.entry.")||suffix(k,"_random")||
        one_of(k,"flight.ticks flight.remainder launcher.frame launcher.side_port launcher.shot_sequence launcher.pending_warning launcher.cloak.random launcher.factories.random launcher.debris.random");
}

typedef struct Basis {
    Cursor cursor;
    char profile,key[KEY_LIMIT+1];
    Value value;
    int end;
    unsigned authority_count, replace_mask;
    DmsResearchCollect collect;
    void *context;
    int sink_failed;
} Basis;

/* Collect only prospective authority; no externally visible result until
   the authenticated reader, phase and subsequent candidate checks pass. */
static int emit_basis(Basis *b)
{
    if (!b->collect||b->collect(b->context,0,b->key,b->value.type,b->value.raw)) return 1;
    b->sink_failed=1;
    return 0;
}

/* Basis cursor consumes the exact registered bytes, hashed by the
   envelope. For scalar keys, a merge join over two sorted streams
   avoids storing the full authority or an untrusted key dictionary. */
static int tsv_token(Cursor *p,char *out,unsigned cap,int separator)
{
    unsigned n=0;
    while (p->c!=separator) {
        if (p->c<32||p->c>126||n+1>=cap) return 0;
        out[n++]=(char)p->c; next(p);
    }
    out[n]='\0'; next(p);
    return n!=0;
}
static int excluded(const char *k)
{
    return prefix(k,"recipe.")||prefix(k,"gate.")||prefix(k,"derived.")||
        prefix(k,"observation.")||!strcmp(k,"launcher.primary")||
        !strcmp(k,"launcher.secondary");
}
DmsResearchKeyRole dms_research_key_role(const char *k)
{
    if (excluded(k)) return DMS_KEY_EXCLUDED;
    if (prefix(k,"flight.entry.")) return DMS_KEY_ENTRY;
    if (required(k)) return DMS_KEY_ANCHOR;
    if (collection_mask(k)) return DMS_KEY_COLLECTION;
    return DMS_KEY_SCALAR;
}
/* Read one authoritative base row, including collection leaves. */
static int basis_read(Basis *b)
{
    Cursor *p=&b->cursor;
    while (!b->end) {
        if (p->c=='E') {
            if (!literal(p,"END\n")||p->c!=EOF) return 0;
            b->end=1;
            return 1;
        }
        if (!literal(p,"F\t")||
            !tsv_token(p,b->key,sizeof b->key,'\t')||!valid_name(b->key)||
            !tsv_token(p,b->value.type,sizeof b->value.type,'\t')||
            !tsv_token(p,b->value.raw,sizeof b->value.raw,'\n'))
            return 0;
        if (!excluded(b->key)) {
            if (++b->authority_count>ROW_LIMIT) return 0;
            return 1;
        }
    }
    return 1;
}
static int basis_next(Basis *b)
{
    unsigned mask;
    for (;;) {
        if (!basis_read(b)) return 0;
        if (b->end) return 1;
        mask=collection_mask(b->key);
        if (!mask) return 1;
        if (!(b->replace_mask&mask)&&!emit_basis(b)) return 0;
    }
}
static int basis_start(Basis *b,DmsResearchStream *s)
{
    memset(b,0,sizeof *b);
    start(&b->cursor,s);
    if (!literal(&b->cursor,"D1-RESEARCH-BASIS\t1\t")||
        (b->cursor.c!='A'&&b->cursor.c!='P')) return 0;
    b->profile=(char)b->cursor.c; next(&b->cursor);
    return take(&b->cursor,'\n');
}

static int walk_next(void *context,const char **key,const char **type,const char **value)
{
    Basis *b=(Basis *)context;
    if (!basis_read(b)) return -1;
    if (b->end) return 0;
    *key=b->key; *type=b->value.type; *value=b->value.raw;
    return 1;
}

int dms_research_walk_basis(DmsResearchStream *stream,DmsResearchBasisWalk walk,void *context)
{
    Basis b;
    if (!stream||!walk||!basis_start(&b,stream)) return 0;
    return walk(context,walk_next,&b)&&b.end;
}

/* Small absolute counts only, never arbitrary u64 conversions. */
static unsigned long small(const char *s)
{
    unsigned long n=0;
    while (*s) n=n*10UL+(unsigned long)(*s++-'0');
    return n;
}
static int index_of(const char *key,unsigned *index,const char **leaf)
{
    unsigned n=0;
    if (!digit((unsigned char)*key)) return 0;
    if (*key=='0'&&digit((unsigned char)key[1])) return 0;
    while (digit((unsigned char)*key)) {
        if (n>350) return 0;
        n=n*10U+(unsigned)(*key++-'0');
    }
    if (*key&&*key!='.') return 0;
    *index=n;
    *leaf=*key?key+1:key;
    if (*key&&!*(*leaf)) return 0;
    return 1;
}

typedef struct Parsed {
    DmsResearchDeltaStatus status;
    unsigned scalar_count,collection_count,collection_leaf_count,removed_basis_leaves;
    unsigned replace_mask;
    DmsResearchCollect collect;
    void *context;
    unsigned long tick,remainder,frame;
    int secondary,appearance;
    char profile;
} Parsed;

static DmsResearchDeltaStatus collection(Cursor *p,const Owner *o,Parsed *r,char profile)
{
    char key[KEY_LIMIT+1],previous[KEY_LIMIT+1]="",full[KEY_LIMIT+1];
    Value v;
    unsigned limit=o->max_count,declared=0,groups=0,highest=0,idx,
        last=0,fields=0,i,slot;
    int extent=0,changed=0;
    const char *leaf;
    unsigned char seen[32];
    DmsResearchDeltaStatus e;
    memset(seen,0,sizeof seen);
    if (!strcmp(o->name,"items.removed")&&profile=='A') limit=0;
    if (!take(p,'{')) return DMS_DELTA_SYNTAX;
    if (p->c=='}') return DMS_DELTA_EXTENT;
    for (;;) {
        if (++r->collection_leaf_count>ROW_LIMIT) return DMS_DELTA_EXTENT;
        if (!quoted(p,key,sizeof key)||!valid_name(key)||
            strcmp(previous,key)>=0||!take(p,':')) return DMS_DELTA_SYNTAX;
        strcpy(previous,key);
        e=typed(p,&v); if (e) return e;
        if (!strcmp(key,o->palette?"present":"count")) {
            if (extent) return DMS_DELTA_EXTENT;
            if (o->palette) {
                if (strcmp(v.type,"bool")) return DMS_DELTA_TYPE;
                declared=!strcmp(v.raw,"true")?3U:0U;
            } else {
                if (strcmp(v.type,"u32")) return DMS_DELTA_TYPE;
                if (number_compare(v.raw,"350")>0) return DMS_DELTA_EXTENT;
                declared=(unsigned)small(v.raw);
            }
            if (declared>limit) return DMS_DELTA_EXTENT;
            extent=1;
        } else {
            if (!index_of(key,&idx,&leaf)||idx>=limit) return DMS_DELTA_EXTENT;
            if (groups==0||idx!=last) {
                if (groups&&fields!=o->fields) return DMS_DELTA_EXTENT;
                ++groups; fields=0; last=idx;
                if (idx>highest) highest=idx;
            }
            for (i=0;i<o->fields;++i)
                if (!strcmp(leaf,o->leaves[i].name)) break;
            if (i==o->fields) return DMS_DELTA_FIELD;
            e=leaf_check(o->leaves+i,&v); if (e) return e;
            ++fields;
            if (o->free_pool||(o->bolt_pool&&!strcmp(leaf,"slot"))) {
                slot=(unsigned)small(v.raw);
                if (seen[slot/8]&(1U<<(slot%8))) return DMS_DELTA_VALUE;
                seen[slot/8]|=(unsigned char)(1U<<(slot%8));
                if (o->free_pool&&idx!=slot) changed=1;
            }
        }
        if (r->collect) {
            if (strlen(o->name)+1+strlen(key)>KEY_LIMIT) return DMS_DELTA_FIELD;
            strcpy(full,o->name); strcat(full,"."); strcat(full,key);
            if (!r->collect(r->context,1,full,v.type,v.raw)) return DMS_DELTA_MEMORY;
        }
        if (take(p,'}')) break;
        if (!take(p,',')) return DMS_DELTA_SYNTAX;
    }
    /* Global lexicographic sorting makes every numeric record contiguous.
       Full member sets + distinct indices + highest < count prove 0..n-1,
       regardless of their lexicographic ordering (0,1,10,...,2). */
    if (!extent||(groups&&fields!=o->fields)||groups!=declared||
        (groups&&highest>=declared)) return DMS_DELTA_EXTENT;
    /* Registered B: all owners empty/absent except free slots 0..255. */
    if (o->free_pool?(declared==256&&!changed):declared==0)
        return DMS_DELTA_REDUNDANT;
    return DMS_DELTA_FIELDS_ONLY;
}

static DmsResearchDeltaStatus replacements(Cursor *p,Parsed *r,char profile)
{
    char key[KEY_LIMIT+1],previous[KEY_LIMIT+1]="";
    const Owner *o;
    DmsResearchDeltaStatus e;
    if (!take(p,'{')) return DMS_DELTA_SYNTAX;
    if (take(p,'}')) return DMS_DELTA_FIELDS_ONLY;
    for (;;) {
        if (!quoted(p,key,sizeof key)||!valid_name(key)||strcmp(previous,key)>=0||
            !take(p,':')) return DMS_DELTA_SYNTAX;
        strcpy(previous,key);
        o=owner_named(key);
        if (!o) return DMS_DELTA_FIELD;
        r->replace_mask|=1U<<(unsigned)(o-owners);
        ++r->collection_count;
        r->removed_basis_leaves+=o->free_pool?257U:1U;
        e=collection(p,o,r,profile); if (e) return e;
        if (take(p,'}')) return DMS_DELTA_FIELDS_ONLY;
        if (!take(p,',')) return DMS_DELTA_SYNTAX;
    }
}

/* Selected local A/P limits in addition to universal type/width checks.
   Complete geometry, object/reference relations, all active domains and
   overlays of omitted values still need the prospective candidate. */
static DmsResearchDeltaStatus scalar_value(const char *key,const Value *v,
                                            Parsed *r)
{
    static const Leaf checks[]={
        N("flight.ticks","u64","1","40"),
        N("flight.remainder","u64","0","999999999"),
        N("launcher.frame","u32","1","40"),
        N("flight.difficulty","u32","2","2"),N("flight.segments","u32","3","3"),
        N("flight.debris_limit","u32","15","15"),N("flight.drops","u32","0","0"),
        E("flight.auto_level","bool","false"),
        E("flight.animated_pickups","bool","false"),
        E("flight.doors.present","bool","false"),E("flight.effects.present","bool","false"),
        E("flight.triggers.present","bool","false"),
        N("flight.pilot.energy","i32","0","6553600"),N("flight.pilot.shields","i32","0","6553600"),
        N("flight.pitch","i32","-546","546"),N("flight.heading","i32","-1093","1093"),
        N("flight.cruise","i32","0","100"),N("launcher.agitation","u32","0","100"),
        N("launcher.pending_alerts","u32","0","64"),N("launcher.next_muzzle_light","u32","0","7"),
        N("launcher.warning.elapsed","i32","0","65536"),
        E("launcher.targets.1.behavior","enum","None"),
        E("launcher.targets.1.awareness.intent","enum","Idle Watch Approach Circle Retreat Search Flee FollowPath Evade"),
        E("launcher.targets.1.awareness.pursuit","enum","Direct Follow Still OpenDoor"),
        E("launcher.targets.1.awareness.stimulus","enum","None Shot Wall Contact Hit"),
        E("launcher.targets.1.joints.current","enum","Rest Search Lock Flinch Fire Recoil"),
        E("launcher.targets.1.joints.goal","enum","Rest Search Lock Flinch Fire Recoil")
    };
    unsigned i;
    DmsResearchDeltaStatus e;
    for (i=0;i<LEN(checks);++i)
        if (!strcmp(key,checks[i].name)) {
            e=leaf_check(checks+i,v); if (e) return e;
            break;
        }
    if (!strcmp(key,"flight.ticks")) r->tick=small(v->raw);
    if (!strcmp(key,"flight.remainder")) r->remainder=small(v->raw);
    if (!strcmp(key,"launcher.frame")) r->frame=small(v->raw);
    if (!strcmp(key,"flight.secondary")) r->secondary=!strcmp(v->raw,"true");
    if (!strcmp(key,"launcher.appearance_sound_pending")) r->appearance=!strcmp(v->raw,"true");
    if (!strcmp(key,"flight.pilot.flags")&&strcmp(v->raw,r->profile=='P'?"2":"0"))
        return DMS_DELTA_VALUE;
    return DMS_DELTA_FIELDS_ONLY;
}

static DmsResearchDeltaStatus sets(Cursor *p,Basis *b,Parsed *r)
{
    char key[KEY_LIMIT+1],previous[KEY_LIMIT+1]="";
    Value v;
    DmsResearchDeltaStatus e;
    if (!take(p,'{')) return DMS_DELTA_SYNTAX;
    if (!take(p,'}')) {
        for (;;) {
            if (++r->scalar_count>ROW_LIMIT) return DMS_DELTA_EXTENT;
            if (!quoted(p,key,sizeof key)||!valid_name(key)||strcmp(previous,key)>=0||
                !take(p,':')) return DMS_DELTA_SYNTAX;
            strcpy(previous,key);
            e=typed(p,&v); if (e) return e;
            while (!b->end&&strcmp(b->key,key)<0) {
                if (required(b->key)) return DMS_DELTA_ANCHOR;
                if (!emit_basis(b)||!basis_next(b))
                    return b->sink_failed?DMS_DELTA_MEMORY:DMS_DELTA_BASIS;
            }
            if (b->end||strcmp(b->key,key)) return DMS_DELTA_FIELD;
            if (strcmp(v.type,b->value.type)) return DMS_DELTA_TYPE;
            if (prefix(key,"flight.entry.")&&strcmp(v.raw,b->value.raw))
                return DMS_DELTA_VALUE;
            if (!required(key)&&!strcmp(v.raw,b->value.raw)) return DMS_DELTA_REDUNDANT;
            e=scalar_value(key,&v,r); if (e) return e;
            b->value=v;
            if (!emit_basis(b)||!basis_next(b))
                return b->sink_failed?DMS_DELTA_MEMORY:DMS_DELTA_BASIS;
            if (take(p,'}')) break;
            if (!take(p,',')) return DMS_DELTA_SYNTAX;
        }
    }
    while (!b->end) {
        if (required(b->key)) return DMS_DELTA_ANCHOR;
        if (!emit_basis(b)||!basis_next(b))
            return b->sink_failed?DMS_DELTA_MEMORY:DMS_DELTA_BASIS;
    }
    return DMS_DELTA_FIELDS_ONLY;
}

static void visit(void *ctx,DmsResearchStream *delta,DmsResearchStream *basis)
{
    Parsed *r=(Parsed *)ctx;
    Basis b;
    Cursor p;
    if (!basis_start(&b,basis)) { r->status=DMS_DELTA_BASIS; return; }
    r->profile=b.profile;
    start(&p,delta);
    if (!literal(&p,"{\"replace\":")) { r->status=DMS_DELTA_SYNTAX; return; }
    r->status=replacements(&p,r,b.profile); if (r->status) return;
    if (!literal(&p,",\"set\":")) { r->status=DMS_DELTA_SYNTAX; return; }
    b.collect=r->collect; b.context=r->context; b.replace_mask=r->replace_mask;
    if (!basis_next(&b)) { r->status=b.sink_failed?DMS_DELTA_MEMORY:DMS_DELTA_BASIS; return; }
    r->status=sets(&p,&b,r); if (r->status) return;
    if (r->removed_basis_leaves>b.authority_count||
        b.authority_count-r->removed_basis_leaves+r->collection_leaf_count>ROW_LIMIT) {
        r->status=DMS_DELTA_EXTENT; return;
    }
    if (!take(&p,'}')||p.c!=EOF) r->status=DMS_DELTA_SYNTAX;
}

/* Narrow phase relations known independently from the A/P itinerary.
   (n*10^9) mod 60 == (40*n) mod 60; no wide multiplication. */
static int phase(const Parsed *r,const DmsResearchEnvelope *e)
{
    unsigned long n,rem;
    int buffered=!strcmp(e->anchor,"buffered"),first=!strcmp(e->anchor,"first");
    if (buffered||first||!strcmp(e->anchor,"cue-consumed")) {
        n=1; rem=buffered?999999980UL:200000000UL;
    } else {
        n=small(e->anchor+4);
        rem=(60UL-(40UL*n)%60UL)%60UL;
    }
    return r->profile==e->profile&&r->tick==n&&r->frame==n&&r->remainder==rem&&
        r->secondary==buffered&&r->appearance==first;
}

DmsResearchDeltaStatus dms_research_collect_delta(
    FILE *archive,FILE *basis,DmsResearchDeltaInfo *out,
    DmsResearchCollect collect,void *context)
{
    Parsed r;
    DmsResearchDeltaInfo result;
    DmsResearchEnvelopeStatus e;
    if (!out) return DMS_DELTA_IO;
    memset(&r,0,sizeof r);
    r.collect=collect; r.context=context;
    memset(&result,0,sizeof result);
    /* Envelope has precedence, and no provisional visitor output is public. */
    e=dms_research_visit_envelope(archive,basis,&result.envelope,visit,&r);
    switch (e) {
    case DMS_RESEARCH_ENVELOPE_ONLY: break;
    case DMS_RESEARCH_IO: return DMS_DELTA_IO;
    case DMS_RESEARCH_ZIP: return DMS_DELTA_ZIP;
    case DMS_RESEARCH_MANIFEST: return DMS_DELTA_MANIFEST;
    case DMS_RESEARCH_BASIS: return DMS_DELTA_BASIS;
    case DMS_RESEARCH_DELTA_DIGEST: return DMS_DELTA_DIGEST;
    default: return DMS_DELTA_IO;
    }
    if (r.status) return r.status;
    if (!phase(&r,&result.envelope)) return DMS_DELTA_PHASE;
    result.scalar_count=r.scalar_count;
    result.collection_count=r.collection_count;
    result.collection_leaf_count=r.collection_leaf_count;
    *out=result;
    return DMS_DELTA_FIELDS_ONLY;
}

DmsResearchDeltaStatus dms_research_check_delta(
    FILE *archive,FILE *basis,DmsResearchDeltaInfo *out)
{
    return dms_research_collect_delta(archive,basis,out,NULL,NULL);
}

const char *dms_research_delta_status(DmsResearchDeltaStatus s)
{
    switch (s) {
    case DMS_DELTA_FIELDS_ONLY: return "FIELDS_ONLY";
    case DMS_DELTA_IO: return "IO";
    case DMS_DELTA_ZIP: return "ZIP";
    case DMS_DELTA_MANIFEST: return "MANIFEST";
    case DMS_DELTA_BASIS: return "BASIS";
    case DMS_DELTA_DIGEST: return "DELTA_DIGEST";
    case DMS_DELTA_SYNTAX: return "SYNTAX";
    case DMS_DELTA_TYPE: return "TYPE";
    case DMS_DELTA_FIELD: return "FIELD";
    case DMS_DELTA_EXTENT: return "EXTENT";
    case DMS_DELTA_ANCHOR: return "ANCHOR";
    case DMS_DELTA_VALUE: return "VALUE";
    case DMS_DELTA_REDUNDANT: return "REDUNDANT";
    case DMS_DELTA_PHASE: return "PHASE";
    case DMS_DELTA_MEMORY: return "MEMORY";
    case DMS_DELTA_DOMAIN: return "DOMAIN";
    case DMS_DELTA_GEOMETRY: return "GEOMETRY";
    case DMS_DELTA_RELATION: return "RELATION";
    case DMS_DELTA_PICKUP: return "PICKUP";
    case DMS_DELTA_CANDIDATE_ONLY: return "CANDIDATE_ONLY";
    }
    return "UNKNOWN";
}
