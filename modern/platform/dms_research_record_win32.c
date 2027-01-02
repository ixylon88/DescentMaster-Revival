#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "dms_research_record_win32_internal.h"
#include "dms_directory_prefixes.h"
#include <stdlib.h>
#include <string.h>

struct DmsResearchRecordWriter {
    HANDLE handle;
    DmsResearchFiles *files;
    char directory[DMS_DIRECTORY_PATH_SIZE],backup[DMS_DIRECTORY_PATH_SIZE],
         target[DMS_DIRECTORY_PATH_SIZE];
    DmsReceiptId parent,identity;
    unsigned char wire[DMS_RESEARCH_RECEIPT_SIZE];
};

static int join(char *out,const char *dir,const char *leaf)
{
    size_t n=strlen(dir),m=strlen(leaf);
    if (!n||n+m+2U>DMS_DIRECTORY_PATH_SIZE) return 0;
    strcpy(out,dir);
    if (out[n-1U]!='\\') out[n++]='\\';
    strcpy(out+n,leaf);
    return 1;
}
static HANDLE observe(const char *path)
{
    return CreateFileA(path,FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,NULL);
}
static int absent(const char *path)
{
    HANDLE h=observe(path);
    if (h==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND;
    CloseHandle(h);
    return 0;
}
int dms_research_record_absent(DmsResearchFiles *f,const char *dir,
    const DmsResearchReceiptNames *n)
{
    char backup[DMS_DIRECTORY_PATH_SIZE],target[DMS_DIRECTORY_PATH_SIZE];
    DmsReceiptId id;
    return f&&dir&&dms_research_active_receipt_targets(n)&&
        dms_research_files_check(f)&&dms_research_files_directory_id(f,dir,&id)&&
        join(backup,dir,n->backup)&&join(target,dir,n->receipt)&&
        absent(backup)&&absent(target);
}
static int information(HANDLE h,DmsReceiptId *id)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (h==INVALID_HANDLE_VALUE||GetFileType(h)!=FILE_TYPE_DISK||
        !GetFileInformationByHandle(h,&info)||info.nNumberOfLinks!=1||
        (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))||
        (!info.nFileIndexHigh&&!info.nFileIndexLow)||info.nFileSizeHigh||
        info.nFileSizeLow!=DMS_RESEARCH_RECEIPT_SIZE) return 0;
    id->volume=info.dwVolumeSerialNumber;
    id->high=info.nFileIndexHigh;
    id->low=info.nFileIndexLow;
    return 1;
}
static int distinct(const DmsResearchReceipt *r,const DmsReceiptId *id)
{
    return id->volume==r->pair.directory.volume&&
        !dms_receipt_id_equal(id,&r->pair.directory)&&
        !dms_receipt_id_equal(id,&r->pair.original.id)&&
        !dms_receipt_id_equal(id,&r->pair.stage.id)&&
        !dms_receipt_id_equal(id,&r->basis.id)&&
        (r->pair.operation!=2U||!dms_receipt_id_equal(id,&r->restore.id));
}
static int named(DmsResearchRecordWriter *w)
{
    HANDLE h;
    DmsReceiptId id;
    int ok;
    h=observe(w->target);
    if (h==INVALID_HANDLE_VALUE) return 0;
    ok=information(h,&id)&&dms_receipt_id_equal(&id,&w->identity);
    return CloseHandle(h)&&ok;
}
int dms_research_record_check(DmsResearchRecordWriter *w)
{
    DmsReceiptId id;
    DmsResearchReceipt decoded;
    unsigned char bytes[DMS_RESEARCH_RECEIPT_SIZE],canonical[DMS_RESEARCH_RECEIPT_SIZE],extra;
    DWORD got;
    LARGE_INTEGER zero;
    zero.QuadPart=0;
    if (!w||!dms_research_files_check(w->files)||
        !dms_research_files_directory_id(w->files,w->directory,&id)||
        !dms_receipt_id_equal(&id,&w->parent)||!absent(w->backup)||
        !information(w->handle,&id)||!dms_receipt_id_equal(&id,&w->identity)||
        !named(w)||!SetFilePointerEx(w->handle,zero,NULL,FILE_BEGIN)||
        !ReadFile(w->handle,bytes,(DWORD)sizeof(bytes),&got,NULL)||got!=sizeof(bytes)||
        !ReadFile(w->handle,&extra,1U,&got,NULL)||got||
        memcmp(bytes,w->wire,sizeof(bytes))||
        !dms_research_receipt_decode(bytes,sizeof(bytes),&decoded)||
        !dms_research_receipt_encode(&decoded,canonical,sizeof(canonical))||
        memcmp(bytes,canonical,sizeof(bytes))||
        !information(w->handle,&id)||!dms_receipt_id_equal(&id,&w->identity)||
        !named(w)||!absent(w->backup)||!dms_research_files_check(w->files)) return 0;
    return 1;
}
int dms_research_record_close(DmsResearchRecordWriter *w)
{
    int ok;
    if (!w) return 0;
    ok=CloseHandle(w->handle)!=0;
    free(w);
    return ok;
}
DmsResearchRecordWriter *dms_research_record_begin(DmsResearchFiles *f,
    const char *dir,const DmsResearchReceiptNames *n,const DmsResearchReceipt *r,
    DmsResearchRecordReport *report)
{
    DmsResearchRecordWriter *w;
    DWORD wrote;
    if (!r||!report||!dms_research_record_absent(f,dir,n)) return NULL;
    w=(DmsResearchRecordWriter *)calloc(1,sizeof(*w));
    if (!w) return NULL;
    w->files=f;
    if (!dms_research_receipt_encode(r,w->wire,sizeof(w->wire))||
        strcmp(n->original,r->pair.leaf[0])||strcmp(n->backup,r->pair.leaf[1])||
        strcmp(n->stage,r->pair.leaf[2])||strcmp(n->basis,r->basis_leaf)||
        (n->restore?strcmp(n->restore,r->restore_leaf):r->restore_leaf[0])||
        !dms_research_files_directory_id(f,dir,&w->parent)||
        !dms_receipt_id_equal(&w->parent,&r->pair.directory)||
        !join(w->backup,dir,n->backup)||!join(w->target,dir,n->receipt)) {
        free(w); return NULL;
    }
    strcpy(w->directory,dir);
    w->handle=CreateFileA(w->target,GENERIC_READ|GENERIC_WRITE,0,NULL,CREATE_NEW,
                          FILE_ATTRIBUTE_NORMAL,NULL);
    if (w->handle==INVALID_HANDLE_VALUE) { free(w); return NULL; }
    report->receipt_created=1;
    if (!WriteFile(w->handle,w->wire,(DWORD)sizeof(w->wire),&wrote,NULL)||
        wrote!=sizeof(w->wire)||!FlushFileBuffers(w->handle)) goto held;
    report->receipt_flushed=1;
    if (!information(w->handle,&w->identity)||!distinct(r,&w->identity)||
        !dms_research_record_check(w)) goto held;
    report->receipt_identity=w->identity;
    report->receipt_readback=1;
    return w;
held:
    dms_research_record_close(w);
    return NULL;
}
