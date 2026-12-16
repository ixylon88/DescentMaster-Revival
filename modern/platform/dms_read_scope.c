#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "dms_read_scope.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
typedef BY_HANDLE_FILE_INFORMATION FileInfo;

static int missing_error(DWORD error)
{
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
}

static HANDLE open_native(const char *path)
{
    return CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static int info_native(HANDLE h, FileInfo *info)
{
    return GetFileType(h) == FILE_TYPE_DISK &&
        GetFileInformationByHandle(h, info) &&
        !(info->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        (info->nFileIndexHigh || info->nFileIndexLow);
}

static FILE *open_file(const char *path, FileInfo *info)
{
    HANDLE h = open_native(path);
    int fd;
    FILE *f;
    if (h == INVALID_HANDLE_VALUE) {
        errno = missing_error(GetLastError()) ? ENOENT : EACCES;
        return NULL;
    }
    if (!info_native(h, info)) {
        CloseHandle(h);
        errno = EACCES;
        return NULL;
    }
    fd = _open_osfhandle((intptr_t)h, _O_RDONLY | _O_BINARY);
    if (fd < 0) {
        CloseHandle(h);
        errno = EACCES;
        return NULL;
    }
    f = _fdopen(fd, "rb");
    if (!f) {
        _close(fd);
        errno = EACCES;
    }
    return f;
}

static int current_info(FILE *f, FileInfo *info)
{
    return info_native((HANDLE)_get_osfhandle(_fileno(f)), info);
}

/* A metadata-only verification open, never used for parser reads. */
static int path_info(const char *path, FileInfo *info)
{
    HANDLE h = open_native(path);
    int ok;
    if (h == INVALID_HANDLE_VALUE)
        return missing_error(GetLastError()) ? 0 : -1;
    ok = info_native(h, info);
    if (!CloseHandle(h)) ok = 0;
    return ok ? 1 : -1;
}

static int same_file(const FileInfo *a, const FileInfo *b)
{
    return a->dwVolumeSerialNumber == b->dwVolumeSerialNumber &&
        a->nFileIndexHigh == b->nFileIndexHigh &&
        a->nFileIndexLow == b->nFileIndexLow;
}

static int same_info(const FileInfo *a, const FileInfo *b)
{
    return same_file(a, b) && a->nFileSizeHigh == b->nFileSizeHigh &&
        a->nFileSizeLow == b->nFileSizeLow &&
        CompareFileTime(&a->ftLastWriteTime, &b->ftLastWriteTime) == 0 &&
        CompareFileTime(&a->ftCreationTime, &b->ftCreationTime) == 0 &&
        a->nNumberOfLinks == b->nNumberOfLinks;
}
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct stat FileInfo;

static FILE *open_file(const char *path, FileInfo *info)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    FILE *f;
    if (fd < 0) return NULL;
    if (fstat(fd, info) != 0 || !S_ISREG(info->st_mode)) {
        close(fd);
        errno = EACCES;
        return NULL;
    }
    f = fdopen(fd, "rb");
    if (!f) {
        close(fd);
        errno = EACCES;
    }
    return f;
}
static int current_info(FILE *f, FileInfo *info)
{
    return fstat(fileno(f), info) == 0 && S_ISREG(info->st_mode);
}
static int path_info(const char *path, FileInfo *info)
{
    if (stat(path, info) != 0) return errno == ENOENT ? 0 : -1;
    return S_ISREG(info->st_mode) ? 1 : -1;
}
static int same_file(const FileInfo *a, const FileInfo *b)
{
    return a->st_dev == b->st_dev && a->st_ino == b->st_ino;
}
static int same_info(const FileInfo *a, const FileInfo *b)
{
    return same_file(a, b) && a->st_size == b->st_size &&
        a->st_mtim.tv_sec == b->st_mtim.tv_sec && a->st_mtim.tv_nsec == b->st_mtim.tv_nsec &&
        a->st_ctim.tv_sec == b->st_ctim.tv_sec && a->st_ctim.tv_nsec == b->st_ctim.tv_nsec &&
        a->st_nlink == b->st_nlink;
}
#endif

/* At most two saves, MSN, loose RDL, mission HOG, base HOG, PIG.
   One extra slot; never silently evict a binding. */
#define SCOPE_CAPACITY 8U

typedef struct ScopeEntry {
    char *path;
    FILE *stream; /* NULL denotes a recorded ENOENT */
    FileInfo initial;
    int borrowed;
} ScopeEntry;

struct DmsReadScope {
    DmsReadAccess access;
    DmsReadScopeReport report;
    ScopeEntry entries[SCOPE_CAPACITY];
    unsigned int count;
};

static FILE *hold(DmsReadScope *s, DmsReadScopeStatus status)
{
    if (s->report.status == DMS_SCOPE_UNCHECKED) s->report.status = status;
    errno = EACCES;
    return NULL;
}

static FILE *borrow(void *context, const char *path)
{
    DmsReadScope *s = (DmsReadScope *)context;
    ScopeEntry *e;
    unsigned int i;
    if (s->report.status != DMS_SCOPE_UNCHECKED) return hold(s, s->report.status);
    if (!path || !*path) return hold(s, DMS_SCOPE_ARGUMENT);
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        if (strcmp(e->path, path)) continue;
        if (!e->stream) {
            errno = ENOENT;
            return NULL;
        }
        if (e->borrowed) return hold(s, DMS_SCOPE_BUSY);
        clearerr(e->stream);
        if (fseek(e->stream, 0L, SEEK_SET) != 0) return hold(s, DMS_SCOPE_IO);
        ++s->report.reused;
        e->borrowed = 1;
        return e->stream;
    }
    if (s->count == SCOPE_CAPACITY) return hold(s, DMS_SCOPE_CAPACITY);
    e = &s->entries[s->count];
    e->path = (char *)malloc(strlen(path) + 1U);
    if (!e->path) return hold(s, DMS_SCOPE_IO);
    strcpy(e->path, path);
    e->stream = open_file(path, &e->initial);
    if (!e->stream && errno != ENOENT) {
        free(e->path);
        return hold(s, DMS_SCOPE_IO);
    }
    ++s->count;
    if (!e->stream) {
        ++s->report.missing;
        errno = ENOENT;
        return NULL;
    }
    ++s->report.opened;
    for (i = 0U; i + 1U < s->count; ++i) {
        if (s->entries[i].stream && same_file(&e->initial, &s->entries[i].initial))
            return hold(s, DMS_SCOPE_ALIAS);
    }
    e->borrowed = 1;
    return e->stream;
}

