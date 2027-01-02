#include "../core/dms_research_stage.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#ifdef DMS_TEST_ALLOCATOR
static unsigned long allocations,live,fail_after=ULONG_MAX;
void *dms_test_malloc(size_t size)
{
    void *p;
    if (allocations++==fail_after) return NULL;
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

typedef struct Sink {
    FILE *file;
    unsigned long bytes,limit,calls;
    FILE *mutate;
    int changed,old;
} Sink;
static int sink(void *context,const char *bytes,unsigned size)
{
    Sink *s=(Sink *)context;
    unsigned n=size;
    ++s->calls;
    /* Deliberate test-only violation of stable-input contract.
       Corrupt a separate private verification stream after measurement
       but before the second encoder pass, then restore it on refusal. */
    if (s->mutate&&!s->changed) {
        if (fseek(s->mutate,0,SEEK_SET)||(s->old=fgetc(s->mutate))==EOF||
            fseek(s->mutate,0,SEEK_SET)||fputc(s->old^1,s->mutate)==EOF||
            fflush(s->mutate)) return 0;
        s->changed=1;
    }
    if ((unsigned long)n>s->limit-s->bytes) n=(unsigned)(s->limit-s->bytes);
    if (fwrite(bytes,1,n,s->file)!=n) return 0;
    s->bytes+=n;
    return n==size;
}
static int row(void *context,const char *k,const char *t,const char *v)
{ return fprintf((FILE *)context,"F\t%s\t%s\t%s\n",k,t,v)>=0; }

static int stage_mode(const DmsResearchEditPlan *p,FILE *a,FILE *b,
                      FILE *va,FILE *vb,const char *mode)
{
    DmsResearchStageInfo out,before;
    DmsResearchStageStatus status,first=DMS_STAGE_STAGED_ONLY;
    Sink s;
    unsigned long prefix=0,calls=0;
    int abort_test=strcmp(mode,"-")&&strcmp(mode,"api");
    memset(&s,0,sizeof s);
    memset(&out,0xA5,sizeof out); memcpy(&before,&out,sizeof out);
    if (!strcmp(mode,"api")) {
        if (dms_research_stage_plan(NULL,a,b,sink,&s,&out)!=DMS_STAGE_ARGUMENT||
            dms_research_stage_plan(p,NULL,b,sink,&s,&out)!=DMS_STAGE_ARGUMENT||
            dms_research_stage_plan(p,a,NULL,sink,&s,&out)!=DMS_STAGE_ARGUMENT||
            dms_research_stage_plan(p,a,a,sink,&s,&out)!=DMS_STAGE_ARGUMENT||
            dms_research_stage_plan(p,a,b,NULL,&s,&out)!=DMS_STAGE_ARGUMENT||
            dms_research_stage_plan(p,a,b,sink,&s,NULL)!=DMS_STAGE_ARGUMENT||
            s.calls||memcmp(&out,&before,sizeof out)) return 2;
    }
    if (abort_test) {
        s.file=tmpfile();
        if (!s.file) return 2;
        s.limit=(!strcmp(mode,"source")||!strcmp(mode,"late-source"))?ULONG_MAX:strtoul(mode,NULL,10);
        if (!strcmp(mode,"late-source")) s.mutate=va;
        first=dms_research_stage_plan(p,va,vb,sink,&s,&out);
        prefix=s.bytes; calls=s.calls;
        if (s.mutate) {
            if (!s.changed||fseek(s.mutate,0,SEEK_SET)||fputc(s.old,s.mutate)==EOF||
                fflush(s.mutate)||first!=DMS_STAGE_SOURCE||!prefix) {
                fclose(s.file); return 2;
            }
            s.mutate=NULL;
        } else if (first==DMS_STAGE_SOURCE&&(prefix||calls)) {
            fclose(s.file); return 2;
        }
        if (fclose(s.file)) return 2;
        if (first==DMS_STAGE_STAGED_ONLY||memcmp(&out,&before,sizeof out)) return 2;
        /* Failure prefix has been discarded. Retry same immutable plan. */
    }
    s.file=stdout; s.bytes=s.calls=0; s.limit=ULONG_MAX;
    status=dms_research_stage_plan(p,abort_test?a:va,abort_test?b:vb,sink,&s,&out);
    if (status!=DMS_STAGE_STAGED_ONLY) {
        if (memcmp(&out,&before,sizeof out)) return 2;
        fprintf(stderr,"REFUSE_STAGE %s %lu %lu\n",dms_research_stage_status(status),s.bytes,s.calls);
        return 1;
    }
    /* The harness redirects stdout to a newly created binary private
       staging file. It closes the file before the separate verifier.
       This Linux development probe never selects a destination slot. */
    if (s.bytes!=out.archive_size||fflush(stdout)||ferror(stdout)) return 2;
    fprintf(stderr,"%s %lu %lu %lu %lu %u %u %u %s\n",
            dms_research_stage_status(first),prefix,calls,out.archive_size,out.delta.delta_size,
            out.delta.scalar_count,out.delta.collection_count,out.delta.collection_leaf_count,
            out.delta_sha256);
    return 0;
}

static int verify_mode(const DmsResearchEditPlan *p,FILE *va,FILE *vb,char **argv)
{
    DmsResearchStageInfo receipt;
    DmsResearchStageStatus status;
    unsigned matched=UINT_MAX;
#ifdef DMS_TEST_ALLOCATOR
    unsigned long original_live=live;
#endif
    memset(&receipt,0,sizeof receipt);
    receipt.archive_size=strtoul(argv[6],NULL,10);
    receipt.delta.delta_size=strtoul(argv[7],NULL,10);
    receipt.delta.scalar_count=(unsigned)strtoul(argv[8],NULL,10);
    receipt.delta.collection_count=(unsigned)strtoul(argv[9],NULL,10);
    receipt.delta.collection_leaf_count=(unsigned)strtoul(argv[10],NULL,10);
    if (strlen(argv[11])!=64) return 2;
    strcpy(receipt.delta_sha256,argv[11]);
    if (dms_research_verify_stage(NULL,va,vb,&receipt,&matched)!=DMS_STAGE_ARGUMENT||
        dms_research_verify_stage(p,NULL,vb,&receipt,&matched)!=DMS_STAGE_ARGUMENT||
        dms_research_verify_stage(p,va,NULL,&receipt,&matched)!=DMS_STAGE_ARGUMENT||
        dms_research_verify_stage(p,va,va,&receipt,&matched)!=DMS_STAGE_ARGUMENT||
        dms_research_verify_stage(p,va,vb,NULL,&matched)!=DMS_STAGE_ARGUMENT||
        dms_research_verify_stage(p,va,vb,&receipt,NULL)!=DMS_STAGE_ARGUMENT||
        matched!=UINT_MAX) return 2;
#ifdef DMS_TEST_ALLOCATOR
    if (!strcmp(argv[1],"verify-fault")) fail_after=allocations;
    if (!strcmp(argv[1],"verify-fault-late")) fail_after=allocations+10;
#endif
    status=dms_research_verify_stage(p,va,vb,&receipt,&matched);
#ifdef DMS_TEST_ALLOCATOR
    if (live!=original_live) return 2;
    if (fail_after!=ULONG_MAX) {
        if (status!=DMS_STAGE_READBACK||matched!=UINT_MAX) return 2;
        fail_after=ULONG_MAX;
        status=dms_research_verify_stage(p,va,vb,&receipt,&matched);
        if (live!=original_live||status!=DMS_STAGE_VERIFIED_STAGE) return 2;
        printf("ALLOC_RETRY %u\n",matched);
        return 0;
    }
#endif
    if (status!=DMS_STAGE_VERIFIED_STAGE) {
        if (matched!=UINT_MAX) return 2;
        printf("%s\n",dms_research_stage_status(status));
        return 1;
    }
    printf("%s %u\n",dms_research_stage_status(status),matched);
    return 0;
}

int main(int argc,char **argv)
{
    FILE *a=NULL,*b=NULL,*va=NULL,*vb=NULL;
    DmsResearchCandidate *c=NULL;
    DmsResearchEditPlan *p=NULL;
    DmsResearchEditRequest requests[2];
    DmsResearchDeltaStatus cs;
    DmsResearchEditStatus ps;
    unsigned i,n,start;
    int rc=2,verify;
    if (argc<2) return 2;
    verify=strcmp(argv[1],"stage")!=0;
    if (verify&&strcmp(argv[1],"verify")&&strcmp(argv[1],"verify-fault")&&
        strcmp(argv[1],"verify-fault-late")) return 2;
    start=verify?12U:7U;
    if ((unsigned)argc!=start+4U&&(unsigned)argc!=start+8U) return 2;
    n=((unsigned)argc-start)/4U;
    for (i=0;i<n;++i) {
        requests[i].key=argv[start+i*4U]; requests[i].type=argv[start+i*4U+1U];
        requests[i].expected_old=argv[start+i*4U+2U]; requests[i].new_value=argv[start+i*4U+3U];
    }
    a=fopen(argv[2],"rb"); b=fopen(argv[3],"rb");
    if (!a||!b) goto done;
    cs=dms_research_build_candidate(a,b,&c);
    if (cs!=DMS_DELTA_CANDIDATE_ONLY) {
        fprintf(stderr,"REFUSE_SOURCE %s\n",dms_research_delta_status(cs)); rc=1; goto done;
    }
    ps=dms_research_make_edit_plan(c,requests,n,&p);
    if (ps!=DMS_EDIT_PLAN_ONLY) {
        fprintf(stderr,"REFUSE_PLAN %s\n",dms_research_edit_status(ps)); rc=1; goto done;
    }
    va=fopen(argv[4],!verify&&!strcmp(argv[6],"late-source")?"r+b":"rb"); vb=fopen(argv[5],"rb");
    if (!va||!vb) goto done;
    rc=verify?verify_mode(p,va,vb,argv):stage_mode(p,a,b,va,vb,argv[6]);
    if (!rc) {
        FILE *report=verify?stdout:stderr;
        if (fprintf(report,"SOURCE\n")<0||!dms_research_candidate_rows(c,row,report)||
            fprintf(report,"END\nPLAN\n")<0) rc=2;
        dms_research_free_candidate(c); c=NULL;
        if (!dms_research_edit_plan_rows(p,row,report)||fprintf(report,"END\n")<0) rc=2;
    }
done:
    if (va&&fclose(va)) rc=2;
    if (vb&&fclose(vb)) rc=2;
    if (a&&fclose(a)) rc=2;
    if (b&&fclose(b)) rc=2;
    dms_research_free_edit_plan(p);
    dms_research_free_candidate(c);
#ifdef DMS_TEST_ALLOCATOR
    if (live) rc=2;
#endif
    if (!verify&&fclose(stdout)) rc=2;
    return rc;
}
