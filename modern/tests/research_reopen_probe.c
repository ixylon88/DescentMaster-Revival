#include "../platform/dms_research_reopen_internal.h"
#include "../platform/dms_research_confirm.h"
#include "../platform/dms_research_forward_internal.h"
#include "../platform/dms_research_archive_internal.h"
#include "../platform/dms_research_test_checkpoint.h"
#include <errno.h>
#include "../platform/dms_research_receipt_files.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef DMS_RESEARCH_TEST_CHECKPOINTS
static int armed_point;
void dms_research_test_checkpoint(DmsResearchTestPoint point)
{
    int release;
    if ((int)point!=armed_point) return;
    printf("checkpoint %d\n",(int)point);
    fflush(stdout);
    /* Parent must kill an alive child. EOF or an unexpected resume is
       a distinct failure, never an externally terminated test result. */
    if (scanf("%d",&release)!=1||release!=91) exit(77);
    exit(78);
}
#endif

static int fp(DmsResearchFingerprint *p,const char *size,const char *sha)
{
    char *end;
    p->size=strtoul(size,&end,10);
    if (*end||strlen(sha)!=64U) return 0;
    memcpy(p->sha256,sha,65U); return 1;
}
static void print_report(const DmsResearchReopenReport *r)
{
    printf("%d %d %d %d %d %d %d %d %u %d %u %u\n",(int)r->status,(int)r->state,
        (int)r->review_status,(int)r->observation[0],(int)r->observation[1],
        (int)r->observation[2],r->original_index,r->stage_index,r->matched,
        (int)r->scope.status,r->scope.opened,r->scope.missing);
}
static int route(void)
{
    DmsRecoveryObservation o[3];
    int i,j,k,old,stage,ok;
    for (i=0;i<5;++i) for (j=0;j<5;++j) for (k=0;k<5;++k) {
        o[0]=(DmsRecoveryObservation)i; o[1]=(DmsRecoveryObservation)j; o[2]=(DmsRecoveryObservation)k;
        old=stage=99;
        ok=dms_research_recovery_route(o,&old,&stage);
        printf("%d %d %d %d\n",ok,old,stage,(int)dms_activation_recovery_classify(ok,o[0],o[1],o[2]));
    }
    return 0;
}
static int streams(const char *dir,const DmsResearchReceiptNames *n,const DmsResearchReviewRequest *q,
    char **ids,DmsResearchReopenReport *report,DmsResearchObservationEvidence *evidence)
{
    DmsResearchRecoveryStreams f;
    const char *names[DMS_REOPEN_COUNT];
    char path[520];
    unsigned i,count=n->restore?6U:5U;
    long size;
    int ok=1;
    memset(&f,0,sizeof(f));
    f.directory.volume=9; f.directory.low=1;
    names[0]=n->original; names[1]=n->backup; names[2]=n->stage;
    names[3]=n->basis; names[4]=n->receipt; names[5]=n->restore;
    for (i=0;i<count;++i) {
        if (!strcmp(ids[i],"0")) continue;
        if (strlen(dir)+strlen(names[i])+2U>sizeof(path)) { ok=0; break; }
        strcpy(path,dir); strcat(path,"/"); strcat(path,names[i]);
        f.stream[i]=fopen(path,"rb");
        if (!f.stream[i]||fseek(f.stream[i],0L,SEEK_END)||(size=ftell(f.stream[i]))<0||
            fseek(f.stream[i],0L,SEEK_SET)) { ok=0; break; }
        f.metadata[i].id.volume=9;
        f.metadata[i].id.low=strtoul(ids[i],NULL,10);
        f.metadata[i].size_low=(unsigned long)size;
    }
    if (ok) dms_research_capture_streams(n,q,&f,report,evidence);
    for (i=0;i<count;++i) if (f.stream[i]&&fclose(f.stream[i])) ok=0;
    return ok;
}
/* Synthetic comparison tests exercise the witness contract, not an
   independently validated receipt or a native confirmation. */
