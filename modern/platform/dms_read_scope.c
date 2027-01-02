#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "dms_read_scope_stage_internal.h"
#include "dms_activation_test_checkpoint.h"

#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <fcntl.h>
typedef BY_HANDLE_FILE_INFORMATION FileInfo;

static int missing_error(DWORD error, int strict)
{
    return error == ERROR_FILE_NOT_FOUND || (!strict && error == ERROR_PATH_NOT_FOUND);
}

static HANDLE open_native(const char *path, int rotation, int strict)
{
    return CreateFileA(path, GENERIC_READ | (rotation ? DELETE : 0),
        rotation ? 0 : FILE_SHARE_READ, NULL, OPEN_EXISTING,
        (rotation || strict) ? FILE_FLAG_OPEN_REPARSE_POINT : FILE_ATTRIBUTE_NORMAL, NULL);
}

static int info_native(HANDLE h, FileInfo *info)
{
    return GetFileType(h) == FILE_TYPE_DISK &&
        GetFileInformationByHandle(h, info) &&
        !(info->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        (info->nFileIndexHigh || info->nFileIndexLow);
}

static FILE *open_file(const char *path, FileInfo *info, int rotation, int strict, int directory_fd)
{
    HANDLE h = open_native(path, rotation, strict);
    int fd;
    FILE *f;
    (void)directory_fd;
    if (h == INVALID_HANDLE_VALUE) {
        errno = missing_error(GetLastError(), strict) ? ENOENT : EACCES;
        return NULL;
    }
    if (!info_native(h, info) || ((rotation || strict) &&
        (info->nNumberOfLinks != 1 || (info->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)))) {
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
static int path_info(const char *path, FileInfo *info, int rotation, int strict, int directory_fd)
{
    /* Request only attributes, not data access. Fully share this short
       metadata handle so a continuously held exclusive stage writer
       remains compatible; its own sharing restrictions stay in force. */
    HANDLE h = CreateFileA(path, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, (rotation || strict) ? FILE_FLAG_OPEN_REPARSE_POINT : FILE_ATTRIBUTE_NORMAL, NULL);
    int ok;
    (void)directory_fd;
    if (h == INVALID_HANDLE_VALUE)
        return missing_error(GetLastError(), strict) ? 0 : -1;
    ok = info_native(h, info) && (!(rotation || strict) ||
        (info->nNumberOfLinks == 1 && !(info->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)));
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
/* Windows may defer publication of last-write timestamps until the
   writing handle closes. Only for the exclusively created, still held
   stage do we omit that field; identity, length, creation and link
   count are still compared. Ordinary writers/deleters remain denied. */
static int same_stage_info(const FileInfo *a, const FileInfo *b)
{
    return same_file(a, b) && a->nFileSizeHigh == b->nFileSizeHigh &&
        a->nFileSizeLow == b->nFileSizeLow &&
        CompareFileTime(&a->ftCreationTime, &b->ftCreationTime) == 0 &&
        a->nNumberOfLinks == b->nNumberOfLinks;
}
/* Controlled rename into a recently vacated name can inherit its
   creation time (Windows filesystem tunneling). Only terminal moved
   objects may differ from the original creation timestamp. The live
   and named observations must agree, and identity, size, link count
   and original last-write (stage exception as before) still match. */
static int same_rotated_info(const FileInfo *initial, const FileInfo *live,
    const FileInfo *named, int stage, int *creation_changed)
{
    FileInfo adjusted = *initial;
    *creation_changed = CompareFileTime(&initial->ftCreationTime,
        &live->ftCreationTime) != 0;
    adjusted.ftCreationTime = live->ftCreationTime;
    return (stage ? same_stage_info(&adjusted, live) : same_info(&adjusted, live)) &&
        (stage ? same_stage_info(&adjusted, named) : same_info(&adjusted, named));
}
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct stat FileInfo;

static FILE *open_file(const char *path, FileInfo *info, int rotation, int strict, int directory_fd)
{
    int fd;
    FILE *f;
    if (rotation || (strict && directory_fd < 0)) { errno = EACCES; return NULL; }
    fd = directory_fd >= 0 ? openat(directory_fd, path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW | O_CLOEXEC) :
        open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return NULL;
    if (fstat(fd, info) != 0 || !S_ISREG(info->st_mode) ||
        (strict && info->st_nlink != 1)) {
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
static int path_info(const char *path, FileInfo *info, int rotation, int strict, int directory_fd)
{
    if (rotation || (strict && directory_fd < 0)) return -1;
    if ((directory_fd >= 0 ? fstatat(directory_fd, path, info, AT_SYMLINK_NOFOLLOW) :
        stat(path, info)) != 0) return errno == ENOENT ? 0 : -1;
    return S_ISREG(info->st_mode) && (!strict || info->st_nlink == 1) ? 1 : -1;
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
static int same_stage_info(const FileInfo *a, const FileInfo *b)
{
    return same_info(a, b);
}
#endif

/* At most two saves and two independent mission contexts: two MSN,
   two loose RDL, two mission HOG, shared base HOG and shared PIG.
   Never silently evict a binding, including a recorded absence. */
#define SCOPE_CAPACITY 10U
/* Recovery also observes the active receipt and the third save leaf. */
#define RECOVERY_CAPACITY (SCOPE_CAPACITY + 2U)
/* Restore additionally observes a distinct independently selected source. */
#define RESTORE_CAPACITY (RECOVERY_CAPACITY + 1U)
#ifdef _WIN32
#if RESTORE_CAPACITY != DMS_RECOVERY_SCOPE_MAX
#error Recovery scope evidence capacity must match the actual scope
#endif
#endif

typedef struct ScopeEntry {
    char *path;
    FILE *stream; /* NULL denotes a recorded ENOENT */
    FileInfo initial;
    int borrowed;
    int stage; /* 0 ordinary reader, 1 unsealed writer, 2 sealed stage */
    int rotation; /* exclusive DELETE access acquired at open/create */
} ScopeEntry;

struct DmsReadScope {
    DmsReadAccess access;
    DmsReadScopeReport report;
    ScopeEntry entries[RESTORE_CAPACITY];
    unsigned int count;
    char *rotation_original;
    char *preparation_stage; /* sole strict CREATE_NEW target, no DELETE */
    int frozen; /* 1 old rotation, 2 single move, 3 strict activation (cached reads only) */
    int recovery; /* 0 ordinary, 1 receipt, 2 receipt + Restore source */
    int research; /* independent research staging, never recovery or DELETE */
    int directory_fd; /* borrowed POSIX directory capability; -1 for ordinary paths */
    unsigned int rotation_old_index, rotation_stage_index, rotation_backup_index;
};

static FILE *hold(DmsReadScope *s, DmsReadScopeStatus status)
{
    if (s->report.status == DMS_SCOPE_UNCHECKED) s->report.status = status;
    errno = EACCES;
    return NULL;
}

static unsigned int scope_capacity(const DmsReadScope *s)
{
    if (s->research) return s->research==2 ? 4U : 3U;
    return s->recovery == 2 ? RESTORE_CAPACITY :
        s->recovery ? RECOVERY_CAPACITY : SCOPE_CAPACITY;
}

static FILE *borrow(void *context, const char *path)
{
    DmsReadScope *s = (DmsReadScope *)context;
    ScopeEntry *e;
    unsigned int i;
    if (s->report.status != DMS_SCOPE_UNCHECKED) return hold(s, s->report.status);
    if (s->frozen == 1) return hold(s, DMS_SCOPE_BUSY);
    if (!path || !*path) return hold(s, DMS_SCOPE_ARGUMENT);
#ifndef _WIN32
    if (s->research && (strchr(path, '/') || !strcmp(path, ".") || !strcmp(path, "..")))
        return hold(s, DMS_SCOPE_ARGUMENT);
#endif
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        if (strcmp(e->path, path)) continue;
        if (!e->stream) {
            errno = ENOENT;
            return NULL;
        }
        if (e->borrowed || e->stage == 1) return hold(s, DMS_SCOPE_BUSY);
        clearerr(e->stream);
        if (fseek(e->stream, 0L, SEEK_SET) != 0) return hold(s, DMS_SCOPE_IO);
        ++s->report.reused;
        e->borrowed = 1;
        return e->stream;
    }
    if (s->frozen) return hold(s, DMS_SCOPE_BUSY);
    if (s->count == scope_capacity(s))
        return hold(s, DMS_SCOPE_CAPACITY);
    e = &s->entries[s->count];
    e->path = (char *)malloc(strlen(path) + 1U);
    if (!e->path) return hold(s, DMS_SCOPE_IO);
    strcpy(e->path, path);
    e->rotation = s->rotation_original && !strcmp(path, s->rotation_original);
    e->stream = open_file(path, &e->initial, e->rotation, s->recovery || s->research, s->directory_fd);
    if (!e->stream && (errno != ENOENT || e->rotation)) {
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
        if (s->entries[i].stream == stream && stream && s->entries[i].borrowed &&
            s->entries[i].stage != 1) {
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
        s->directory_fd = -1;
        s->access.context = s;
        s->access.open = borrow;
        s->access.close = release;
    }
    return s;
}

/* Narrow, non-rotating research scope. Only the research adapter supplies
   keys: POSIX single-component leaves relative to its retained directory,
   Win32 full paths beneath its retained ordinary directory chain. */
DmsReadScope *dms_read_scope_create_research(const char *stage, int directory_fd)
{
    DmsReadScope *s;
    if (!stage || !*stage) return NULL;
#ifndef _WIN32
    if (strchr(stage, '/') || !strcmp(stage, ".") || !strcmp(stage, "..")) return NULL;
#endif
#ifdef _WIN32
    if (directory_fd != -1) return NULL;
#else
    if (directory_fd < 0) return NULL;
#endif
    s = dms_read_scope_create();
    if (!s) return NULL;
    s->preparation_stage = (char *)malloc(strlen(stage) + 1U);
    if (!s->preparation_stage) { free(s); return NULL; }
    strcpy(s->preparation_stage, stage);
    s->research = 1;
    s->directory_fd = directory_fd;
    return s;
}

DmsReadScope *dms_read_scope_create_research_review(int directory_fd,int with_restore)
{
    DmsReadScope *s;
    if (with_restore!=0&&with_restore!=1) return NULL;
#ifdef _WIN32
    if (directory_fd!=-1) return NULL;
#else
    if (directory_fd<0) return NULL;
#endif
    s=dms_read_scope_create();
    if (s) {
        s->research=with_restore?2:1;
        s->directory_fd=directory_fd;
    }
    return s;
}

DmsReadScope *dms_read_scope_create_rotation(const char *original)
{
#ifdef _WIN32
    DmsReadScope *s;
    /* Explicit opt-in, no change to normal parser/diagnostic opens. */
    if (!original || !*original) return NULL;
    s = dms_read_scope_create();
    if (!s) return NULL;
    s->rotation_original = (char *)malloc(strlen(original) + 1U);
    if (!s->rotation_original) { free(s); return NULL; }
    strcpy(s->rotation_original, original);
    return s;
#else
    (void)original;
    return NULL;
#endif
}

DmsReadScope *dms_read_scope_create_recovery(int with_restore_source)
{
#ifdef _WIN32
    DmsReadScope *s = dms_read_scope_create();
    if (s) s->recovery = with_restore_source ? 2 : 1;
    return s;
#else
    (void)with_restore_source;
    return NULL;
#endif
}

static DmsReadScope *create_preparation(const char *stage, const char *original,
    int with_restore_source)
{
    DmsReadScope *s;
    if (!stage || !*stage) return NULL;
    s = original ? dms_read_scope_create_rotation(original) :
        dms_read_scope_create_recovery(with_restore_source);
    if (!s) return NULL;
    s->recovery = with_restore_source ? 2 : 1;
    s->preparation_stage = (char *)malloc(strlen(stage) + 1U);
    if (!s->preparation_stage) { free(s->rotation_original); free(s); return NULL; }
    strcpy(s->preparation_stage, stage);
    return s;
}

DmsReadScope *dms_read_scope_create_preparation(const char *stage, int with_restore_source)
{
    return create_preparation(stage, NULL, with_restore_source);
}

DmsReadScope *dms_read_scope_create_activation(const char *original, const char *stage,
    int with_restore_source)
{
    if (!original || !*original) return NULL;
    return create_preparation(stage, original, with_restore_source);
}

DmsReadScope *dms_read_scope_create_recovery_move(const char *operand, int with_restore_source)
{
    DmsReadScope *s = dms_read_scope_create_rotation(operand);
    if (s) s->recovery = with_restore_source ? 2 : 1;
    return s;
}

DmsReadAccess *dms_read_scope_access(DmsReadScope *s)
{
    return s ? &s->access : NULL;
}

static DmsReadScopeStatus check_bindings(DmsReadScope *s,
    const char *original_name, const char *stage_name,
    const char *missing_from, const char *missing_to)
{
    unsigned int i;
    FileInfo live, named;
    ScopeEntry *e;
    const char *name;
#ifdef _WIN32
    int creation_changed;
#endif
    if (!s) return DMS_SCOPE_ARGUMENT;
    /* Check every path while all file handles remain held. */
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        name = e->path;
        if (original_name && i == s->rotation_old_index) name = original_name;
        if (stage_name && i == s->rotation_stage_index) name = stage_name;
        /* A controlled move fills one cached miss and vacates another
           name. Only that exact missing entry may be remapped. */
        if (missing_from && !e->stream && !strcmp(e->path, missing_from))
            name = missing_to;
        if (e->borrowed || e->stage == 1) hold(s, DMS_SCOPE_BUSY);
        /* No stable content baseline until the writer is sealed. */
        if (e->stage == 1) continue;
        if (e->stream) {
            if (!current_info(e->stream, &live) || path_info(name, &named, e->rotation, s->recovery || s->research, s->directory_fd) != 1) {
                hold(s, DMS_SCOPE_CHANGED);
                continue;
            }
#ifdef _WIN32
            if ((s->recovery || s->research) && (live.nNumberOfLinks != 1 ||
                    (live.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
                    e->initial.dwFileAttributes != live.dwFileAttributes ||
                    e->initial.dwFileAttributes != named.dwFileAttributes)) {
                hold(s, DMS_SCOPE_CHANGED);
                continue;
            }
            /* The name overrides exist only for terminal handoff finish.
               Never relax pre-handoff checks or ordinary dependencies. */
            if (e->rotation && strcmp(name, e->path) &&
                ((original_name && i == s->rotation_old_index) ||
                 (stage_name && i == s->rotation_stage_index))) {
                if (!same_rotated_info(&e->initial, &live, &named, e->stage == 2,
                        &creation_changed)) hold(s, DMS_SCOPE_CHANGED);
                else if (creation_changed)
                    s->report.rotation_creation_changed |= e->stage == 2 ? 2U : 1U;
                continue;
            }
#endif
            if (!(e->stage == 2 ? same_stage_info(&e->initial, &live) :
                    same_info(&e->initial, &live)) ||
                !(e->stage == 2 ? same_stage_info(&e->initial, &named) :
                    same_info(&e->initial, &named)))
                hold(s, DMS_SCOPE_CHANGED);
        } else if (path_info(name, &named, e->rotation, s->recovery || s->research, s->directory_fd) != 0) hold(s, DMS_SCOPE_CHANGED);
    }
    if (!s->report.opened && !(s->recovery && s->count)) hold(s, DMS_SCOPE_ARGUMENT);
    if (s->report.status != DMS_SCOPE_UNCHECKED) return s->report.status;
    return DMS_SCOPE_STABLE_OBSERVED;
}

DmsReadScopeStatus dms_read_scope_check(DmsReadScope *s)
{
    return check_bindings(s, NULL, NULL, NULL, NULL);
}

#ifdef _WIN32
static int scope_evidence(DmsReadScope *s,
    DmsRecoveryScopeEvidence *out, int preparation, DmsRecoveryState state,
    const char *moved_to, int into_cached_missing)
{
    unsigned int i, sealed = 0U, rotating = 0U;
    int activation = state != DMS_REC_UNVERIFIED;
    const ScopeEntry *e;
    const FileInfo *info;
    DmsRecoveryScopeEntry *dest;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!s || !s->recovery || s->count > DMS_RECOVERY_SCOPE_MAX ||
        (preparation ? !s->preparation_stage : s->preparation_stage != NULL))
        return 0;
    if (moved_to) {
        if (preparation || activation || s->frozen != 2 ||
            !s->rotation_original || !*moved_to) return 0;
    } else if (activation) {
        if (!preparation || !s->rotation_original ||
            (s->frozen != 0 && s->frozen != 3) ||
            (!s->frozen && state != DMS_REC_ORIGINAL_IN_SLOT))
            return 0;
    } else if (s->frozen || (preparation && s->rotation_original)) return 0;
    if ((moved_to ? dms_read_scope_recovery_move_check(s, moved_to, into_cached_missing) :
        activation && s->frozen ? dms_read_scope_activation_check(s, state) :
        dms_read_scope_check(s)) != DMS_SCOPE_STABLE_OBSERVED) return 0;
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        dest = &out->entry[i];
        if (strlen(e->path) >= sizeof(dest->path) ||
            (e->rotation && !e->stage &&
                (!s->rotation_original || strcmp(e->path, s->rotation_original))))
            return 0;
        if (e->rotation && !e->stage && e->stream) ++rotating;
        if (e->stage) {
            if (!preparation || e->stage != 2 || !e->stream ||
                e->rotation != activation ||
                strcmp(e->path, s->preparation_stage)) return 0;
            ++sealed;
        }
        strcpy(dest->path, e->path);
        dest->present = e->stream != NULL;
        if (!dest->present) continue;
        info = &e->initial;
        dest->metadata[0] = info->dwVolumeSerialNumber;
        dest->metadata[1] = info->nFileIndexHigh;
        dest->metadata[2] = info->nFileIndexLow;
        dest->metadata[3] = info->nFileSizeHigh;
        dest->metadata[4] = info->nFileSizeLow;
        dest->metadata[5] = info->ftCreationTime.dwHighDateTime;
        dest->metadata[6] = info->ftCreationTime.dwLowDateTime;
        dest->metadata[7] = info->ftLastWriteTime.dwHighDateTime;
        dest->metadata[8] = info->ftLastWriteTime.dwLowDateTime;
        dest->metadata[9] = info->nNumberOfLinks;
        dest->metadata[10] = info->dwFileAttributes;
    }
    if ((preparation && sealed != 1U) || (activation && rotating != 1U)) return 0;
    out->count = s->count;
    return out->count != 0U;
}

int dms_read_scope_recovery_evidence(DmsReadScope *s,
    DmsRecoveryScopeEvidence *out)
{
    return scope_evidence(s, out, 0, DMS_REC_UNVERIFIED, NULL, 0);
}

int dms_read_scope_preparation_evidence(DmsReadScope *s,
    DmsRecoveryScopeEvidence *out)
{
    return scope_evidence(s, out, 1, DMS_REC_UNVERIFIED, NULL, 0);
}

/* Metadata retains the ORIGINAL cache keys and presence bits even
   after the checked mapping changes. The caller must exclude the
   three rotation roles, not reinterpret them as resource leaves. */
int dms_read_scope_activation_evidence(DmsReadScope *s, DmsRecoveryState state,
    DmsRecoveryScopeEvidence *out)
{
    if (state == DMS_REC_UNVERIFIED) {
        if (out) memset(out, 0, sizeof(*out));
        return 0;
    }
    return scope_evidence(s, out, 1, state, NULL, 0);
}

int dms_read_scope_recovery_move_evidence(DmsReadScope *s,
    const char *moved_to, int into_cached_missing, DmsRecoveryScopeEvidence *out)
{
    if (!moved_to || !*moved_to || (into_cached_missing != 0 && into_cached_missing != 1)) {
        if (out) memset(out, 0, sizeof(*out));
        return 0;
    }
    return scope_evidence(s, out, 0, DMS_REC_UNVERIFIED, moved_to, into_cached_missing);
}

int dms_read_scope_same_recovery_evidence(const DmsRecoveryScopeEvidence *a,
    const DmsRecoveryScopeEvidence *b)
{
    unsigned int i;
    if (!a || !b || a == b || !a->count ||
        a->count > DMS_RECOVERY_SCOPE_MAX || a->count != b->count) return 0;
    for (i = 0U; i < a->count; ++i) {
        if (strcmp(a->entry[i].path, b->entry[i].path) ||
            a->entry[i].present != b->entry[i].present ||
            (a->entry[i].present && memcmp(a->entry[i].metadata,
                b->entry[i].metadata, sizeof(a->entry[i].metadata)))) return 0;
    }
    return 1;
}
#endif

static DmsReadScopeStatus close_scope(DmsReadScope *s, DmsReadScopeReport *out)
{
    unsigned int i;
    ScopeEntry *e;
    DmsReadScopeStatus status;
    if (!s) {
        if (out) {
            memset(out, 0, sizeof(*out));
            out->status = DMS_SCOPE_ARGUMENT;
        }
        return DMS_SCOPE_ARGUMENT;
    }
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        if (e->stream && fclose(e->stream) != 0) hold(s, DMS_SCOPE_IO);
        free(e->path);
    }
    if (s->report.status == DMS_SCOPE_UNCHECKED)
        s->report.status = (s->report.opened || (s->recovery && s->count)) ?
            DMS_SCOPE_STABLE_OBSERVED : DMS_SCOPE_ARGUMENT;
    status = s->report.status;
    if (out) *out = s->report;
    free(s->rotation_original);
    free(s->preparation_stage);
    free(s);
    return status;
}

DmsReadScopeStatus dms_read_scope_finish(DmsReadScope *s, DmsReadScopeReport *out)
{
    (void)dms_read_scope_check(s);
    return close_scope(s, out);
}

DmsReadScopeStatus dms_read_scope_rotation_finish(DmsReadScope *s,
    const char *original_name, const char *stage_name, DmsReadScopeReport *out)
{
    if (s) {
        if (s->frozen != 1 || !original_name || !*original_name ||
            !stage_name || !*stage_name || !strcmp(original_name, stage_name))
            hold(s, DMS_SCOPE_ARGUMENT);
        else
            (void)check_bindings(s, original_name, stage_name, NULL, NULL);
    }
    return close_scope(s, out);
}

/* A single recovery move keeps all original cache keys. The moved
   stream may be re-read after rename; new acquisitions are refused. */
int dms_read_scope_recovery_move_handoff(DmsReadScope *s, FILE **operand)
{
    unsigned int i;
    if (operand) *operand = NULL;
    if (!s || !s->recovery || s->preparation_stage || !s->rotation_original || !operand || s->frozen) {
        if (s) hold(s, DMS_SCOPE_ARGUMENT);
        return 0;
    }
    if (dms_read_scope_check(s) != DMS_SCOPE_STABLE_OBSERVED) return 0;
    for (i = 0U; i < s->count; ++i) {
        ScopeEntry *e = &s->entries[i];
        if (!e->rotation || !e->stream || e->stage ||
            strcmp(e->path, s->rotation_original)) continue;
        s->rotation_old_index = i;
        s->frozen = 2;
        *operand = e->stream;
        return 1;
    }
    hold(s, DMS_SCOPE_ARGUMENT);
    return 0;
}

DmsReadScopeStatus dms_read_scope_recovery_move_check(DmsReadScope *s,
    const char *destination, int into_cached_missing)
{
    FileInfo named;
    unsigned int i;
    int valid = 1, found = 0;
    if (s) {
        if (s->frozen != 2 || !destination || !*destination ||
            !strcmp(destination, s->rotation_original) ||
            (into_cached_missing != 0 && into_cached_missing != 1))
            hold(s, DMS_SCOPE_ARGUMENT);
        else {
            /* Archive must target an unbound leaf; the gap return must
               target an explicitly observed missing entry. Never mask
               a held dependency or silently drop another binding. */
            for (i = 0U; i < s->count; ++i) {
                if (strcmp(destination, s->entries[i].path)) continue;
                if (s->entries[i].stream || found) valid = 0;
                found = 1;
            }
            if (!valid || found != into_cached_missing)
                hold(s, DMS_SCOPE_ARGUMENT);
            else {
                (void)check_bindings(s, destination, NULL, into_cached_missing ? destination : NULL,
                    into_cached_missing ? s->rotation_original : NULL);
                if (path_info(s->rotation_original, &named, 1, 1, -1) != 0)
                    hold(s, DMS_SCOPE_CHANGED);
            }
        }
    }
    if (!s) return DMS_SCOPE_ARGUMENT;
    return s->report.status == DMS_SCOPE_UNCHECKED ?
        DMS_SCOPE_STABLE_OBSERVED : s->report.status;
}

DmsReadScopeStatus dms_read_scope_recovery_move_finish(DmsReadScope *s,
    const char *destination, int into_cached_missing, DmsReadScopeReport *out)
{
    (void)dms_read_scope_recovery_move_check(s, destination, into_cached_missing);
    return close_scope(s, out);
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

DmsReadScopeStatus dms_d1_guarded_recovery_pair(const char *original,
    const char *staged, const char *game_dir, DmsD1PairOperation operation,
    DmsD1GuardedPairReport *out)
{
    DmsReadScope *s;
    DmsReadScopeStatus status;
    if (!out) return DMS_SCOPE_ARGUMENT;
    memset(out, 0, sizeof(*out));
    if (!original || !*original || !staged || !*staged || !strcmp(original, staged) ||
        !game_dir || !*game_dir ||
        (operation != DMS_D1_PAIR_SAVE && operation != DMS_D1_PAIR_RESTORE))
        return out->scope.status = DMS_SCOPE_ARGUMENT;
    s = dms_read_scope_create();
    if (!s) return out->scope.status = DMS_SCOPE_IO;
    if (acquire_required(s, original) && acquire_required(s, staged))
        out->pair_status = dms_d1_validate_installation_pair_access(original, staged,
            game_dir, operation, &out->pair, &s->access);
    status = dms_read_scope_finish(s, &out->scope);
    if (status != DMS_SCOPE_STABLE_OBSERVED) out->pair_status = DMS_D1_PAIR_UNCHECKED;
    return status;
}

/* The diagnostic must not be used to publish a playable slot. */
static int temporary_name(const char *stage)
{
    size_t n;
    if (!stage) return 0;
    /* This tool cannot publish a playable slot or resource by name. */
    n = strlen(stage);
    if (n < 5U || strcmp(stage+n-4U, ".tmp")) return 0;
#ifdef _WIN32
    /* Reject alternate data streams (CREATE_NEW could otherwise create
       a new stream on an existing file, including the source). */
    if (strchr(stage + (stage[1] == ':' ? 2 : 0), ':')) return 0;
    if (stage[0] == '\\' && stage[1] == '\\' &&
        (stage[2] == '.' || stage[2] == '?') && stage[3] == '\\')
        return 0;
#endif
    return 1;
}

/* Never truncate an existing destination or follow an existing alias.
   The created flag surviving an I/O failure identifies quarantine only. */
static FILE *create_stage(const char *path, int *created, int rotation, int directory_fd)
{
    int fd;
    FILE *f;
#ifdef _WIN32
    HANDLE h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE | (rotation ? DELETE : 0), 0,
        NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    (void)directory_fd;
    if (h == INVALID_HANDLE_VALUE) return NULL;
    *created = 1;
    fd = _open_osfhandle((intptr_t)h, _O_RDWR | _O_BINARY);
    if (fd < 0) { CloseHandle(h); return NULL; }
    f = _fdopen(fd, "w+b");
    if (!f) _close(fd);
#else
    if (rotation) { errno = EACCES; return NULL; }
    fd = directory_fd >= 0 ? openat(directory_fd, path, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600) :
        open(path, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd < 0) return NULL;
    *created = 1;
    f = fdopen(fd, "w+b");
    if (!f) close(fd);
#endif
    return f;
}

static int flush_stage(FILE *f, FileInfo *identity)
{
    if (fflush(f) != 0) return 0;
#ifdef _WIN32
    if (_commit(_fileno(f)) != 0) return 0;
#else
    if (fsync(fileno(f)) != 0) return 0;
#endif
    return current_info(f, identity);
}

FILE *dms_read_scope_stage_begin(DmsReadScope *s, const char *path,
    int *created)
{
    ScopeEntry *e;
    unsigned int i;
    if (!created) return NULL;
    *created = 0;
    if (!s || s->report.status != DMS_SCOPE_UNCHECKED || !temporary_name(path))
        return NULL;
    if (s->frozen) return hold(s, DMS_SCOPE_BUSY);
    if ((s->recovery || s->research) && (!s->preparation_stage ||
        strcmp(s->preparation_stage, path))) return hold(s, DMS_SCOPE_ARGUMENT);
    if (s->count == scope_capacity(s)) return hold(s, DMS_SCOPE_CAPACITY);
    /* Never promote a cached missing/resource binding into a stage. */
    for (i = 0U; i < s->count; ++i) {
        if (!strcmp(s->entries[i].path, path)) return NULL;
        if ((s->rotation_original || s->preparation_stage) && s->entries[i].stage) return hold(s, DMS_SCOPE_ARGUMENT);
    }
    if (s->rotation_original && !strcmp(s->rotation_original, path)) return hold(s, DMS_SCOPE_ARGUMENT);
    e = &s->entries[s->count];
    e->path = (char *)malloc(strlen(path)+1U);
    if (!e->path) return hold(s, DMS_SCOPE_IO);
    strcpy(e->path, path);
    e->rotation = s->rotation_original != NULL;
    e->stream = create_stage(path, created, e->rotation, s->directory_fd);
    if (!e->stream) {
        free(e->path);
        return NULL;
    }
    ++s->count;
    ++s->report.opened;
    e->stage = 1;
    e->borrowed = 1;
    if (!current_info(e->stream, &e->initial)) return hold(s, DMS_SCOPE_IO);
#ifdef _WIN32
    if ((s->recovery || s->research) && (e->initial.nNumberOfLinks != 1 ||
        (e->initial.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)))
        return hold(s, DMS_SCOPE_IO);
#else
    if (s->research && e->initial.st_nlink != 1) return hold(s, DMS_SCOPE_IO);
#endif
    for (i = 0U; i + 1U < s->count; ++i)
        if (s->entries[i].stream && same_file(&e->initial, &s->entries[i].initial))
            return hold(s, DMS_SCOPE_ALIAS);
    return e->stream;
}

int dms_read_scope_stage_seal(DmsReadScope *s, FILE *writer)
{
    ScopeEntry *e;
    FileInfo sealed;
    unsigned int i;
    if (!s || !writer || s->report.status != DMS_SCOPE_UNCHECKED) return 0;
    for (i = 0U; i < s->count; ++i) {
        e = &s->entries[i];
        if (e->stream != writer || e->stage != 1 || !e->borrowed) continue;
        if (!flush_stage(writer, &sealed) || fseek(writer, 0L, SEEK_SET) != 0) {
            (void)hold(s, DMS_SCOPE_IO);
            return 0;
        }
        if (!same_file(&e->initial, &sealed)
#ifdef _WIN32
            || (s->research && (sealed.nNumberOfLinks != 1 ||
                (sealed.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)))
#else
            || (s->research && sealed.st_nlink != 1)
#endif
            ) {
            (void)hold(s, DMS_SCOPE_CHANGED);
            return 0;
        }
        /* The positioning operation also makes switching from writes
           to reads legal for the C update stream. Never reopen by name. */
        e->initial = sealed;
        e->borrowed = 0;
        e->stage = 2;
        return 1;
    }
    (void)hold(s, DMS_SCOPE_ARGUMENT);
    return 0;
}

static int rotation_handoff(DmsReadScope *s, const char *stage, const char *backup,
    FILE **original_stream, FILE **stage_stream)
{
    unsigned int i, old_index = RESTORE_CAPACITY, stage_index = RESTORE_CAPACITY;
    unsigned int backup_index = RESTORE_CAPACITY;
    if (original_stream) *original_stream = NULL;
    if (stage_stream) *stage_stream = NULL;
    if (!s || !s->rotation_original || !stage || !original_stream ||
        !stage_stream || original_stream == stage_stream ||
        (backup ? (!s->recovery || !s->preparation_stage ||
            strcmp(s->preparation_stage, stage) || !strcmp(backup, stage) ||
            !strcmp(backup, s->rotation_original)) : s->recovery != 0)) {
        if (s) hold(s, DMS_SCOPE_ARGUMENT);
        return 0;
    }
    if (s->frozen) { hold(s, DMS_SCOPE_BUSY); return 0; }
    if (dms_read_scope_check(s) != DMS_SCOPE_STABLE_OBSERVED) return 0;
    for (i = 0U; i < s->count; ++i) {
        ScopeEntry *e = &s->entries[i];
        if (backup && !e->stream && !strcmp(e->path, backup)) backup_index = i;
        if (!e->rotation || !e->stream) continue;
        if (!e->stage && !strcmp(e->path, s->rotation_original)) old_index = i;
        if (e->stage == 2 && !strcmp(e->path, stage)) stage_index = i;
    }
    if (old_index == RESTORE_CAPACITY || stage_index == RESTORE_CAPACITY ||
        old_index == stage_index || (backup && backup_index == RESTORE_CAPACITY)) {
        hold(s, DMS_SCOPE_ARGUMENT);
        return 0;
    }
    s->rotation_old_index = old_index;
    s->rotation_stage_index = stage_index;
    s->rotation_backup_index = backup_index;
    s->frozen = backup ? 3 : 1;
    *original_stream = s->entries[old_index].stream;
    *stage_stream = s->entries[stage_index].stream;
    return 1;
}

int dms_read_scope_rotation_handoff(DmsReadScope *s, const char *stage,
    FILE **original_stream, FILE **stage_stream)
{
    return rotation_handoff(s, stage, NULL, original_stream, stage_stream);
}

int dms_read_scope_activation_handoff(DmsReadScope *s, const char *backup,
    FILE **original_stream, FILE **stage_stream)
{
    if (!backup || !*backup) {
        if (original_stream) *original_stream = NULL;
        if (stage_stream) *stage_stream = NULL;
        if (s) hold(s, DMS_SCOPE_ARGUMENT);
        return 0;
    }
    return rotation_handoff(s, s ? s->preparation_stage : NULL, backup,
        original_stream, stage_stream);
}

/* A strict activation has exactly three admissible layouts, with the
   original cached backup miss checked at the currently vacated leaf.
   Other cached absences and all dependencies are never remapped. */
DmsReadScopeStatus dms_read_scope_activation_check(DmsReadScope *s, DmsRecoveryState state)
{
    const char *backup;
    if (!s) return DMS_SCOPE_ARGUMENT;
    if (s->frozen != 3) {
        (void)hold(s, DMS_SCOPE_ARGUMENT);
        return s->report.status;
    }
    backup = s->entries[s->rotation_backup_index].path;
    switch (state) {
    case DMS_REC_ORIGINAL_IN_SLOT:
        return check_bindings(s, NULL, NULL, NULL, NULL);
    case DMS_REC_ORIGINAL_IN_BACKUP:
        return check_bindings(s, backup, NULL, backup, s->rotation_original);
    case DMS_REC_STAGE_IN_SLOT:
        return check_bindings(s, backup, s->rotation_original, backup, s->preparation_stage);
    default:
        (void)hold(s, DMS_SCOPE_ARGUMENT);
        return s->report.status;
    }
}

DmsReadScopeStatus dms_read_scope_activation_finish(DmsReadScope *s,
    DmsRecoveryState state, DmsReadScopeReport *out)
{
    (void)dms_read_scope_activation_check(s, state);
    return close_scope(s, out);
}

/* Plan was independently verified. Still check the old byte and every
   patch consumed; never use a second source open to create the copy. */
static int copy_plan(FILE *source, FILE *stage,
    const DmsBytePatch *patches, unsigned int count)
{
    unsigned char buffer[4096];
    size_t got, j;
    unsigned int p = 0U;
    long offset = 0L;
    while ((got = fread(buffer, 1U, sizeof(buffer), source)) != 0U) {
        if ((unsigned long)got > (unsigned long)(LONG_MAX - offset)) return 0;
        for (j = 0U; j < got; ++j, ++offset) {
            if (p < count && patches[p].file_offset == offset) {
                if (buffer[j] != patches[p].original_value) return 0;
                buffer[j] = patches[p++].new_value;
            }
        }
        if (fwrite(buffer, 1U, got, stage) != got) return 0;
    }
    return !ferror(source) && p == count;
}

/* Only the scope owns the writer. A zero-patch plan is an exact copy
   (used for Restore after validating the independently selected source). */
int dms_read_scope_copy_stage(DmsReadScope *s, const char *source, const char *stage,
    const DmsBytePatch *bytes, unsigned int count, int *created, int *retained)
{
    FILE *src, *dst;
    int ok;
    if (!created || !retained) return 0;
    *created = *retained = 0;
    if (!s || !source || !stage || (count && !bytes)) return 0;
    src = borrow(s, source);
    if (!src) return 0;
    dst = dms_read_scope_stage_begin(s, stage, created);
    if (!dst) { (void)release(s, src); return 0; }
    if (s->rotation_original && s->preparation_stage)
        DMS_ACT_TEST_POINT(DMS_ACT_TEST_EMPTY_STAGE);
    ok = copy_plan(src, dst, bytes, count);
    if (release(s, src) != 0) ok = 0;
    if (!ok || !dms_read_scope_stage_seal(s, dst)) return 0;
    *retained = 1;
    return 1;
}

DmsD1PrepareStatus dms_d1_prepare_guarded_stage(const char *source,
    const char *stage, const char *game_dir, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count, DmsD1PrepareReport *out)
{
    DmsReadScope *s;
    if (!out) return DMS_D1_PREPARE_ARGUMENT;
    memset(out, 0, sizeof(*out));
    if (!source || !*source || !stage || !game_dir || !*game_dir ||
        !intent || (count && !bytes) || !strcmp(source, stage))
        return out->status;
    if (!temporary_name(stage)) return out->status;
    s = dms_read_scope_create();
    if (!s) return out->status = DMS_D1_PREPARE_SCOPE_HELD;
    out->status = DMS_D1_PREPARE_PLAN_HELD;
    if (!acquire_required(s, source)) goto done;
    out->plan_status = dms_d1_review_installation_access(source, NULL, 0,
        game_dir, intent, bytes, count, &out->plan, &s->access);
    if (out->plan_status != DMS_D1_REVIEW_INCOMPLETE) goto done;
    if (dms_read_scope_check(s) != DMS_SCOPE_STABLE_OBSERVED) goto done;

    out->status = DMS_D1_PREPARE_STAGE_IO;
    if (!dms_read_scope_copy_stage(s, source, stage, bytes, count,
        &out->stage_created, &out->stage_retained)) goto done;

    /* Source and stage remain pinned throughout the actual byte and
       semantic review. Closing either handle would end the proof. */
    out->status = DMS_D1_PREPARE_STAGE_HELD;
    if (dms_read_scope_check(s) != DMS_SCOPE_STABLE_OBSERVED) goto done;
    out->staged_status = dms_d1_review_installation_access(source, stage, 1,
        game_dir, intent, bytes, count, &out->staged, &s->access);
    if (out->staged_status == DMS_D1_REVIEW_INCOMPLETE)
        out->status = DMS_D1_PREPARE_INCOMPLETE;
done:
    if (dms_read_scope_finish(s, &out->scope) != DMS_SCOPE_STABLE_OBSERVED)
        out->status = DMS_D1_PREPARE_SCOPE_HELD;
    return out->status;
}
