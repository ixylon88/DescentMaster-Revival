/* Synthetic capability probe only, never linked into the editor.
   Vista+ API; the internal subprocess accepts only synthetic fixture tokens. */
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0600
#include <windows.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include "../platform/dms_activation_sequence.h"
#include "../platform/dms_activation_receipt.h"
#include "../platform/dms_fingerprint_win32.h"
#include "../platform/dms_recovery_review.h"
#include "../platform/dms_recovery_binding_win32.h"
#include "../platform/dms_activation_prepare_win32.h"
#include "../platform/dms_recovery_archive.h"
#include "../platform/dms_rename_win32.h"
#include "../platform/dms_read_scope_stage_internal.h"
#include "test_d1_intent_args.h"
#include "../platform/dms_activation_test_checkpoint.h"

typedef struct Fixture {
    char dir[MAX_PATH];
    HANDLE directory;
    HANDLE object[2];
    const char *leaf[3];
    int moves, refuse_move, insert_move, ambiguous_move, directory_verified;
    int relative;
    DWORD move_error;
} Fixture;

#ifdef DMS_ACTIVATION_TEST_CHECKPOINTS
static int interrupt_point = -1, pause_point = -1;

void dms_activation_test_checkpoint(DmsActivationTestPoint point)
{
    if ((int)point == pause_point) {
        /* Synthetic driver can change an absent namespace leaf while
           handles stay held. No hook in production builds. */
        printf("checkpoint=%d\n", (int)point);
        fflush(stdout);
        if (getchar() != 'c') ExitProcess(0xfeU);
    }
    if ((int)point != interrupt_point) return;
    /* Actual abrupt termination of the full adapter. Do not close or
       flush any stream here; not even a normal return from the test. */
    TerminateProcess(GetCurrentProcess(), 0xe0U + (UINT)point);
    ExitProcess(0xffU); /* termination did not occur; distinct failure */
}
#endif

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