static int model(void)
{
    DmsResearchObservationEvidence a,b;
    unsigned i,j,checks=0;
    int restore,layout;
    const int roles[3][3]={{1,0,2},{0,1,2},{2,1,0}};
    const char *names[6]={"slot.zip","slot.bak","next.tmp","basis.tsv","record.d1rx","history.zip"};
    for (restore=0;restore<2;++restore) for (layout=0;layout<3;++layout) {
        memset(&a,0,sizeof(a)); a.valid=1; a.matched=86; a.directory.volume=9; a.directory.low=1;
        a.state=(DmsRecoveryState)(layout+2);
        for (i=0;i<3U;++i) a.observation[i]=(DmsRecoveryObservation)roles[layout][i];
        if (!dms_research_recovery_route(a.observation,&a.original_index,&a.stage_index)) return 4;
        for (i=0;i<(restore?6U:5U);++i) {
            strcpy(a.leaf[i],names[i]);
            if (i<3U&&!roles[layout][i]) continue;
            a.present_mask|=1U<<i;
            a.object[i].id.volume=9; a.object[i].id.low=i+2U;
            a.object[i].size_low=100U+i;
            memset(a.object[i].sha256,(int)i+1,sizeof(a.object[i].sha256));
        }
        b=a;
        if (!dms_research_same_observation(&a,&b)||dms_research_same_observation(&a,&a)) return 5;
#define MUTATE(expr) do { b=a; expr; if (dms_research_same_observation(&a,&b)) return 6; ++checks; } while (0)
        MUTATE(b.valid=0);
        MUTATE(b.matched++);
        MUTATE(b.directory.volume++);
        MUTATE(b.directory.high++);
        MUTATE(b.directory.low++);
        MUTATE(b.state=DMS_REC_FOREIGN_SLOT);
        MUTATE(b.state=DMS_REC_INCONSISTENT);
        MUTATE(b.original_index=b.stage_index);
        MUTATE(b.stage_index=b.original_index);
        for (i=0;i<3U;++i) { MUTATE(b.observation[i]=DMS_REC_UNKNOWN); }
        for (i=0;i<6U;++i) {
            MUTATE(b.present_mask^=1U<<i);
            MUTATE(b.leaf[i][0]='X');
            MUTATE(memset(b.leaf[i],'X',sizeof(b.leaf[i])));
            if (!(a.present_mask&(1U<<i))) continue;
            MUTATE(b.object[i].id.volume++);
            MUTATE(b.object[i].id.high++);
            MUTATE(b.object[i].id.low++);
            MUTATE(b.object[i].size_high++);
            MUTATE(b.object[i].size_low++);
            for (j=0;j<32U;++j) { MUTATE(b.object[i].sha256[j]^=1); }
        }
        for (i=0;i<sizeof(a.wire);++i) { MUTATE(b.wire[i]^=1); }
#undef MUTATE
    }
    printf("6 %u\n",checks);
    return 0;
}
static int pair(const char *dir,const DmsResearchReceiptNames *n,DmsResearchReviewRequest *q,
    char **ids,int native,int forward)
{
    DmsResearchObservationEvidence a,b,predicted;
    DmsResearchReopenReport r;
    DmsResearchConfirmReport c;
    DmsResearchForwardReport move;
    DmsResearchForwardStatus moved;
    DmsResearchRecoveryOffer *offer=NULL;
    DmsResearchConfirmStatus status;
    DmsResearchReceiptNames second=*n;
    char digits[6][16],*p[6];
    int selected,variation,i;
    memset(&a,0,sizeof(a)); memset(&b,0,sizeof(b));
    memset(&r,0,sizeof(r)); memset(&c,0,sizeof(c));
    memset(&move,0,sizeof(move)); memset(&predicted,0,sizeof(predicted));
    if (native) {
        status=dms_research_recovery_offer(dir,n,q,&offer,&c);
        r=c.observation;
    } else {
        if (!streams(dir,n,q,ids,&r,&a)) return 7;
        status=r.status!=DMS_REOPEN_OBSERVED_ONLY?DMS_CONFIRM_OBSERVATION_HELD:
            dms_research_confirmable_state(r.state)?DMS_CONFIRM_OFFERED_ONLY:DMS_CONFIRM_STATE_HELD;
    }
    printf("%d %d %d\n",(int)status,(int)r.state,(int)r.status); fflush(stdout);
    if (native&&forward&&status==DMS_CONFIRM_OFFERED_ONLY)
        DMS_RX_TEST_POINT(DMS_RX_TEST_OFFER);
    if (scanf("%d %d",&selected,&variation)!=2) { dms_research_recovery_discard(&offer); return 8; }
    for (i=0;i<6;++i) {
        p[i]=digits[i];
        if (scanf("%15s",digits[i])!=1) { dms_research_recovery_discard(&offer); return 8; }
    }
    if (variation==1) q->original.sha256[0]=q->original.sha256[0]=='0'?'1':'0';
    if (variation==2) second.receipt="other.d1rx";
    if (forward) {
        if (native) {
            if (variation==3) dms_research_recovery_discard(&offer);
            moved=dms_research_recovery_forward(dir,&second,q,(DmsRecoveryState)selected,&offer,
                variation==4?NULL:&move);
            printf("%d %d %d %d %d\n",(int)moved,(int)move.before.state,(int)move.after.state,
                move.attempted,move.native_succeeded);
            if (offer||dms_research_recovery_forward(dir,n,q,(DmsRecoveryState)selected,&offer,&move)!=DMS_FORWARD_ARGUMENT)
                return 13;
        } else {
            /* The fixture driver, not this model/probe, moves files. */
            moved=DMS_FORWARD_ARGUMENT;
            if (status==DMS_CONFIRM_OFFERED_ONLY) {
                if (selected!=(int)a.state||!dms_research_forward_expected(&a,&predicted))
                    moved=DMS_FORWARD_STATE_HELD;
                else {
                    if (!streams(dir,&second,q,p,&r,&b)) return 14;
                    moved=r.status!=DMS_REOPEN_OBSERVED_ONLY?DMS_FORWARD_OBSERVATION_HELD:
                        dms_research_same_observation(&predicted,&b)?DMS_FORWARD_MOVED_ONLY:DMS_FORWARD_DIFFERENT;
                }
            }
            printf("%d %d\n",(int)moved,(int)r.state);
        }
        return 0;
    }
    if (native) {
        if (variation==3) { dms_research_recovery_discard(&offer); dms_research_recovery_discard(&offer); }
        status=dms_research_recovery_confirm(dir,&second,q,(DmsRecoveryState)selected,&offer,
            variation==4?NULL:&c);
        if (variation==4) memset(&c,0,sizeof(c));
        printf("%d %d %d\n",(int)status,(int)c.observation.state,(int)c.observation.status);
        if (offer||dms_research_recovery_confirm(dir,n,q,(DmsRecoveryState)selected,&offer,&c)!=DMS_CONFIRM_ARGUMENT)
            return 9;
    } else {
        if (status!=DMS_CONFIRM_OFFERED_ONLY) status=DMS_CONFIRM_ARGUMENT;
        else if (selected!=(int)a.state) status=DMS_CONFIRM_STATE_HELD;
        else {
            if (!streams(dir,&second,q,p,&r,&b)) return 10;
            status=r.status!=DMS_REOPEN_OBSERVED_ONLY?DMS_CONFIRM_OBSERVATION_HELD:
                dms_research_same_observation(&a,&b)?DMS_CONFIRM_CONFIRMED_ONLY:DMS_CONFIRM_DIFFERENT;
        }
        printf("%d %d %d\n",(int)status,(int)r.state,(int)r.status);
    }
    return 0;
}

