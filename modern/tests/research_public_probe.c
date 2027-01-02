/* Public synthetic rejection/primitive test. No registered resource data. */
#include "../core/dms_research_stage.h"
#include "../core/dms_research_hash_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int sink(void *context,const char *bytes,unsigned size)
{
    unsigned *calls=(unsigned *)context;
    (void)bytes;
    (void)size;
    ++*calls;
    return 0;
}

static int hash_file(FILE *file,unsigned chunk)
{
    DmsResearchHash hash;
    unsigned char buf[128];
    char sha[65];
    unsigned long crc;
    size_t n;
    if (!chunk||chunk>sizeof buf) return 2;
    dms_research_hash_init(&hash);
    while ((n=fread(buf,1,chunk,file))!=0) {
        if (!dms_research_hash_add(&hash,buf,(unsigned)n)) {
            puts("HASH_LIMIT");
            return 0;
        }
    }
    if (ferror(file)) return 2;
    dms_research_hash_finish(&hash,sha,&crc);
    printf("%s %08lx\n",sha,crc);
    return 0;
}

static int reject(FILE *a,FILE *b)
{
    DmsResearchEnvelope env,e0;
    DmsResearchDeltaInfo delta,d0;
    DmsResearchCandidate *candidate=NULL;
    DmsResearchEditPlan *plan=NULL;
    DmsResearchEditRequest request={"synthetic.test","i32","0","1"};
    DmsResearchFieldInfo field,f0;
    DmsResearchEncodeInfo enc,n0;
    DmsResearchStageInfo stage,s0;
    DmsResearchEnvelopeStatus es;
    DmsResearchDeltaStatus ds,cs;
    unsigned calls=0,matched=17;
    memset(&env,0x5a,sizeof env); memcpy(&e0,&env,sizeof env);
    memset(&delta,0x5a,sizeof delta); memcpy(&d0,&delta,sizeof delta);
    memset(&field,0x5a,sizeof field); memcpy(&f0,&field,sizeof field);
    memset(&enc,0x5a,sizeof enc); memcpy(&n0,&enc,sizeof enc);
    memset(&stage,0x5a,sizeof stage); memcpy(&s0,&stage,sizeof stage);
    es=dms_research_check_envelope(a,b,&env);
    ds=dms_research_check_delta(a,b,&delta);
    cs=dms_research_build_candidate(a,b,&candidate);
    if (cs==DMS_DELTA_CANDIDATE_ONLY) {
        dms_research_free_candidate(candidate);
        return 2;
    }
    if (!es||!ds||candidate||memcmp(&env,&e0,sizeof env)||
        memcmp(&delta,&d0,sizeof delta)) return 2;
    if (dms_research_inspect_field(NULL,request.key,&field)!=DMS_EDIT_ARGUMENT||
        dms_research_make_edit_plan(NULL,&request,1,&plan)!=DMS_EDIT_ARGUMENT||
        dms_research_encode_plan(NULL,a,b,sink,&calls,&enc)!=DMS_ENCODE_ARGUMENT||
        dms_research_stage_plan(NULL,a,b,sink,&calls,&stage)!=DMS_STAGE_ARGUMENT||
        dms_research_verify_stage(NULL,a,b,&stage,&matched)!=DMS_STAGE_ARGUMENT||
        plan||calls||matched!=17||memcmp(&field,&f0,sizeof field)||
        memcmp(&enc,&n0,sizeof enc)||memcmp(&stage,&s0,sizeof stage)) return 2;
    dms_research_free_edit_plan(plan);
    dms_research_free_candidate(candidate);
    printf("%s %s %s\n",dms_research_envelope_status(es),
           dms_research_delta_status(ds),dms_research_delta_status(cs));
    return 0;
}

int main(int argc,char **argv)
{
    FILE *a,*b;
    int rc;
    if (argc!=4) return 2;
    a=fopen(argv[2],"rb");
    if (!a) return 2;
    if (!strcmp(argv[1],"hash"))
        rc=hash_file(a,(unsigned)strtoul(argv[3],NULL,10));
    else if (!strcmp(argv[1],"reject")) {
        b=fopen(argv[3],"rb");
        if (!b) { fclose(a); return 2; }
        rc=reject(a,b);
        if (fclose(b)) rc=2;
    } else rc=2;
    if (fclose(a)) rc=2;
    return rc;
}
