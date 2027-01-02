#include "dms_research_reopen_internal.h"
#include "dms_research_forward_internal.h"
#include "dms_research_archive_internal.h"
#include "dms_research_successor.h"
#include "dms_research_test_checkpoint.h"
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
#include "dms_rename_win32.h"
#include <errno.h>
#include <io.h>
#include <stdlib.h>

static int join(char *out,const char *dir,const char *leaf)
{
    size_t n=strlen(dir),m=strlen(leaf);
    if (!n||n+m+2U>DMS_DIRECTORY_PATH_SIZE) return 0;
    strcpy(out,dir);
    if (out[n-1U]!='\\') out[n++]='\\';
    strcpy(out+n,leaf);
    return 1;
}
typedef struct HeldResearch {
    DmsDirectoryChain *chain;
    DmsReadScope *scope;
    char path[DMS_RECOVERY_SCOPE_MAX][DMS_DIRECTORY_PATH_SIZE];
    int cache[DMS_RECOVERY_SCOPE_MAX]; /* logical leaf -> original held cache key, or -1 */
    unsigned count,total;
} HeldResearch;

static int acquire_many(HeldResearch *h,const char *dir,const DmsResearchReceiptNames *n,int operand,
    const char * const *extra,unsigned extra_count)
{
    DmsDirectoryChainReport chain_report;
    DmsReadAccess *a;
    const char *names[DMS_REOPEN_COUNT];
    FILE *stream;
    unsigned i;
    memset(h,0,sizeof(*h));
    h->count=n->restore?6U:5U;
    h->total=h->count+extra_count;
    if (extra_count>5U||h->total>DMS_RECOVERY_SCOPE_MAX) return 0;
    names[0]=n->original; names[1]=n->backup; names[2]=n->stage;
    names[3]=n->basis; names[4]=n->receipt; names[5]=n->restore;
    for (i=0;i<DMS_RECOVERY_SCOPE_MAX;++i) h->cache[i]=-1;
    for (i=0;i<h->count;++i) if (!join(h->path[i],dir,names[i])) return 0;
    for (i=0;i<extra_count;++i) if (!join(h->path[h->count+i],dir,extra[i])) return 0;
    h->chain=dms_directory_chain_open(dir,&chain_report);
    if (!h->chain) return 0;
    h->scope=operand<0?dms_read_scope_create_recovery(n->restore!=NULL):
        dms_read_scope_create_recovery_move(h->path[operand],n->restore!=NULL);
    if (!h->scope) return 0;
    a=dms_read_scope_access(h->scope);
    for (i=0;i<h->total;++i) {
        errno=0;
        stream=a->open(a->context,h->path[i]);
        if (!stream) { if (errno!=ENOENT) return 0; }
        else { h->cache[i]=(int)i; if (a->close(a->context,stream)) return 0; }
    }
    return dms_read_scope_check(h->scope)==DMS_SCOPE_STABLE_OBSERVED;
}

static int acquire(HeldResearch *h,const char *dir,const DmsResearchReceiptNames *n,int operand,const char *extra)
{
    return acquire_many(h,dir,n,operand,&extra,extra?1U:0U);
}

static DmsResearchReopenStatus capture_held(HeldResearch *h,const char *dir,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    DmsResearchReopenReport *r,DmsResearchObservationEvidence *evidence)
{
    DmsResearchRecoveryStreams f;
    DmsReadAccess *a=dms_read_scope_access(h->scope);
    DmsResearchReopenStatus status=DMS_REOPEN_BINDING_HELD;
    unsigned i;
    init(r);
    memset(&f,0,sizeof(f));
    if (evidence) memset(evidence,0,sizeof(*evidence));
    if (!dms_directory_chain_observe(h->chain,dir,&f.directory)) return r->status=status;
    /* After rename the held cache keys have NOT changed. Only the logical
       mapping changes after the native binding check has proved it. */
    for (i=0;i<h->count;++i) if (h->cache[i]>=0) {
        f.stream[i]=a->open(a->context,h->path[h->cache[i]]);
        if (!f.stream[i]||!dms_win32_stream_info(f.stream[i],&f.metadata[i])) goto release;
    }
    status=dms_research_capture_streams(n,q,&f,r,evidence);
release:
    for (i=0;i<h->count;++i)
        if (f.stream[i]&&a->close(a->context,f.stream[i])) status=DMS_REOPEN_CHANGED;
    r->status=status;
    return status;
}