static const char *archive_leaf="record.archived.d1rx";

/* Test-only fixture presence observations. Never used by native APIs. */
static int fixture_present(const char *dir,const char *name)
{
    char path[520];
    FILE *f;
    if (strlen(dir)+strlen(name)+2U>sizeof(path)) return -1;
    strcpy(path,dir); strcat(path,"/"); strcat(path,name);
    errno=0; f=fopen(path,"rb");
    if (!f) return errno==ENOENT?0:-1;
    return fclose(f)?-1:1;
}
static DmsResearchArchiveStatus model_archive(const char *dir,const DmsResearchReceiptNames *n,
    const char *archive,const DmsResearchReviewRequest *q,char **ids,DmsResearchArchiveReport *r,
    DmsResearchObservationEvidence *e)
{
    DmsResearchReceiptNames chosen=*n;
    int which;
    memset(r,0,sizeof(*r));
    if (e) memset(e,0,sizeof(*e));
    if (!dms_research_archive_targets(n,archive)) return r->status=DMS_ARCHIVE_ARGUMENT;
    which=dms_research_archive_choice(fixture_present(dir,n->receipt),fixture_present(dir,archive));
    if (!which) return r->status=DMS_ARCHIVE_BINDING_HELD;
    if (which==2) chosen.receipt=archive;
    if (!streams(dir,&chosen,q,ids,&r->observation,e)||
        r->observation.status!=DMS_REOPEN_OBSERVED_ONLY) return r->status=DMS_ARCHIVE_OBSERVATION_HELD;
    if (r->observation.state!=DMS_REC_STAGE_IN_SLOT) {
        r->observation.state=DMS_REC_UNVERIFIED; r->observation.matched=0;
        r->observation.status=DMS_REOPEN_BINDING_HELD;
        if (e) memset(e,0,sizeof(*e));
        return r->status=DMS_ARCHIVE_STATE_HELD;
    }
    return r->status=which==1?DMS_ARCHIVE_ACTIVE_COMPLETE:DMS_ARCHIVE_ARCHIVED_COMPLETE;
}
static void print_archive(const DmsResearchArchiveReport *r)
{
    printf("%d %d %d %d %d %u\n",(int)r->status,(int)r->observation.state,
        (int)r->observation.status,r->attempted,r->native_succeeded,r->observation.matched);
}
static int archive_pair(const char *dir,const DmsResearchReceiptNames *n,DmsResearchReviewRequest *q,
    char **ids,int native)
{
    DmsResearchArchiveOffer *offer=NULL;
    DmsResearchArchiveReport r;
    DmsResearchObservationEvidence a,b,predicted;
    DmsResearchArchiveStatus status;
    const char *destination=archive_leaf;
    int variation;
    memset(&a,0,sizeof(a)); memset(&b,0,sizeof(b));
    if (native) status=dms_research_archive_offer(dir,n,destination,q,&offer,&r);
    else status=model_archive(dir,n,destination,q,ids,&r,&a);
    print_archive(&r); fflush(stdout);
    if (native&&status==DMS_ARCHIVE_OFFERED_ONLY) DMS_RX_TEST_POINT(DMS_RX_TEST_OFFER);
    if (scanf("%d",&variation)!=1) { dms_research_archive_discard(&offer); return 20; }
    if (variation==1) destination="other.archived.d1rx";
    if (variation==2) q->original.sha256[0]=q->original.sha256[0]=='0'?'1':'0';
    if (native) {
        if (variation==3) { dms_research_archive_discard(&offer); dms_research_archive_discard(&offer); }
        status=dms_research_archive_move(dir,n,destination,q,&offer,variation==4?NULL:&r);
        if (variation==4) { memset(&r,0,sizeof(r)); r.status=status; }
        print_archive(&r);
        if (offer||dms_research_archive_move(dir,n,destination,q,&offer,&r)!=DMS_ARCHIVE_ARGUMENT) return 21;
    } else {
        memset(&r,0,sizeof(r));
        r.status=DMS_ARCHIVE_ARGUMENT;
        if (status==DMS_ARCHIVE_ACTIVE_COMPLETE) {
            if (!dms_research_archive_expected(&a,n,destination,&predicted)) r.status=DMS_ARCHIVE_STATE_HELD;
            else if (model_archive(dir,n,destination,q,ids,&r,&b)!=DMS_ARCHIVE_ARCHIVED_COMPLETE)
                r.status=DMS_ARCHIVE_OBSERVATION_HELD;
            else r.status=dms_research_same_observation(&predicted,&b)?DMS_ARCHIVE_MOVED_ONLY:DMS_ARCHIVE_DIFFERENT;
        }
        print_archive(&r);
    }
    return 0;
}
static int archive_matrix(void)
{
    DmsResearchReceiptNames n;
    DmsResearchObservationEvidence a,b,c;
    const char *names[]={"slot.zip","slot.bak","next.tmp","basis.tsv","record.d1rx","history.zip"};
    const char *invalid[]={"record.d1rx","RECORD.d1rx","../x.archived.d1rx","x/abc.archived.d1rx",
        "x.ARCHIVED.d1rx","x.archived.D1RX","x.archived.d1rx.","CON.archived.d1rx",
        "COM0.archived.d1rx","a:stream.archived.d1rx","a~1.archived.d1rx",""};
    int i,j,restore,layout;
    unsigned k,checks=0;
    for (i=-1;i<=2;++i) for (j=-1;j<=2;++j) {
        if (dms_research_archive_choice(i,j)!=(i==1&&j==0?1:i==0&&j==1?2:0)) return 22;
        ++checks;
    }
    n.original=names[0]; n.backup=names[1]; n.stage=names[2]; n.basis=names[3]; n.receipt=names[4];
    n.restore=NULL;
    if (!dms_research_archive_targets(&n,archive_leaf)) return 23;
    ++checks;
    for (k=0;k<sizeof(invalid)/sizeof(invalid[0]);++k) {
        if (dms_research_archive_targets(&n,invalid[k])) return 24;
        ++checks;
    }
    n.receipt="stale.ARCHIVED.d1rx";
    if (dms_research_archive_targets(&n,archive_leaf)||dms_research_active_receipt_targets(&n)||
        !dms_research_receipt_targets(&n)) return 25;
    ++checks; n.receipt=names[4];
    n.basis="RECORD.archived.d1rx";
    if (dms_research_archive_targets(&n,archive_leaf)) return 26;
    ++checks; n.basis=names[3];
    for (restore=0;restore<2;++restore) for (layout=0;layout<3;++layout) {
        int roles[3][3]={{1,0,2},{0,1,2},{2,1,0}};
        memset(&a,0,sizeof(a)); a.valid=1; a.matched=86; a.directory.volume=9; a.directory.low=1;
        a.state=(DmsRecoveryState)(layout+2); n.restore=restore?names[5]:NULL;
        for (i=0;i<3;++i) a.observation[i]=(DmsRecoveryObservation)roles[layout][i];
        if (!dms_research_recovery_route(a.observation,&a.original_index,&a.stage_index)) return 27;
        for (k=0;k<(restore?6U:5U);++k) {
            strcpy(a.leaf[k],names[k]); if (k<3U&&!roles[layout][k]) continue;
            a.present_mask|=1U<<k; a.object[k].id.volume=9; a.object[k].id.low=k+2U;
            a.object[k].size_low=100U+k;
        }
        if (dms_research_archive_expected(&a,&n,archive_leaf,&b)!=(layout==2)) return 28;
        ++checks;
        if (layout!=2) { if (b.valid) return 29; continue; }
        c=a; memset(c.leaf[4],0,sizeof(c.leaf[4])); strcpy(c.leaf[4],archive_leaf);
        if (!dms_research_same_observation(&b,&c)||dms_research_same_observation(&a,&b)) return 30;
        ++checks; c=a; strcpy(c.leaf[4],"different.d1rx");
        if (dms_research_archive_expected(&c,&n,archive_leaf,&b)) return 31;
        ++checks;
    }
    printf("%u\n",checks); return 0;
}

