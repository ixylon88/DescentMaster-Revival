#include "dms_research_successor.h"
#include "dms_research_reopen_internal.h"
#include "dms_receipt_wire_internal.h"
#include <string.h>

static int request_shape(const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q)
{
    return q&&((q->operation==DMS_RESEARCH_REVIEW_SAVE&&!n->restore&&q->count&&q->count<=2U)||
        (q->operation==DMS_RESEARCH_REVIEW_RESTORE&&n->restore&&!q->count));
}
int dms_research_successor_targets(const DmsResearchReceiptNames *p,const char *archive,
    const DmsResearchReceiptNames *n)
{
    const char *prior[7],*fresh[4];
    unsigned i,j;
    if (!dms_research_archive_targets(p,archive)||!dms_research_active_receipt_targets(n)||
        strcmp(p->original,n->original)||strcmp(p->basis,n->basis)) return 0;
    prior[0]=p->original; prior[1]=p->basis; prior[2]=p->stage; prior[3]=p->backup;
    prior[4]=p->receipt; prior[5]=archive; prior[6]=p->restore;
    fresh[0]=n->stage; fresh[1]=n->backup; fresh[2]=n->receipt; fresh[3]=n->restore;
    for (i=0;i<(n->restore?4U:3U);++i)
        for (j=0;j<(p->restore?7U:6U);++j)
            if (dms_receipt_wire_name_equal(fresh[i],prior[j])) return 0;
    return 1;
}
static int new_binding(const DmsResearchRecoveryStreams *p,FILE *f,const DmsReceiptObject *meta)
{
    unsigned i;
    if (!f||!dms_receipt_wire_valid_object(meta)||meta->id.volume!=p->directory.volume||
        dms_receipt_id_equal(&meta->id,&p->directory)) return 0;
    for (i=0;i<DMS_REOPEN_COUNT;++i)
        if (p->stream[i]&&(p->stream[i]==f||dms_receipt_id_equal(&p->metadata[i].id,&meta->id))) return 0;
    return 1;
}
static int role_still_matches(FILE *f,const DmsResearchFingerprint *expected)
{
    DmsResearchFingerprint fp;
    return dms_research_fingerprint(f,0,&fp)&&dms_research_fingerprint_equal(&fp,expected);
}
DmsResearchSuccessorStatus dms_research_successor_streams(const DmsResearchReceiptNames *p,
    const char *archive,const DmsResearchReviewRequest *pq,const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *nq,const DmsResearchSuccessorStreams *s,DmsResearchSuccessorReport *r)
{
    DmsResearchReceiptNames retired;
    DmsResearchObservationEvidence old,again;
    DmsResearchReviewSnapshot next;
    DmsResearchReceiptBindings bindings;
    DmsResearchReceipt proposed;
    DmsResearchReopenReport repeated;
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE];
    const DmsResearchRecoveryStreams *f;
    if (!r) return DMS_SUCCESSOR_ARGUMENT;
    memset(r,0,sizeof(*r));
    if (!s||!dms_research_successor_targets(p,archive,n)||!request_shape(p,pq)||!request_shape(n,nq))
        return DMS_SUCCESSOR_ARGUMENT;
    f=&s->predecessor;
    if (s->prior_active_present||s->next_backup_present||s->next_receipt_present||
        !new_binding(f,s->next_stage,&s->stage_meta)||
        ((n->restore!=NULL)!=(s->next_restore!=NULL))||
        (n->restore&&(!new_binding(f,s->next_restore,&s->restore_meta)||
        s->next_restore==s->next_stage||dms_receipt_id_equal(&s->stage_meta.id,&s->restore_meta.id))))
        return r->status=DMS_SUCCESSOR_BINDING_HELD;
    retired=*p; retired.receipt=archive;
    if (dms_research_capture_streams(&retired,pq,f,&r->predecessor,&old)!=DMS_REOPEN_OBSERVED_ONLY)
        return r->status=DMS_SUCCESSOR_PREDECESSOR_HELD;
    if (old.state!=DMS_REC_STAGE_IN_SLOT) return r->status=DMS_SUCCESSOR_STATE_HELD;
    /* The predecessor's Stage is the successor's Original, not a
       replacement with equal bytes and never the older backup. */
    memset(&next,0,sizeof(next)); memset(&bindings,0,sizeof(bindings));
    r->next_review=dms_research_review_streams(nq,f->stream[DMS_REOPEN_SLOT],
        f->stream[DMS_REOPEN_BASIS],s->next_stage,s->next_restore,&next);
    if (r->next_review!=DMS_REVIEW_STREAMS_ONLY) return r->status=DMS_SUCCESSOR_NEXT_HELD;
    bindings.directory=f->directory; bindings.original=f->metadata[DMS_REOPEN_SLOT];
    bindings.basis=f->metadata[DMS_REOPEN_BASIS]; bindings.stage=s->stage_meta;
    if (n->restore) bindings.restore=s->restore_meta;
    if (!dms_research_receipt_build(n,nq,&next,&bindings,&proposed)||
        !dms_receipt_object_equal(&proposed.pair.original,&old.object[DMS_REOPEN_SLOT])||
        !dms_receipt_object_equal(&proposed.basis,&old.object[DMS_REOPEN_BASIS])||
        !dms_research_receipt_encode(&proposed,wire,sizeof(wire)))
        return r->status=DMS_SUCCESSOR_NEXT_HELD;
    /* Bracket the new semantic review with complete old observations;
       rehash new participants once more. No evidence published on refusal. */
    if (dms_research_capture_streams(&retired,pq,f,&repeated,&again)!=DMS_REOPEN_OBSERVED_ONLY||
        !dms_research_same_observation(&old,&again)||!role_still_matches(s->next_stage,&next.stage)||
        (n->restore&&!role_still_matches(s->next_restore,&next.restore)))
        return r->status=DMS_SUCCESSOR_CHANGED;
    memcpy(r->prospective,wire,sizeof(wire)); r->matched=next.matched;
    memcpy(r->prior_wire,old.wire,sizeof(old.wire));
    r->prior_archive=old.object[DMS_REOPEN_RECEIPT];
    strcpy(r->prior_active,p->receipt); strcpy(r->archive,archive);
    strcpy(r->next_active,n->receipt);
    return r->status=DMS_SUCCESSOR_REVIEWED_ONLY;
}

#ifndef _WIN32
DmsResearchSuccessorStatus dms_research_successor_inspect(const char *dir,
    const DmsResearchReceiptNames *p,const char *archive,const DmsResearchReviewRequest *pq,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *nq,DmsResearchSuccessorReport *r)
{
    if (!r) return DMS_SUCCESSOR_ARGUMENT;
    memset(r,0,sizeof(*r));
    if (!dir||!dms_research_successor_targets(p,archive,n)||!request_shape(p,pq)||!request_shape(n,nq))
        return DMS_SUCCESSOR_ARGUMENT;
    return r->status=DMS_SUCCESSOR_UNSUPPORTED;
}
#endif