static int binding_entry(const DmsRecoveryScopeEntry *entry,const char *path,
    const DmsReceiptObject *object)
{
    return !strcmp(entry->path,path)&&entry->present==(object!=NULL)&&
        (!object||(entry->metadata[0]==object->id.volume&&
            entry->metadata[1]==object->id.high&&entry->metadata[2]==object->id.low&&
            entry->metadata[3]==object->size_high&&entry->metadata[4]==object->size_low));
}
/* Before handoff, the extra entry (if present) is the explicit archive
   leaf. Contents identify exactly one receipt, physical scope both. */
static int binding(HeldResearch *h,const char *dir,DmsResearchNativeObservation *e,int archived)
{
    DmsReceiptId id;
    unsigned i,role;
    const DmsReceiptObject *object;
    if (dms_read_scope_check(h->scope)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_observe(h->chain,dir,&id)) return 0;
    if (!e) return 1;
    if (!dms_receipt_id_equal(&e->contents.directory,&id)||
        !dms_read_scope_recovery_evidence(h->scope,&e->scope)||
        e->scope.count!=h->total||!dms_directory_chain_evidence(h->chain,&e->chain)||
        !e->chain.count||!dms_receipt_id_equal(&e->contents.directory,&e->chain.id[e->chain.count-1U]))
        return 0;
    for (i=0;i<h->total;++i) {
        object=NULL; role=i;
        if (archived&&i==h->count) role=DMS_REOPEN_RECEIPT;
        if (!(archived&&i==DMS_REOPEN_RECEIPT)&&role<h->count&&
            (e->contents.present_mask&(1U<<role))) object=&e->contents.object[role];
        if (!binding_entry(&e->scope.entry[i],h->path[i],object)) return 0;
    }
    return 1;
}
static int before_binding(HeldResearch *h,const char *dir,DmsResearchNativeObservation *e)
{
    return binding(h,dir,e,0);
}

static void invalidate(DmsResearchReopenReport *r,DmsResearchReopenStatus status)
{
    r->status=status; r->state=DMS_REC_UNVERIFIED; r->matched=0;
}

static DmsResearchReopenStatus native(const char *dir,const DmsResearchReceiptNames *n,
    const DmsResearchReviewRequest *q,DmsResearchReopenReport *r,DmsResearchNativeObservation *evidence)
{
    HeldResearch h;
    DmsResearchReopenStatus status=DMS_REOPEN_BINDING_HELD;
    if (acquire(&h,dir,n,-1,NULL)) {
        status=capture_held(&h,dir,n,q,r,evidence?&evidence->contents:NULL);
        if (!before_binding(&h,dir,status==DMS_REOPEN_OBSERVED_ONLY?evidence:NULL))
            status=DMS_REOPEN_CHANGED;
    }
    if (h.scope&&dms_read_scope_finish(h.scope,&r->scope)!=DMS_SCOPE_STABLE_OBSERVED)
        status=DMS_REOPEN_BINDING_HELD;
    if (h.chain) {
        if (!dms_directory_chain_matches(h.chain)) status=DMS_REOPEN_CHANGED;
        if (!dms_directory_chain_close(h.chain)) status=DMS_REOPEN_CHANGED;
    }
    if (status!=DMS_REOPEN_OBSERVED_ONLY) {
        invalidate(r,status);
        if (evidence) memset(evidence,0,sizeof(*evidence));
    }
    return status;
}

