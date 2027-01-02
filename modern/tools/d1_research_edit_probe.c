#include "../core/dms_research_edit.h"
#include "../core/dms_research_candidate_internal.h"
#include <stdlib.h>
#include <string.h>

/* Test-only allocator interception for BOTH candidate and plan modules. */
#ifdef DMS_TEST_ALLOCATOR
static unsigned long live;
static int fail_next;
void *dms_test_malloc(size_t size)
{
    void *p;
    if (fail_next) { fail_next=0; return NULL; }
    p=malloc(size);
    if (p) ++live;
    return p;
}
void dms_test_free(void *p)
{
    if (p) --live;
    free(p);
}
#endif

static int row(void *unused,const char *key,const char *type,const char *value)
{
    (void)unused;
    return printf("F\t%s\t%s\t%s\n",key,type,value)>=0;
}
static int stop_row(void *unused,const char *key,const char *type,const char *value)
{
    (void)unused; (void)key; (void)type; (void)value;
    return 0;
}
static int stop_field(void *unused,const DmsResearchFieldInfo *field)
{
    (void)unused; (void)field;
    return 0;
}
static int inspect(void *context,const DmsResearchFieldInfo *f)
{
    DmsResearchCandidate *source=(DmsResearchCandidate *)context;
    DmsResearchFieldInfo lookup;
    /* Iterator and lookup must refer to the same actual source row and
       policy metadata, not copies based on a caller-supplied key. */
    if (dms_research_inspect_field(source,f->key,&lookup)!=DMS_EDIT_INSPECTED||
        lookup.key!=f->key||lookup.type!=f->type||lookup.value!=f->value||
        lookup.role!=f->role||lookup.min_value!=f->min_value||
        lookup.max_value!=f->max_value||lookup.unit!=f->unit) return 0;
    return printf("I\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n",dms_research_field_role(f->role),
        f->key,f->type,f->value,f->min_value?f->min_value:"-",
        f->max_value?f->max_value:"-",f->unit?f->unit:"-")>=0;
}
static int source_rows(DmsResearchCandidate *c)
{
    return puts("SOURCE")!=EOF&&dms_research_candidate_rows(c,row,NULL)&&puts("END")!=EOF;
}
static int plan_rows(const DmsResearchEditPlan *p,const char *label)
{
    if (dms_research_edit_plan_rows(p,stop_row,NULL)) return 0;
    return puts(label)!=EOF&&dms_research_edit_plan_rows(p,row,NULL)&&puts("END")!=EOF;
}
static int changes(const DmsResearchEditPlan *p,const char *label)
{
    unsigned i,n=dms_research_edit_plan_count(p);
    const DmsResearchEditChange *e;
    if (!n||dms_research_edit_plan_change(p,n)) return 0;
    for (i=0;i<n;++i) {
        e=dms_research_edit_plan_change(p,i);
        if (!e||printf("%s\t%s\t%s\t%s\t%s\n",label,e->key,e->type,e->old_value,e->new_value)<0)
            return 0;
    }
    return 1;
}
#ifdef DMS_TEST_ALLOCATOR
typedef struct PlanCheck {
    const char *target;
    unsigned rows,matched;
} PlanCheck;
static int check_energy(void *context,const char *key,const char *type,const char *value)
{
    PlanCheck *check=(PlanCheck *)context;
    ++check->rows;
    if (!strcmp(key,"flight.pilot.energy")) {
        if (strcmp(type,"i32")||strcmp(value,check->target)) return 0;
        ++check->matched;
    }
    return 1;
}
#endif
static int api_controls(DmsResearchCandidate *c)
{
    DmsResearchFieldInfo f,before;
    DmsResearchEditRequest r;
    DmsResearchEditPlan *p=NULL;
    DmsResearchOverride o,duplicate[2];
#ifdef DMS_TEST_ALLOCATOR
    DmsResearchEditPlan *second=NULL;
    unsigned long before_failure;
    PlanCheck check;
#endif
    memset(&f,0x4a,sizeof f); memcpy(&before,&f,sizeof f);
    if (dms_research_inspect_field(c,NULL,&f)!=DMS_EDIT_ARGUMENT||
        dms_research_inspect_field(NULL,"flight.pilot.energy",&f)!=DMS_EDIT_ARGUMENT||
        dms_research_inspect_field(c,"flight.pilot.energy",NULL)!=DMS_EDIT_ARGUMENT||
        memcmp(&f,&before,sizeof f)) return 0;
    r.key="flight.pilot.energy"; r.type="i32"; r.expected_old="0"; r.new_value="1";
    if (dms_research_make_edit_plan(NULL,&r,1,&p)!=DMS_EDIT_ARGUMENT||
        dms_research_make_edit_plan(c,NULL,1,&p)!=DMS_EDIT_ARGUMENT||
        dms_research_make_edit_plan(c,&r,1,NULL)!=DMS_EDIT_ARGUMENT||p) return 0;
    r.new_value=NULL;
    if (dms_research_make_edit_plan(c,&r,1,&p)!=DMS_EDIT_ARGUMENT||p) return 0;
    if (dms_research_edit_plan_count(NULL)||dms_research_edit_plan_allocated(NULL)||
        dms_research_edit_plan_source_info(NULL)||dms_research_edit_plan_change(NULL,0)||
        dms_research_edit_plan_rows(NULL,row,NULL)||dms_research_inspect_rows(NULL,inspect,c)) return 0;
    dms_research_free_edit_plan(NULL);
    /* Deliberately INVALID internal prospective views. They must fail
       full validation even though source passes. No public-plan bypass
       or publication; prove shared validator reads the overlay values. */
    o.key="unknown.prospective.field"; o.value="1";
    if (dms_research_candidate_validate_overlay(c,&o,1)!=DMS_DELTA_FIELD||
        dms_research_candidate_validate_overlay(c,&o,3)!=DMS_DELTA_EXTENT||
        dms_research_candidate_overlay_rows(c,&o,1,stop_row,NULL)) return 0;
    o.key="flight.pilot.energy"; o.value="6553601";
    duplicate[0]=duplicate[1]=o;
    if (dms_research_candidate_validate_overlay(c,duplicate,2)!=DMS_DELTA_FIELD) return 0;
    if (dms_research_candidate_validate_overlay(c,&o,1)!=DMS_DELTA_DOMAIN) return 0;
    o.key="flight.ship.position.0"; o.value="1310721";
    if (dms_research_candidate_validate_overlay(c,&o,1)!=DMS_DELTA_GEOMETRY) return 0;
    o.key="launcher.shot_sequence"; o.value="0";
    if (dms_research_candidate_validate_overlay(c,&o,1)!=DMS_DELTA_RELATION) return 0;
    if (dms_research_candidate_info(c)->envelope.profile=='P') {
        o.key="feedback.sounds.count"; o.value="0";
        if (dms_research_candidate_validate_overlay(c,&o,1)!=DMS_DELTA_PICKUP) return 0;
    }
#ifdef DMS_TEST_ALLOCATOR
    /* Fail a second plan while the first is live; neither the retained
       source nor the first preview may be discarded by the failure. */
    if (dms_research_inspect_field(c,"flight.pilot.energy",&f)!=DMS_EDIT_INSPECTED) return 0;
    r.key=f.key; r.type=f.type; r.expected_old=f.value;
    r.new_value=strcmp(f.value,"0")?"0":"6553600";
    if (dms_research_make_edit_plan(c,&r,1,&p)!=DMS_EDIT_PLAN_ONLY) return 0;
    before_failure=live; fail_next=1;
    if (dms_research_make_edit_plan(c,&r,1,&second)!=DMS_EDIT_MEMORY||second||
        live!=before_failure||fail_next||!dms_research_edit_plan_change(p,0)) {
        dms_research_free_edit_plan(p); dms_research_free_edit_plan(second); return 0;
    }
    check.target=r.new_value; check.rows=check.matched=0;
    if (!dms_research_edit_plan_rows(p,check_energy,&check)||
        check.rows!=dms_research_candidate_count(c)||check.matched!=1U) {
        dms_research_free_edit_plan(p); return 0;
    }
    dms_research_free_edit_plan(p);
#endif
    return puts("API_OK")!=EOF&&source_rows(c);
}
static int exercise(DmsResearchCandidate **owner,int argc,char **argv)
{
    DmsResearchCandidate *c=*owner;
    const DmsResearchDeltaInfo *info=dms_research_candidate_info(c);
    DmsResearchEditStatus s;
    DmsResearchFieldInfo f,before;
    DmsResearchEditRequest r[3],repeat[2];
    union { void *p; long l; double d; } sentinel;
    DmsResearchEditPlan *p=(DmsResearchEditPlan *)(void *)&sentinel,*second=NULL,*const unchanged=p;
    unsigned count,i,second_count;
    int dual=!strcmp(argv[3],"dual"),fault=!strcmp(argv[3],"fault"),ok;
#ifdef DMS_TEST_ALLOCATOR
    unsigned long initial_live=live;
#endif
    if (!strcmp(argv[3],"inspect")&&argc==4) {
        printf("INSPECTED %c %s %u %s %s\n",info->envelope.profile,info->envelope.anchor,
               dms_research_candidate_count(c),info->envelope.basis_sha256,info->envelope.delta_sha256);
        return !dms_research_inspect_rows(c,stop_field,NULL)&&
            dms_research_inspect_rows(c,inspect,c)&&puts("END")!=EOF?0:2;
    }
    if (!strcmp(argv[3],"lookup")&&argc==5) {
        memset(&f,0xa5,sizeof f); memcpy(&before,&f,sizeof f);
        s=dms_research_inspect_field(c,argv[4],&f);
        if (s!=DMS_EDIT_INSPECTED) {
            if (memcmp(&f,&before,sizeof f)) return 2;
            printf("REFUSE %s\n",dms_research_edit_status(s)); return 1;
        }
        return puts("INSPECTED")!=EOF&&inspect(c,&f)?0:2;
    }
    if (!strcmp(argv[3],"api")&&argc==4) return api_controls(c)?0:2;
    if ((!dual&&!fault&&strcmp(argv[3],"plan"))||((argc-4)%4)||argc>16) return 2;
    count=(unsigned)(argc-4)/4;
    if (dual&&count!=2U) return 2;
    for (i=0;i<count;++i) {
        r[i].key=argv[4+4*i]; r[i].type=argv[5+4*i]; r[i].expected_old=argv[6+4*i]; r[i].new_value=argv[7+4*i];
    }
#ifdef DMS_TEST_ALLOCATOR
    if (fault) fail_next=1;
#else
    if (fault) return 2;
#endif
    s=dms_research_make_edit_plan(c,r,dual?1U:count,&p);
    if (s!=DMS_EDIT_PLAN_ONLY) {
        if (p!=unchanged) return 2;
#ifdef DMS_TEST_ALLOCATOR
        if (live!=initial_live||(fault&&fail_next)) return 2;
#endif
        printf("REFUSE %s\n",dms_research_edit_status(s));
        return source_rows(c)?1:2;
    }
    if (p==unchanged) return 2;
    /* Two plans over the same immutable source. Reversed requests test
       canonical ordering; dual mode plans separate values independently. */
    second_count=dual?1U:count;
    if (dual) repeat[0]=r[1];
    else for (i=0;i<count;++i) repeat[i]=r[count-1-i];
    s=dms_research_make_edit_plan(c,repeat,second_count,&second);
    if (s!=DMS_EDIT_PLAN_ONLY) { dms_research_free_edit_plan(p); return 2; }
    if (dms_research_edit_plan_source_info(p)!=info||dms_research_edit_plan_source_info(second)!=info) {
        dms_research_free_edit_plan(p); dms_research_free_edit_plan(second); return 2;
    }
    /* The plan must not borrow the caller's request strings. */
    for (i=4;i<(unsigned)argc;++i) memset(argv[i],'x',strlen(argv[i]));
    printf("PLAN_ONLY %c %s %u %u %lu %s %s\n",info->envelope.profile,info->envelope.anchor,
        dms_research_candidate_count(c),dms_research_edit_plan_count(p),
        dms_research_edit_plan_allocated(p),info->envelope.basis_sha256,info->envelope.delta_sha256);
    ok=changes(p,"E")&&changes(second,"E2")&&source_rows(c);
    dms_research_free_candidate(c); *owner=NULL;
    ok=ok&&plan_rows(p,"PREVIEW");
    dms_research_free_edit_plan(p);
    /* Second plan still works after the original caller and first plan
       released their references. */
    ok=ok&&dms_research_edit_plan_source_info(second)==info&&plan_rows(second,"REPEAT");
    dms_research_free_edit_plan(second);
    return ok?0:2;
}

int main(int argc,char **argv)
{
    FILE *a,*b;
    DmsResearchCandidate *c=NULL;
    DmsResearchDeltaStatus s;
    int result;
    if (argc<4) return 2;
    a=fopen(argv[1],"rb"); b=fopen(argv[2],"rb");
    if (!a||!b) { if (a) fclose(a); if (b) fclose(b); return 2; }
    s=dms_research_build_candidate(a,b,&c);
    fclose(a); fclose(b);
    if (s!=DMS_DELTA_CANDIDATE_ONLY) {
        if (c) return 2;
        printf("REFUSE_SOURCE %s\n",dms_research_delta_status(s));
        result=1;
    } else result=exercise(&c,argc,argv);
    dms_research_free_candidate(c);
#ifdef DMS_TEST_ALLOCATOR
    if (live) return 2;
#endif
    return result;
}
