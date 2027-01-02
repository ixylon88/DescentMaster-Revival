#include "dms_research_reopen_internal.h"
#include "dms_receipt_wire_internal.h"
#include <string.h>

static void init(DmsResearchReopenReport *r)
{
    unsigned i;
    memset(r,0,sizeof(*r));
    r->original_index=r->stage_index=-1;
    for (i=0;i<3U;++i) r->observation[i]=DMS_REC_UNKNOWN;
}
static int arguments(const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q)
{
    return q&&dms_research_receipt_targets(n)&&
        ((q->operation==DMS_RESEARCH_REVIEW_SAVE&&!n->restore&&q->count&&q->count<=2U)||
         (q->operation==DMS_RESEARCH_REVIEW_RESTORE&&n->restore&&!q->count));
}
int dms_research_recovery_route(const DmsRecoveryObservation observation[3],int *old,int *stage)
{
    int i,o=-1,s=-1;
    if (!old||!stage||old==stage) return 0;
    *old=*stage=-1;
    if (!observation) return 0;
    for (i=0;i<3;++i) {
        switch (observation[i]) {
        case DMS_REC_ORIGINAL: if (o>=0) return 0; o=i; break;
        case DMS_REC_STAGE: if (s>=0) return 0; s=i; break;
        case DMS_REC_ABSENT: case DMS_REC_OTHER: break;
        default: return 0;
        }
    }
    if (o<0||s<0) return 0;
    *old=o; *stage=s; return 1;
}
static int receipt_bytes(FILE *f,unsigned char *wire)
{
    return f&&!ferror(f)&&!fseek(f,0L,SEEK_SET)&&
        fread(wire,1U,DMS_RESEARCH_RECEIPT_SIZE,f)==DMS_RESEARCH_RECEIPT_SIZE&&
        fgetc(f)==EOF&&feof(f)&&!ferror(f);
}
static int names_match(const DmsResearchReceiptNames *n,const DmsResearchReceipt *r)
{
    return !strcmp(n->original,r->pair.leaf[0])&&!strcmp(n->backup,r->pair.leaf[1])&&
        !strcmp(n->stage,r->pair.leaf[2])&&!strcmp(n->basis,r->basis_leaf)&&
        (n->restore?!strcmp(n->restore,r->restore_leaf):!r->restore_leaf[0]);
}
static int valid_metadata(const DmsResearchRecoveryStreams *f,int history)
{
    unsigned i,j;
    if ((!f->directory.low&&!f->directory.high)||f->directory.low>0xffffffffUL||
        f->directory.high>0xffffffffUL||f->directory.volume>0xffffffffUL||
        !f->stream[DMS_REOPEN_BASIS]||!f->stream[DMS_REOPEN_RECEIPT]||
        (history!=(f->stream[DMS_REOPEN_HISTORY]!=NULL))) return 0;
    for (i=0;i<DMS_REOPEN_COUNT;++i) {
        if (!f->stream[i]) continue;
        if (!dms_receipt_wire_valid_object(&f->metadata[i])||
            f->metadata[i].id.volume!=f->directory.volume||
            dms_receipt_id_equal(&f->metadata[i].id,&f->directory)) return 0;
        for (j=0;j<i;++j)
            if (f->stream[j]&&(f->stream[i]==f->stream[j]||
                dms_receipt_id_equal(&f->metadata[i].id,&f->metadata[j].id))) return 0;
    }
    return 1;
}
static int fingerprint(const DmsResearchRecoveryStreams *f,unsigned i,DmsReceiptObject *out)
{
    DmsResearchFingerprint fp;
    int basis=i==DMS_REOPEN_BASIS;
    unsigned long limit=basis?262144UL:524288UL;
    if (!f->stream[i]||f->metadata[i].size_high||f->metadata[i].size_low>limit||
        !dms_research_fingerprint(f->stream[i],basis,&fp)) return 0;
    return dms_research_receipt_object(&f->metadata[i],&fp,limit,out);
}
static int receipt_distinct(const DmsResearchReceipt *r,const DmsReceiptId *id)
{
    return !dms_receipt_id_equal(id,&r->pair.original.id)&&
        !dms_receipt_id_equal(id,&r->pair.stage.id)&&!dms_receipt_id_equal(id,&r->basis.id)&&
        (r->pair.operation!=2U||!dms_receipt_id_equal(id,&r->restore.id));
}
static DmsResearchReopenStatus examine(const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *q,const DmsResearchRecoveryStreams *f,
    DmsResearchReopenReport *rep,DmsResearchObservationEvidence *evidence)
{
    DmsResearchReceipt r,rebuilt;
    DmsResearchReviewSnapshot review;
    DmsResearchReceiptBindings b;
    DmsReceiptObject first[DMS_REOPEN_COUNT],again;
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE],second[DMS_RESEARCH_RECEIPT_SIZE];
    unsigned i;
    int old=-1,stage=-1;
    memset(&r,0,sizeof(r)); memset(&rebuilt,0,sizeof(rebuilt));
    memset(&review,0,sizeof(review)); memset(&b,0,sizeof(b));
    memset(first,0,sizeof(first)); memset(&again,0,sizeof(again));
    if (!valid_metadata(f,n->restore!=NULL)) return DMS_REOPEN_BINDING_HELD;
    if (f->metadata[DMS_REOPEN_RECEIPT].size_high||
        f->metadata[DMS_REOPEN_RECEIPT].size_low!=DMS_RESEARCH_RECEIPT_SIZE||
        !receipt_bytes(f->stream[DMS_REOPEN_RECEIPT],wire)||
        !dms_research_receipt_decode(wire,sizeof(wire),&r)||
        !dms_research_receipt_encode(&r,second,sizeof(second))||memcmp(wire,second,sizeof(wire)))
        return DMS_REOPEN_RECEIPT_HELD;
    if (!names_match(n,&r)||r.pair.operation!=q->operation||
        !dms_receipt_id_equal(&f->directory,&r.pair.directory)||
        !receipt_distinct(&r,&f->metadata[DMS_REOPEN_RECEIPT].id))
        return DMS_REOPEN_AUTHORITY_HELD;
    rep->receipt_identity=f->metadata[DMS_REOPEN_RECEIPT].id;
    if (!fingerprint(f,DMS_REOPEN_RECEIPT,&first[DMS_REOPEN_RECEIPT]))
        return DMS_REOPEN_RECEIPT_HELD;
    /* A foreign ordinary file is read and hashed too (bounded). A file
       with the recorded ID but different bytes is UNKNOWN, not OTHER. */
    for (i=0;i<3U;++i) {
        if (!f->stream[i]) rep->observation[i]=DMS_REC_ABSENT;
        else if (fingerprint(f,i,&first[i]))
            rep->observation[i]=dms_receipt_observe(&r.pair,&first[i]);
    }
    if (!fingerprint(f,DMS_REOPEN_BASIS,&first[DMS_REOPEN_BASIS])||
        !dms_receipt_object_equal(&r.basis,&first[DMS_REOPEN_BASIS])||
        (n->restore&&(!fingerprint(f,DMS_REOPEN_HISTORY,&first[DMS_REOPEN_HISTORY])||
        !dms_receipt_object_equal(&r.restore,&first[DMS_REOPEN_HISTORY]))))
        return DMS_REOPEN_AUTHORITY_HELD;
    if (!dms_research_recovery_route(rep->observation,&old,&stage)) return DMS_REOPEN_ROUTE_HELD;
    rep->original_index=old; rep->stage_index=stage;
    rep->review_status=dms_research_review_streams(q,f->stream[old],
        f->stream[DMS_REOPEN_BASIS],f->stream[stage],f->stream[DMS_REOPEN_HISTORY],&review);
    if (rep->review_status!=DMS_REVIEW_STREAMS_ONLY) return DMS_REOPEN_SEMANTICS_HELD;
    b.directory=f->directory; b.original=f->metadata[old]; b.stage=f->metadata[stage];
    b.basis=f->metadata[DMS_REOPEN_BASIS]; b.restore=f->metadata[DMS_REOPEN_HISTORY];
    /* Use the independent request, not the receipt's inline intent. */
    if (!dms_research_receipt_build(n,q,&review,&b,&rebuilt)||
        !dms_research_receipt_encode(&rebuilt,second,sizeof(second))||memcmp(wire,second,sizeof(wire)))
        return DMS_REOPEN_AUTHORITY_HELD;
    for (i=0;i<DMS_REOPEN_COUNT;++i) {
        if (!f->stream[i]) continue;
        if (!fingerprint(f,i,&again)||!dms_receipt_object_equal(&first[i],&again)) return DMS_REOPEN_CHANGED;
    }
    if (!receipt_bytes(f->stream[DMS_REOPEN_RECEIPT],second)||memcmp(wire,second,sizeof(wire)))
        return DMS_REOPEN_CHANGED;
    rep->state=dms_research_receipt_classify(&r,&f->directory,&first[DMS_REOPEN_BASIS],
        n->restore?&first[DMS_REOPEN_HISTORY]:NULL,1,rep->observation[0],rep->observation[1],rep->observation[2]);
    if (rep->state==DMS_REC_UNVERIFIED) return DMS_REOPEN_AUTHORITY_HELD;
    rep->matched=review.matched;
    if (evidence) {
        const char *names[DMS_REOPEN_COUNT];
        names[0]=n->original; names[1]=n->backup; names[2]=n->stage;
        names[3]=n->basis; names[4]=n->receipt; names[5]=n->restore;
        evidence->directory=f->directory;
        for (i=0;i<DMS_REOPEN_COUNT;++i) {
            if (names[i]) strcpy(evidence->leaf[i],names[i]);
            if (f->stream[i]) {
                evidence->present_mask|=1U<<i;
                evidence->object[i]=first[i];
            }
        }
        memcpy(evidence->wire,wire,sizeof(wire));
        evidence->state=rep->state;
        for (i=0;i<3U;++i) evidence->observation[i]=rep->observation[i];
        evidence->original_index=old; evidence->stage_index=stage;
        evidence->matched=review.matched;
        evidence->valid=1;
    }
    return DMS_REOPEN_OBSERVED_ONLY;
}
DmsResearchReopenStatus dms_research_capture_streams(const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *q,const DmsResearchRecoveryStreams *f,DmsResearchReopenReport *r,
    DmsResearchObservationEvidence *evidence)
{
    if (evidence) memset(evidence,0,sizeof(*evidence));
    if (!r) return DMS_REOPEN_ARGUMENT;
    init(r);
    if (!f||!arguments(n,q)) return DMS_REOPEN_ARGUMENT;
    r->status=examine(n,q,f,r,evidence);
    return r->status;
}