DmsResearchForwardStatus dms_research_forward_native(const char *dir,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    const DmsResearchNativeObservation *offered,DmsResearchForwardReport *r)
{
    HeldResearch h;
    DmsResearchNativeObservation *now;
    DmsResearchObservationEvidence expected,after;
    DmsRecoveryState next;
    DmsResearchForwardStatus result=DMS_FORWARD_OBSERVATION_HELD;
    DmsReadScopeStatus closed;
    FILE *operand=NULL;
    DWORD error=0;
    int from,to,stable=1;
    memset(&h,0,sizeof(h));
    if (!arguments(n,q)||!dir||!offered) return DMS_FORWARD_ARGUMENT;
    if (!dms_research_forward_route(offered->contents.state,&from,&to,&next)||
        !dms_research_forward_expected(&offered->contents,&expected)) return DMS_FORWARD_STATE_HELD;
    now=(DmsResearchNativeObservation *)calloc(1,sizeof(*now));
    if (!now) return DMS_FORWARD_MEMORY_HELD;
    if (!acquire(&h,dir,n,from,NULL)) goto done;
    if (capture_held(&h,dir,n,q,&r->before,&now->contents)!=DMS_REOPEN_OBSERVED_ONLY||
        !before_binding(&h,dir,now)) goto done;
    if (!dms_research_same_observation(&offered->contents,&now->contents)||
        !dms_read_scope_same_recovery_evidence(&offered->scope,&now->scope)||
        !dms_directory_chain_same_evidence(&offered->chain,&now->chain)) {
        result=DMS_FORWARD_DIFFERENT; goto done;
    }
    /* No namespace mutation until full independent semantic and binding
       equality, a currently missing destination and a successful handoff. */
    if (h.cache[from]!=from||h.cache[to]!=-1||
        !dms_read_scope_recovery_move_handoff(h.scope,&operand)||
        dms_read_scope_check(h.scope)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_matches(h.chain)) goto done;
    DMS_RX_TEST_POINT(DMS_RX_TEST_BEFORE_MOVE);
    r->attempted=1;
    result=DMS_FORWARD_RECOVERY_REQUIRED;
    r->native_succeeded=dms_win32_rename_no_replace(
        (HANDLE)_get_osfhandle(_fileno(operand)),NULL,h.path[to],&error);
    r->native_error=error;
    DMS_RX_TEST_POINT(DMS_RX_TEST_AFTER_CALL);
    if (!r->native_succeeded) goto done;
    /* Verify destination identity and vacated source before remapping.
       All other original cache entries remain pinned and unchanged. */
    if (dms_read_scope_recovery_move_check(h.scope,h.path[to],1)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_matches(h.chain)) goto done;
    h.cache[to]=from; h.cache[from]=-1;
    if (capture_held(&h,dir,n,q,&r->after,&after)!=DMS_REOPEN_OBSERVED_ONLY||
        r->after.state!=next||!dms_research_same_observation(&expected,&after)||
        dms_read_scope_recovery_move_check(h.scope,h.path[to],1)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_matches(h.chain)) goto done;
    result=DMS_FORWARD_MOVED_ONLY;
    DMS_RX_TEST_POINT(DMS_RX_TEST_VERIFIED);
done:
    if (h.scope) {
        closed=r->native_succeeded?dms_read_scope_recovery_move_finish(h.scope,h.path[to],1,&r->scope):
            dms_read_scope_finish(h.scope,&r->scope);
        if (closed!=DMS_SCOPE_STABLE_OBSERVED) stable=0;
    }
    if (h.chain) {
        if (!dms_directory_chain_matches(h.chain)) stable=0;
        if (!dms_directory_chain_close(h.chain)) stable=0;
    }
    if (!stable) result=r->attempted?DMS_FORWARD_RECOVERY_REQUIRED:DMS_FORWARD_OBSERVATION_HELD;
    if (result!=DMS_FORWARD_MOVED_ONLY) invalidate(&r->after,
        r->attempted?DMS_REOPEN_CHANGED:DMS_REOPEN_BINDING_HELD);
    if (!r->attempted&&result==DMS_FORWARD_OBSERVATION_HELD&&
        (!stable||r->before.status==DMS_REOPEN_OBSERVED_ONLY||r->before.status==DMS_REOPEN_ARGUMENT))
        invalidate(&r->before,DMS_REOPEN_BINDING_HELD);
    free(now);
    if (result==DMS_FORWARD_MOVED_ONLY) DMS_RX_TEST_POINT(DMS_RX_TEST_CLOSED);
    return result;
}
/* Capture either complete layout without accepting an alternate if the
   active is occupied, damaged or inaccessible. Scope errors fail closed. */