static int matches_handle_leaf(const Fixture *f, HANDLE object, const char *leaf)
{
    char full[MAX_PATH];
    HANDLE named;
    int ok;
    if (!directory_matches(f)) return 0;
    path(f, leaf, full);
    named = CreateFileA(full, FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (named == INVALID_HANDLE_VALUE) return 0;
    ok = same_id(object, named);
    CloseHandle(named);
    return ok;
}

static int matches(void *ctx, DmsActivationObject object, DmsActivationName name)
{
    Fixture *f = (Fixture *)ctx;
    return matches_handle_leaf(f, f->object[object], f->leaf[name]);
}

static int absent(const Fixture *f, const char *leaf)
{
    char full[MAX_PATH];
    path(f, leaf, full);
    return GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES &&
        GetLastError() == ERROR_FILE_NOT_FOUND;
}

static int move_handle_no_replace(Fixture *f, HANDLE object, const char *leaf)
{
    HANDLE other;
    char full[MAX_PATH];
    int ok;
    ++f->moves;
    f->move_error = ERROR_SUCCESS;
    if (!directory_matches(f)) return 0;
    if (f->moves == f->insert_move) {
        other = create_byte(f, leaf, 'X');
        check(other != INVALID_HANDLE_VALUE, "interloper creates previously absent name");
        if (other == INVALID_HANDLE_VALUE) return 0;
        CloseHandle(other);
    }
    if (f->moves == f->refuse_move) return 0;
    path(f, leaf, full);
    ok = dms_win32_rename_no_replace(object, f->relative ? f->directory : NULL,
        f->relative ? leaf : full, &f->move_error);
    if (!ok)
        fprintf(stdout, "No-replace native move held (Win32 error %lu)\n",
                (unsigned long)f->move_error);
    return ok && f->moves != f->ambiguous_move;
}

static int move_no_replace(void *ctx, DmsActivationObject object,
                           DmsActivationName dest)
{
    Fixture *f = (Fixture *)ctx;
    return move_handle_no_replace(f, f->object[object], f->leaf[dest]);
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
        "slot.bin", "backup.bin", "stage.tmp", "backup2.bin", "dependency.bin", "missing.bin", DMS_RECOVERY_RECEIPT_LEAF, "oldintent.bin", "DMSR0000.RCV"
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

/* Synthetic one-byte scope probe, not a DGSS validation shortcut.
   Deterministically introduce namespace changes after the handoff. */
static void test_single_move_scope(int mode, int returning)
{
    Fixture f;
    DmsReadScope *scope;
    DmsReadAccess *access;
    DmsReadScopeReport report;
    DmsRecoveryScopeEvidence evidence, after;
    DmsReadScopeStatus status;
    FILE *reader, *operand_stream = NULL;
    HANDLE h, moved_handle;
    char receipt[MAX_PATH], target[MAX_PATH], slot[MAX_PATH], stage[MAX_PATH], missing[MAX_PATH];
    char backup[MAX_PATH], dependency[MAX_PATH];
    const char *operand_leaf, *target_leaf, *operand_path, *original_path;
    int operand_byte;
    int ready, moved = 0;
    ready = initialize(&f, 80 + mode + returning * 10);
    check(ready, "initialize single-move scope fixture");
    if (!ready) { cleanup(&f); return; }
    close_objects(&f);
    h = create_byte(&f, DMS_RECOVERY_RECEIPT_LEAF, 'R');
    ready = h != INVALID_HANDLE_VALUE;
    if (ready) CloseHandle(h);
    check(ready, "create synthetic receipt");
    if (!ready) { cleanup(&f); return; }
    path(&f, DMS_RECOVERY_RECEIPT_LEAF, receipt);
    operand_leaf = returning ? f.leaf[1] : DMS_RECOVERY_RECEIPT_LEAF;
    target_leaf = returning ? f.leaf[0] : "DMSR0000.RCV";
    path(&f, target_leaf, target);
    path(&f, f.leaf[0], slot);
    path(&f, f.leaf[2], stage);
    path(&f, f.leaf[1], backup);
    path(&f, returning ? f.leaf[0] : f.leaf[1], missing);
    path(&f, "missing.bin", dependency);
    if (returning) {
        ready = MoveFileA(slot, backup);
        check(ready, "prepare synthetic gap");
        if (!ready) { cleanup(&f); return; }
    }
    operand_path = returning ? backup : receipt;
    original_path = returning ? backup : slot;
    operand_byte = returning ? 'O' : 'R';

    scope = dms_read_scope_create_recovery_move(operand_path, 0);
    check(scope != NULL, "create strict single-operand DELETE scope");
    if (!scope) { cleanup(&f); return; }
    access = dms_read_scope_access(scope);
    reader = access->open(access->context, receipt);
    ready = reader && fgetc(reader) == 'R' && fgetc(reader) == EOF;
    if (reader) ready = access->close(access->context, reader) == 0 && ready;
    check(ready, "initial receipt read");
    reader = access->open(access->context, original_path);
    ready = reader && fgetc(reader) == 'O';
    if (reader) ready = access->close(access->context, reader) == 0 && ready;
    check(ready, "hold original game object");
    reader = access->open(access->context, stage);
    ready = reader && fgetc(reader) == 'S';
    if (reader) ready = access->close(access->context, reader) == 0 && ready;
    check(ready, "hold stage game object");
    check(!access->open(access->context, missing), "cache missing game leaf");
    check(!access->open(access->context, dependency), "cache another missing dependency");
    check(dms_read_scope_recovery_evidence(scope, &evidence) && evidence.count == 5,
          "strict move scope exports ordinary comparable evidence");
    if (mode == 0)
        check(!dms_read_scope_recovery_move_evidence(scope, target, returning, &after) && !after.count,
              "mapped single-move evidence unavailable before handoff");
    check(!dms_read_scope_preparation_evidence(scope, &after) && !after.count,
          "single-move recovery scope cannot export preparation evidence");
    check(!DeleteFileA(receipt) && !DeleteFileA(original_path) && !DeleteFileA(stage),
          "held receipt and game objects deny ordinary deletion");
    ready = dms_read_scope_recovery_move_handoff(scope, &operand_stream);
    check(ready, "handoff retains operand handle");
    if (ready) {
        moved_handle = (HANDLE)_get_osfhandle(_fileno(operand_stream));
        if (mode == 1) {
            h = create_byte(&f, target_leaf, 'X');
            check(h != INVALID_HANDLE_VALUE, "late synthetic destination collision");
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        }
        moved = move_handle_no_replace(&f, moved_handle, target_leaf);
        check(moved == (mode != 1), "one no-replace attempt");
        check(matches_handle_leaf(&f, moved_handle,
            moved ? target_leaf : operand_leaf),
            "same operand object at observed name");
        reader = access->open(access->context, operand_path);
        ready = reader == operand_stream && fgetc(reader) == operand_byte && fgetc(reader) == EOF;
        if (reader) ready = access->close(access->context, reader) == 0 && ready;
        check(ready, "reread held operand through original cache key");
        if (mode == 2 || mode == 3) {
            h = create_byte(&f, mode == 2 ? operand_leaf : "missing.bin", 'N');
            check(h != INVALID_HANDLE_VALUE, "late active or missing leaf appears");
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        }
        if (mode == 4) {
            path(&f, "dependency.bin", dependency);
            check(!access->open(access->context, dependency), "new path forbidden after handoff");
        }
    }
    if (moved && mode == 0)
        check(dms_read_scope_recovery_move_evidence(scope, target, returning, &after) &&
              dms_read_scope_same_recovery_evidence(&evidence, &after),
              "mapped move keeps original cache keys and metadata");
    if (moved && (mode == 2 || mode == 3))
        check(!dms_read_scope_recovery_move_evidence(scope, target, returning, &after),
              "mapped move rejects foreign vacated or dependency leaf");
    status = moved ? dms_read_scope_recovery_move_finish(scope, target, returning, &report) :
        dms_read_scope_finish(scope, &report);
    check(status == (mode == 2 || mode == 3 || (returning && mode == 1) ? DMS_SCOPE_CHANGED :
        mode == 4 ? DMS_SCOPE_BUSY : DMS_SCOPE_STABLE_OBSERVED),
        "finish checks new binding, old absence and all cached dependencies");
    if (mode == 1) {
        h = open_byte(&f, target_leaf, GENERIC_READ);
        check(byte_is(h, 'X'), "late collision remains untouched");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    }
    h = open_byte(&f, returning && !moved ? f.leaf[1] : f.leaf[0], GENERIC_READ);
    check(byte_is(h, 'O'), "original byte preserved");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    h = open_byte(&f, f.leaf[2], GENERIC_READ);
    check(byte_is(h, 'S'), "stage byte preserved");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    if (returning) {
        h = open_byte(&f, DMS_RECOVERY_RECEIPT_LEAF, GENERIC_READ);
        check(byte_is(h, 'R'), "active receipt unchanged by return");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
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

/* Subprocess test only. Fixed synthetic leaf names, never a game path. */
/* Deterministic namespace changes in the strict activation scope. The
   full DGSS adapter is exercised separately without fault injection. */
static void test_strict_activation_scope(int mode)
{
    Fixture f;
    DmsReadScope *scope;
    DmsReadAccess *access;
    DmsReadScopeReport report;
    DmsRecoveryScopeEvidence before, evidence;
    DmsReadScopeStatus expected = DMS_SCOPE_STABLE_OBSERVED;
    DmsRecoveryState state = DMS_REC_ORIGINAL_IN_SLOT;
    FILE *reader, *writer, *old_stream = NULL, *stage_stream = NULL;
    HANDLE h, old_handle, stage_handle;
    char slot[MAX_PATH], backup[MAX_PATH], stage[MAX_PATH], missing[MAX_PATH];
    int ready, created;
    ready = initialize(&f, 110 + mode);
    check(ready, "initialize strict activation fixture");
    if (!ready) { cleanup(&f); return; }
    close_objects(&f);
    path(&f, f.leaf[0], slot);
    path(&f, f.leaf[1], backup);
    path(&f, f.leaf[2], stage);
    path(&f, "missing.bin", missing);
    check(DeleteFileA(stage), "remove unvalidated synthetic Stage");
    scope = dms_read_scope_create_activation(slot, stage, 1);
    check(scope != NULL, "strict activation scope created");
    if (!scope) { cleanup(&f); return; }
    access = dms_read_scope_access(scope);
    reader = access->open(access->context, slot);
    ready = reader && fgetc(reader) == 'O';
    if (reader) ready = access->close(access->context, reader) == 0 && ready;
    check(ready, "strictly hold original");
    check(!access->open(access->context, backup), "cache missing backup");
    check(!access->open(access->context, missing), "cache missing resource");
    writer = dms_read_scope_stage_begin(scope, stage, &created);
    ready = writer && created && fputc('S', writer) == 'S' &&
        dms_read_scope_stage_seal(scope, writer);
    check(ready, "strict Stage creation and seal");
    check(!dms_read_scope_preparation_evidence(scope, &evidence) && !evidence.count,
          "activation cannot export ordinary preparation evidence");
    check(!dms_read_scope_recovery_evidence(scope, &evidence) && !evidence.count,
          "activation cannot export recovery offer evidence");
    check(!dms_read_scope_activation_evidence(scope, DMS_REC_ORIGINAL_IN_BACKUP, &evidence),
          "pre-handoff evidence requires original layout");
    check(dms_read_scope_activation_evidence(scope, state, &before) && before.count == 4,
          "export strict original layout cache keys");
    if (mode == 1) {
        h = create_byte(&f, f.leaf[1], 'X');
        check(h != INVALID_HANDLE_VALUE, "backup occupied before handoff");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        check(!dms_read_scope_activation_handoff(scope, backup, &old_stream, &stage_stream),
              "strict handoff refuses changed missing backup");
        check(dms_read_scope_finish(scope, &report) == DMS_SCOPE_CHANGED,
              "backup change detected before any move");
        check(f.moves == 0, "no rename attempted");
        cleanup(&f); return;
    }
    ready = dms_read_scope_activation_handoff(scope, backup, &old_stream, &stage_stream);
    check(ready && old_stream == reader && stage_stream == writer,
          "strict handoff keeps original and Stage pointers");
    if (!ready) { dms_read_scope_finish(scope, &report); cleanup(&f); return; }
    old_handle = (HANDLE)_get_osfhandle(_fileno(old_stream));
    stage_handle = (HANDLE)_get_osfhandle(_fileno(stage_stream));
    check(dms_read_scope_activation_check(scope, state) == DMS_SCOPE_STABLE_OBSERVED,
          "strict original layout stable");
    check(dms_read_scope_activation_evidence(scope, state, &evidence) &&
          dms_read_scope_same_recovery_evidence(&before, &evidence),
          "mapped layout retains original cache metadata keys");
    ready = move_handle_no_replace(&f, old_handle, f.leaf[1]);
    check(ready, "move original to empty backup");
    if (ready) {
        state = DMS_REC_ORIGINAL_IN_BACKUP;
        check(dms_read_scope_activation_check(scope, state) == DMS_SCOPE_STABLE_OBSERVED,
              "strict gap layout stable; slot now missing");
        check(dms_read_scope_activation_evidence(scope, state, &evidence) &&
              dms_read_scope_same_recovery_evidence(&before, &evidence),
              "mapped layout retains original cache metadata keys");
        reader = access->open(access->context, slot);
        ready = reader == old_stream && fgetc(reader) == 'O';
        if (reader) ready = access->close(access->context, reader) == 0 && ready;
        check(ready, "original cache key still uses exact original stream");
        if (mode == 2) {
            f.insert_move = 2;
            check(!move_handle_no_replace(&f, stage_handle, f.leaf[0]),
                "late slot collision refuses Stage rename");
            expected = DMS_SCOPE_CHANGED;
        } else if (mode == 3) {
            h = create_byte(&f, "missing.bin", 'M');
            check(h != INVALID_HANDLE_VALUE, "new missing resource during gap");
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
            expected = DMS_SCOPE_CHANGED;
        } else if (mode == 4) {
            f.refuse_move = 2;
            check(!move_handle_no_replace(&f, stage_handle, f.leaf[0]),
                "simulated second-call refusal leaves gap");
        } else if (mode == 6) {
            char uncached[MAX_PATH];
            path(&f, "dependency.bin", uncached);
            check(!access->open(access->context, uncached), "no new acquisition after handoff");
            expected = DMS_SCOPE_BUSY;
        } else {
            ready = move_handle_no_replace(&f, stage_handle, f.leaf[0]);
            check(ready, "activate held Stage");
            if (ready) {
                state = DMS_REC_STAGE_IN_SLOT;
                check(dms_read_scope_activation_check(scope, state) == DMS_SCOPE_STABLE_OBSERVED,
                      "strict terminal layout stable; temporary now missing");
                check(dms_read_scope_activation_evidence(scope, state, &evidence) &&
                      dms_read_scope_same_recovery_evidence(&before, &evidence),
                      "mapped layout retains original cache metadata keys");
                if (mode == 5) {
                    h = create_byte(&f, f.leaf[2], 'N');
                    check(h != INVALID_HANDLE_VALUE, "new vacated temporary name");
                    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
                    expected = DMS_SCOPE_CHANGED;
                }
            }
        }
    }
    check(byte_is(old_handle, 'O') && byte_is(stage_handle, 'S'),
          "both retained handles preserve bytes");
    check(dms_read_scope_activation_finish(scope, state, &report) == expected,
          "strict finish validates exact layout and all dependencies");
    check(f.moves <= 2, "no rollback or retry in strict fixtures");
    if (mode == 2) {
        h = open_byte(&f, f.leaf[0], GENERIC_READ);
        check(byte_is(h, 'X'), "late foreign slot preserved");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    }
    if (mode == 4) check(absent(&f, f.leaf[0]), "failed activation leaves true gap");
    cleanup(&f);
}


static void receipt_id(const BY_HANDLE_FILE_INFORMATION *info, DmsReceiptId *id)
{
    id->volume = info->dwVolumeSerialNumber;
    id->high = info->nFileIndexHigh;
    id->low = info->nFileIndexLow;
}

static int ordinary(HANDLE h, BY_HANDLE_FILE_INFORMATION *info)
{
    return h != INVALID_HANDLE_VALUE && GetFileType(h) == FILE_TYPE_DISK &&
        GetFileInformationByHandle(h, info) && info->nNumberOfLinks == 1 &&
        !(info->dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

static int directory_id(const Fixture *f, DmsReceiptId *id)
{
    BY_HANDLE_FILE_INFORMATION info;
    if (!directory_matches(f) ||
        !GetFileInformationByHandle(f->directory, &info)) return 0;
    receipt_id(&info, id);
    return 1;
}

static HANDLE receipt_open(const Fixture *f, const char *leaf, DWORD access,
                           DWORD disposition)
{
    char full[MAX_PATH];
    path(f, leaf, full);
    return CreateFileA(full, access, 0, NULL, disposition,
                       FILE_FLAG_OPEN_REPARSE_POINT, NULL);
}

/* The synthetic test still requires exactly one byte. A duplicated
   handle is a reference to the same already opened object, not another
   path acquisition; wrapping it in a read stream preserves ownership
   of the original handle for the experiment's subsequent rename. */
static int receipt_object(HANDLE h, DmsReceiptObject *o)
{
    HANDLE duplicate;
    int fd, ok;
    FILE *f;
    if (h == INVALID_HANDLE_VALUE ||
        !DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &duplicate,
            0, FALSE, DUPLICATE_SAME_ACCESS)) return 0;
    fd = _open_osfhandle((intptr_t)duplicate, _O_RDONLY | _O_BINARY);
    if (fd < 0) { CloseHandle(duplicate); return 0; }
    f = _fdopen(fd, "rb");
    if (!f) { _close(fd); return 0; }
    ok = dms_win32_fingerprint(f, o) && !o->size_high && o->size_low == 1;
    return fclose(f) == 0 && ok;
}

static int read_receipt(HANDLE h, DmsActivationReceipt *r)
{
    BY_HANDLE_FILE_INFORMATION info;
    unsigned char wire[DMS_RECEIPT_SIZE + 1];
    DWORD n = 0;
    return ordinary(h, &info) && !info.nFileSizeHigh &&
        info.nFileSizeLow == DMS_RECEIPT_SIZE &&
        SetFilePointer(h, 0, NULL, FILE_BEGIN) == 0 &&
        ReadFile(h, wire, sizeof(wire), &n, NULL) &&
        n == DMS_RECEIPT_SIZE && dms_receipt_decode(wire, n, r);
}

static int fixture_names(const Fixture *f, const DmsActivationReceipt *r)
{
    return !strcmp(f->leaf[0], r->leaf[0]) &&
        !strcmp(f->leaf[1], r->leaf[1]) && !strcmp(f->leaf[2], r->leaf[2]);
}

/* CREATE_NEW, full write, flush, readback from the same held handle.
   Failure never permits a rename; any partial receipt is left in place. */
static HANDLE persist_receipt(Fixture *f, const DmsActivationReceipt *r)
{
    DmsActivationReceipt back;
    unsigned char wire[DMS_RECEIPT_SIZE], encoded[DMS_RECEIPT_SIZE];
    DWORD n = 0;
    HANDLE h;
    if (!dms_receipt_encode(r, wire, sizeof(wire))) return INVALID_HANDLE_VALUE;
    h = receipt_open(f, DMS_RECOVERY_RECEIPT_LEAF, GENERIC_READ | GENERIC_WRITE, CREATE_NEW);
    if (h == INVALID_HANDLE_VALUE) return h;
    if (!WriteFile(h, wire, sizeof(wire), &n, NULL) || n != sizeof(wire) ||
        !FlushFileBuffers(h) || !read_receipt(h, &back) ||
        !dms_receipt_encode(&back, encoded, sizeof(encoded)) ||
        memcmp(wire, encoded, sizeof(wire))) {
        CloseHandle(h);
        return INVALID_HANDLE_VALUE;
    }
    return h;
}

static HANDLE pin_receipt_directory(const char *dir)
{
    return CreateFileA(dir, FILE_LIST_DIRECTORY | FILE_ADD_FILE | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
}

/* Only exact canonical dms-activation-<pid>-<tick>-<index> tokens.
   Do not accept paths, and never replace an existing name. */
static int receipt_child(const char *token, const char *phase_text)
{
    Fixture f;
    static const unsigned char digest_o[DMS_RECEIPT_DIGEST] = {
        0xc4,0x69,0x4f,0x2e,0x93,0xd5,0xc4,0xe7,0xd5,0x1f,0x9c,0x5d,0xeb,0x75,0xe6,0xcc,
        0x8b,0xe5,0xe1,0x11,0x41,0x78,0xc6,0xa4,0x5b,0x6f,0xc2,0xc5,0x66,0xa0,0xaa,0x8c
    };
    DmsActivationReceipt r;
    HANDLE receipt, foreign;
    char canonical[80], temp[MAX_PATH];
    unsigned long pid, tick;
    int index, phase;
    DWORD n;
    if (strlen(token) >= sizeof(canonical) || strlen(phase_text) != 1 ||
        phase_text[0] < '0' || phase_text[0] > '4') return 2;
    phase = phase_text[0] - '0';
    if (sscanf(token, "dms-activation-%lu-%lu-%d", &pid, &tick, &index) != 3 ||
        index < 20 || index > 50) return 2;
    sprintf(canonical, "dms-activation-%lu-%lu-%d", pid, tick, index);
    if (strcmp(token, canonical)) return 2;
    memset(&f, 0, sizeof(f));
    f.leaf[0] = "slot.bin"; f.leaf[1] = "backup.bin"; f.leaf[2] = "stage.tmp";
    n = GetTempPathA(sizeof(temp), temp);
    if (!n || n >= sizeof(temp) - 80) return 2;
    sprintf(f.dir, "%s%s", temp, canonical);
    memset(&r, 0, sizeof(r));
    r.operation = (index % 2) ? 2U : 1U;
    strcpy(r.leaf[0], f.leaf[0]); strcpy(r.leaf[1], f.leaf[1]);
    strcpy(r.leaf[2], f.leaf[2]);
    f.directory = pin_receipt_directory(f.dir);
    if (f.directory == INVALID_HANDLE_VALUE || !directory_id(&f, &r.directory)) return 3;
    f.object[0] = receipt_open(&f, f.leaf[0], GENERIC_READ | DELETE, OPEN_EXISTING);
    f.object[1] = receipt_open(&f, f.leaf[2], GENERIC_READ | DELETE, OPEN_EXISTING);
    if (!byte_is(f.object[0], 'O') || !byte_is(f.object[1], 'S') ||
        !receipt_object(f.object[0], &r.original) || !receipt_object(f.object[1], &r.stage) ||
        memcmp(r.original.sha256, digest_o, sizeof(digest_o)) ||
        !absent(&f, f.leaf[1]) || !matches(&f, DMS_ACT_OLD, DMS_ACT_SLOT) ||
        !matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP)) return 4;
    receipt = persist_receipt(&f, &r);
    if (receipt == INVALID_HANDLE_VALUE) return 5;
    if (phase >= 1 && (!move_no_replace(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) ||
        !matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP))) return 6;
    if (phase == 2 && (!move_no_replace(&f, DMS_ACT_STAGE, DMS_ACT_SLOT) ||
        !matches(&f, DMS_ACT_STAGE, DMS_ACT_SLOT))) return 7;
    if (phase >= 3) {
        foreign = create_byte(&f, f.leaf[0], phase == 3 ? 'X' : 'O');
        if (foreign == INVALID_HANDLE_VALUE) return 8;
        CloseHandle(foreign);
        if (move_no_replace(&f, DMS_ACT_STAGE, DMS_ACT_SLOT) ||
            !matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) ||
            !matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP)) return 9;
    }
    /* Actual abrupt self-termination: no fclose, CloseHandle, cleanup
       callbacks or normal C exit after the selected namespace boundary. */
    if (!TerminateProcess(GetCurrentProcess(), 0xd5U)) return 10;
    return 11; /* normal return can never masquerade as the crash */
}

static int launch_receipt_child(const Fixture *f, int phase, DWORD expected)
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char exe[MAX_PATH], command[160];
    const char *token = strrchr(f->dir, '\\');
    DWORD n, code = 0;
    int ok;
    n = GetModuleFileNameA(NULL, exe, sizeof(exe));
    if (!token || !n || n >= sizeof(exe)) return 0;
    sprintf(command, "dms-probe --receipt-child %s %d", token + 1, phase);
    memset(&si, 0, sizeof(si)); si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    if (!CreateProcessA(exe, command, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return 0;
    ok = WaitForSingleObject(pi.hProcess, 30000) == WAIT_OBJECT_0 &&
        GetExitCodeProcess(pi.hProcess, &code) && code == expected;
    if (!ok) {
        fprintf(stderr, "Receipt child exit code %lu (expected %lu)\n",
            (unsigned long)code, (unsigned long)expected);
        TerminateProcess(pi.hProcess, 0xd6U);
        WaitForSingleObject(pi.hProcess, 5000);
    }
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    return ok;
}

/* The observer keeps fresh evidence and its actual handles together.
   Only the native synthetic test has access to the move-capable form. */
typedef struct HeldRecoveryProbe {
    HANDLE receipt, name[3];
} HeldRecoveryProbe;

static void release_probe(HeldRecoveryProbe *held)
{
    int i;
    if (held->receipt != INVALID_HANDLE_VALUE) CloseHandle(held->receipt);
    held->receipt = INVALID_HANDLE_VALUE;
    for (i = 0; i < 3; ++i) {
        if (held->name[i] != INVALID_HANDLE_VALUE) CloseHandle(held->name[i]);
        held->name[i] = INVALID_HANDLE_VALUE;
    }
}

static DmsRecoveryLookup failed_lookup(void)
{
    return GetLastError() == ERROR_FILE_NOT_FOUND ?
        DMS_LOOKUP_ABSENT : DMS_LOOKUP_UNKNOWN;
}

/* Read at most 321 bytes, retaining a length mismatch as invalid
   rather than conflating it with an absent or inaccessible receipt. */
static int receipt_evidence(HANDLE h, DmsRecoveryProbe *p)
{
    BY_HANDLE_FILE_INFORMATION info;
    unsigned char raw[DMS_RECEIPT_SIZE + 1];
    DWORD n = 0, expected;
    if (!ordinary(h, &info) || SetFilePointer(h, 0, NULL, FILE_BEGIN) != 0)
        return 0;
    expected = info.nFileSizeHigh || info.nFileSizeLow > DMS_RECEIPT_SIZE ?
        DMS_RECEIPT_SIZE + 1 : info.nFileSizeLow;
    if (!ReadFile(h, raw, sizeof(raw), &n, NULL) || n != expected) return 0;
    p->receipt_size = n;
    if (n == DMS_RECEIPT_SIZE) memcpy(p->receipt_wire, raw, n);
    receipt_id(&info, &p->receipt_id);
    return 1;
}

static void capture_probe_at(const Fixture *f, DmsRecoveryProbe *p,
                             HeldRecoveryProbe *held, int move_capable,
                             const char *receipt_leaf, DWORD receipt_access)
{
    DmsActivationReceipt r;
    DmsReceiptId after;
    int i;
    memset(p, 0, sizeof(*p));
    held->receipt = INVALID_HANDLE_VALUE;
    for (i = 0; i < 3; ++i) held->name[i] = INVALID_HANDLE_VALUE;
    if (!directory_id(f, &p->directory)) return;
    p->directory_verified = 1;
    held->receipt = receipt_open(f, receipt_leaf, receipt_access, OPEN_EXISTING);
    if (held->receipt == INVALID_HANDLE_VALUE)
        p->receipt_lookup = failed_lookup();
    else if (receipt_evidence(held->receipt, p))
        p->receipt_lookup = DMS_LOOKUP_OBJECT;

    /* This fixture accepts only its fixed synthetic leaf names. Do not
       use names supplied by a record to access arbitrary test paths. */
    if (p->receipt_lookup == DMS_LOOKUP_OBJECT &&
        dms_receipt_decode(p->receipt_wire, p->receipt_size, &r) &&
        !fixture_names(f, &r)) p->receipt_size = 0;
    if (dms_recovery_review(p).discovery == DMS_DISC_OBSERVED) {
        for (i = 0; i < 3; ++i) {
            DWORD access = GENERIC_READ;
            if (move_capable && i == DMS_ACT_BACKUP) access |= DELETE;
            held->name[i] = receipt_open(f, f->leaf[i], access, OPEN_EXISTING);
            if (held->name[i] == INVALID_HANDLE_VALUE)
                p->name[i].lookup = failed_lookup();
            else if (receipt_object(held->name[i], &p->name[i].object))
                p->name[i].lookup = DMS_LOOKUP_OBJECT;
        }
    }
    if (!directory_id(f, &after) || !dms_receipt_id_equal(&after, &p->directory))
        p->directory_verified = 0;
}

static void capture_probe(const Fixture *f, DmsRecoveryProbe *p,
                          HeldRecoveryProbe *held, int move_capable)
{
    capture_probe_at(f, p, held, move_capable,
                     DMS_RECOVERY_RECEIPT_LEAF, GENERIC_READ);
}

static DmsRecoveryState inspect_receipt(const Fixture *f)
{
    DmsRecoveryProbe p;
    HeldRecoveryProbe held;
    DmsRecoveryReview review;
    capture_probe(f, &p, &held, 0);
    review = dms_recovery_review(&p);
    release_probe(&held);
    return review.state;
}

static int mutate_receipt(const Fixture *f, int mode)
{
    HANDLE h;
    DWORD n;
    unsigned char wire[DMS_RECEIPT_SIZE];
    DmsActivationReceipt r;
    int ok = 0;
    if (mode == 7) {
        char full[MAX_PATH];
        path(f, DMS_RECOVERY_RECEIPT_LEAF, full);
        return DeleteFileA(full) != 0; /* only the synthetic fault fixture */
    }
    if (mode == 5) {
        h = receipt_open(f, f->leaf[1], GENERIC_WRITE, OPEN_EXISTING);
        if (h == INVALID_HANDLE_VALUE) return 0;
        ok = WriteFile(h, "X", 1, &n, NULL) && n == 1 && FlushFileBuffers(h);
    } else {
        h = receipt_open(f, DMS_RECOVERY_RECEIPT_LEAF, GENERIC_READ | GENERIC_WRITE, OPEN_EXISTING);
        if (h == INVALID_HANDLE_VALUE) return 0;
        if (read_receipt(h, &r)) {
            if (mode == 8) r.directory.low ^= 0x80000000UL;
            if (dms_receipt_encode(&r, wire, sizeof(wire))) {
                if (mode == 4) wire[20] ^= 1;
                ok = SetFilePointer(h, 0, NULL, FILE_BEGIN) == 0 &&
                    WriteFile(h, wire, sizeof(wire), &n, NULL) &&
                    n == sizeof(wire) && FlushFileBuffers(h);
            }
        }
    }
    CloseHandle(h);
    return ok;
}

static void test_receipt_crash(int mode)
{
    static const DmsRecoveryState expected[] = {
        DMS_REC_ORIGINAL_IN_SLOT, DMS_REC_ORIGINAL_IN_BACKUP,
        DMS_REC_STAGE_IN_SLOT, DMS_REC_FOREIGN_SLOT,
        DMS_REC_UNVERIFIED, DMS_REC_UNRESOLVED,
        DMS_REC_FOREIGN_SLOT, DMS_REC_UNVERIFIED, DMS_REC_UNVERIFIED,
        DMS_REC_ORIGINAL_IN_SLOT
    };
    Fixture f;
    DmsRecoveryState state;
    int phase = mode <= 3 ? mode : mode == 6 ? 4 : mode == 9 ? 0 : 1;
    int ready = initialize(&f, 20 + mode);
    check(ready, "create synthetic subprocess fixture");
    if (!ready) { cleanup(&f); return; }
    close_objects(&f);
    CloseHandle(f.directory); f.directory = INVALID_HANDLE_VALUE;
    ready = launch_receipt_child(&f, phase, 0xd5U);
    check(ready, "child really terminated at chosen boundary");
    if (!ready) { cleanup(&f); return; }
    if (mode == 9) check(launch_receipt_child(&f, 0, 5), "existing receipt prevents second intent");
    f.directory = pin_receipt_directory(f.dir);
    check(f.directory != INVALID_HANDLE_VALUE && directory_matches(&f), "fresh directory pin after crash");
    if (mode == 4 || mode == 5 || mode == 7 || mode == 8)
        check(mutate_receipt(&f, mode), "inject synthetic post-crash fault");
    state = inspect_receipt(&f);
    printf("Receipt restart mode %d: state=%d expected=%d\n", mode, (int)state, (int)expected[mode]);
    check(state == expected[mode], "read-only restart classification");
    check(inspect_receipt(&f) == state, "repeat inspection has same result");
    if (mode == 1) {
        f.object[0] = receipt_open(&f, f.leaf[1], GENERIC_READ, OPEN_EXISTING);
        check(f.object[0] != INVALID_HANDLE_VALUE &&
            inspect_receipt(&f) == DMS_REC_UNRESOLVED, "inaccessible object is not absent");
        close_objects(&f);
    }
    if (mode == 3 || mode == 6) {
        f.object[0] = receipt_open(&f, f.leaf[0], GENERIC_READ, OPEN_EXISTING);
        check(byte_is(f.object[0], mode == 3 ? 'X' : 'O'), "foreign slot preserved");
    }
    cleanup(&f);
}

/* Change only the synthetic fixture between preview and confirmation.
   Keep the displaced receipt alive so the filesystem cannot reuse its ID. */
static int replace_receipt_for_test(Fixture *f, const DmsRecoveryProbe *shown)
{
    DmsActivationReceipt r;
    char old[MAX_PATH], displaced[MAX_PATH];
    HANDLE h;
    if (!dms_receipt_decode(shown->receipt_wire, shown->receipt_size, &r)) return 0;
    path(f, DMS_RECOVERY_RECEIPT_LEAF, old);
    path(f, "oldintent.bin", displaced);
    if (!MoveFileA(old, displaced)) return 0;
    h = persist_receipt(f, &r);
    if (h == INVALID_HANDLE_VALUE) return 0;
    CloseHandle(h);
    return 1;
}

static void test_recovery_lifecycle(int mode)
{
    Fixture f;
    DmsRecoveryProbe shown, fresh, after;
    HeldRecoveryProbe held;
    DmsRecoveryReview review;
    DmsRecoveryConfirmation confirmation;
    HANDLE h;
    int ready, moved = 0;
    DmsRecoveryState expected;
    ready = initialize(&f, 30 + mode);
    check(ready, "create synthetic lifecycle fixture");
    if (!ready) { cleanup(&f); return; }
    close_objects(&f);
    if (mode != 6) {
        CloseHandle(f.directory); f.directory = INVALID_HANDLE_VALUE;
        ready = launch_receipt_child(&f, 1, 0xd5U);
        check(ready, "child exited in rename gap");
        if (!ready) { cleanup(&f); return; }
        f.directory = pin_receipt_directory(f.dir);
    }
    ready = f.directory != INVALID_HANDLE_VALUE && directory_matches(&f);
    check(ready, "pin directory for recovery discovery");
    if (!ready) { cleanup(&f); return; }

    if (mode == 7) {
        h = receipt_open(&f, DMS_RECOVERY_RECEIPT_LEAF, GENERIC_READ, OPEN_EXISTING);
        check(h != INVALID_HANDLE_VALUE, "another process could deny receipt access");
        capture_probe(&f, &shown, &held, 0);
        review = dms_recovery_review(&shown);
        check(review.discovery == DMS_DISC_RECEIPT_UNREADABLE &&
              review.offer == DMS_OFFER_NONE, "blocked receipt is not absent");
        release_probe(&held);
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        cleanup(&f);
        return;
    }

    capture_probe(&f, &shown, &held, 0);
    review = dms_recovery_review(&shown);
    release_probe(&held);
    if (mode == 6) {
        check(review.discovery == DMS_DISC_NO_RECEIPT &&
              review.offer == DMS_OFFER_NONE && f.moves == 0,
              "no observed receipt does not offer recovery");
        check(!absent(&f, f.leaf[0]) && !absent(&f, f.leaf[2]),
              "no receipt does not discard possible orphan stage");
        cleanup(&f);
        return;
    }
    check(review.discovery == DMS_DISC_OBSERVED &&
          review.state == DMS_REC_ORIGINAL_IN_BACKUP &&
          review.offer == DMS_OFFER_RETURN_ORIGINAL, "offer only return from gap");

    /* Simulate the dialog being open, with no data handles borrowed
       across the user interaction. The second probe must be fresh. */
    if (mode == 2) {
        h = create_byte(&f, f.leaf[0], 'X');
        check(h != INVALID_HANDLE_VALUE, "foreign slot appears during dialog");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    } else if (mode == 3) {
        check(replace_receipt_for_test(&f, &shown), "replace receipt with identical bytes");
    } else if (mode == 4) {
        check(mutate_receipt(&f, 5), "change original backup during dialog");
    }

    capture_probe(&f, &fresh, &held, 1);
    confirmation = dms_recovery_confirm(&shown, &fresh,
        mode == 0 ? DMS_CHOICE_CANCEL : DMS_CHOICE_RETURN_ORIGINAL);
    printf("Recovery lifecycle mode %d: confirmation=%d\n", mode, (int)confirmation);
    check(confirmation == (mode == 0 ? DMS_CONFIRM_CANCELLED :
        mode == 1 || mode == 5 ? DMS_CONFIRM_MATCHED : DMS_CONFIRM_STALE),
        "confirmation outcome");
    if (mode == 3)
        check(dms_recovery_review(&fresh).offer == DMS_OFFER_RETURN_ORIGINAL &&
              !dms_receipt_id_equal(&shown.receipt_id, &fresh.receipt_id) &&
              !memcmp(shown.receipt_wire, fresh.receipt_wire, DMS_RECEIPT_SIZE),
              "same receipt content does not imply same receipt object");

    if (confirmation == DMS_CONFIRM_MATCHED && (mode == 1 || mode == 5)) {
        /* Test only: the one-byte O and S are independently verified.
           A MATCHED model result alone is NOT a real save-write grant.
           Borrow the freshly held backup and stage handles for the
           existing no-replace capability; do not reopen either. */
        f.object[0] = held.name[DMS_ACT_BACKUP];
        f.object[1] = held.name[DMS_ACT_TEMP];
        ready = byte_is(f.object[0], 'O') && byte_is(f.object[1], 'S') &&
            matches(&f, DMS_ACT_OLD, DMS_ACT_BACKUP) &&
            matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP) &&
            absent(&f, f.leaf[0]);
        check(ready, "independent synthetic operand and destination verification");
        if (ready) {
            if (mode == 5) f.insert_move = 1;
            moved = move_no_replace(&f, DMS_ACT_OLD, DMS_ACT_SLOT);
            check(moved == (mode == 1), "no-replace return attempt");
            check(matches(&f, DMS_ACT_OLD, moved ? DMS_ACT_SLOT : DMS_ACT_BACKUP) &&
                  matches(&f, DMS_ACT_STAGE, DMS_ACT_TEMP) &&
                  byte_is(f.object[0], 'O') && byte_is(f.object[1], 'S'),
                  "original and stage preserved after return attempt");
        }
        f.object[0] = f.object[1] = INVALID_HANDLE_VALUE;
    }
    release_probe(&held);
    capture_probe(&f, &after, &held, 0);
    review = dms_recovery_review(&after);
    expected = mode == 1 ? DMS_REC_ORIGINAL_IN_SLOT :
        mode == 2 || mode == 5 ? DMS_REC_FOREIGN_SLOT :
        mode == 4 ? DMS_REC_UNRESOLVED : DMS_REC_ORIGINAL_IN_BACKUP;
    check(review.state == expected, "fresh post-confirmation disposition");
    check(after.receipt_lookup == DMS_LOOKUP_OBJECT &&
          dms_receipt_id_equal(&fresh.receipt_id, &after.receipt_id) &&
          !memcmp(fresh.receipt_wire, after.receipt_wire, DMS_RECEIPT_SIZE),
          "receipt not removed or rewritten by confirmation/return");
    check(f.moves == ((mode == 1 || mode == 5) ? 1 : 0),
          "only explicit matching confirmation attempts a move");
    if (mode == 2 || mode == 5)
        check(byte_is(held.name[DMS_ACT_SLOT], 'X'), "foreign slot not clobbered");
    if (mode == 1)
        check(byte_is(held.name[DMS_ACT_SLOT], 'O') &&
              byte_is(held.name[DMS_ACT_TEMP], 'S') &&
              after.name[DMS_ACT_BACKUP].lookup == DMS_LOOKUP_ABSENT &&
              review.offer == DMS_OFFER_NONE, "return leaves stage and intent intact");
    release_probe(&held);
    cleanup(&f);
}

/* Explicitly probe only the chosen fixed test leaf. Inaccessibility
   is not the same thing as absence. No arbitrary pathname is accepted. */
static DmsRecoveryLookup lookup_leaf(const Fixture *f, const char *leaf)
{
    HANDLE h;
    if (!directory_matches(f)) return DMS_LOOKUP_UNKNOWN;
    h = receipt_open(f, leaf, GENERIC_READ, OPEN_EXISTING);
    if (h == INVALID_HANDLE_VALUE) return failed_lookup();
    CloseHandle(h);
    return DMS_LOOKUP_OBJECT;
}

static int validate_terminal_fixture(const Fixture *f, const DmsRecoveryProbe *p,
                                     const HeldRecoveryProbe *held)
{
    DmsRecoveryReview r = dms_recovery_review(p);
    if (r.state == DMS_REC_ORIGINAL_IN_SLOT)
        return byte_is(held->name[DMS_ACT_SLOT], 'O') &&
            byte_is(held->name[DMS_ACT_TEMP], 'S') &&
            matches_handle_leaf(f, held->name[DMS_ACT_SLOT], f->leaf[DMS_ACT_SLOT]) &&
            matches_handle_leaf(f, held->name[DMS_ACT_TEMP], f->leaf[DMS_ACT_TEMP]) &&
            absent(f, f->leaf[DMS_ACT_BACKUP]);
    if (r.state == DMS_REC_STAGE_IN_SLOT)
        return byte_is(held->name[DMS_ACT_SLOT], 'S') &&
            byte_is(held->name[DMS_ACT_BACKUP], 'O') &&
            matches_handle_leaf(f, held->name[DMS_ACT_SLOT], f->leaf[DMS_ACT_SLOT]) &&
            matches_handle_leaf(f, held->name[DMS_ACT_BACKUP], f->leaf[DMS_ACT_BACKUP]) &&
            absent(f, f->leaf[DMS_ACT_TEMP]);
    return 0;
}

static void capture_archive(const Fixture *f, DmsArchiveProbe *p,
                            HeldRecoveryProbe *held, int move_capable)
{
    char leaf[DMS_ARCHIVE_LEAF_SIZE];
    DmsReceiptId after;
    memset(p, 0, sizeof(*p));
    capture_probe_at(f, &p->recovery, held, 0, DMS_RECOVERY_RECEIPT_LEAF,
                     GENERIC_READ | (move_capable ? DELETE : 0));
    if (dms_recovery_archive_leaf(p->number, leaf))
        p->destination = lookup_leaf(f, leaf);
    if (validate_terminal_fixture(f, &p->recovery, held) &&
        matches_handle_leaf(f, held->receipt, DMS_RECOVERY_RECEIPT_LEAF))
        p->validation = DMS_ARCHIVE_VALIDATED;
    if (!directory_id(f, &after) ||
        !dms_receipt_id_equal(&p->recovery.directory, &after))
        p->recovery.directory_verified = 0;
}

static void capture_archive_after(const Fixture *f, unsigned int number,
                                  DmsArchiveAfter *after, HeldRecoveryProbe *held)
{
    char leaf[DMS_ARCHIVE_LEAF_SIZE];
    DmsReceiptId id;
    memset(after, 0, sizeof(*after));
    after->number = number;
    /* Only the test's valid, selected archive index reaches here. */
    if (!dms_recovery_archive_leaf(number, leaf)) {
        capture_probe(f, &after->archived, held, 0);
        after->archived.directory_verified = 0;
        return;
    }
    capture_probe_at(f, &after->archived, held, 0, leaf, GENERIC_READ);
    after->active = lookup_leaf(f, DMS_RECOVERY_RECEIPT_LEAF);
    if (!directory_id(f, &id) || !dms_receipt_id_equal(&after->archived.directory, &id))
        after->archived.directory_verified = 0;
}

static void test_recovery_archive(int mode)
{
    Fixture f;
    DmsArchiveProbe shown, fresh;
    DmsArchiveAfter after;
    DmsRecoveryProbe active;
    HeldRecoveryProbe held;
    DmsArchiveChoice choice;
    DmsArchiveOffer offer;
    DmsRecoveryConfirmation confirmation;
    DmsRecoveryState terminal;
    char leaf[DMS_ARCHIVE_LEAF_SIZE];
    HANDLE foreign = INVALID_HANDLE_VALUE, h;
    int ready, moved = 0, expect_move;
    int phase = mode == 1 ? 2 : mode == 2 ? 1 : 0;

    ready = initialize(&f, 40 + mode);
    check(ready, "create synthetic archive fixture");
    if (!ready) { cleanup(&f); return; }
    close_objects(&f);
    CloseHandle(f.directory); f.directory = INVALID_HANDLE_VALUE;
    ready = launch_receipt_child(&f, phase, 0xd5U);
    check(ready, "child stopped at selected activation boundary");
    if (!ready) { cleanup(&f); return; }
    f.directory = pin_receipt_directory(f.dir);
    ready = f.directory != INVALID_HANDLE_VALUE && directory_matches(&f) &&
        dms_recovery_archive_leaf(0, leaf);
    check(ready, "pin archive directory and derive fixed destination");
    if (!ready) { cleanup(&f); return; }

    /* Mode 4: already occupied. Mode 10: occupied and inaccessible. */
    if (mode == 4 || mode == 10) {
        foreign = create_byte(&f, leaf, 'X');
        check(foreign != INVALID_HANDLE_VALUE, "existing foreign archive leaf");
        if (mode == 4 && foreign != INVALID_HANDLE_VALUE) {
            CloseHandle(foreign); foreign = INVALID_HANDLE_VALUE;
        }
    }

    capture_archive(&f, &shown, &held, 0);
    if (mode == 8) shown.validation = DMS_ARCHIVE_NOT_VALIDATED;
    offer = dms_recovery_archive_offer(&shown);
    check(offer == (mode == 2 || mode == 4 || mode == 8 || mode == 10 ?
          DMS_ARCHIVE_NONE : mode == 1 ? DMS_ARCHIVE_KEEP_STAGE : DMS_ARCHIVE_KEEP_ORIGINAL),
          "only validated terminal state and unoccupied archive generate offer");
    if (mode == 10)
        check(shown.destination == DMS_LOOKUP_UNKNOWN, "blocked archive leaf is not absent");
    if (foreign != INVALID_HANDLE_VALUE) CloseHandle(foreign);
    release_probe(&held);

    if (mode == 5) {
        h = create_byte(&f, leaf, 'X');
        check(h != INVALID_HANDLE_VALUE, "archive leaf appears during confirmation dialog");
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    } else if (mode == 7) {
        check(replace_receipt_for_test(&f, &shown.recovery), "replace receipt during archive dialogue");
    }
    capture_archive(&f, &fresh, &held, 1);
    if (mode == 8) fresh.validation = DMS_ARCHIVE_NOT_VALIDATED;
    choice = mode == 3 ? DMS_ARCHIVE_CANCEL :
        mode == 1 ? DMS_ARCHIVE_ACCEPT_STAGE : DMS_ARCHIVE_ACCEPT_ORIGINAL;
    confirmation = dms_recovery_archive_confirm(&shown, &fresh, choice);
    printf("Archive mode %d: confirmation=%d\n", mode, (int)confirmation);
    check(confirmation == (mode == 3 ? DMS_CONFIRM_CANCELLED :
        mode == 2 || mode == 4 || mode == 8 || mode == 10 ? DMS_CONFIRM_UNAVAILABLE :
        mode == 5 || mode == 7 ? DMS_CONFIRM_STALE : DMS_CONFIRM_MATCHED),
        "archive confirmation result");
    expect_move = mode == 0 || mode == 1 || mode == 6 || mode == 9;
    if (confirmation == DMS_CONFIRM_MATCHED && expect_move) {
        ready = validate_terminal_fixture(&f, &fresh.recovery, &held) &&
            matches_handle_leaf(&f, held.receipt, DMS_RECOVERY_RECEIPT_LEAF) &&
            absent(&f, leaf);
        check(ready, "fresh retained handles and free archive leaf");
        if (ready) {
            if (mode == 6) f.insert_move = 1;
            moved = move_handle_no_replace(&f, held.receipt, leaf);
            check(moved == (mode != 6), "handle-bound no-replace archive rename");
            check(matches_handle_leaf(&f, held.receipt,
                 moved ? leaf : DMS_RECOVERY_RECEIPT_LEAF) &&
                 validate_terminal_fixture(&f, &fresh.recovery, &held),
                 "receipt identity and both terminal game files preserved");
        }
    }
    release_probe(&held);
    check(f.moves == (expect_move ? 1 : 0), "only explicit matched archive attempts rename");

    if (moved) {
        if (mode == 9) {
            h = create_byte(&f, DMS_RECOVERY_RECEIPT_LEAF, 'N');
            check(h != INVALID_HANDLE_VALUE, "new active leaf appears after archive rename");
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        }
        capture_archive_after(&f, 0, &after, &held);
        check(dms_recovery_archive_completed(&fresh, &after) == (mode != 9),
              "final archive evidence requires active-name absence");
        check(dms_recovery_same_evidence(&fresh.recovery, &after.archived),
              "archived receipt retains exact ID and contents; terminal files unchanged");
        release_probe(&held);
        capture_probe(&f, &active, &held, 0);
        check(dms_recovery_review(&active).discovery ==
              (mode == 9 ? DMS_DISC_RECEIPT_INVALID : DMS_DISC_NO_RECEIPT),
              "active discovery after archive does not read archives as new intent");
        release_probe(&held);
    } else {
        capture_probe(&f, &active, &held, 0);
        terminal = mode == 2 ? DMS_REC_ORIGINAL_IN_BACKUP : DMS_REC_ORIGINAL_IN_SLOT;
        check(dms_recovery_review(&active).state == terminal &&
              dms_recovery_same_evidence(&fresh.recovery, &active),
              "active receipt and files remain after blocked or declined archive");
        release_probe(&held);
        if (mode == 4 || mode == 5 || mode == 6 || mode == 10) {
            h = receipt_open(&f, leaf, GENERIC_READ, OPEN_EXISTING);
            check(byte_is(h, 'X'), "foreign archive file remains unchanged");
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        } else {
            check(absent(&f, leaf), "no archive created by decline or stale confirmation");
        }
    }
    cleanup(&f);
}

static int bound_cli(const char *saves, const char *game, const DmsD1EditIntent *intent,
    const char *restore_source, int v2)
{
    DmsBoundRecoveryReport r;
    if (v2 == 2) dms_d1_bound_v3_recovery(saves, game, restore_source, &r);
    else if (v2) dms_d1_bound_v2_recovery(saves, game, restore_source, &r);
    else if (restore_source) dms_d1_bound_restore_recovery(saves, game, restore_source, &r);
    else if (intent) dms_d1_bound_save_recovery(saves, game, intent, &r);
    else dms_d1_bound_recovery(saves, game, &r);
    printf("status=%d discovery=%d state=%d operation=%u original_index=%d "
           "staged_index=%d pair=%d evidence=%d scope=%d opened=%u missing=%u reused=%u "
           "candidates=%d/%d pending=%u/%u context=%d edit=%d/%d/%d restore=%d/%d/%d/%d",
           (int)r.status, (int)r.discovery, (int)r.state, r.selection.operation,
           (int)r.selection.original, (int)r.selection.staged, (int)r.pair_status,
           r.evidence_matched, (int)r.scope.status, r.scope.opened, r.scope.missing,
           r.scope.reused, (int)r.pair.original.candidate.status,
           (int)r.pair.staged.candidate.status, r.pair.original.candidate.pending,
           r.pair.staged.candidate.pending, (int)r.pair.context_match,
           r.edit_required, r.edit_checked, (int)r.edit_status,
           r.restore_required, r.restore_checked, (int)r.restore_status, r.restore_reobserved);
    if (v2) printf(" record=%d", r.restore_record_matched);
    if (v2 == 2) printf(" resources=%d/%d count=%u",
        r.resources_checked, r.resources_matched, r.resource_count);
    printf("\n");
    return r.status == DMS_BOUND_INCOMPLETE ? 3 : 1;
}

/* Synthetic UI boundary: print the released observation, then wait for
   an explicit decision on stdin. The test driver may change the namespace
   between the two observations. Execute mode selects the separate native
   return adapter; ordinary confirmation remains read-only. */
static int confirm_gap_cli(const char *saves, const char *game, const char *source,
    int execute, int schema3)
{
    DmsBoundRecoveryReport r, repeated;
    DmsBoundMoveReport move, repeat_move;
    DmsBoundV2Offer *shown = NULL;
    DmsBoundV3Offer *shown3 = NULL;
    DmsRecoveryChoice choice;
    int result, repeat;
    char line[32];
    if (schema3) shown3 = dms_d1_bound_v3_offer(saves, game, source, &r);
    else shown = dms_d1_bound_v2_offer(saves, game, source, &r);
    printf("offer=%d status=%d state=%d scope=%d pending=%u/%u",
           shown != NULL || shown3 != NULL, (int)r.status, (int)r.state, (int)r.scope.status,
           r.pair.original.candidate.pending, r.pair.staged.candidate.pending);
    if (schema3) printf(" resources=%d/%d count=%u",
        r.resources_checked, r.resources_matched, r.resource_count);
    printf("\n");
    if (fflush(stdout) != 0 || !fgets(line, sizeof(line), stdin)) {
        dms_d1_bound_v2_discard(shown);
        dms_d1_bound_v3_discard(shown3);
        return 2;
    }
    if (!strcmp(line, "return\n")) choice = DMS_CHOICE_RETURN_ORIGINAL;
    else if (!strcmp(line, "cancel\n")) choice = DMS_CHOICE_CANCEL;
    else choice = (DmsRecoveryChoice)99;
    memset(&move, 0, sizeof(move));
    if (execute) {
        if (schema3) {
            result = (int)dms_d1_bound_v3_return_original(&shown3, choice, saves, game, source, &move);
            repeat = (int)dms_d1_bound_v3_return_original(&shown3, DMS_CHOICE_RETURN_ORIGINAL,
                saves, game, source, &repeat_move);
        } else {
            result = (int)dms_d1_bound_v2_return_original(&shown, choice, saves, game, source, &move);
            repeat = (int)dms_d1_bound_v2_return_original(&shown, DMS_CHOICE_RETURN_ORIGINAL,
                saves, game, source, &repeat_move);
        }
        r = move.recovery; repeated = repeat_move.recovery;
    } else if (schema3) {
        result = (int)dms_d1_bound_v3_confirm(&shown3, choice, saves, game, source, &r);
        repeat = (int)dms_d1_bound_v3_confirm(&shown3, DMS_CHOICE_RETURN_ORIGINAL,
            saves, game, source, &repeated);
    } else {
        result = (int)dms_d1_bound_v2_confirm(&shown, choice, saves, game, source, &r);
        repeat = (int)dms_d1_bound_v2_confirm(&shown, DMS_CHOICE_RETURN_ORIGINAL,
            saves, game, source, &repeated);
    }
    printf("confirmation=%d status=%d state=%d scope=%d opened=%u "
           "evidence=%d pending=%u/%u repeat=%d repeat_opened=%u consumed=%d",
           (int)result, (int)r.status, (int)r.state, (int)r.scope.status,
           r.scope.opened, r.evidence_matched, r.pair.original.candidate.pending,
           r.pair.staged.candidate.pending, (int)repeat, repeated.scope.opened,
           shown == NULL && shown3 == NULL);
    if (schema3) printf(" resources=%d/%d count=%u",
        r.resources_checked, r.resources_matched, r.resource_count);
    if (execute) printf(" attempted=%d renamed=%d error=%lu final_state=%d",
        move.attempted, move.renamed, move.win32_error, (int)move.final_state);
    if (schema3 && execute) printf(" after_resources=%d/%d after_count=%u",
        move.resources_after_checked, move.resources_after_matched, move.resources_after_count);
    printf("\n");
    return result == DMS_CONFIRM_MATCHED ? 3 :
           result == DMS_CONFIRM_CANCELLED ? 0 : 1;
}

/* Same real UI gap as the recovery confirmation, but a distinct
   terminal disposition and explicitly selected archive number. */
static int archive_cli(const char *saves, const char *game, const char *number,
    const char *source, int execute, int schema3)
{
    DmsBoundRecoveryReport r, repeated;
    DmsBoundArchiveMoveReport move, repeat_move;
    DmsBoundV2ArchiveOffer *shown = NULL;
    DmsBoundV3ArchiveOffer *shown3 = NULL;
    DmsArchiveOffer kind;
    DmsArchiveChoice choice;
    int result, repeat;
    char line[32], *end;
    unsigned long n = strtoul(number, &end, 10);
    if (end == number || *end || n > DMS_ARCHIVE_COUNT) return 2;
    if (schema3) shown3 = dms_d1_bound_v3_archive_offer(saves, game, source, (unsigned int)n, &kind, &r);
    else shown = dms_d1_bound_v2_archive_offer(saves, game, source, (unsigned int)n, &kind, &r);
    printf("offer=%d status=%d state=%d scope=%d pending=%u/%u",
           (int)kind, (int)r.status, (int)r.state, (int)r.scope.status,
           r.pair.original.candidate.pending, r.pair.staged.candidate.pending);
    if (schema3) printf(" resources=%d/%d count=%u",
        r.resources_checked, r.resources_matched, r.resource_count);
    printf("\n");
    if (fflush(stdout) != 0 || !fgets(line, sizeof(line), stdin)) {
        if (schema3) dms_d1_bound_v3_archive_discard(shown3);
        else dms_d1_bound_v2_archive_discard(shown);
        return 2;
    }
    if (!strcmp(line, "original\n")) choice = DMS_ARCHIVE_ACCEPT_ORIGINAL;
    else if (!strcmp(line, "stage\n")) choice = DMS_ARCHIVE_ACCEPT_STAGE;
    else if (!strcmp(line, "cancel\n")) choice = DMS_ARCHIVE_CANCEL;
    else choice = (DmsArchiveChoice)99;
    memset(&move, 0, sizeof(move));
    if (execute) {
        if (schema3) {
            result = (int)dms_d1_bound_v3_archive_execute(&shown3, choice, saves, game, source, &move);
            repeat = (int)dms_d1_bound_v3_archive_execute(&shown3, DMS_ARCHIVE_ACCEPT_ORIGINAL,
                saves, game, source, &repeat_move);
        } else {
            result = (int)dms_d1_bound_v2_archive_execute(&shown, choice, saves, game, source, &move);
            repeat = (int)dms_d1_bound_v2_archive_execute(&shown, DMS_ARCHIVE_ACCEPT_ORIGINAL,
                saves, game, source, &repeat_move);
        }
        r = move.recovery; repeated = repeat_move.recovery;
    } else if (schema3) {
        result = (int)dms_d1_bound_v3_archive_confirm(&shown3, choice, saves, game, source, &r);
        repeat = (int)dms_d1_bound_v3_archive_confirm(&shown3, DMS_ARCHIVE_ACCEPT_ORIGINAL,
            saves, game, source, &repeated);
    } else {
        result = (int)dms_d1_bound_v2_archive_confirm(&shown, choice, saves, game, source, &r);
        repeat = (int)dms_d1_bound_v2_archive_confirm(&shown, DMS_ARCHIVE_ACCEPT_ORIGINAL,
            saves, game, source, &repeated);
    }
    printf("confirmation=%d status=%d state=%d scope=%d opened=%u "
           "evidence=%d pending=%u/%u repeat=%d repeat_opened=%u consumed=%d",
           (int)result, (int)r.status, (int)r.state, (int)r.scope.status,
           r.scope.opened, r.evidence_matched, r.pair.original.candidate.pending,
           r.pair.staged.candidate.pending, (int)repeat, repeated.scope.opened,
           schema3 ? shown3 == NULL : shown == NULL);
    if (schema3) printf(" resources=%d/%d count=%u",
        r.resources_checked, r.resources_matched, r.resource_count);
    if (execute) printf(" attempted=%d renamed=%d error=%lu",
        move.attempted, move.renamed, move.win32_error);
    if (schema3 && execute) printf(" final_state=%d after_resources=%d/%d after_count=%u",
        (int)move.final_state, move.resources_after_checked, move.resources_after_matched,
        move.resources_after_count);
    printf("\n");
    return result == DMS_CONFIRM_MATCHED ? 3 :
           result == DMS_CONFIRM_CANCELLED ? 0 : 1;
}

static int prepare_cli(char **argv, const DmsD1EditIntent *intent, int create,
    const DmsBytePatch *bytes, unsigned int count)
{
    DmsReceiptPrepareReport r;
    if (create == 4) {
        if (intent)
            dms_d1_activate_save_v3(argv[0], argv[1], argv[2], argv[3],
                argv[4], intent, bytes, count, &r);
        else
            dms_d1_activate_restore_v3(argv[0], argv[1], argv[2], argv[3],
                argv[4], argv[5], &r);
    } else if (create == 2) {
        if (intent)
            dms_d1_activate_save_v2(argv[0], argv[1], argv[2], argv[3],
                argv[4], intent, bytes, count, &r);
        else
            dms_d1_activate_restore_v2(argv[0], argv[1], argv[2], argv[3],
                argv[4], argv[5], &r);
    } else if (create == 3) {
        if (intent)
            dms_d1_create_save_stage_receipt_v3(argv[0], argv[1], argv[2], argv[3],
                argv[4], intent, bytes, count, &r);
        else
            dms_d1_create_restore_stage_receipt_v3(argv[0], argv[1], argv[2], argv[3],
                argv[4], argv[5], &r);
    } else if (create) {
        if (intent)
            dms_d1_create_save_stage_receipt_v2(argv[0], argv[1], argv[2], argv[3],
                argv[4], intent, bytes, count, &r);
        else
            dms_d1_create_restore_stage_receipt_v2(argv[0], argv[1], argv[2], argv[3],
                argv[4], argv[5], &r);
    } else if (intent)
        dms_d1_prepare_save_receipt_v2(argv[0], argv[1], argv[2], argv[3],
                                      argv[4], intent, &r);
    else
        dms_d1_prepare_restore_receipt_v2(argv[0], argv[1], argv[2], argv[3],
                                         argv[4], argv[5], &r);
    printf("status=%d pair=%d scope=%d opened=%u missing=%u reused=%u "
           "intent=%d/%d evidence=%d receipt=%d/%d pending=%u/%u context=%d",
           (int)r.status, (int)r.pair_status, (int)r.scope.status,
           r.scope.opened, r.scope.missing, r.scope.reused,
           r.intent_checked, (int)r.intent_status, r.evidence_matched,
           r.receipt_created, r.receipt_readback, r.pair.original.candidate.pending,
           r.pair.staged.candidate.pending, (int)r.pair.context_match);
    if (create) printf(" stage=%d/%d preflight=%d/%d", r.stage_created, r.stage_retained,
        (int)r.preflight_save, (int)r.preflight_restore);
    if (create == 3) printf(" resources=%u handoff=%d moves=%u/%u",
        r.resources_bound, r.activation_handoff, r.moves_attempted, r.moves_succeeded);
    if (create == 4) printf(" resources=%u resource_rechecks=%u",
        r.resources_bound, r.resource_rechecks);
    if (create == 2 || create == 4) printf(" handoff=%d rotation=%d moves=%u/%u error=%lu final_state=%d",
        r.activation_handoff, (int)r.rotation, r.moves_attempted, r.moves_succeeded,
        r.win32_error, (int)r.final_state);
    printf("\n");
    return r.status == DMS_RECEIPT_PREPARE_INCOMPLETE ||
        r.status == DMS_RECEIPT_ACTIVATION_OBSERVED ? 3 : 1;
}

int main(int argc, char **argv)
{
    int mode;
    DmsD1EditIntent intent;
    DmsBytePatch bytes[DMS_RECEIPT_PREPARE_MAX_PATCHES];
    unsigned int count;
    DmsBoundRecoveryReport report;
    DmsReceiptPrepareReport prepare;
    DmsBoundArchiveMoveReport move;
#ifdef DMS_ACTIVATION_TEST_CHECKPOINTS
    /* Explicit diagnostic-only prefix, never accepted by an editor. */
    if (argc > 1 && !strcmp(argv[1], "--pause-archive-at")) {
        if ((argc != 7 && argc != 8) || strcmp(argv[3], "--execute-v3-archive") ||
            (strcmp(argv[2], "11") && strcmp(argv[2], "12") && strcmp(argv[2], "13"))) return 2;
        pause_point = atoi(argv[2]);
        argc -= 2;
        argv += 2;
    }
    if (argc > 1 && !strcmp(argv[1], "--pause-return-at")) {
        if ((argc != 6 && argc != 7) || strcmp(argv[3], "--execute-v3-return") ||
            (strcmp(argv[2], "8") && strcmp(argv[2], "9") && strcmp(argv[2], "10"))) return 2;
        pause_point = atoi(argv[2]);
        argc -= 2;
        argv += 2;
    }
    if (argc > 1 && !strcmp(argv[1], "--pause-at")) {
        if (argc < 4 || strlen(argv[2]) != 1 ||
            argv[2][0] < '5' || argv[2][0] > '7' ||
            (strcmp(argv[3], "--activate-v3-save") &&
             strcmp(argv[3], "--activate-v3-restore"))) return 2;
        pause_point = argv[2][0] - '0';
        argc -= 2;
        argv += 2;
    }
    if (argc > 1 && !strcmp(argv[1], "--interrupt-at")) {
        if (argc < 4 || strlen(argv[2]) != 1 ||
            argv[2][0] < '1' || argv[2][0] > '7' ||
            (strcmp(argv[3], "--activate-v2-save") &&
             strcmp(argv[3], "--activate-v2-restore") &&
             strcmp(argv[3], "--activate-v3-save") &&
             strcmp(argv[3], "--activate-v3-restore"))) return 2;
        interrupt_point = argv[2][0] - '0';
        argc -= 2;
        argv += 2;
    }
#endif
    if (argc == 4 && !strcmp(argv[1], "--receipt-child"))
        return receipt_child(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--bound-recovery"))
        return bound_cli(argv[2], argv[3], NULL, NULL, 0);
    if (argc == 20 && !strcmp(argv[1], "--bound-save-recovery")) {
        if (!intent_args(argv + 4, &intent)) return 2;
        return bound_cli(argv[2], argv[3], &intent, NULL, 0);
    }
    if (argc == 5 && !strcmp(argv[1], "--bound-restore-recovery"))
        return bound_cli(argv[2], argv[3], NULL, argv[4], 0);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--bound-v2-recovery"))
        return bound_cli(argv[2], argv[3], NULL, argc == 5 ? argv[4] : NULL, 1);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--bound-v3-recovery"))
        return bound_cli(argv[2], argv[3], NULL, argc == 5 ? argv[4] : NULL, 2);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--confirm-v2-recovery"))
        return confirm_gap_cli(argv[2], argv[3], argc == 5 ? argv[4] : NULL, 0, 0);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--confirm-v3-recovery"))
        return confirm_gap_cli(argv[2], argv[3], argc == 5 ? argv[4] : NULL, 0, 1);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--execute-v2-return"))
        return confirm_gap_cli(argv[2], argv[3], argc == 5 ? argv[4] : NULL, 1, 0);
    if ((argc == 4 || argc == 5) && !strcmp(argv[1], "--execute-v3-return"))
        return confirm_gap_cli(argv[2], argv[3], argc == 5 ? argv[4] : NULL, 1, 1);
    if ((argc == 5 || argc == 6) && !strcmp(argv[1], "--confirm-v2-archive"))
        return archive_cli(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : NULL, 0, 0);
    if ((argc == 5 || argc == 6) && !strcmp(argv[1], "--execute-v2-archive"))
        return archive_cli(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : NULL, 1, 0);
    if ((argc == 5 || argc == 6) && !strcmp(argv[1], "--confirm-v3-archive"))
        return archive_cli(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : NULL, 0, 1);
    if ((argc == 5 || argc == 6) && !strcmp(argv[1], "--execute-v3-archive"))
        return archive_cli(argv[2], argv[3], argv[4], argc == 6 ? argv[5] : NULL, 1, 1);
    if (argc == 23 && !strcmp(argv[1], "--prepare-v2-save")) {
        if (!intent_args(argv + 7, &intent)) return 2;
        return prepare_cli(argv + 2, &intent, 0, NULL, 0U);
    }
    if (argc == 8 && !strcmp(argv[1], "--prepare-v2-restore"))
        return prepare_cli(argv + 2, NULL, 0, NULL, 0U);
    if (argc >= 23 && (!strcmp(argv[1], "--create-v2-save") ||
        !strcmp(argv[1], "--activate-v2-save"))) {
        if (!intent_args(argv + 7, &intent) ||
            !patch_args(argc-23, argv+23, bytes, DMS_RECEIPT_PREPARE_MAX_PATCHES, &count))
            return 2;
        return prepare_cli(argv + 2, &intent, !strcmp(argv[1], "--activate-v2-save") ? 2 : 1, bytes, count);
    }
    if (argc == 8 && !strcmp(argv[1], "--create-v2-restore"))
        return prepare_cli(argv + 2, NULL, 1, NULL, 0U);
    if (argc == 8 && !strcmp(argv[1], "--activate-v2-restore"))
        return prepare_cli(argv + 2, NULL, 2, NULL, 0U);
    if (argc >= 23 && (!strcmp(argv[1], "--create-v3-save") ||
        !strcmp(argv[1], "--activate-v3-save"))) {
        if (!intent_args(argv + 7, &intent) ||
            !patch_args(argc-23, argv+23, bytes, DMS_RECEIPT_PREPARE_MAX_PATCHES, &count))
            return 2;
        return prepare_cli(argv + 2, &intent,
            !strcmp(argv[1], "--activate-v3-save") ? 4 : 3, bytes, count);
    }
    if (argc == 8 && !strcmp(argv[1], "--create-v3-restore"))
        return prepare_cli(argv + 2, NULL, 3, NULL, 0U);
    if (argc == 8 && !strcmp(argv[1], "--activate-v3-restore"))
        return prepare_cli(argv + 2, NULL, 4, NULL, 0U);
    if (argc != 1) return 2;
    check(dms_d1_prepare_save_receipt_v2("unused", "unused", "slot", "backup",
          "stage", NULL, &prepare) == DMS_RECEIPT_PREPARE_ARGUMENT &&
          !prepare.receipt_created && !prepare.scope.opened,
          "receipt preparation requires independent Save intent");
    check(dms_d1_prepare_restore_receipt_v2("unused", "unused", "slot", "backup",
          "stage", NULL, &prepare) == DMS_RECEIPT_PREPARE_ARGUMENT &&
          !prepare.receipt_created && !prepare.scope.opened,
          "receipt preparation requires independent Restore source");
    check(dms_d1_bound_save_recovery("unused", "unused", NULL, &report) ==
          DMS_BOUND_ARGUMENT && report.edit_required && !report.edit_checked &&
          report.edit_status == DMS_D1_INTEGRITY_ARGUMENT && !report.scope.opened,
          "Save recovery requires independent intent before any acquisition");
    check(dms_d1_bound_restore_recovery("unused", "unused", NULL, &report) ==
          DMS_BOUND_ARGUMENT && report.restore_required && !report.restore_checked &&
          report.restore_status == DMS_D1_INTEGRITY_ARGUMENT &&
          !report.restore_reobserved && !report.scope.opened,
          "Restore recovery requires independent source before any acquisition");
    check(dms_d1_bound_v2_confirm(NULL, DMS_CHOICE_CANCEL,
          NULL, NULL, NULL, &report) == DMS_CONFIRM_CANCELLED && !report.scope.opened,
          "V2 cancel never acquires files");
    check(dms_d1_bound_v2_confirm(NULL, DMS_CHOICE_RETURN_ORIGINAL,
          "unused", "unused", NULL, &report) == DMS_CONFIRM_UNAVAILABLE && !report.scope.opened,
          "V2 return requires a previously offered snapshot");
    check(dms_d1_bound_v3_confirm(NULL, DMS_CHOICE_CANCEL,
          NULL, NULL, NULL, &report) == DMS_CONFIRM_CANCELLED && !report.scope.opened,
          "V3 cancel never acquires files");
    check(dms_d1_bound_v3_confirm(NULL, DMS_CHOICE_RETURN_ORIGINAL,
          "unused", "unused", NULL, &report) == DMS_CONFIRM_UNAVAILABLE && !report.scope.opened,
          "V3 return requires a previously offered snapshot");
    check(dms_d1_bound_v3_archive_confirm(NULL, DMS_ARCHIVE_CANCEL,
          NULL, NULL, NULL, &report) == DMS_CONFIRM_CANCELLED && !report.scope.opened &&
          !report.resources_checked, "V3 archive cancel has no I/O");
    check(dms_d1_bound_v3_archive_confirm(NULL, DMS_ARCHIVE_ACCEPT_STAGE,
          "unused", "unused", NULL, &report) == DMS_CONFIRM_UNAVAILABLE && !report.scope.opened &&
          !report.resources_checked, "V3 archive requires offer");
    check(dms_d1_bound_v2_archive_confirm(NULL, DMS_ARCHIVE_CANCEL,
          NULL, NULL, NULL, &report) == DMS_CONFIRM_CANCELLED && !report.scope.opened,
          "V2 archive cancel never acquires files");
    check(dms_d1_bound_v2_archive_confirm(NULL, DMS_ARCHIVE_ACCEPT_STAGE,
          "unused", "unused", NULL, &report) == DMS_CONFIRM_UNAVAILABLE && !report.scope.opened,
          "V2 archive requires a previously offered snapshot");
    check(dms_d1_bound_v3_archive_execute(NULL, DMS_ARCHIVE_CANCEL,
          NULL, NULL, NULL, &move) == DMS_BOUND_MOVE_CANCELLED &&
          !move.attempted && !move.recovery.scope.opened && !move.resources_after_checked,
          "V3 archive execute cancel has no I/O");
    check(dms_d1_bound_v3_archive_execute(NULL, DMS_ARCHIVE_ACCEPT_STAGE,
          "unused", "unused", NULL, &move) == DMS_BOUND_MOVE_UNAVAILABLE &&
          !move.attempted && !move.recovery.scope.opened && !move.resources_after_checked,
          "V3 archive execute requires offer");
    check(dms_d1_bound_v2_archive_execute(NULL, DMS_ARCHIVE_CANCEL,
          NULL, NULL, NULL, &move) == DMS_ARCHIVE_MOVE_CANCELLED &&
          !move.attempted && !move.recovery.scope.opened, "archive execute cancel has no I/O");
    check(dms_d1_bound_v2_archive_execute(NULL, DMS_ARCHIVE_ACCEPT_STAGE,
          "unused", "unused", NULL, &move) == DMS_ARCHIVE_MOVE_UNAVAILABLE &&
          !move.attempted && !move.recovery.scope.opened, "archive execute requires offer");
    check(dms_d1_bound_v2_return_original(NULL, DMS_CHOICE_CANCEL,
          NULL, NULL, NULL, &move) == DMS_BOUND_MOVE_CANCELLED &&
          !move.attempted && !move.recovery.scope.opened, "return cancel has no I/O");
    check(dms_d1_bound_v2_return_original(NULL, DMS_CHOICE_RETURN_ORIGINAL,
          "unused", "unused", NULL, &move) == DMS_BOUND_MOVE_UNAVAILABLE &&
          !move.attempted && !move.recovery.scope.opened, "return requires offer");
    check(dms_d1_bound_v3_return_original(NULL, DMS_CHOICE_CANCEL,
          NULL, NULL, NULL, &move) == DMS_BOUND_MOVE_CANCELLED &&
          !move.attempted && !move.recovery.scope.opened && !move.resources_after_checked,
          "V3 return cancel has no I/O");
    check(dms_d1_bound_v3_return_original(NULL, DMS_CHOICE_RETURN_ORIGINAL,
          "unused", "unused", NULL, &move) == DMS_BOUND_MOVE_UNAVAILABLE &&
          !move.attempted && !move.recovery.scope.opened && !move.resources_after_checked,
          "V3 return requires offer");
    check(dms_d1_create_save_stage_receipt_v2("unused", "unused", "slot", "backup",
          "stage.tmp", NULL, NULL, 0U, &prepare) == DMS_RECEIPT_PREPARE_ARGUMENT &&
          !prepare.stage_created && !prepare.receipt_created && !prepare.scope.opened,
          "continuous Save requires independent intent");
    check(dms_d1_create_restore_stage_receipt_v2("unused", "unused", "slot", "backup",
          "stage.tmp", NULL, &prepare) == DMS_RECEIPT_PREPARE_ARGUMENT &&
          !prepare.stage_created && !prepare.receipt_created && !prepare.scope.opened,
          "continuous Restore requires independent source");
    check(dms_d1_create_save_stage_receipt_v3("unused", "unused", "slot", "backup",
          "stage.tmp", NULL, NULL, 0U, &prepare) == DMS_RECEIPT_PREPARE_ARGUMENT &&
          !prepare.stage_created && !prepare.receipt_created && !prepare.scope.opened &&
          !prepare.resources_bound, "V3 continuous Save requires independent intent");
    check(dms_d1_create_restore_stage_receipt_v3("unused", "unused", "slot", "backup",
          "stage.tmp", NULL, &prepare) == DMS_RECEIPT_PREPARE_ARGUMENT &&
          !prepare.stage_created && !prepare.receipt_created && !prepare.scope.opened &&
          !prepare.resources_bound, "V3 continuous Restore requires independent source");
    test_relative();
    for (mode = 0; mode < 5; ++mode) test_single_move_scope(mode, 0);
    for (mode = 0; mode < 5; ++mode) test_single_move_scope(mode, 1);
    for (mode = 0; mode < 6; ++mode) test_case(mode);
    for (mode = 0; mode < 6; ++mode) test_scope_rotation(mode);
    for (mode = 0; mode < 7; ++mode) test_strict_activation_scope(mode);
    for (mode = 0; mode < 10; ++mode) test_receipt_crash(mode);
    for (mode = 0; mode < 8; ++mode) test_recovery_lifecycle(mode);
    for (mode = 0; mode < 11; ++mode) test_recovery_archive(mode);
    printf("Win32 handle activation capability: %d checks, %d failures\n",
           checks, failures);
    return failures ? 1 : 0;
}