DmsResearchReopenStatus dms_research_reopen_streams(const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *q,const DmsResearchRecoveryStreams *f,DmsResearchReopenReport *r)
{
    return dms_research_capture_streams(n,q,f,r,NULL);
}

#ifdef _WIN32
#include "dms_directory_chain_win32.h"
#include "dms_read_scope_stage_internal.h"
#include "dms_fingerprint_win32.h"
#include <errno.h>

static int join(char *out,const char *dir,const char *leaf)
{
    size_t n=strlen(dir),m=strlen(leaf);
    if (!n||n+m+2U>DMS_DIRECTORY_PATH_SIZE) return 0;
    strcpy(out,dir);
    if (out[n-1U]!='\\') out[n++]='\\';
    strcpy(out+n,leaf);
    return 1;
}
static DmsResearchReopenStatus native(const char *dir,const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *q,DmsResearchReopenReport *r,DmsResearchNativeObservation *evidence)
{
    DmsDirectoryChain *chain;
    DmsDirectoryChainReport chain_report;
    DmsReadScope *scope=NULL;
    DmsReadAccess *a;
    DmsResearchRecoveryStreams f;
    DmsReceiptId final;
    const char *names[DMS_REOPEN_COUNT];
    char path[DMS_REOPEN_COUNT][DMS_DIRECTORY_PATH_SIZE];
    int present[DMS_REOPEN_COUNT]={0,0,0,0,0,0};
    unsigned i,count=n->restore?6U:5U;
    FILE *stream;
    DmsResearchReopenStatus status=DMS_REOPEN_BINDING_HELD;
    memset(&f,0,sizeof(f)); memset(&final,0,sizeof(final));
    names[0]=n->original; names[1]=n->backup; names[2]=n->stage;
    names[3]=n->basis; names[4]=n->receipt; names[5]=n->restore;
    for (i=0;i<count;++i) if (!join(path[i],dir,names[i])) return status;
    chain=dms_directory_chain_open(dir,&chain_report);
    if (!chain) return status;
    scope=dms_read_scope_create_recovery(n->restore!=NULL);
    if (!scope) goto done;
    a=dms_read_scope_access(scope);
    /* All names, including absences, are observed before interpreting
       even the receipt. Only strict FILE_NOT_FOUND becomes ENOENT. */
    for (i=0;i<count;++i) {
        errno=0;
        stream=a->open(a->context,path[i]);
        if (!stream) { if (errno!=ENOENT) goto done; }
        else { present[i]=1; if (a->close(a->context,stream)) goto done; }
    }
    if (dms_read_scope_check(scope)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_observe(chain,dir,&f.directory)) goto done;
    for (i=0;i<count;++i) if (present[i]) {
        f.stream[i]=a->open(a->context,path[i]);
        if (!f.stream[i]||!dms_win32_stream_info(f.stream[i],&f.metadata[i])) goto release;
    }
    status=dms_research_capture_streams(n,q,&f,r,evidence?&evidence->contents:NULL);
release:
    for (i=0;i<count;++i)
        if (f.stream[i]&&a->close(a->context,f.stream[i])) status=DMS_REOPEN_CHANGED;
    if (dms_read_scope_check(scope)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_observe(chain,dir,&final)||
        !dms_receipt_id_equal(&f.directory,&final)) status=DMS_REOPEN_CHANGED;
    if (evidence&&status==DMS_REOPEN_OBSERVED_ONLY) {
        if (!dms_read_scope_recovery_evidence(scope,&evidence->scope)||
            evidence->scope.count!=count||
            !dms_directory_chain_evidence(chain,&evidence->chain)||
            !evidence->chain.count||
            !dms_receipt_id_equal(&evidence->contents.directory,
                &evidence->chain.id[evidence->chain.count-1U])) status=DMS_REOPEN_CHANGED;
        else for (i=0;i<count;++i) {
            const DmsRecoveryScopeEntry *entry=&evidence->scope.entry[i];
            const DmsReceiptObject *object=&evidence->contents.object[i];
            if (strcmp(entry->path,path[i])||
                entry->present!=(int)((evidence->contents.present_mask>>i)&1U)||
                (entry->present&&(entry->metadata[0]!=object->id.volume||
                    entry->metadata[1]!=object->id.high||entry->metadata[2]!=object->id.low||
                    entry->metadata[3]!=object->size_high||entry->metadata[4]!=object->size_low)))
                status=DMS_REOPEN_CHANGED;
        }
    }
done:
    if (scope&&dms_read_scope_finish(scope,&r->scope)!=DMS_SCOPE_STABLE_OBSERVED)
        status=DMS_REOPEN_BINDING_HELD;
    if (!dms_directory_chain_matches(chain)) status=DMS_REOPEN_CHANGED;
    if (!dms_directory_chain_close(chain)) status=DMS_REOPEN_CHANGED;
    if (status!=DMS_REOPEN_OBSERVED_ONLY) { r->state=DMS_REC_UNVERIFIED; r->matched=0; }
    if (evidence&&status!=DMS_REOPEN_OBSERVED_ONLY) memset(evidence,0,sizeof(*evidence));
    return status;
}
DmsResearchReopenStatus dms_research_capture_receipt(const char *directory,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,DmsResearchReopenReport *r,
    DmsResearchNativeObservation *evidence)
{
    if (evidence) memset(evidence,0,sizeof(*evidence));
    if (!r) return DMS_REOPEN_ARGUMENT;
    init(r);
    if (!directory||!arguments(n,q)) return DMS_REOPEN_ARGUMENT;
    r->status=native(directory,n,q,r,evidence);
    return r->status;
}
#endif
DmsResearchReopenStatus dms_research_reopen_receipt(const char *directory,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,DmsResearchReopenReport *r)
{
    if (!r) return DMS_REOPEN_ARGUMENT;
    init(r);
    if (!directory||!arguments(n,q)) return DMS_REOPEN_ARGUMENT;
#ifdef _WIN32
    return dms_research_capture_receipt(directory,n,q,r,NULL);
#else
    r->status=DMS_REOPEN_UNSUPPORTED;
    return r->status;
#endif
}
