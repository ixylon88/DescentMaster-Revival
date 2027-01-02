#include "../core/dms_research_candidate.h"
#include <stdlib.h>
#include <limits.h>
#include <string.h>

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

static int row(void *unused,const char *key,const char *type,const char *value)
{
    (void)unused;
    return printf("F\t%s\t%s\t%s\n",key,type,value)>=0;
}
static int stop(void *unused,const char *key,const char *type,const char *value)
{
    (void)unused; (void)key; (void)type; (void)value;
    return 0;
}

int main(int argc,char **argv)
{
    FILE *a,*b;
    union { void *p; long l; double d; } sentinel;
    DmsResearchCandidate *c=(DmsResearchCandidate *)(void *)&sentinel;
    DmsResearchCandidate *before=c;
    DmsResearchDeltaStatus status;
    const DmsResearchDeltaInfo *info;
#ifdef DMS_TEST_ALLOCATOR
    if (argc==4) fail_after=strtoul(argv[3],NULL,10);
    else if (argc!=3) return 2;
#else
    if (argc!=3) return 2;
#endif
    a=fopen(argv[1],"rb"); b=fopen(argv[2],"rb");
    if (!a||!b) { if (a) fclose(a); if (b) fclose(b); return 2; }
    status=dms_research_build_candidate(a,b,&c);
    fclose(a); fclose(b);
    if (status!=DMS_DELTA_CANDIDATE_ONLY) {
        if (c!=before) return 2;
#ifdef DMS_TEST_ALLOCATOR
        if (live) return 2;
#endif
        printf("REFUSE %s\n",dms_research_delta_status(status)); return 1;
    }
    if (c==before||dms_research_candidate_rows(c,stop,NULL)) return 2;
    info=dms_research_candidate_info(c);
    printf("CANDIDATE_ONLY %c %s %u %lu\n",info->envelope.profile,info->envelope.anchor,
           dms_research_candidate_count(c),dms_research_candidate_allocated(c));
    if (!dms_research_candidate_rows(c,row,NULL)||printf("END\n")<0) {
        dms_research_free_candidate(c); return 2;
    }
    dms_research_free_candidate(c);
#ifdef DMS_TEST_ALLOCATOR
    if (live) return 2;
#endif
    return 0;
}
