/* Synthetic capability probe only, never linked into the editor.
   Vista+ API; no real save paths or user arguments accepted. */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include "../platform/dms_activation_sequence.h"
#include "../platform/dms_read_scope_stage_internal.h"

typedef struct Fixture {
    char dir[MAX_PATH];
    HANDLE directory;
    HANDLE object[2];
    const char *leaf[3];
    int moves, refuse_move, insert_move, ambiguous_move, directory_verified;
    int relative;
    DWORD move_error;
} Fixture;

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) {
        ++failures;
        fprintf(stderr, "FAIL: %s (Win32 error %lu)\n", label,
                (unsigned long)GetLastError());
    }
}

static void path(const Fixture *f, const char *leaf, char out[MAX_PATH])
{
    /* Only fixed leaf names and the bounded, privately created dir. */
    sprintf(out, "%s\\%s", f->dir, leaf);
}

static HANDLE create_byte(const Fixture *f, const char *leaf, char value)
{
    char full[MAX_PATH];
    HANDLE h;
    DWORD n = 0;
    path(f, leaf, full);
    h = CreateFileA(full, GENERIC_READ | GENERIC_WRITE | DELETE, 0,
                   NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return h;
    if (!WriteFile(h, &value, 1, &n, NULL) || n != 1 ||
        !FlushFileBuffers(h)) {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
    }
    return h;
}

static HANDLE open_byte(const Fixture *f, const char *leaf, DWORD access)
{
    char full[MAX_PATH];
    path(f, leaf, full);
    return CreateFileA(full, access, 0, NULL, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, NULL);
}

static int byte_is(HANDLE h, char expected)
{
    char data[2];
    DWORD n = 0;
    return h != INVALID_HANDLE_VALUE &&
        SetFilePointer(h, 0, NULL, FILE_BEGIN) == 0 &&
        ReadFile(h, data, sizeof(data), &n, NULL) && n == 1 &&
        data[0] == expected;
}

static int same_id(HANDLE a, HANDLE b)
{
    BY_HANDLE_FILE_INFORMATION x, y;
    return GetFileInformationByHandle(a, &x) &&
        GetFileInformationByHandle(b, &y) &&
        (x.nFileIndexHigh || x.nFileIndexLow) &&
        x.dwVolumeSerialNumber == y.dwVolumeSerialNumber &&
        x.nFileIndexHigh == y.nFileIndexHigh &&
        x.nFileIndexLow == y.nFileIndexLow &&
        x.nNumberOfLinks == 1 && y.nNumberOfLinks == 1 &&
        !(x.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

/* An absolute destination is a different capability from RootDirectory.
   Observe the pinned synthetic directory at its path, without claiming
   a race-free binding of the entire real-world directory ancestry. */
static int directory_matches(const Fixture *f)
{
    BY_HANDLE_FILE_INFORMATION a, b;
    HANDLE h = CreateFileA(f->dir, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    int ok;
    if (h == INVALID_HANDLE_VALUE) return 0;
    ok = GetFileInformationByHandle(f->directory, &a) &&
        GetFileInformationByHandle(h, &b) &&
        (a.nFileIndexHigh || a.nFileIndexLow) &&
        a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
        a.nFileIndexHigh == b.nFileIndexHigh &&
        a.nFileIndexLow == b.nFileIndexLow &&
        (b.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        !(b.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT);
    CloseHandle(h);
    return ok;
}

static int matches(void *ctx, DmsActivationObject object, DmsActivationName name)
{
    Fixture *f = (Fixture *)ctx;
    char full[MAX_PATH];
    HANDLE named;
    int ok;
    if (!directory_matches(f)) return 0;
    path(f, f->leaf[name], full);
    named = CreateFileA(full, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (named == INVALID_HANDLE_VALUE) return 0;
    ok = same_id(f->object[object], named);
    CloseHandle(named);
    return ok;
}

static int absent(const Fixture *f, const char *leaf)
{
    char full[MAX_PATH];
    path(f, leaf, full);
    return GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES &&
        GetLastError() == ERROR_FILE_NOT_FOUND;
}

static int move_no_replace(void *ctx, DmsActivationObject object,
                           DmsActivationName dest)
{
    Fixture *f = (Fixture *)ctx;
    FILE_RENAME_INFO *info;
    HANDLE other;
    DWORD size;
    char full[MAX_PATH];
    const char *destination;
    int count, ok;
    ++f->moves;
    f->move_error = ERROR_SUCCESS;
    if (!directory_matches(f)) return 0;
    if (f->moves == f->insert_move) {
        other = create_byte(f, f->leaf[dest], 'X');
        check(other != INVALID_HANDLE_VALUE, "interloper creates previously absent name");
        if (other == INVALID_HANDLE_VALUE) return 0;
        CloseHandle(other);
    }
    if (f->moves == f->refuse_move) return 0;
    path(f, f->leaf[dest], full);
    destination = f->relative ? f->leaf[dest] : full;
    count = MultiByteToWideChar(CP_ACP, 0, destination, -1, NULL, 0);
    if (count <= 0 || count > MAX_PATH) return 0;
    size = (DWORD)(sizeof(*info) + (size_t)count * sizeof(WCHAR));
    info = (FILE_RENAME_INFO *)calloc(1, size);
    if (!info) return 0;
    info->ReplaceIfExists = FALSE;
    info->RootDirectory = f->relative ? f->directory : NULL;
    info->FileNameLength = (DWORD)((count - 1) * sizeof(WCHAR));
    ok = MultiByteToWideChar(CP_ACP, 0, destination, -1,
                            info->FileName, count) == count &&
        SetFileInformationByHandle(f->object[object], FileRenameInfo,
                                   info, size);
    if (!ok) {
        f->move_error = GetLastError();
        fprintf(stdout, "No-replace native move held (Win32 error %lu)\n",
                (unsigned long)f->move_error);
    }
    free(info);
    return ok && f->moves != f->ambiguous_move;
}

static DmsActivationResult rotate(Fixture *f)
{
    DmsActivationOps ops;
    ops.context = f;
    ops.matches = matches;
    ops.move_no_replace = move_no_replace;
    return dms_activation_rotate(&ops);
}

static void close_objects(Fixture *f)
{
    int i;
    for (i = 0; i < 2; ++i) {
        if (f->object[i] != INVALID_HANDLE_VALUE) CloseHandle(f->object[i]);
        f->object[i] = INVALID_HANDLE_VALUE;
    }
}

static int initialize(Fixture *f, int index)
{
    char temp[MAX_PATH];
    DWORD n;
    BY_HANDLE_FILE_INFORMATION info;
    memset(f, 0, sizeof(*f));
    f->directory = f->object[0] = f->object[1] = INVALID_HANDLE_VALUE;
    f->leaf[0] = "slot.bin";
    f->leaf[1] = "backup.bin";
    f->leaf[2] = "stage.tmp";
    n = GetTempPathA(sizeof(temp), temp);
    if (!n || n >= sizeof(temp) - 64) return 0;
    sprintf(f->dir, "%sdms-activation-%lu-%lu-%d", temp,
            (unsigned long)GetCurrentProcessId(),
            (unsigned long)GetTickCount(), index);
    if (!CreateDirectoryA(f->dir, NULL)) {
        /* Never clean up an existing directory. */
        f->dir[0] = '\0';
        return 0;
    }
    f->directory = CreateFileA(f->dir, FILE_LIST_DIRECTORY | FILE_ADD_FILE |
        FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (f->directory == INVALID_HANDLE_VALUE ||
        !GetFileInformationByHandle(f->directory, &info) ||
        !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
        (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) return 0;
    f->directory_verified = 1;
    f->object[0] = create_byte(f, f->leaf[0], 'O');
    f->object[1] = create_byte(f, f->leaf[2], 'S');
    return byte_is(f->object[0], 'O') && byte_is(f->object[1], 'S');
}

static void cleanup(Fixture *f)
{
    static const char *const leaves[] = {
        "slot.bin", "backup.bin", "stage.tmp", "backup2.bin", "dependency.bin", "missing.bin"
    };
    char full[MAX_PATH];
    unsigned int i;
    close_objects(f);
    if (f->directory != INVALID_HANDLE_VALUE) CloseHandle(f->directory);
    if (!f->directory_verified) return;
    /* This exclusively created synthetic directory is under the test
       process temp path. No recursive deletion and no input paths. */
    for (i = 0; i < sizeof(leaves)/sizeof(leaves[0]); ++i) {
        path(f, leaves[i], full);
        DeleteFileA(full);
    }
    check(RemoveDirectoryA(f->dir), "remove synthetic test directory");
}

static void test_case(int mode)
{
    Fixture f;
    HANDLE other, historical;
    char full[MAX_PATH];
    DmsActivationResult r;
    int ready = initialize(&f, mode);
    check(ready, "initialize isolated fixture and flush held objects");
    if (!ready) { cleanup(&f); return; }
    if (mode == 0) {
        path(&f, f.leaf[0], full);
        other = CreateFileA(full, GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        check(other == INVALID_HANDLE_VALUE, "exclusive original denies competing writer");
        if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
        check(!DeleteFileA(full), "exclusive original denies path deletion");
    }
    if (mode == 1) {
        other = create_byte(&f, f.leaf[1], 'X');
        check(other != INVALID_HANDLE_VALUE, "existing independent backup");
        if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
    }
    if (mode == 2) f.insert_move = 2;
    if (mode == 3) f.refuse_move = 2;
    if (mode == 4) f.ambiguous_move = 2;
    if (mode == 5) { f.refuse_move = 2; f.insert_move = 3; }
    r = rotate(&f);
    check(byte_is(f.object[0], 'O') && byte_is(f.object[1], 'S'),
          "same original and stage bytes remain readable by their held handles");
    if (mode == 0) {
        check(r == DMS_ACT_COMPLETE && matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) &&
              matches(&f, DMS_ACT_STAGE, DMS_ACT_SLOT) && absent(&f, f.leaf[2]),
              "handle-bound absolute-target no-replace rotation");
        if (r != DMS_ACT_COMPLETE) { cleanup(&f); return; }
        /* Restore the historical data via a NEW stage. Retain the
           current slot as a separate backup, never move the selection. */
        close_objects(&f);
        historical = open_byte(&f, "backup.bin", GENERIC_READ);
        check(byte_is(historical, 'O'), "historical backup retained");
        f.leaf[1] = "backup2.bin";
        f.object[0] = open_byte(&f, f.leaf[0], GENERIC_READ | DELETE);
        f.object[1] = create_byte(&f, f.leaf[2], 'O');
        check(byte_is(f.object[0], 'S') && byte_is(f.object[1], 'O'),
              "restore candidate and current slot independently read");
        check(rotate(&f) == DMS_ACT_COMPLETE &&
              matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) &&
              matches(&f, DMS_ACT_STAGE, DMS_ACT_SLOT) &&
              byte_is(f.object[0], 'S') && byte_is(f.object[1], 'O') &&
              byte_is(historical, 'O'), "restore rotates current and preserves selection");
        if (historical != INVALID_HANDLE_VALUE) CloseHandle(historical);
    } else if (mode == 1) {
        other = open_byte(&f, f.leaf[1], GENERIC_READ);
        check(r == DMS_ACT_BACKUP_HELD && byte_is(other, 'X') &&
              matches(&f, DMS_ACT_OLD, DMS_ACT_SLOT) &&
              matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP), "backup collision is no-clobber");
        if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
    } else if (mode == 2 || mode == 5) {
        other = open_byte(&f, f.leaf[0], GENERIC_READ);
        check(r == DMS_ACT_RECOVERY_REQUIRED && byte_is(other, 'X') &&
              matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) &&
              matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP),
              "new game slot survives attempted activation or rollback");
        if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
    } else if (mode == 3) {
        check(r == DMS_ACT_ROLLED_BACK && absent(&f, f.leaf[1]) &&
              matches(&f, DMS_ACT_OLD, DMS_ACT_SLOT) &&
              matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP),
              "rollback uses original held handle and empty target");
    } else {
        check(r == DMS_ACT_RECOVERY_REQUIRED &&
              matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) &&
              matches(&f, DMS_ACT_STAGE, DMS_ACT_SLOT),
              "reported failure after real rename does not trigger blind rollback");
    }
    cleanup(&f);
}

/* Separate fixture and one attempt: an unsupported relative call
   is a measured capability boundary, not a reason to retry the
   operation using an absolute path or less protective API. */
static void test_relative(void)
{
    Fixture f;
    int ready = initialize(&f, 6);
    int ok;
    check(ready, "initialize separate relative-rename capability fixture");
    if (!ready) { cleanup(&f); return; }
    f.relative = 1;
    ok = move_no_replace(&f, DMS_ACT_OLD, DMS_ACT_BACKUP);
    if (ok) {
        check(matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) &&
            absent(&f, f.leaf[0]), "relative destination supported");
        printf("RootDirectory-relative capability: supported\n");
    } else {
        check(f.move_error == ERROR_INVALID_PARAMETER &&
            matches(&f, DMS_ACT_OLD, DMS_ACT_SLOT) &&
            absent(&f, f.leaf[1]), "relative destination refused without change");
        printf("RootDirectory-relative capability: refused (%lu)\n",
            (unsigned long)f.move_error);
    }
    check(matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP) &&
          byte_is(f.object[0], 'O') && byte_is(f.object[1], 'S'),
          "relative capability probe preserves both objects");
    cleanup(&f);
}

