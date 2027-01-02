#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "dms_research_files_internal.h"
#include "dms_read_scope_stage_internal.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include "dms_directory_chain_win32.h"
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#define RESEARCH_PATH_MAX 260U
#define RESEARCH_LEAF_MAX 64U

struct DmsResearchFiles {
    DmsReadScope *scope;
    DmsResearchPrepareReport *report;
    char directory[RESEARCH_PATH_MAX];
    char key[4][RESEARCH_PATH_MAX];
    int held,review,has_restore;
#ifdef _WIN32
    DmsDirectoryChain *chain;
#else
    int dirfd;
    struct stat identity;
#endif
};

static int alnum_ascii(unsigned char c)
{
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9');
}
static int lower_ascii(int c)
{
    return c>='A'&&c<='Z' ? c-'A'+'a' : c;
}
static int equal_folded(const char *a,const char *b)
{
    while (*a&&*b&&lower_ascii((unsigned char)*a)==lower_ascii((unsigned char)*b)) { ++a; ++b; }
    return *a==*b;
}
static int leaf(const char *name)
{
    size_t i,n,k=0;
    char stem[RESEARCH_LEAF_MAX+1U];
    if (!name) return 0;
    n=strlen(name);
    if (!n||n>RESEARCH_LEAF_MAX||!alnum_ascii((unsigned char)name[0])||
        !alnum_ascii((unsigned char)name[n-1U])) return 0;
    for (i=0;i<n;++i) {
        unsigned char c=(unsigned char)name[i];
        if (!alnum_ascii(c)&&c!='-'&&c!='_'&&c!='.') return 0;
    }
    while (name[k]&&name[k]!='.') { stem[k]=(char)lower_ascii((unsigned char)name[k]); ++k; }
    stem[k]='\0';
    if (!strcmp(stem,"con")||!strcmp(stem,"prn")||!strcmp(stem,"aux")||!strcmp(stem,"nul")||
        (k==4U&&(!memcmp(stem,"com",3U)||!memcmp(stem,"lpt",3U))&&
         stem[3]>='0'&&stem[3]<='9')) return 0;
    return 1;
}
int dms_research_leaf_names(const char *source,const char *basis,const char *stage)
{
    size_t n;
    if (!leaf(source)||!leaf(basis)||!leaf(stage)) return 0;
    n=strlen(stage);
    return n>4U&&!strcmp(stage+n-4U,".tmp")&&!equal_folded(source,basis)&&
        !equal_folded(source,stage)&&!equal_folded(basis,stage);
}

#ifndef _WIN32
/* Follow no symlinks at any component. The returned descriptor pins the
   selected directory, so no later file creation uses the absolute path.
   Re-walk at checkpoints to detect a persistently moved/rebound path. */