static int release(void *context, FILE *stream)
{
    DmsReadScope *s = (DmsReadScope *)context;
    unsigned int i;
    for (i = 0U; i < s->count; ++i) {
        if (s->entries[i].stream == stream && stream && s->entries[i].borrowed) {
            s->entries[i].borrowed = 0;
            if (ferror(stream)) {
                hold(s, DMS_SCOPE_IO);
                return EOF;
            }
            return 0;
        }
    }
    hold(s, DMS_SCOPE_BUSY);
    return EOF;
}

DmsReadScope *dms_read_scope_create(void)
{
    DmsReadScope *s = (DmsReadScope *)calloc(1U, sizeof(*s));
    if (s) {
        s->access.context = s;
        s->access.open = borrow;
        s->access.close = release;
    }
    return s;
}

DmsReadAccess *dms_read_scope_access(DmsReadScope *s)
{
    return s ? &s->access : NULL;
}

DmsReadScopeStatus dms_read_scope_finish(DmsReadScope *s, DmsReadScopeReport *out)
{
    unsigned int i;
    FileInfo live, named;
    ScopeEntry *e;
    DmsReadScopeStatus status;
    if (!s) {
        if (out) {
            memset(out, 0, sizeof(*out));
            out->status = DMS_SCOPE_ARGUMENT;
        }
        return DMS_SCOPE_ARGUMENT;
    }
    /* Check every path before releasing any file handle. */
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        if (e->borrowed) hold(s, DMS_SCOPE_BUSY);
        if (e->stream) {
            if (!current_info(e->stream, &live) || path_info(e->path, &named) != 1 ||
                !same_info(&e->initial, &live) || !same_info(&e->initial, &named))
                hold(s, DMS_SCOPE_CHANGED);
        } else if (path_info(e->path, &named) != 0) hold(s, DMS_SCOPE_CHANGED);
    }
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        if (e->stream && fclose(e->stream) != 0) hold(s, DMS_SCOPE_IO);
        free(e->path);
    }
    if (s->report.status == DMS_SCOPE_UNCHECKED)
        s->report.status = s->report.opened ? DMS_SCOPE_STABLE_OBSERVED : DMS_SCOPE_ARGUMENT;
    status = s->report.status;
    if (out) *out = s->report;
    free(s);
    return status;
}

static int acquire_required(DmsReadScope *s, const char *path)
{
    FILE *f = borrow(s, path);
    if (!f) {
        hold(s, DMS_SCOPE_IO);
        return 0;
    }
    return release(s, f) == 0;
}

DmsReadScopeStatus dms_d1_guarded_review(const char *source,
    const char *staged, int with_output, const char *game_dir,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1GuardedReviewReport *out)
{
    DmsReadScope *s;
    if (!out) return DMS_SCOPE_ARGUMENT;
    memset(out, 0, sizeof(*out));
    if (!source || !*source || !game_dir || !*game_dir || !intent || (count && !bytes) ||
        (with_output && (!staged || !*staged || !strcmp(source, staged))))
        return out->scope.status = DMS_SCOPE_ARGUMENT;
    s = dms_read_scope_create();
    if (!s) return out->scope.status = DMS_SCOPE_IO;
    if (acquire_required(s, source) && (!with_output || acquire_required(s, staged)))
        out->review_status = dms_d1_review_installation_access(source, staged,
            with_output, game_dir, intent, bytes, count, &out->review, &s->access);
    return dms_read_scope_finish(s, &out->scope);
}