static int forward_route(void)
{
    int i,from,to,ok;
    DmsRecoveryState next;
    for (i=-1;i<8;++i) {
        from=to=99; next=DMS_REC_STAGE_IN_SLOT;
        ok=dms_research_forward_route((DmsRecoveryState)i,&from,&to,&next);
        printf("%d %d %d %d\n",ok,from,to,(int)next);
    }
    return 0;
}
#ifdef _WIN32
/* Native public binding-only comparison: synthetic files cannot mint
   a semantic offer. All handles are closed before the handshake. */
static int binding(const char *dir,DmsRecoveryScopeEvidence *out,DmsDirectoryChainEvidence *chain_out)
{
    const char *names[5]={"slot.zip","slot.bak","next.tmp","basis.tsv","record.d1rx"};
    char path[260];
    unsigned i;
    DmsDirectoryChainReport cr;
    DmsReadScopeReport sr;
    DmsDirectoryChain *chain=dms_directory_chain_open(dir,&cr);
    DmsReadScope *scope;
    DmsReadAccess *access;
    FILE *f;
    int ok=0;
    if (!chain) return 0;
    scope=dms_read_scope_create_recovery(0);
    if (!scope) goto done;
    access=dms_read_scope_access(scope);
    for (i=0;i<5U;++i) {
        if (strlen(dir)+strlen(names[i])+2U>sizeof(path)) goto done;
        strcpy(path,dir); strcat(path,"\\"); strcat(path,names[i]);
        errno=0; f=access->open(access->context,path);
        if (!f) { if (errno!=ENOENT) goto done; }
        else if (access->close(access->context,f)) goto done;
    }
    ok=dms_read_scope_recovery_evidence(scope,out)&&dms_directory_chain_evidence(chain,chain_out);
done:
    if (scope&&dms_read_scope_finish(scope,&sr)!=DMS_SCOPE_STABLE_OBSERVED) ok=0;
    if (!dms_directory_chain_matches(chain)) ok=0;
    if (!dms_directory_chain_close(chain)) ok=0;
    return ok;
}
static int binding_pair(const char *dir)
{
    DmsRecoveryScopeEvidence a,b;
    DmsDirectoryChainEvidence ca,cb;
    int go;
    if (!binding(dir,&a,&ca)) return 11;
    printf("1\n"); fflush(stdout);
    if (scanf("%d",&go)!=1||go!=1) return 12;
    if (!binding(dir,&b,&cb)) printf("0 0 0\n");
    else printf("1 %d %d\n",dms_read_scope_same_recovery_evidence(&a,&b),
        dms_directory_chain_same_evidence(&ca,&cb));
    return 0;
}
/* Public synthetic namespace-only experiment with the SAME single-operand
   scope and no-replace API. It does NOT fabricate a semantic offer. The
   first handshake is deliberately after handoff to test a late collision. */