static int open_directory(const char *path)
{
    int fd,next;
    const char *start,*end;
    char part[RESEARCH_PATH_MAX];
    size_t n;
    if (!path||path[0]!='/'||!path[1]) return -1;
    fd=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if (fd<0) return -1;
    start=path+1;
    for (;;) {
        end=strchr(start,'/');
        n=end?(size_t)(end-start):strlen(start);
        if (!n||n>=sizeof part||(n==1U&&start[0]=='.')||
            (n==2U&&start[0]=='.'&&start[1]=='.')) { close(fd); return -1; }
        memcpy(part,start,n); part[n]='\0';
        next=openat(fd,part,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
        if (close(fd)!=0) { if (next>=0) close(next); return -1; }
        if (next<0) return -1;
        fd=next;
        if (!end) return fd;
        start=end+1;
    }
}
static int private_info(int fd,struct stat *info)
{
    return fstat(fd,info)==0&&S_ISDIR(info->st_mode)&&info->st_uid==geteuid()&&
        (info->st_mode&0777)==0700;
}
static int same_dir(const struct stat *a,const struct stat *b)
{
    return a->st_dev==b->st_dev&&a->st_ino==b->st_ino;
}
#endif

static int directory_matches(DmsResearchFiles *f)
{
#ifdef _WIN32
    return dms_directory_chain_matches(f->chain);
#else
    struct stat live,named;
    int fd,ok;
    if (!private_info(f->dirfd,&live)||!same_dir(&f->identity,&live)) return 0;
    fd=open_directory(f->directory);
    if (fd<0) return 0;
    ok=private_info(fd,&named)&&same_dir(&f->identity,&named);
    return close(fd)==0&&ok;
#endif
}
static int directory_open(DmsResearchFiles *f)
{
#ifdef _WIN32
    DmsDirectoryChainReport report;
    f->chain=dms_directory_chain_open(f->directory,&report);
    return f->chain!=NULL;
#else
    f->dirfd=open_directory(f->directory);
    return f->dirfd>=0&&private_info(f->dirfd,&f->identity);
#endif
}
static int directory_close(DmsResearchFiles *f)
{
#ifdef _WIN32
    return !f->chain||dms_directory_chain_close(f->chain);
#else
    return f->dirfd<0||close(f->dirfd)==0;
#endif
}
static int key(DmsResearchFiles *f,unsigned index,const char *name)
{
#ifdef _WIN32
    size_t n=strlen(f->directory),m=strlen(name);
    if (n+m+2U>sizeof f->key[index]) return 0;
    strcpy(f->key[index],f->directory);
    if (f->directory[n-1U]!='\\') { f->key[index][n]='\\'; ++n; }
    strcpy(f->key[index]+n,name);
#else
    strcpy(f->key[index],name);
#endif
    return 1;
}

int dms_research_files_check(DmsResearchFiles *f)
{
    if (!f||f->held) return 0;
    if (!directory_matches(f)||dms_read_scope_check(f->scope)!=DMS_SCOPE_STABLE_OBSERVED) {
        f->held=1; return 0;
    }
    return 1;
}
#ifdef _WIN32
int dms_research_files_directory_id(DmsResearchFiles *f,const char *directory,DmsReceiptId *id)
{
    return f&&f->review&&!f->held&&dms_directory_chain_observe(f->chain,directory,id);
}
#endif
FILE *dms_research_files_borrow(DmsResearchFiles *f,DmsResearchFileRole role)
{
    DmsReadAccess *a;
    FILE *stream;
    if (!f||f->held||role<DMS_RESEARCH_FILE_SOURCE||role>DMS_RESEARCH_FILE_RESTORE||
        (role==DMS_RESEARCH_FILE_RESTORE&&!f->has_restore)||
        (role==DMS_RESEARCH_FILE_STAGE&&!f->review&&!f->report->stage_sealed)) return NULL;
    a=dms_read_scope_access(f->scope);
    stream=a->open(a->context,f->key[(unsigned)role]);
    if (!stream) f->held=1;
    return stream;
}
int dms_research_files_release(DmsResearchFiles *f,FILE *stream)
{
    DmsReadAccess *a;
    if (!f||!stream) return 0;
    a=dms_read_scope_access(f->scope);
    if (a->close(a->context,stream)!=0) { f->held=1; return 0; }
    return 1;
}
FILE *dms_research_files_begin(DmsResearchFiles *f)
{
    FILE *writer;
    if (!f||f->review||f->report->stage_created||!dms_research_files_check(f)) return NULL;
    writer=dms_read_scope_stage_begin(f->scope,f->key[2],&f->report->stage_created);
    if (!writer) f->held=1;
    return writer;
}
int dms_research_files_seal(DmsResearchFiles *f,FILE *writer)
{
    if (!f||f->review||f->held||!writer||!dms_read_scope_stage_seal(f->scope,writer)) {
        if (f) f->held=1;
        return 0;
    }
    f->report->stage_sealed=1;
    return dms_research_files_check(f);
}
int dms_research_files_finish(DmsResearchFiles *f)
{
    int ok;
    if (!f) return 0;
    ok=!f->held&&directory_matches(f);
    if (dms_read_scope_finish(f->scope,&f->report->scope)!=DMS_SCOPE_STABLE_OBSERVED) ok=0;
    if (!directory_matches(f)) ok=0;
    if (!directory_close(f)) ok=0;
    free(f);
    return ok;
}
static DmsResearchFiles *open_files(const char *directory,const char *source,
    const char *basis,const char *stage,const char *restore,int review,DmsResearchPrepareReport *report)
{
    DmsResearchFiles *f;
    FILE *stream;
    unsigned i,count=review?(restore?4U:3U):2U;
    int fd=-1,ok=1;
    if (!report||!directory||!*directory||strlen(directory)>=RESEARCH_PATH_MAX||
        !dms_research_leaf_names(source,basis,stage)||
        (restore&&(!review||!leaf(restore)||equal_folded(restore,source)||
                   equal_folded(restore,basis)||equal_folded(restore,stage)))) return NULL;
    f=(DmsResearchFiles *)calloc(1U,sizeof(*f));
    if (!f) return NULL;
    f->report=report; f->review=review; f->has_restore=restore!=NULL;
#ifndef _WIN32
    f->dirfd=-1;
#endif
    strcpy(f->directory,directory);
    if (!directory_open(f)||!key(f,0U,source)||!key(f,1U,basis)||!key(f,2U,stage)||
        (restore&&!key(f,3U,restore))) goto fail;
#ifndef _WIN32
    fd=f->dirfd;
#endif
    f->scope=review?dms_read_scope_create_research_review(fd,f->has_restore):
        dms_read_scope_create_research(f->key[2],fd);
    if (!f->scope) goto fail;
    report->directory_observed=1;
    /* All bindings are acquired before any interpretation; releasing a
       borrow does not close its native handle. */
    for (i=0;i<count;++i) {
        stream=dms_research_files_borrow(f,(DmsResearchFileRole)i);
        if (!stream||!dms_research_files_release(f,stream)) { ok=0; break; }
    }
    if (ok&&dms_research_files_check(f)) return f;
    (void)dms_research_files_finish(f);
    return NULL;
fail:
    (void)directory_close(f);
    free(f);
    return NULL;
}
DmsResearchFiles *dms_research_files_open(const char *directory,const char *source,
    const char *basis,const char *stage,DmsResearchPrepareReport *report)
{
    return open_files(directory,source,basis,stage,NULL,0,report);
}
DmsResearchFiles *dms_research_files_open_review(const char *directory,const char *source,
    const char *basis,const char *stage,const char *restore,DmsResearchPrepareReport *report)
{
    return open_files(directory,source,basis,stage,restore,1,report);
}
static int sink(void *context,const char *bytes,unsigned size)
{
    return fwrite(bytes,1U,size,(FILE *)context)==size;
}
static int release_pair(DmsResearchFiles *f,FILE **a,FILE **b)
{
    int ok=1;
    if (*a&&!dms_research_files_release(f,*a)) ok=0;
    if (*b&&!dms_research_files_release(f,*b)) ok=0;
    *a=*b=NULL;
    return ok;
}
DmsResearchPrepareStatus dms_research_prepare(const char *directory,
    const char *source,const char *basis,const char *stage,
    const DmsResearchEditRequest *requests,unsigned count,DmsResearchPrepareReport *out)
{
    DmsResearchFiles *f;
    DmsResearchCandidate *candidate=NULL;
    DmsResearchEditPlan *plan=NULL;
    DmsResearchStageInfo receipt;
    DmsResearchEnvelope final_source;
    const DmsResearchDeltaInfo *original;
    FILE *a=NULL,*b=NULL,*writer;
    if (!out) return DMS_RESEARCH_PREPARE_ARGUMENT;
    memset(out,0,sizeof(*out));
    if (!directory||!*directory||strlen(directory)>=RESEARCH_PATH_MAX||
        !dms_research_leaf_names(source,basis,stage)||!requests||!count||count>2U)
        return out->status;
    out->status=DMS_RESEARCH_PREPARE_BINDING_HELD;
    f=dms_research_files_open(directory,source,basis,stage,out);
    if (!f) return out->status;
    a=dms_research_files_borrow(f,DMS_RESEARCH_FILE_SOURCE);
    b=dms_research_files_borrow(f,DMS_RESEARCH_FILE_BASIS);
    if (!a||!b) goto done;
    out->status=DMS_RESEARCH_PREPARE_SOURCE_HELD;
    out->source_checked=1;
    out->source_status=dms_research_build_candidate(a,b,&candidate);
    if (!release_pair(f,&a,&b)||out->source_status!=DMS_DELTA_CANDIDATE_ONLY) goto done;
    out->status=DMS_RESEARCH_PREPARE_PLAN_HELD;
    out->plan_checked=1;
    out->plan_status=dms_research_make_edit_plan(candidate,requests,count,&plan);
    if (out->plan_status!=DMS_EDIT_PLAN_ONLY) goto done;
    if (!dms_research_files_check(f)) goto done;
    out->status=DMS_RESEARCH_PREPARE_CREATE_HELD;
    writer=dms_research_files_begin(f);
    if (!writer) goto done;
    out->status=DMS_RESEARCH_PREPARE_WRITE_HELD;
    a=dms_research_files_borrow(f,DMS_RESEARCH_FILE_SOURCE);
    b=dms_research_files_borrow(f,DMS_RESEARCH_FILE_BASIS);
    if (!a||!b) goto done;
    out->write_checked=1;
    out->write_status=dms_research_stage_plan(plan,a,b,sink,writer,&receipt);
    if (!release_pair(f,&a,&b)||out->write_status!=DMS_STAGE_STAGED_ONLY) goto done;
    out->status=DMS_RESEARCH_PREPARE_SEAL_HELD;
    if (!dms_research_files_seal(f,writer)) goto done;
    out->status=DMS_RESEARCH_PREPARE_READBACK_HELD;
    a=dms_research_files_borrow(f,DMS_RESEARCH_FILE_STAGE);
    b=dms_research_files_borrow(f,DMS_RESEARCH_FILE_BASIS);
    if (!a||!b) goto done;
    out->readback_checked=1;
    out->readback_status=dms_research_verify_stage(plan,a,b,&receipt,&out->matched);
    if (!release_pair(f,&a,&b)||out->readback_status!=DMS_STAGE_VERIFIED_STAGE) goto done;
    /* Final source content reauthentication, not just metadata.
       The plan identifies the original canonical delta and basis. */
    out->status=DMS_RESEARCH_PREPARE_BINDING_HELD;
    a=dms_research_files_borrow(f,DMS_RESEARCH_FILE_SOURCE);
    b=dms_research_files_borrow(f,DMS_RESEARCH_FILE_BASIS);
    original=dms_research_edit_plan_source_info(plan);
    if (!a||!b||!original||
        dms_research_check_envelope(a,b,&final_source)!=DMS_RESEARCH_ENVELOPE_ONLY||
        final_source.profile!=original->envelope.profile||
        final_source.delta_size!=original->envelope.delta_size||
        strcmp(final_source.anchor,original->envelope.anchor)||
        strcmp(final_source.basis_sha256,original->envelope.basis_sha256)||
        strcmp(final_source.delta_sha256,original->envelope.delta_sha256)) goto done;
    if (!release_pair(f,&a,&b)) goto done;
    out->source_rechecked=1;
    out->status=DMS_RESEARCH_PREPARE_REVIEWED;
done:
    (void)release_pair(f,&a,&b);
    dms_research_free_edit_plan(plan);
    dms_research_free_candidate(candidate);
    /* Preserve the explicit failing phase, but never expose REVIEWED
       if the final observations or handle cleanup failed. */
    if (!dms_research_files_finish(f)&&out->status==DMS_RESEARCH_PREPARE_REVIEWED)
        out->status=DMS_RESEARCH_PREPARE_BINDING_HELD;
    return out->status;
}
