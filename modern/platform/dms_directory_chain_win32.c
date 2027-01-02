#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "dms_directory_chain_win32.h"

struct DmsDirectoryChain {
    char path[DMS_DIRECTORY_PATH_SIZE];
    DmsDirectoryPrefixes prefixes;
    HANDLE handle[DMS_DIRECTORY_PREFIX_LIMIT];
    BY_HANDLE_FILE_INFORMATION identity[DMS_DIRECTORY_PREFIX_LIMIT];
    size_t held;
};

static HANDLE open_directory(const char *path)
{
    /* Request actual directory-read access, without enumerating content.
       Do not share DELETE. Inspect the last component itself. */
    return CreateFileA(path, FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
}

static int ordinary_directory(HANDLE h, BY_HANDLE_FILE_INFORMATION *info)
{
    return h != INVALID_HANDLE_VALUE && GetFileType(h) == FILE_TYPE_DISK &&
        GetFileInformationByHandle(h, info) &&
        (info->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        !(info->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
        (info->nFileIndexHigh || info->nFileIndexLow);
}

static int same_id(const BY_HANDLE_FILE_INFORMATION *a,
                   const BY_HANDLE_FILE_INFORMATION *b)
{
    return a->dwVolumeSerialNumber == b->dwVolumeSerialNumber &&
           a->nFileIndexHigh == b->nFileIndexHigh &&
           a->nFileIndexLow == b->nFileIndexLow;
}

static void prefix(const DmsDirectoryChain *chain, size_t index,
                   char path[DMS_DIRECTORY_PATH_SIZE])
{
    size_t end = chain->prefixes.end[index];
    memcpy(path, chain->path, end);
    path[end] = '\0';
}

int dms_directory_chain_close(DmsDirectoryChain *chain)
{
    int ok = 1;
    if (!chain) return 0;
    while (chain->held) {
        --chain->held;
        if (!CloseHandle(chain->handle[chain->held])) ok = 0;
    }
    free(chain);
    return ok;
}

int dms_directory_chain_matches(const DmsDirectoryChain *chain)
{
    char path[DMS_DIRECTORY_PATH_SIZE];
    BY_HANDLE_FILE_INFORMATION actual;
    HANDLE named;
    size_t i;
    int ok;
    if (!chain || !chain->held || chain->held != chain->prefixes.count)
        return 0;
    for (i = 0U; i < chain->held; ++i) {
        if (!ordinary_directory(chain->handle[i], &actual) ||
            !same_id(&actual, &chain->identity[i])) return 0;
        prefix(chain, i, path);
        named = open_directory(path);
        if (named == INVALID_HANDLE_VALUE) return 0;
        ok = ordinary_directory(named, &actual) &&
             same_id(&actual, &chain->identity[i]);
        if (!CloseHandle(named) || !ok) return 0;
    }
    return 1;
}

int dms_directory_chain_observe(const DmsDirectoryChain *chain,
    const char *path, DmsReceiptId *id)
{
    const BY_HANDLE_FILE_INFORMATION *leaf;
    if (!id) return 0;
    memset(id, 0, sizeof(*id));
    if (!chain || !path || strcmp(path, chain->path) ||
        !dms_directory_chain_matches(chain)) return 0;
    leaf = &chain->identity[chain->held-1U];
    id->volume = leaf->dwVolumeSerialNumber;
    id->high = leaf->nFileIndexHigh;
    id->low = leaf->nFileIndexLow;
    return 1;
}

int dms_directory_chain_evidence(const DmsDirectoryChain *chain,
    DmsDirectoryChainEvidence *out)
{
    size_t i;
    if (!out) return 0;
    memset(out,0,sizeof(*out));
    if (!dms_directory_chain_matches(chain)) return 0;
    strcpy(out->path,chain->path);
    for (i=0;i<chain->held;++i) {
        out->id[i].volume=chain->identity[i].dwVolumeSerialNumber;
        out->id[i].high=chain->identity[i].nFileIndexHigh;
        out->id[i].low=chain->identity[i].nFileIndexLow;
    }
    out->count=chain->held;
    return 1;
}

int dms_directory_chain_same_evidence(const DmsDirectoryChainEvidence *a,
    const DmsDirectoryChainEvidence *b)
{
    size_t i;
    if (!a||!b||a==b||!a->count||a->count>DMS_DIRECTORY_PREFIX_LIMIT||
        a->count!=b->count||!memchr(a->path,0,sizeof(a->path))||
        !memchr(b->path,0,sizeof(b->path))||strcmp(a->path,b->path)) return 0;
    for (i=0;i<a->count;++i)
        if (a->id[i].volume!=b->id[i].volume||a->id[i].high!=b->id[i].high||
            a->id[i].low!=b->id[i].low) return 0;
    return 1;
}

DmsDirectoryChain *dms_directory_chain_open(const char *path,
    DmsDirectoryChainReport *report)
{
    DmsDirectoryPrefixes plan;
    DmsDirectoryChain *chain;
    char name[DMS_DIRECTORY_PATH_SIZE];
    size_t i, j;
    if (!report) return NULL;
    memset(report, 0, sizeof(*report));
    if (!dms_directory_prefixes(path, &plan)) return NULL;
    report->status = DMS_CHAIN_HELD;
    chain = (DmsDirectoryChain *)calloc(1U, sizeof(*chain));
    if (!chain) return NULL;
    strcpy(chain->path, path);
    chain->prefixes = plan;
    prefix(chain, 0U, name);
    if (GetDriveTypeA(name) != DRIVE_FIXED) goto held;
    for (i = 0U; i < plan.count; ++i) {
        prefix(chain, i, name);
        chain->handle[i] = open_directory(name);
        if (chain->handle[i] == INVALID_HANDLE_VALUE) goto held;
        ++chain->held; /* also close the last handle if its check fails */
        if (!ordinary_directory(chain->handle[i], &chain->identity[i]) ||
            chain->identity[i].dwVolumeSerialNumber != chain->identity[0].dwVolumeSerialNumber)
            goto held;
        for (j = 0U; j < i; ++j)
            if (same_id(&chain->identity[i], &chain->identity[j])) goto held;
        ++report->acquired;
    }
    if (!dms_directory_chain_matches(chain)) goto held;
    report->status = DMS_CHAIN_OBSERVED;
    return chain;
held:
    (void)dms_directory_chain_close(chain);
    return NULL;
}