#include "../platform/dms_rename_win32.h"
#include <io.h>
static int native_step(const char *dir,DmsRecoveryState state)
{
    const char *names[6]={"slot.zip","slot.bak","next.tmp","basis.tsv","record.d1rx","record.archived.d1rx"};
    char path[6][260];
    DmsDirectoryChainReport cr;
    DmsReadScopeReport sr;
    DmsDirectoryChain *chain=NULL;
    DmsReadScope *scope=NULL;
    DmsReadAccess *access;
    FILE *f,*operand=NULL;
    DWORD error=0;
    DmsRecoveryState next;
    int from,to,go,ok=0,moved=0,checked=0;
    unsigned i,count=5U;
    if (state==DMS_REC_STAGE_IN_SLOT) { from=4; to=5; count=6U; }
    else if (!dms_research_forward_route(state,&from,&to,&next)) return 15;
    for (i=0;i<count;++i) {
        if (strlen(dir)+strlen(names[i])+2U>sizeof(path[i])) return 15;
        strcpy(path[i],dir); strcat(path[i],"\\"); strcat(path[i],names[i]);
    }
    chain=dms_directory_chain_open(dir,&cr);
    if (!chain) goto done_step;
    scope=dms_read_scope_create_recovery_move(path[from],0);
    if (!scope) goto done_step;
    access=dms_read_scope_access(scope);
    for (i=0;i<count;++i) {
        errno=0; f=access->open(access->context,path[i]);
        if (!f) { if (errno!=ENOENT||(i!=(unsigned)to&&!(count==6U&&i==2U))) goto done_step; }
        else { if (access->close(access->context,f)||i==(unsigned)to||(count==6U&&i==2U)) goto done_step; }
    }
    if (!dms_read_scope_recovery_move_handoff(scope,&operand)||
        !dms_directory_chain_matches(chain)) goto done_step;
    printf("1\n"); fflush(stdout);
    if (scanf("%d",&go)!=1||go!=1) goto done_step;
    DMS_RX_TEST_POINT(DMS_RX_TEST_BEFORE_MOVE);
    moved=dms_win32_rename_no_replace((HANDLE)_get_osfhandle(_fileno(operand)),NULL,path[to],&error);
    DMS_RX_TEST_POINT(DMS_RX_TEST_AFTER_CALL);
    /* A second handshake permits deliberate reoccupation of the source
       only after a successful native move. */
    printf("%d\n",moved); fflush(stdout);
    if (scanf("%d",&go)!=1||go!=1) goto done_step;
    checked=moved&&dms_read_scope_recovery_move_check(scope,path[to],1)==DMS_SCOPE_STABLE_OBSERVED&&
        dms_directory_chain_matches(chain);
    if (checked) DMS_RX_TEST_POINT(DMS_RX_TEST_VERIFIED);
    ok=1;
done_step:
    if (scope) {
        DmsReadScopeStatus closed=moved?dms_read_scope_recovery_move_finish(scope,path[to],1,&sr):
            dms_read_scope_finish(scope,&sr);
        if (closed!=DMS_SCOPE_STABLE_OBSERVED) checked=0;
    }
    if (chain) {
        if (!dms_directory_chain_matches(chain)) checked=0;
        if (!dms_directory_chain_close(chain)) checked=0;
    }
    if (!ok) return 16;
    if (checked) DMS_RX_TEST_POINT(DMS_RX_TEST_CLOSED);
    printf("%d %lu\n",checked,(unsigned long)error);
    return 0;
}
#endif
int main(int argc,char **argv)
{
    DmsResearchReceiptNames n;
    DmsResearchReviewRequest q;
    DmsResearchReopenReport report;
    DmsResearchRecordReport record;
    unsigned i;
    if (argc==2&&!strcmp(argv[1],"route")) return route();
    if (argc==2&&!strcmp(argv[1],"model")) return model();
    if (argc==2&&!strcmp(argv[1],"forward-route")) return forward_route();
    if (argc==2&&!strcmp(argv[1],"archive-matrix")) return archive_matrix();
#ifdef _WIN32
    if (argc==3&&!strcmp(argv[1],"binding-pair")) return binding_pair(argv[2]);
    if (argc==4&&!strcmp(argv[1],"native-step")) return native_step(argv[2],(DmsRecoveryState)atoi(argv[3]));
#ifdef DMS_RESEARCH_TEST_CHECKPOINTS
    if (argc==5&&!strcmp(argv[1],"native-crash-step")) {
        armed_point=atoi(argv[4]);
        if (armed_point<2||armed_point>5) return 17;
        return native_step(argv[2],(DmsRecoveryState)atoi(argv[3]));
    }
    /* Extra point first, then the ordinary argument vector. Reuse its
       independent request parser and real production offer/action. */
    if (argc>=18&&(!strcmp(argv[1],"native-crash-forward")||!strcmp(argv[1],"native-crash-archive"))) {
        armed_point=atoi(argv[2]);
        if (armed_point<1||armed_point>5) return 17;
        argv[2]=argv[1]; ++argv; --argc;
    }
#endif
#endif
    if (argc<17) return 1;
    memset(&q,0,sizeof(q)); memset(&report,0,sizeof(report));
    n.original="slot.zip"; n.basis="basis.tsv"; n.stage="next.tmp";
    n.backup="slot.bak"; n.receipt="record.d1rx"; n.restore=atoi(argv[3])?"history.zip":NULL;
    q.operation=n.restore?2U:1U; q.count=(unsigned)atoi(argv[4]);
    if (q.count>2U||argc!=17+(int)q.count*4||
        !fp(&q.original,argv[11],argv[12])||!fp(&q.basis,argv[13],argv[14])||
        !fp(&q.restore,argv[15],argv[16])) return 2;
    for (i=0;i<q.count;++i) {
        q.edit[i].key=argv[17+4U*i]; q.edit[i].type=argv[18+4U*i];
        q.edit[i].expected_old=argv[19+4U*i]; q.edit[i].new_value=argv[20+4U*i];
    }
    if (!strcmp(argv[1],"model-pair")||!strcmp(argv[1],"native-pair"))
        return pair(argv[2],&n,&q,argv+5,!strcmp(argv[1],"native-pair"),0);
    if (!strcmp(argv[1],"model-forward")||!strcmp(argv[1],"native-forward"))
        return pair(argv[2],&n,&q,argv+5,!strcmp(argv[1],"native-forward"),1);
#if defined(_WIN32) && defined(DMS_RESEARCH_TEST_CHECKPOINTS)
    if (!strcmp(argv[1],"native-crash-forward")) return pair(argv[2],&n,&q,argv+5,1,1);
#endif
    if (!strcmp(argv[1],"archive-native-pair")||!strcmp(argv[1],"archive-model-pair")
#if defined(_WIN32) && defined(DMS_RESEARCH_TEST_CHECKPOINTS)
        ||!strcmp(argv[1],"native-crash-archive")
#endif
        ) return archive_pair(argv[2],&n,&q,argv+5,strcmp(argv[1],"archive-model-pair")!=0);
    if (!strcmp(argv[1],"archive-native")||!strcmp(argv[1],"archive-model")) {
        DmsResearchArchiveReport ar;
        if (!strcmp(argv[1],"archive-native")) dms_research_archive_inspect(argv[2],&n,archive_leaf,&q,&ar);
        else model_archive(argv[2],&n,archive_leaf,&q,argv+5,&ar,NULL);
        print_archive(&ar); return 0;
    }
    if (!strcmp(argv[1],"record-archived")) n.receipt=archive_leaf;
    if (!strcmp(argv[1],"recovery-archived")) {
        DmsResearchRecoveryOffer *off=NULL;
        DmsResearchConfirmReport cr;
        n.receipt=archive_leaf;
        printf("%d\n",(int)dms_research_recovery_offer(argv[2],&n,&q,&off,&cr));
        if (off) { dms_research_recovery_discard(&off); return 32; }
        return 0;
    }
    if (!strcmp(argv[1],"native")) dms_research_reopen_receipt(argv[2],&n,&q,&report);
    else if (!strcmp(argv[1],"record")||!strcmp(argv[1],"record-archived")) {
        dms_research_record_receipt(argv[2],&n,&q,&record);
        printf("%d %d %d %d %d %d\n",(int)record.status,(int)record.review_status,
            record.receipt_created,record.receipt_flushed,record.receipt_readback,record.rechecked);
        return 0;
    } else if (strcmp(argv[1],"streams")||!streams(argv[2],&n,&q,argv+5,&report,NULL)) return 3;
    print_report(&report); return 0;
}
