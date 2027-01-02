#include "dms_research_review.h"
#include "dms_research_hash_internal.h"
#include "dms_research_candidate_internal.h"
#include <string.h>

int dms_research_fingerprint(FILE *file,int basis,DmsResearchFingerprint *out)
{
    DmsResearchHash hash;
    DmsResearchFingerprint result;
    unsigned char bytes[512];
    unsigned long crc;
    size_t n;
    if (!file||!out||(basis!=0&&basis!=1)||ferror(file)||fseek(file,0L,SEEK_SET)) return 0;
    memset(&result,0,sizeof(result));
    dms_research_hash_init(&hash);
    do {
        n=fread(bytes,1,sizeof(bytes),file);
        if (ferror(file)||!(basis?dms_research_hash_add(&hash,bytes,(unsigned)n):
                            dms_research_hash_add_archive(&hash,bytes,(unsigned)n))) return 0;
        result.size+=(unsigned long)n;
    } while (n==sizeof(bytes));
    if (!feof(file)) return 0;
    dms_research_hash_finish(&hash,result.sha256,&crc);
    *out=result;
    return 1;
}

int dms_research_fingerprint_equal(const DmsResearchFingerprint *a,
    const DmsResearchFingerprint *b)
{
    return a&&b&&a->size==b->size&&!memcmp(a->sha256,b->sha256,65U);
}

static int plan_rows(const void *p,DmsResearchCandidateRow row,void *context)
{
    return dms_research_edit_plan_rows((const DmsResearchEditPlan *)p,row,context);
}
static int same_basis(const DmsResearchDeltaInfo *a,const DmsResearchDeltaInfo *b)
{
    return a&&b&&a->envelope.profile==b->envelope.profile&&
        !strcmp(a->envelope.basis_sha256,b->envelope.basis_sha256);
}
static int exact_copy(FILE *a,FILE *b)
{
    unsigned char x[512],y[512];
    size_t n,m;
    if (fseek(a,0L,SEEK_SET)||fseek(b,0L,SEEK_SET)) return 0;
    do {
        n=fread(x,1,sizeof(x),a); m=fread(y,1,sizeof(y),b);
        if (ferror(a)||ferror(b)||n!=m||memcmp(x,y,n)) return 0;
    } while (n==sizeof(x));
    return feof(a)&&feof(b);
}
static int snapshot(FILE *a,FILE *b,FILE *s,FILE *r,DmsResearchReviewSnapshot *out)
{
    return dms_research_fingerprint(a,0,&out->original)&&
        dms_research_fingerprint(b,1,&out->basis)&&
        dms_research_fingerprint(s,0,&out->stage)&&
        (!r||dms_research_fingerprint(r,0,&out->restore));
}
static int unchanged(const DmsResearchReviewSnapshot *a,const DmsResearchReviewSnapshot *b,int restore)
{
    return dms_research_fingerprint_equal(&a->original,&b->original)&&
        dms_research_fingerprint_equal(&a->basis,&b->basis)&&
        dms_research_fingerprint_equal(&a->stage,&b->stage)&&
        (!restore||dms_research_fingerprint_equal(&a->restore,&b->restore));
}
DmsResearchReviewStatus dms_research_review_streams(const DmsResearchReviewRequest *req,
    FILE *a,FILE *b,FILE *s,FILE *r,DmsResearchReviewSnapshot *out)
{
    DmsResearchReviewSnapshot first,last;
    DmsResearchCandidate *original=NULL,*stage=NULL,*restore=NULL;
    DmsResearchEditPlan *plan=NULL;
    const DmsResearchDeltaInfo *oi,*si;
    DmsResearchReviewStatus status=DMS_REVIEW_ARGUMENT;
    if (!req||!a||!b||!s||!out||a==b||a==s||b==s||
        (r&&(r==a||r==b||r==s))) return status;
    if ((req->operation==DMS_RESEARCH_REVIEW_SAVE&&(!req->count||req->count>2U||r))||
        (req->operation==DMS_RESEARCH_REVIEW_RESTORE&&(req->count||!r))||
        (req->operation!=DMS_RESEARCH_REVIEW_SAVE&&req->operation!=DMS_RESEARCH_REVIEW_RESTORE)) return status;
    memset(&first,0,sizeof(first)); memset(&last,0,sizeof(last));
    status=DMS_REVIEW_FINGERPRINT_HELD;
    if (!snapshot(a,b,s,r,&first)||
        !dms_research_fingerprint_equal(&req->original,&first.original)||
        !dms_research_fingerprint_equal(&req->basis,&first.basis)||
        (r&&!dms_research_fingerprint_equal(&req->restore,&first.restore))) goto done;
    status=DMS_REVIEW_ORIGINAL_HELD;
    if (dms_research_build_candidate(a,b,&original)!=DMS_DELTA_CANDIDATE_ONLY) goto done;
    oi=dms_research_candidate_info(original);
    if (!r) {
        status=DMS_REVIEW_INTENT_HELD;
        if (dms_research_make_edit_plan(original,req->edit,req->count,&plan)!=DMS_EDIT_PLAN_ONLY) goto done;
    } else {
        status=DMS_REVIEW_RESTORE_HELD;
        if (dms_research_build_candidate(r,b,&restore)!=DMS_DELTA_CANDIDATE_ONLY||
            !same_basis(oi,dms_research_candidate_info(restore))) goto done;
    }
    status=DMS_REVIEW_STAGE_HELD;
    if (dms_research_build_candidate(s,b,&stage)!=DMS_DELTA_CANDIDATE_ONLY) goto done;
    si=dms_research_candidate_info(stage);
    status=DMS_REVIEW_MISMATCH;
    if (!same_basis(oi,si)) goto done;
    if (r) {
        if (!dms_research_fingerprint_equal(&first.stage,&first.restore)||!exact_copy(s,r)) goto done;
        first.matched=dms_research_candidate_count(stage);
    } else if (strcmp(oi->envelope.anchor,si->envelope.anchor)||
        !dms_research_candidate_matches_rows(stage,plan_rows,plan,&first.matched)) goto done;
    status=DMS_REVIEW_CHANGED;
    if (!snapshot(a,b,s,r,&last)||!unchanged(&first,&last,r!=NULL)) goto done;
    *out=first;
    status=DMS_REVIEW_STREAMS_ONLY;
done:
    dms_research_free_edit_plan(plan);
    dms_research_free_candidate(original);
    dms_research_free_candidate(stage);
    dms_research_free_candidate(restore);
    return status;
}
