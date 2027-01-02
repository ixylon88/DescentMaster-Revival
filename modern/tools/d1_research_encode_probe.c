#include "../core/dms_research_encode.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef struct Stage {
    FILE *file;
    unsigned long bytes,limit,calls;
} Stage;
static int stage(void *context,const char *bytes,unsigned size)
{
    Stage *s=(Stage *)context;
    unsigned n=size;
    ++s->calls;
    if ((unsigned long)n>s->limit-s->bytes) n=(unsigned)(s->limit-s->bytes);
    if (fwrite(bytes,1,n,s->file)!=n) return 0;
    s->bytes+=n;
    return n==size;
}
static int row(void *unused,const char *k,const char *t,const char *v)
{
    (void)unused;
    return printf("F\t%s\t%s\t%s\n",k,t,v)>=0;
}
static int print_delta(Stage *s)
{
    int ch;
    if (fflush(s->file)||fseek(s->file,0L,SEEK_SET)) return 0;
    while ((ch=fgetc(s->file))!=EOF)
        if (putchar(ch)==EOF) return 0;
    return !ferror(s->file)&&putchar('\n')!=EOF;
}
static DmsResearchEncodeStatus encode(const DmsResearchEditPlan *p,FILE *a,FILE *b,
                                     Stage *s,DmsResearchEncodeInfo *out)
{
    return dms_research_encode_plan(p,a,b,stage,s,out);
}

int main(int argc,char **argv)
{
    FILE *a=NULL,*b=NULL,*va=NULL,*vb=NULL;
    DmsResearchCandidate *c=NULL;
    DmsResearchEditPlan *p=NULL;
    DmsResearchEditRequest requests[2];
    DmsResearchDeltaStatus cs;
    DmsResearchEditStatus ps;
    DmsResearchEncodeStatus es,first;
    DmsResearchEncodeInfo out,before;
    Stage s;
    unsigned i,n;
    unsigned long first_bytes=0,first_calls=0;
    int rc=2,api;
    memset(&s,0,sizeof s);
    if (argc!=10&&argc!=14) return 2;
    n=(unsigned)(argc-6)/4U;
    for (i=0;i<n;++i) {
        requests[i].key=argv[6+i*4U]; requests[i].type=argv[7+i*4U];
        requests[i].expected_old=argv[8+i*4U]; requests[i].new_value=argv[9+i*4U];
    }
    api=!strcmp(argv[5],"api");
    s.limit=api||!strcmp(argv[5],"-")?ULONG_MAX:strtoul(argv[5],NULL,10);
    a=fopen(argv[1],"rb"); b=fopen(argv[2],"rb");
    if (!a||!b) goto done;
    cs=dms_research_build_candidate(a,b,&c);
    if (cs!=DMS_DELTA_CANDIDATE_ONLY) {
        printf("REFUSE_SOURCE %s\n",dms_research_delta_status(cs)); rc=1; goto done;
    }
    ps=dms_research_make_edit_plan(c,requests,n,&p);
    if (ps!=DMS_EDIT_PLAN_ONLY) {
        printf("REFUSE_PLAN %s\n",dms_research_edit_status(ps)); rc=1; goto done;
    }
    va=fopen(argv[3],"rb"); vb=fopen(argv[4],"rb"); s.file=tmpfile();
    if (!va||!vb||!s.file) goto done;
    memset(&out,0xA5,sizeof out); memcpy(&before,&out,sizeof out);
    if (api) {
        if (encode(NULL,a,b,&s,&out)!=DMS_ENCODE_ARGUMENT||
            encode(p,NULL,b,&s,&out)!=DMS_ENCODE_ARGUMENT||
            encode(p,a,NULL,&s,&out)!=DMS_ENCODE_ARGUMENT||
            encode(p,a,a,&s,&out)!=DMS_ENCODE_ARGUMENT||
            dms_research_encode_plan(p,a,b,NULL,&s,&out)!=DMS_ENCODE_ARGUMENT||
            encode(p,a,b,&s,NULL)!=DMS_ENCODE_ARGUMENT||
            s.calls||memcmp(&out,&before,sizeof out)) goto done;
    }
    first=encode(p,va,vb,&s,&out);
    if (first!=DMS_ENCODE_DELTA_ONLY) {
        if (memcmp(&out,&before,sizeof out)||
            (first!=DMS_ENCODE_SINK&&(s.calls||s.bytes))) goto done;
        first_bytes=s.bytes; first_calls=s.calls;
        /* Discard the entire private staging prefix and retry with
           original verified streams and the exact same edit plan. */
        fclose(s.file); s.file=tmpfile();
        if (!s.file) goto done;
        s.bytes=s.calls=0; s.limit=ULONG_MAX;
        es=encode(p,a,b,&s,&out);
        if (es!=DMS_ENCODE_DELTA_ONLY) goto done;
    }
    if (s.bytes!=out.delta_size) goto done;
    printf("%s %lu %lu %lu %u %u %u\n",dms_research_encode_status(first),first_bytes,first_calls,
           out.delta_size,out.scalar_count,out.collection_count,out.collection_leaf_count);
    if (!print_delta(&s)||printf("SOURCE\n")<0||
        !dms_research_candidate_rows(c,row,NULL)||printf("END\nPLAN\n")<0) goto done;
    /* The plan itself owns a source reference. */
    dms_research_free_candidate(c); c=NULL;
    if (!dms_research_edit_plan_rows(p,row,NULL)||printf("END\n")<0) goto done;
    rc=0;
done:
    if (s.file) fclose(s.file);
    if (va) fclose(va);
    if (vb) fclose(vb);
    if (a) fclose(a);
    if (b) fclose(b);
    dms_research_free_edit_plan(p);
    dms_research_free_candidate(c);
    return rc;
}