static DmsResearchArchiveStatus archive_held(HeldResearch *h,const char *dir,
    const DmsResearchReceiptNames *n,const char *archive,const DmsResearchReviewRequest *q,
    DmsResearchArchiveReport *r,DmsResearchNativeObservation *evidence)
{
    DmsResearchReceiptNames selected=*n;
    int choice=dms_research_archive_choice(h->cache[DMS_REOPEN_RECEIPT]>=0,h->cache[h->count]>=0);
    if (!choice) return DMS_ARCHIVE_BINDING_HELD;
    if (choice==2) {
        selected.receipt=archive;
        h->cache[DMS_REOPEN_RECEIPT]=(int)h->count;
    }
    if (capture_held(h,dir,&selected,q,&r->observation,evidence?&evidence->contents:NULL)!=DMS_REOPEN_OBSERVED_ONLY)
        return DMS_ARCHIVE_OBSERVATION_HELD;
    if (!binding(h,dir,evidence,choice==2)) return DMS_ARCHIVE_BINDING_HELD;
    if (r->observation.state!=DMS_REC_STAGE_IN_SLOT) return DMS_ARCHIVE_STATE_HELD;
    return choice==1?DMS_ARCHIVE_ACTIVE_COMPLETE:DMS_ARCHIVE_ARCHIVED_COMPLETE;
}
DmsResearchArchiveStatus dms_research_archive_capture_native(const char *dir,
    const DmsResearchReceiptNames *n,const char *archive,const DmsResearchReviewRequest *q,
    DmsResearchArchiveReport *r,DmsResearchNativeObservation *evidence)
{
    HeldResearch h;
    DmsResearchArchiveStatus result=DMS_ARCHIVE_BINDING_HELD;
    if (evidence) memset(evidence,0,sizeof(*evidence));
    if (acquire(&h,dir,n,-1,archive)) result=archive_held(&h,dir,n,archive,q,r,evidence);
    if (h.scope&&dms_read_scope_finish(h.scope,&r->scope)!=DMS_SCOPE_STABLE_OBSERVED)
        result=DMS_ARCHIVE_BINDING_HELD;
    if (h.chain) {
        if (!dms_directory_chain_matches(h.chain)) result=DMS_ARCHIVE_BINDING_HELD;
        if (!dms_directory_chain_close(h.chain)) result=DMS_ARCHIVE_BINDING_HELD;
    }
    if (result!=DMS_ARCHIVE_ACTIVE_COMPLETE&&result!=DMS_ARCHIVE_ARCHIVED_COMPLETE) {
        if (evidence) memset(evidence,0,sizeof(*evidence));
        if (r->observation.status==DMS_REOPEN_OBSERVED_ONLY||r->observation.status==DMS_REOPEN_ARGUMENT)
            invalidate(&r->observation,DMS_REOPEN_BINDING_HELD);
    }
    return result;
}
DmsResearchArchiveStatus dms_research_archive_move_native(const char *dir,
    const DmsResearchReceiptNames *n,const char *archive,const DmsResearchReviewRequest *q,
    const DmsResearchNativeObservation *offered,DmsResearchArchiveReport *r)
{
    HeldResearch h;
    DmsResearchNativeObservation *now;
    DmsResearchObservationEvidence expected,after;
    DmsResearchReceiptNames selected=*n;
    DmsResearchArchiveStatus result=DMS_ARCHIVE_BINDING_HELD;
    DmsReadScopeStatus closed;
    FILE *operand=NULL;
    DWORD error=0;
    int stable=1;
    memset(&h,0,sizeof(h));
    if (!dms_research_archive_expected(&offered->contents,n,archive,&expected))
        return DMS_ARCHIVE_STATE_HELD;
    now=(DmsResearchNativeObservation *)calloc(1,sizeof(*now));
    if (!now) return DMS_ARCHIVE_MEMORY_HELD;
    if (!acquire(&h,dir,n,DMS_REOPEN_RECEIPT,archive)) goto done;
    result=archive_held(&h,dir,n,archive,q,r,now);
    if (result!=DMS_ARCHIVE_ACTIVE_COMPLETE) {
        if (result==DMS_ARCHIVE_ARCHIVED_COMPLETE) result=DMS_ARCHIVE_DIFFERENT;
        goto done;
    }
    result=DMS_ARCHIVE_DIFFERENT;
    if (!dms_research_same_observation(&offered->contents,&now->contents)||
        !dms_read_scope_same_recovery_evidence(&offered->scope,&now->scope)||
        !dms_directory_chain_same_evidence(&offered->chain,&now->chain)) goto done;
    result=DMS_ARCHIVE_BINDING_HELD;
    if (h.cache[DMS_REOPEN_RECEIPT]!=DMS_REOPEN_RECEIPT||h.cache[h.count]!=-1||
        !dms_read_scope_recovery_move_handoff(h.scope,&operand)||
        dms_read_scope_check(h.scope)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_matches(h.chain)) goto done;
    DMS_RX_TEST_POINT(DMS_RX_TEST_BEFORE_MOVE);
    result=DMS_ARCHIVE_RECOVERY_REQUIRED; r->attempted=1;
    r->native_succeeded=dms_win32_rename_no_replace(
        (HANDLE)_get_osfhandle(_fileno(operand)),NULL,h.path[h.count],&error);
    r->native_error=error;
    DMS_RX_TEST_POINT(DMS_RX_TEST_AFTER_CALL);
    if (!r->native_succeeded||
        dms_read_scope_recovery_move_check(h.scope,h.path[h.count],1)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_matches(h.chain)) goto done;
    /* Same receipt stream and bytes, different explicitly selected leaf.
       The cache keys stay unchanged until scope closure. */
    selected.receipt=archive;
    if (capture_held(&h,dir,&selected,q,&r->observation,&after)!=DMS_REOPEN_OBSERVED_ONLY||
        !dms_research_same_observation(&expected,&after)||
        dms_read_scope_recovery_move_check(h.scope,h.path[h.count],1)!=DMS_SCOPE_STABLE_OBSERVED||
        !dms_directory_chain_matches(h.chain)) goto done;
    result=DMS_ARCHIVE_MOVED_ONLY;
    DMS_RX_TEST_POINT(DMS_RX_TEST_VERIFIED);
done:
    if (h.scope) {
        closed=r->native_succeeded?dms_read_scope_recovery_move_finish(h.scope,h.path[h.count],1,&r->scope):
            dms_read_scope_finish(h.scope,&r->scope);
        if (closed!=DMS_SCOPE_STABLE_OBSERVED) stable=0;
    }
    if (h.chain) {
        if (!dms_directory_chain_matches(h.chain)) stable=0;
        if (!dms_directory_chain_close(h.chain)) stable=0;
    }
    if (!stable) result=r->attempted?DMS_ARCHIVE_RECOVERY_REQUIRED:DMS_ARCHIVE_BINDING_HELD;
    if (result!=DMS_ARCHIVE_MOVED_ONLY&&
        (r->observation.status==DMS_REOPEN_OBSERVED_ONLY||r->observation.status==DMS_REOPEN_ARGUMENT))
        invalidate(&r->observation,r->attempted?DMS_REOPEN_CHANGED:DMS_REOPEN_BINDING_HELD);
    free(now);
    if (result==DMS_ARCHIVE_MOVED_ONLY) DMS_RX_TEST_POINT(DMS_RX_TEST_CLOSED);
    return result;
}
/* One simultaneous read-only scope for both generations. Old active,
   successor backup and successor active must be actually absent. The
   only shared streams are the current slot and the same basis. */