/* Exercise the real retained C streams as native move operands. No
   DGSS path is accepted, and no actual production save is activated. */
static void test_scope_rotation(int mode)
{
    Fixture f;
    DmsReadScope *scope = NULL;
    DmsReadScopeReport report;
    DmsReadAccess *access;
    DmsActivationResult result;
    DmsReadScopeStatus status;
    FILE *original, *writer, *reader, *old_stream, *stage_stream;
    HANDLE h;
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    char dependency[MAX_PATH], missing[MAX_PATH];
    int created, ready;
    BY_HANDLE_FILE_INFORMATION before[2], after[2];
    unsigned int expected_mask = 0;
    SYSTEMTIME old_date;
    FILETIME old_time;
    ready = initialize(&f, 10 + mode);
    check(ready, "initialize scoped rotation fixture");
    if (!ready) { cleanup(&f); return; }
    /* Make the original creation timestamp visibly different. This
       can expose file tunneling when the stage inherits the slot name. */
    memset(&old_date, 0, sizeof(old_date));
    old_date.wYear = 2000; old_date.wMonth = 1; old_date.wDay = 1;
    check(SystemTimeToFileTime(&old_date, &old_time) &&
          SetFileTime(f.object[0], &old_time, NULL, NULL),
          "set distinct original creation timestamp");
    close_objects(&f);
    path(&f, f.leaf[0], slot);
    path(&f, f.leaf[1], backup);
    path(&f, f.leaf[2], stage);
    path(&f, "dependency.bin", dependency);
    path(&f, "missing.bin", missing);
    check(DeleteFileA(stage), "remove synthetic unvalidated stage");
    h = create_byte(&f, "dependency.bin", 'D');
    check(h != INVALID_HANDLE_VALUE, "create synthetic resource");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    scope = dms_read_scope_create_rotation(slot);
    check(scope != NULL, "create explicit rotation-capable read scope");
    if (!scope) { cleanup(&f); return; }
    access = dms_read_scope_access(scope);
    original = access->open(access->context, slot);
    ready = original && fgetc(original) == 'O' && fgetc(original) == EOF;
    if (original) ready = access->close(access->context, original) == 0 && ready;
    check(ready, "validate original through scoped stream");
    reader = access->open(access->context, dependency);
    ready = reader && fgetc(reader) == 'D';
    if (reader) ready = access->close(access->context, reader) == 0 && ready;
    check(ready, "hold read-only dependency");
    check(!access->open(access->context, missing), "cache missing dependency");
    writer = dms_read_scope_stage_begin(scope, stage, &created);
    ready = writer && created && fputc('S', writer) == 'S';
    if (mode == 4) {
        check(ready && !dms_read_scope_rotation_handoff(scope, stage, &old_stream,
            &stage_stream) && !old_stream && !stage_stream,
            "unsealed stage cannot enter rotation");
        status = dms_read_scope_finish(scope, &report);
        check(status == DMS_SCOPE_BUSY, "unsealed failure is sticky");
        cleanup(&f); return;
    }
    ready = ready && dms_read_scope_stage_seal(scope, writer);
    check(ready, "flush and seal rotation-capable stage");
    reader = access->open(access->context, stage);
    ready = reader && reader == writer && fgetc(reader) == 'S' && fgetc(reader) == EOF;
    if (reader) ready = access->close(access->context, reader) == 0 && ready;
    check(ready, "independently reread same stage stream");
    ready = dms_read_scope_rotation_handoff(scope, stage, &old_stream, &stage_stream);
    check(ready && old_stream == original && stage_stream == writer,
          "handoff retains exact validated C streams");
    if (!ready) { dms_read_scope_finish(scope, &report); cleanup(&f); return; }
    /* Handles belong to the scope; this test borrows them only for the
       existing native move callbacks (no new data open). */
    f.object[0] = (HANDLE)_get_osfhandle(_fileno(old_stream));
    f.object[1] = (HANDLE)_get_osfhandle(_fileno(stage_stream));
    check(byte_is(f.object[0], 'O') && byte_is(f.object[1], 'S'),
          "native move operands are validated held objects");
    if (mode == 3) {
        check(!access->open(access->context, slot), "terminal handoff forbids parser reborrow");
        status = dms_read_scope_rotation_finish(scope, slot, stage, &report);
        check(status == DMS_SCOPE_BUSY, "terminal handoff violation held");
    } else if (mode == 5) {
        h = create_byte(&f, "missing.bin", 'M');
        check(h != INVALID_HANDLE_VALUE, "new previously absent dependency");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        check(dms_read_scope_check(scope) == DMS_SCOPE_CHANGED,
              "frozen scope still detects dependency substitution");
        status = dms_read_scope_rotation_finish(scope, slot, stage, &report);
        check(status == DMS_SCOPE_CHANGED && f.moves == 0, "dependency change held without move");
    } else {
        if (mode == 1) f.insert_move = 2;
        if (mode == 2) f.refuse_move = 2;
        ready = GetFileInformationByHandle(f.object[0], &before[0]) &&
            GetFileInformationByHandle(f.object[1], &before[1]);
        check(ready, "capture pre-rotation metadata");
        result = rotate(&f);
        check(result == (mode == 0 ? DMS_ACT_COMPLETE :
              mode == 1 ? DMS_ACT_RECOVERY_REQUIRED : DMS_ACT_ROLLED_BACK),
              "scope-backed rotation reports exact namespace outcome");
        check(byte_is(f.object[0], 'O') && byte_is(f.object[1], 'S'),
              "both original validated handles retain their bytes");
        ready = ready && GetFileInformationByHandle(f.object[0], &after[0]) &&
            GetFileInformationByHandle(f.object[1], &after[1]);
        check(ready, "capture post-rotation metadata");
        if (ready) {
            if (mode != 2 && CompareFileTime(&before[0].ftCreationTime,
                &after[0].ftCreationTime) != 0) expected_mask |= 1U;
            if (mode == 0 && CompareFileTime(&before[1].ftCreationTime,
                &after[1].ftCreationTime) != 0) expected_mask |= 2U;
        }
        status = dms_read_scope_rotation_finish(scope,
            mode == 2 ? slot : backup, mode == 0 ? slot : stage, &report);
        printf("Scope rotation mode %d: result=%d status=%d metadata mask=%u expected=%u opens=%u missing=%u reused=%u\n",
            mode, (int)result, (int)status, report.rotation_creation_changed,
            expected_mask, report.opened, report.missing, report.reused);
        check(status == DMS_SCOPE_STABLE_OBSERVED && report.opened == 3 &&
              report.missing == 1 && report.reused == 1 &&
              report.rotation_creation_changed == expected_mask,
              "finish checks final observed bindings and every dependency");
    }
    f.object[0] = f.object[1] = INVALID_HANDLE_VALUE;
    cleanup(&f);
}

int main(void)
{
    int mode;
    test_relative();
    for (mode = 0; mode < 6; ++mode) test_case(mode);
    for (mode = 0; mode < 6; ++mode) test_scope_rotation(mode);
    printf("Win32 handle activation capability: %d checks, %d failures\n",
           checks, failures);
    return failures ? 1 : 0;
}