DmsResearchSuccessorStatus dms_research_successor_inspect(const char *dir,
    const DmsResearchReceiptNames *p,const char *archive,const DmsResearchReviewRequest *pq,
    const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *nq,DmsResearchSuccessorReport *r)
{
    HeldResearch h;
    DmsResearchSuccessorStreams s;
    DmsResearchReceiptNames prior_selected;
    DmsReadAccess *a=NULL;
    DmsResearchSuccessorStatus status=DMS_SUCCESSOR_BINDING_HELD;
    const char *extra[5];
    unsigned i,k;
    DmsReadScopeReport closed;
    if (!r) return DMS_SUCCESSOR_ARGUMENT;
    memset(r,0,sizeof(*r)); memset(&s,0,sizeof(s));
    if (!dir||!dms_research_successor_targets(p,archive,n)) return DMS_SUCCESSOR_ARGUMENT;
    prior_selected=*p; prior_selected.receipt=archive;
    if (!arguments(&prior_selected,pq)||!arguments(n,nq)) return DMS_SUCCESSOR_ARGUMENT;
    extra[0]=archive; extra[1]=n->stage; extra[2]=n->backup; extra[3]=n->receipt; extra[4]=n->restore;
    if (!acquire_many(&h,dir,p,-1,extra,n->restore?5U:4U)) goto done;
    a=dms_read_scope_access(h.scope);
    if (!dms_directory_chain_observe(h.chain,dir,&s.predecessor.directory)) goto done;
    s.prior_active_present=h.cache[DMS_REOPEN_RECEIPT]>=0;
    s.next_backup_present=h.cache[h.count+2U]>=0;
    s.next_receipt_present=h.cache[h.count+3U]>=0;
    if (s.prior_active_present||s.next_backup_present||s.next_receipt_present) goto done;
    for (i=0;i<h.count;++i) {
        k=i==DMS_REOPEN_RECEIPT?h.count:i;
        if (h.cache[k]<0) continue;
        s.predecessor.stream[i]=a->open(a->context,h.path[k]);
        if (!s.predecessor.stream[i]||!dms_win32_stream_info(s.predecessor.stream[i],&s.predecessor.metadata[i]))
            goto done;
    }
    if (h.cache[h.count+1U]>=0) {
        s.next_stage=a->open(a->context,h.path[h.count+1U]);
        if (!s.next_stage||!dms_win32_stream_info(s.next_stage,&s.stage_meta)) goto done;
    }
    if (n->restore&&h.cache[h.count+4U]>=0) {
        s.next_restore=a->open(a->context,h.path[h.count+4U]);
        if (!s.next_restore||!dms_win32_stream_info(s.next_restore,&s.restore_meta)) goto done;
    }
    status=dms_research_successor_streams(p,archive,pq,n,nq,&s,r);
done:
    if (a) {
        for (i=0;i<h.count;++i)
            if (s.predecessor.stream[i]&&a->close(a->context,s.predecessor.stream[i])) status=DMS_SUCCESSOR_CHANGED;
        if (s.next_stage&&a->close(a->context,s.next_stage)) status=DMS_SUCCESSOR_CHANGED;
        if (s.next_restore&&a->close(a->context,s.next_restore)) status=DMS_SUCCESSOR_CHANGED;
    }
    if (h.scope) {
        if (dms_read_scope_finish(h.scope,&closed)!=DMS_SCOPE_STABLE_OBSERVED) status=DMS_SUCCESSOR_BINDING_HELD;
        r->scope=closed;
    }
    if (h.chain) {
        if (!dms_directory_chain_matches(h.chain)) status=DMS_SUCCESSOR_BINDING_HELD;
        if (!dms_directory_chain_close(h.chain)) status=DMS_SUCCESSOR_BINDING_HELD;
    }
    if (status!=DMS_SUCCESSOR_REVIEWED_ONLY) {
        r->matched=0; memset(r->prospective,0,sizeof(r->prospective));
        memset(r->prior_wire,0,sizeof(r->prior_wire));
        memset(&r->prior_archive,0,sizeof(r->prior_archive));
        memset(r->prior_active,0,sizeof(r->prior_active));
        memset(r->archive,0,sizeof(r->archive));
        memset(r->next_active,0,sizeof(r->next_active));
        if ((status==DMS_SUCCESSOR_BINDING_HELD||status==DMS_SUCCESSOR_CHANGED)&&
            r->predecessor.status==DMS_REOPEN_OBSERVED_ONLY)
            invalidate(&r->predecessor,DMS_REOPEN_CHANGED);
    }
    return r->status=status;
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
