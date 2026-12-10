/* Independent Windows 2000 / XP NTFS file-replacement experiment.
   This is NOT linked into the Descent editor or its Save/Restore writer.
   --probe never writes; --run <directory> uses only a uniquely created
   disposable child directory. Keep all output for human VM inspection. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#ifndef MOVEFILE_REPLACE_EXISTING
#define MOVEFILE_REPLACE_EXISTING 0x00000001UL
#endif

typedef BOOL (WINAPI *DmsReplaceFileA)(LPCSTR, LPCSTR, LPCSTR,
                                       DWORD, LPVOID, LPVOID);
typedef BOOL (WINAPI *DmsMoveFileExA)(LPCSTR, LPCSTR, DWORD);

static DmsReplaceFileA replace_api = NULL;
static DmsMoveFileExA move_api = NULL;
static FILE *transcript = NULL;
static unsigned int checks = 0U;
static unsigned int failed = 0U;

static void note(const char *format, ...)
{
    va_list args;

    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    if (transcript != NULL) {
        va_start(args, format);
        vfprintf(transcript, format, args);
        va_end(args);
        fflush(transcript);
    }
}

static void check(int passed, const char *description)
{
    ++checks;
    if (!passed) {
        ++failed;
    }
    note("%s: %s\n", passed ? "PASS" : "FAIL", description);
}

static int exists(const char *path)
{
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

static int make_path(char *target, const char *folder, const char *leaf)
{
    size_t length = strlen(folder);
    size_t name_length = strlen(leaf);

    if (length + name_length + 2U >= MAX_PATH) {
        return 0;
    }
    strcpy(target, folder);
    if (length > 0U && folder[length - 1U] != '\\') {
        strcat(target, "\\");
    }
    strcat(target, leaf);
    return 1;
}

static int create_text_file(const char *path, const char *contents)
{
    DWORD written = 0U;
    DWORD length = (DWORD)strlen(contents);
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0U, NULL,
                              CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    int valid;

    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    valid = WriteFile(file, contents, length, &written, NULL) != 0 &&
            written == length;
    if (valid) {
        valid = FlushFileBuffers(file) != 0;
    }
    if (!CloseHandle(file)) {
        valid = 0;
    }
    return valid;
}

static int equals_text(const char *path, const char *expected)
{
    char buffer[128];
    DWORD count = 0U;
    DWORD expected_length = (DWORD)strlen(expected);
    DWORD length;
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    int valid;

    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    length = GetFileSize(file, NULL);
    valid = length == expected_length && length < sizeof(buffer);
    if (valid) {
        valid = ReadFile(file, buffer, sizeof(buffer), &count, NULL) != 0 &&
                count == expected_length &&
                memcmp(buffer, expected, expected_length) == 0;
    }
    if (!CloseHandle(file)) {
        valid = 0;
    }
    return valid;
}

/* Native attributes and write times are research observations, not
   preservation guarantees. A successful file replacement may keep
   metadata from the replaced file, the stage, or a platform-dependent
   combination. Log actual states before claiming any policy. */
static void inspect_metadata(const char *label, const char *path)
{
    DWORD attributes = GetFileAttributesA(path);
    HANDLE file;
    FILETIME created, accessed, written;

    if (attributes == INVALID_FILE_ATTRIBUTES) {
        note("  %s metadata: missing (error=%lu)\n", label,
             (unsigned long)GetLastError());
        return;
    }
    note("  %s metadata: attributes=0x%08lX readonly=%d hidden=%d archive=%d\n",
         label, (unsigned long)attributes,
         (attributes & FILE_ATTRIBUTE_READONLY) != 0U,
         (attributes & FILE_ATTRIBUTE_HIDDEN) != 0U,
         (attributes & FILE_ATTRIBUTE_ARCHIVE) != 0U);

    file = CreateFileA(path, FILE_READ_ATTRIBUTES,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        note("  %s metadata: open failed (error=%lu)\n", label,
             (unsigned long)GetLastError());
        return;
    }
    if (GetFileTime(file, &created, &accessed, &written)) {
        note("  %s metadata: creation=%08lX:%08lX write=%08lX:%08lX\n",
             label,
             (unsigned long)created.dwHighDateTime,
             (unsigned long)created.dwLowDateTime,
             (unsigned long)written.dwHighDateTime,
             (unsigned long)written.dwLowDateTime);
    } else {
        note("  %s metadata: GetFileTime failed (error=%lu)\n", label,
             (unsigned long)GetLastError());
    }
    CloseHandle(file);
}

/* Set DIFFERENT creation dates as well as last-write dates. In the
   previous probe, both fixtures had identical creation FILETIME values
   because CREATE_NEW was called within the same clock tick. That was
   insufficient evidence of which creation date ReplaceFileA preserves. */
static int assign_creation_and_write_years(const char *path,
                                            WORD created_year,
                                            WORD written_year)
{
    SYSTEMTIME when;
    FILETIME created, written;
    HANDLE file;
    int ok;

    memset(&when, 0, sizeof(when));
    when.wMonth = 1U;
    when.wDay = 1U;
    when.wYear = created_year;
    if (!SystemTimeToFileTime(&when, &created)) {
        return 0;
    }
    when.wYear = written_year;
    if (!SystemTimeToFileTime(&when, &written)) {
        return 0;
    }
    file = CreateFileA(path, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    ok = SetFileTime(file, &created, NULL, &written) != 0;
    if (!CloseHandle(file)) {
        ok = 0;
    }
    return ok;
}

/* WRITE_DAC is relevant to ReplaceFile's ACL merge. Query current
   access on OUR synthetic fixtures without changing the DACL or owner.
   This is a permission observation, not an ACL-inheritance test. */
static void inspect_write_dac(const char *label, const char *path)
{
    HANDLE file;
    DWORD error;

    file = CreateFileA(path, WRITE_DAC,
                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        note("  %s: WRITE_DAC open denied (error=%lu)\n",
             label, (unsigned long)error);
        return;
    }
    note("  %s: WRITE_DAC open granted\n", label);
    CloseHandle(file);
}

/* An in-memory ACL experiment, deliberately separate from the actual
   filesystem. It uses AccessCheck with the caller's IMPERSONATION token
   and a synthetic descriptor owned by a DIFFERENT SID. No NTFS DACL,
   owner, account, privilege or directory permission is ever modified.
   This verifies that our permissions test can distinguish READ_DATA
   from WRITE_DAC denial; it does NOT trigger ReplaceFile's ACL merge. */
static void test_acl_accesscheck_model(void)
{
    HANDLE process_token = NULL;
    HANDLE impersonation = NULL;
    TOKEN_USER *token_user = NULL;
    PSID other_owner = NULL;
    SID_IDENTIFIER_AUTHORITY authority = SECURITY_NT_AUTHORITY;
    DWORD token_length = 0U;
    DWORD granted = 0U;
    DWORD privilege_length;
    PRIVILEGE_SET privileges;
    GENERIC_MAPPING mapping;
    SECURITY_DESCRIPTOR descriptor;
    PACL acl = NULL;
    DWORD acl_length;
    BOOL status;
    BOOL api_ok;
    int setup_ok = 0;

    note("\nCASE: memory-only ACL AccessCheck (no disk permissions modified)\n");
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE,
                          &process_token)) {
        note("  OpenProcessToken failed: %lu\n",
             (unsigned long)GetLastError());
        goto done;
    }
    GetTokenInformation(process_token, TokenUser, NULL, 0U, &token_length);
    if (token_length == 0U) {
        goto done;
    }
    token_user = (TOKEN_USER *)LocalAlloc(LPTR, token_length);
    if (token_user == NULL ||
        !GetTokenInformation(process_token, TokenUser, token_user,
                             token_length, &token_length) ||
        !DuplicateToken(process_token, SecurityImpersonation,
                        &impersonation)) {
        goto done;
    }

    if (!AllocateAndInitializeSid(&authority, 1U,
                                  SECURITY_LOCAL_SYSTEM_RID,
                                  0U, 0U, 0U, 0U, 0U, 0U, 0U,
                                  &other_owner)) {
        goto done;
    }
    /* If running as LocalSystem, switch to a definitely different
       synthetic owner SID; no actual OS account is created. */
    if (EqualSid(other_owner, token_user->User.Sid)) {
        FreeSid(other_owner);
        other_owner = NULL;
        if (!AllocateAndInitializeSid(&authority, 1U,
                                      0x7FFFFFFFUL,
                                      0U, 0U, 0U, 0U, 0U, 0U, 0U,
                                      &other_owner)) {
            goto done;
        }
    }

    acl_length = sizeof(ACL) +
                 sizeof(ACCESS_ALLOWED_ACE) -
                 sizeof(DWORD) +
                 GetLengthSid(token_user->User.Sid);
    acl = (PACL)LocalAlloc(LPTR, acl_length);
    if (acl == NULL ||
        !InitializeAcl(acl, acl_length, ACL_REVISION) ||
        !AddAccessAllowedAce(acl, ACL_REVISION,
                             FILE_READ_DATA | READ_CONTROL,
                             token_user->User.Sid) ||
        !InitializeSecurityDescriptor(&descriptor,
                                      SECURITY_DESCRIPTOR_REVISION) ||
        !SetSecurityDescriptorOwner(&descriptor, other_owner, FALSE) ||
        !SetSecurityDescriptorGroup(&descriptor, other_owner, FALSE) ||
        !SetSecurityDescriptorDacl(&descriptor, TRUE, acl, FALSE)) {
        goto done;
    }
    setup_ok = 1;
    check(IsValidSecurityDescriptor(&descriptor) != 0,
          "memory-only ACL descriptor has valid owner, group and DACL");

    mapping.GenericRead = FILE_GENERIC_READ;
    mapping.GenericWrite = FILE_GENERIC_WRITE;
    mapping.GenericExecute = FILE_GENERIC_EXECUTE;
    mapping.GenericAll = FILE_ALL_ACCESS;

    privilege_length = sizeof(privileges);
    granted = 0U;
    status = FALSE;
    api_ok = AccessCheck(&descriptor, impersonation, FILE_READ_DATA,
                         &mapping, &privileges, &privilege_length,
                         &granted, &status);
    if (!api_ok) {
        note("  AccessCheck(READ_DATA) API error=%lu\n",
             (unsigned long)GetLastError());
    }
    note("  synthetic non-owner READ_DATA: api=%d allowed=%d granted=0x%08lX\n",
         api_ok != 0, status != 0, (unsigned long)granted);
    check(api_ok && status && (granted & FILE_READ_DATA) != 0U,
          "non-owner synthetic DACL explicitly permits READ_DATA");

    privilege_length = sizeof(privileges);
    granted = 0U;
    status = FALSE;
    api_ok = AccessCheck(&descriptor, impersonation, WRITE_DAC,
                         &mapping, &privileges, &privilege_length,
                         &granted, &status);
    if (!api_ok) {
        note("  AccessCheck(WRITE_DAC) API error=%lu\n",
             (unsigned long)GetLastError());
    }
    note("  synthetic non-owner WRITE_DAC: api=%d allowed=%d granted=0x%08lX\n",
         api_ok != 0, status != 0, (unsigned long)granted);
    check(api_ok && !status,
          "non-owner synthetic DACL withholds WRITE_DAC");

done:
    if (!setup_ok) {
        check(0, "construct memory-only non-owner ACL AccessCheck fixture");
    }
    if (acl != NULL) {
        LocalFree(acl);
    }
    if (other_owner != NULL) {
        FreeSid(other_owner);
    }
    if (token_user != NULL) {
        LocalFree(token_user);
    }
    if (impersonation != NULL) {
        CloseHandle(impersonation);
    }
    if (process_token != NULL) {
        CloseHandle(process_token);
    }
}

/* Fixture names are fixed, but all live ONLY inside the unique child
   directory created under the explicit --run path. */
static int fixture_paths(const char *folder, const char *prefix,
                         char *slot, char *stage, char *backup)
{
    char suffix[64];

    sprintf(suffix, "%s-slot.tmp", prefix);
    if (!make_path(slot, folder, suffix)) {
        return 0;
    }
    sprintf(suffix, "%s-stage.tmp", prefix);
    if (!make_path(stage, folder, suffix)) {
        return 0;
    }
    sprintf(suffix, "%s-backup.tmp", prefix);
    return make_path(backup, folder, suffix);
}

static int create_fixture(const char *folder, const char *prefix,
                          char *slot, char *stage, char *backup)
{
    return fixture_paths(folder, prefix, slot, stage, backup) &&
           create_text_file(slot, "ORIGINAL: DO NOT LOSE\n") &&
           create_text_file(stage, "REPLACEMENT: VERIFIED\n");
}

static void inspect_paths(const char *slot, const char *stage,
                          const char *backup)
{
    note("  slot: exists=%d old=%d new=%d\n", exists(slot),
         equals_text(slot, "ORIGINAL: DO NOT LOSE\n"),
         equals_text(slot, "REPLACEMENT: VERIFIED\n"));
    note("  stage: exists=%d old=%d new=%d\n", exists(stage),
         equals_text(stage, "ORIGINAL: DO NOT LOSE\n"),
         equals_text(stage, "REPLACEMENT: VERIFIED\n"));
    note("  backup: exists=%d old=%d new=%d\n", exists(backup),
         equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
         equals_text(backup, "REPLACEMENT: VERIFIED\n"));
}

static void test_replace_success(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    BOOL ok;
    DWORD error;

    note("\nCASE: ReplaceFileA with original backup, flags=0\n");
    if (!create_fixture(folder, "replace", slot, stage, backup)) {
        check(0, "create exclusive ReplaceFile fixtures");
        return;
    }
    SetLastError(0U);
    ok = replace_api(slot, stage, backup, 0U, NULL, NULL);
    /* GetLastError is meaningful only for a failed Win32 API call.
       Its contents after success may be unrelated stale thread state. */
    error = ok ? 0U : GetLastError();
    note("  ReplaceFileA returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    check(ok != 0, "ReplaceFileA replacement succeeded");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n"),
              "canonical path has new exact bytes");
        check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
              "backup has exact original bytes");
        check(!exists(stage), "staging name retired");
    } else {
        check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
              equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
              "after failed ReplaceFile, old bytes remain discoverable");
    }
}

static void test_move_replace(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    BOOL ok;
    DWORD error;

    note("\nCASE: MoveFileExA(REPLACE_EXISTING) with preverified backup\n");
    if (!create_fixture(folder, "move-ex", slot, stage, backup)) {
        check(0, "create exclusive MoveFileEx fixtures");
        return;
    }
    if (!CopyFileA(slot, backup, TRUE)) {
        check(0, "create never-overwritten original backup before move");
        return;
    }
    check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "pre-move backup is byte-exact");
    SetLastError(0U);
    ok = move_api(stage, slot, MOVEFILE_REPLACE_EXISTING);
    /* GetLastError is meaningful only for a failed Win32 API call.
       Its contents after success may be unrelated stale thread state. */
    error = ok ? 0U : GetLastError();
    note("  MoveFileExA returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    check(ok != 0, "MoveFileExA replacement succeeded");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n"),
              "MoveFileEx canonical path has new bytes");
        check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
              "MoveFileEx independent backup retained original bytes");
        check(!exists(stage), "MoveFileEx staged name retired");
    } else {
        check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
              "original backup remains on MoveFileEx failure");
    }
}

static void test_locked_replace(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    HANDLE lock;
    BOOL ok;
    DWORD error;

    note("\nCASE: ReplaceFileA when the existing slot denies DELETE sharing\n");
    if (!create_fixture(folder, "locked", slot, stage, backup)) {
        check(0, "create exclusive locked-slot fixtures");
        return;
    }
    lock = CreateFileA(slot, GENERIC_READ, FILE_SHARE_READ, NULL,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (lock == INVALID_HANDLE_VALUE) {
        check(0, "obtain test-only lock on slot");
        return;
    }
    SetLastError(0U);
    ok = replace_api(slot, stage, backup, 0U, NULL, NULL);
    /* GetLastError is meaningful only for a failed Win32 API call.
       Its contents after success may be unrelated stale thread state. */
    error = ok ? 0U : GetLastError();
    CloseHandle(lock);
    note("  ReplaceFileA on locked slot returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    /* This test records whether a platform rejects or proceeds. The
       universal invariant is preservation of the original byte string. */
    check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "locked-file attempt preserves original in slot or backup");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n"),
              "successful locked-file replacement remains exact");
    }
}

static void test_readonly_replace(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    BOOL ok;
    DWORD error;

    note("\nCASE: ReplaceFileA on a read-only original\n");
    if (!create_fixture(folder, "readonly", slot, stage, backup)) {
        check(0, "create exclusive readonly fixtures");
        return;
    }
    if (!SetFileAttributesA(slot, FILE_ATTRIBUTE_READONLY)) {
        check(0, "mark test-only slot read-only");
        return;
    }
    note("  BEFORE read-only replacement:\n");
    inspect_metadata("readonly case: old slot", slot);
    inspect_metadata("readonly case: new stage", stage);
    SetLastError(0U);
    ok = replace_api(slot, stage, backup, 0U, NULL, NULL);
    /* GetLastError is meaningful only for a failed Win32 API call.
       Its contents after success may be unrelated stale thread state. */
    error = ok ? 0U : GetLastError();
    note("  ReplaceFileA on read-only slot returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    inspect_metadata("readonly case: slot", slot);
    inspect_metadata("readonly case: stage", stage);
    inspect_metadata("readonly case: backup", backup);
    check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "readonly-file attempt retains original in slot or backup");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n"),
              "successful readonly-file replacement has new bytes");
    }
    /* Deliberately leave fixtures for manual examination. */
}

/* Deliberately different source/stage metadata. The previous round
   already established source Hidden and stage last-write propagation on
   tested W2K/XP; now use distinct CREATION years, too. Success/failure
   may differ by OS: original byte recoverability is the invariant. */
static void test_replace_metadata(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    BOOL ok;
    DWORD error;

    note("\nCASE: ReplaceFileA with distinct HIDDEN, creation and write times\n");
    if (!create_fixture(folder, "metadata", slot, stage, backup)) {
        check(0, "create exclusive metadata fixtures");
        return;
    }
    if (!SetFileAttributesA(slot, FILE_ATTRIBUTE_HIDDEN |
                                  FILE_ATTRIBUTE_ARCHIVE) ||
        !SetFileAttributesA(stage, FILE_ATTRIBUTE_ARCHIVE) ||
        !assign_creation_and_write_years(slot, 1999U, 2000U) ||
        !assign_creation_and_write_years(stage, 2002U, 2001U)) {
        check(0, "prepare distinct fixture attributes and timestamps");
        return;
    }
    note("  BEFORE replacement:\n");
    inspect_metadata("old slot", slot);
    inspect_metadata("new stage", stage);

    SetLastError(0U);
    ok = replace_api(slot, stage, backup, 0U, NULL, NULL);
    error = ok ? 0U : GetLastError();
    note("  metadata ReplaceFileA returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    note("  AFTER replacement:\n");
    inspect_metadata("slot", slot);
    inspect_metadata("stage", stage);
    inspect_metadata("backup", backup);

    check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "metadata test original bytes remain recoverable");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n") &&
              equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
              !exists(stage),
              "metadata test successful replacement and backup exact");
    }
}

/* ReplaceFile may react differently when its backup filename is
   ALREADY occupied. This fixture is disposable and is the ONLY context
   in which we intentionally let the native API touch a pre-existing
   backup. A second independent copy protects the old bytes during
   this test. Production must always choose a fresh backup name. */
static void test_backup_collision(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    char guard[MAX_PATH];
    BOOL ok;
    DWORD error;

    note("\nCASE: ReplaceFileA with OCCUPIED synthetic backup path\n");
    if (!create_fixture(folder, "collision", slot, stage, backup) ||
        !make_path(guard, folder, "collision-preserved-original.tmp") ||
        !create_text_file(guard, "ORIGINAL: DO NOT LOSE\n") ||
        !create_text_file(backup, "PREEXISTING BACKUP SENTINEL\n")) {
        check(0, "prepare collision and independent original guard");
        return;
    }

    note("  WARNING: native API may alter only this synthetic sentinel.\n");
    note("  original WRITE_DAC access before attempt:\n");
    inspect_write_dac("slot", slot);
    inspect_write_dac("stage", stage);
    SetLastError(0U);
    ok = replace_api(slot, stage, backup, 0U, NULL, NULL);
    error = ok ? 0U : GetLastError();
    note("  occupied-backup ReplaceFileA returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    note("  pre-existing sentinel survived=%d original now at backup=%d\n",
         equals_text(backup, "PREEXISTING BACKUP SENTINEL\n"),
         equals_text(backup, "ORIGINAL: DO NOT LOSE\n"));

    check(equals_text(guard, "ORIGINAL: DO NOT LOSE\n"),
          "independent original guard survives backup collision");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n"),
              "successful occupied-backup replacement has new bytes");
        check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n") ||
              equals_text(backup, "PREEXISTING BACKUP SENTINEL\n"),
              "occupied backup outcome has expected synthetic bytes");
    } else {
        check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
              equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
              "failed occupied-backup replacement retains old bytes");
    }
}

/* A non-overwriting, independently verified original backup removes
   the collision risk from ReplaceFileA's lpBackupFileName parameter:
   reserve the path with CopyFileA(..., TRUE), validate bytes, THEN
   call ReplaceFileA with a NULL backup argument. This is a RESEARCH
   candidate only; crash/ACL/concurrency semantics still need review. */
static void test_preverified_backup_no_api_backup(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    BOOL ok;
    DWORD error;

    note("\nCASE: CopyFileA(fail-if-exists) backup + ReplaceFileA(NULL backup)\n");
    if (!create_fixture(folder, "copy-then-replace", slot, stage, backup)) {
        check(0, "prepare separately-backed replacement fixtures");
        return;
    }
    if (!CopyFileA(slot, backup, TRUE)) {
        check(0, "reserve distinct backup with CopyFileA(fail-if-exists)");
        return;
    }
    check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "non-overwriting backup is exact before replacement");
    SetLastError(0U);
    ok = replace_api(slot, stage, NULL, 0U, NULL, NULL);
    error = ok ? 0U : GetLastError();
    note("  ReplaceFileA(NULL backup) returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);

    check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "independent original backup survives all API outcomes");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n") &&
              !exists(stage),
              "NULL-backup ReplaceFileA installs exact new bytes");
    } else {
        note("  RECOVERY REQUIRED if canonical missing: original at %s\n",
             backup);
    }
}

/* A held canonical READ handle denies new writers, but shares DELETE
   so a native replacement may still be possible. This is intentionally
   OBSERVATIONAL: some Windows versions can reject ReplaceFile because
   it requests additional access beyond DELETE. Both outcomes must
   leave an independently verified original backup intact. */
static void test_guarded_backup_replace(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    HANDLE guard;
    HANDLE writer;
    DWORD write_error;
    DWORD replace_error;
    BOOL ok;

    note("\nCASE: held READ guard (share READ|DELETE) + copy + ReplaceFile(NULL)\n");
    if (!create_fixture(folder, "guarded", slot, stage, backup)) {
        check(0, "create guarded-replacement fixtures");
        return;
    }
    guard = CreateFileA(slot, GENERIC_READ,
                        FILE_SHARE_READ | FILE_SHARE_DELETE,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (guard == INVALID_HANDLE_VALUE) {
        check(0, "open canonical file with READ|DELETE sharing");
        return;
    }

    SetLastError(0U);
    writer = CreateFileA(slot, GENERIC_WRITE,
                         FILE_SHARE_READ | FILE_SHARE_WRITE |
                         FILE_SHARE_DELETE,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    write_error = writer == INVALID_HANDLE_VALUE ? GetLastError() : 0U;
    note("  concurrent GENERIC_WRITE while READ guard held: opened=%d error=%lu\n",
         writer != INVALID_HANDLE_VALUE, (unsigned long)write_error);
    if (writer != INVALID_HANDLE_VALUE) {
        CloseHandle(writer);
    }
    check(writer == INVALID_HANDLE_VALUE,
          "READ guard prevents in-place concurrent writer");

    if (!CopyFileA(slot, backup, TRUE)) {
        note("  guarded CopyFileA failed: %lu\n",
             (unsigned long)GetLastError());
        check(0, "copy unique original backup while guard held");
        CloseHandle(guard);
        return;
    }
    check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(slot, "ORIGINAL: DO NOT LOSE\n"),
          "guarded original and independent backup are identical");

    SetLastError(0U);
    ok = replace_api(slot, stage, NULL, 0U, NULL, NULL);
    replace_error = ok ? 0U : GetLastError();
    note("  guarded ReplaceFileA(NULL backup): success=%d error=%lu\n",
         ok != 0, (unsigned long)replace_error);
    CloseHandle(guard);
    inspect_paths(slot, stage, backup);
    check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "verified independent backup survives guarded replace");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n") &&
              !exists(stage),
              "guarded replacement installs exact new canonical bytes");
    } else {
        check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
              equals_text(stage, "REPLACEMENT: VERIFIED\n"),
              "guarded rejection leaves a discoverable canonical or stage");
        note("  OBSERVATION: guarded replacement refused; do not assume\n");
        note("  this share mode permits ReplaceFileA on every Windows version.\n");
    }
}

/* Synthetic race demonstrating WHY verification and a source guard are
   needed: change the original after creating its backup. The backup
   remains valid but no longer corresponds to the canonical source.
   Detect that mismatch and refuse to call ReplaceFileA. */
static void test_source_changed_after_backup(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    HANDLE writer;
    DWORD written = 0U;
    char mutation = 'X';
    int changed;

    note("\nCASE: synthetic source mutation after independent backup\n");
    if (!create_fixture(folder, "source-race", slot, stage, backup) ||
        !CopyFileA(slot, backup, TRUE)) {
        check(0, "prepare source-change test and separate backup");
        return;
    }
    writer = CreateFileA(slot, GENERIC_WRITE, 0U, NULL, OPEN_EXISTING,
                         FILE_ATTRIBUTE_NORMAL, NULL);
    if (writer == INVALID_HANDLE_VALUE) {
        check(0, "open synthetic original for deliberate mutation");
        return;
    }
    changed = WriteFile(writer, &mutation, 1U, &written, NULL) != 0 &&
              written == 1U &&
              FlushFileBuffers(writer) != 0;
    if (!CloseHandle(writer)) {
        changed = 0;
    }
    check(changed, "mutate original after independent backup exists");
    if (!changed) {
        return;
    }
    check(equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
          !equals_text(slot, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(stage, "REPLACEMENT: VERIFIED\n"),
          "changed source is detected; do NOT invoke replacement");
    note("  ABORT: backup no longer matches current canonical bytes.\n");
}

/* Demonstrate that FILE_SHARE_DELETE permits another process to
   potentially rename the canonical file EVEN while our read guard
   rejects in-place writes. All names are synthetic, in our scratch
   folder. Do not replace the interloper: detect a changed file identity
   and fail closed. This is a sequential simulation, not an actual
   concurrent race/atomicity proof. */
static void test_guarded_name_swap(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    char moved[MAX_PATH];
    HANDLE guard;
    HANDLE named;
    BY_HANDLE_FILE_INFORMATION old_info;
    BY_HANDLE_FILE_INFORMATION current_info;
    BOOL moved_ok;
    DWORD error;
    int identity_same;

    note("\nCASE: synthetic name swap while READ|DELETE guard remains open\n");
    if (!create_fixture(folder, "name-swap", slot, stage, backup) ||
        !make_path(moved, folder, "name-swap-moved-original.tmp") ||
        !CopyFileA(slot, backup, TRUE)) {
        check(0, "prepare synthetic name-swap fixture with verified backup");
        return;
    }
    if (!equals_text(backup, "ORIGINAL: DO NOT LOSE\n")) {
        check(0, "name-swap original backup is exact");
        return;
    }

    guard = CreateFileA(slot, GENERIC_READ,
                        FILE_SHARE_READ | FILE_SHARE_DELETE,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (guard == INVALID_HANDLE_VALUE) {
        check(0, "open READ|DELETE guard for synthetic name swap");
        return;
    }
    if (!GetFileInformationByHandle(guard, &old_info)) {
        check(0, "read original file identity by handle");
        CloseHandle(guard);
        return;
    }

    SetLastError(0U);
    moved_ok = MoveFileA(slot, moved);
    error = moved_ok ? 0U : GetLastError();
    note("  rename of guarded canonical name: success=%d error=%lu\n",
         moved_ok != 0, (unsigned long)error);
    if (!moved_ok) {
        check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") &&
              equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
              "guarded name swap rejected with both originals intact");
        CloseHandle(guard);
        return;
    }

    if (!create_text_file(slot, "INTRUDER: DIFFERENT CANONICAL FILE\n")) {
        check(0, "construct a different canonical file after rename");
        CloseHandle(guard);
        return;
    }
    named = CreateFileA(slot, GENERIC_READ,
                        FILE_SHARE_READ | FILE_SHARE_DELETE,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (named == INVALID_HANDLE_VALUE) {
        check(0, "open new canonical name for identity comparison");
        CloseHandle(guard);
        return;
    }
    if (!GetFileInformationByHandle(named, &current_info)) {
        check(0, "read new canonical file identity");
        CloseHandle(named);
        CloseHandle(guard);
        return;
    }

    identity_same =
        old_info.dwVolumeSerialNumber == current_info.dwVolumeSerialNumber &&
        old_info.nFileIndexHigh == current_info.nFileIndexHigh &&
        old_info.nFileIndexLow == current_info.nFileIndexLow;
    note("  original file index=%08lX:%08lX; canonical now=%08lX:%08lX\n",
         (unsigned long)old_info.nFileIndexHigh,
         (unsigned long)old_info.nFileIndexLow,
         (unsigned long)current_info.nFileIndexHigh,
         (unsigned long)current_info.nFileIndexLow);
    check(!identity_same &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(moved, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(slot, "INTRUDER: DIFFERENT CANONICAL FILE\n") &&
          equals_text(stage, "REPLACEMENT: VERIFIED\n"),
          "replaced canonical file identity detected: ABORT without ReplaceFile");
    note("  ABORT: the name no longer identifies the guarded original.\n");

    CloseHandle(named);
    CloseHandle(guard);
}

/* Demonstrate that our own backup reservation rejects a collision
   BEFORE ANY rename or native replacement call. Unlike the
   collision experiment above, this policy preserves the sentinel. */
static void test_copy_backup_collision_guard(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    BOOL copied;
    DWORD error;

    note("\nCASE: CopyFileA(fail-if-exists) backup collision guard\n");
    if (!create_fixture(folder, "copy-collision", slot, stage, backup) ||
        !create_text_file(backup, "PREEXISTING BACKUP SENTINEL\n")) {
        check(0, "prepare never-overwritten backup collision");
        return;
    }
    SetLastError(0U);
    copied = CopyFileA(slot, backup, TRUE);
    error = copied ? 0U : GetLastError();
    note("  CopyFileA(failIfExists) returned=%d GetLastError=%lu\n",
         copied != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);

    check(!copied, "occupied backup path correctly rejects copy");
    check(equals_text(backup, "PREEXISTING BACKUP SENTINEL\n"),
          "existing UTC-style backup sentinel stays byte-exact");
    check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(stage, "REPLACEMENT: VERIFIED\n"),
          "failed backup reservation leaves canonical and stage untouched");
}

/* Deny DELETE sharing for the replacement file itself. The old file
   must remain recoverable even when a rename cannot be completed. */
static void test_locked_stage(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    HANDLE lock;
    BOOL ok;
    DWORD error;

    note("\nCASE: ReplaceFileA with replacement STAGE locked\n");
    if (!create_fixture(folder, "stage-lock", slot, stage, backup)) {
        check(0, "prepare stage-lock fixtures");
        return;
    }
    lock = CreateFileA(stage, GENERIC_READ, FILE_SHARE_READ,
                       NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (lock == INVALID_HANDLE_VALUE) {
        check(0, "open stage without FILE_SHARE_DELETE");
        return;
    }
    SetLastError(0U);
    ok = replace_api(slot, stage, backup, 0U, NULL, NULL);
    error = ok ? 0U : GetLastError();
    CloseHandle(lock);
    note("  locked-stage ReplaceFileA returned=%d GetLastError=%lu\n",
         ok != 0, (unsigned long)error);
    inspect_paths(slot, stage, backup);
    check(equals_text(slot, "ORIGINAL: DO NOT LOSE\n") ||
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "locked-stage attempt retains original at slot or backup");
    if (ok) {
        check(equals_text(slot, "REPLACEMENT: VERIFIED\n"),
              "successful locked-stage replacement remains exact");
    }
}

/* This mimics the DOCUMENTED observable 1177-like state without
   claiming an actual kernel ReplaceFile failure occurred. Prove that
   our emergency rule can identify and recover the original when its
   backup exists and the canonical name is missing. */
static void test_interrupted_state(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];

    note("\nCASE: synthetic partial state (old at backup, stage still new)\n");
    if (!create_fixture(folder, "partial", slot, stage, backup)) {
        check(0, "create synthetic interrupted-state files");
        return;
    }
    if (!MoveFileA(slot, backup)) {
        check(0, "construct synthetic missing-canonical state");
        return;
    }
    check(!exists(slot) &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(stage, "REPLACEMENT: VERIFIED\n"),
          "partial-state classifier finds old backup and new stage");

    /* Revert only after proving canonical absent and exact old bytes.
       Never delete the stage or backup based merely on an error number. */
    if (!exists(slot) &&
        equals_text(backup, "ORIGINAL: DO NOT LOSE\n")) {
        check(MoveFileA(backup, slot) != 0 &&
              equals_text(slot, "ORIGINAL: DO NOT LOSE\n") &&
              equals_text(stage, "REPLACEMENT: VERIFIED\n"),
              "safe synthetic recovery restores canonical original");
    } else {
        check(0, "synthetic recovery conditions verified");
    }
}

/* All recovery decisions below are deliberately conservative and
   apply only to our known synthetic fixtures. A REAL save would need
   its own verified full-byte identity/validator, not these text strings.

   An error code alone never authorizes a destructive rename/delete:
   actual paths and exact bytes must first be inspected. */
typedef enum DmsRecoveryDecision {
    DMS_RECOVERY_MANUAL_REVIEW = 0,
    DMS_RECOVERY_KEEP_OLD,
    DMS_RECOVERY_KEEP_NEW,
    DMS_RECOVERY_COPY_OLD_IF_ABSENT
} DmsRecoveryDecision;

static const char *recovery_decision_text(DmsRecoveryDecision decision)
{
    switch (decision) {
        case DMS_RECOVERY_KEEP_OLD: return "KEEP_OLD_CANONICAL";
        case DMS_RECOVERY_KEEP_NEW: return "KEEP_NEW_CANONICAL";
        case DMS_RECOVERY_COPY_OLD_IF_ABSENT:
            return "COPY_BACKUP_TO_MISSING_CANONICAL";
        default: return "MANUAL_REVIEW_NO_MUTATION";
    }
}

/* Require a known-good independent original backup in every automated
   decision. Unknown bytes, unexpected extra stage, and incomplete
   combinations require manual inspection. Never deduce state from the
   speculative 1175/1176/1177 label alone. */
static DmsRecoveryDecision classify_recovery_state(
    const char *slot, const char *stage, const char *backup)
{
    const char *old_bytes = "ORIGINAL: DO NOT LOSE\n";
    const char *new_bytes = "REPLACEMENT: VERIFIED\n";
    int old_at_slot = equals_text(slot, old_bytes);
    int new_at_slot = equals_text(slot, new_bytes);
    int stage_is_new = equals_text(stage, new_bytes);
    int backup_is_old = equals_text(backup, old_bytes);
    int slot_exists = exists(slot);
    int stage_exists = exists(stage);

    if (!backup_is_old) {
        return DMS_RECOVERY_MANUAL_REVIEW;
    }
    if (old_at_slot && stage_is_new) {
        return DMS_RECOVERY_KEEP_OLD;
    }
    if (new_at_slot && !stage_exists) {
        return DMS_RECOVERY_KEEP_NEW;
    }
    if (!slot_exists && stage_is_new) {
        return DMS_RECOVERY_COPY_OLD_IF_ABSENT;
    }
    return DMS_RECOVERY_MANUAL_REVIEW;
}

/* One *explicitly allowed* recovery: copy the byte-verified backup to a
   missing canonical name using failIfExists=TRUE. Even if another
   process inserts a new canonical file after classification, that file
   must never be overwritten. The independent backup and stage stay
   intact for later manual review. No loops, retries, or auto-deletes. */
static int recover_missing_slot_without_clobber(
    const char *slot, const char *stage, const char *backup)
{
    if (classify_recovery_state(slot, stage, backup) !=
        DMS_RECOVERY_COPY_OLD_IF_ABSENT) {
        return 0;
    }
    if (!CopyFileA(backup, slot, TRUE)) {
        note("  SAFE RECOVERY REFUSED: CopyFileA error=%lu\n",
             (unsigned long)GetLastError());
        return 0;
    }
    return equals_text(slot, "ORIGINAL: DO NOT LOSE\n") &&
           equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
           equals_text(stage, "REPLACEMENT: VERIFIED\n");
}

/* These are constructed NAME/BYTE states, not genuine kernel failures
   with codes 1175, 1176 or 1177. The purpose is to force conservative
   decisions under deterministic conditions, with zero game data. */
static void test_recovery_state_matrix(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];
    char moved[MAX_PATH];
    DmsRecoveryDecision decision;

    note("\nCASE: synthetic recovery matrix (no genuine 1175/1176/1177)\n");

    /* No rename has occurred; retain original and independent backup. */
    if (!create_fixture(folder, "state-old", slot, stage, backup) ||
        !CopyFileA(slot, backup, TRUE)) {
        check(0, "prepare unchanged synthetic state");
        return;
    }
    decision = classify_recovery_state(slot, stage, backup);
    note("  old canonical: %s\n", recovery_decision_text(decision));
    check(decision == DMS_RECOVERY_KEEP_OLD &&
          equals_text(slot, "ORIGINAL: DO NOT LOSE\n") &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "known old canonical is kept without mutation");

    /* Successful replacement: only canonical new and independent old
       backup remain, no stage, so we leave both exactly as they are. */
    if (!create_fixture(folder, "state-new", slot, stage, backup) ||
        !CopyFileA(slot, backup, TRUE)) {
        check(0, "prepare completed synthetic state");
        return;
    }
    if (!replace_api(slot, stage, NULL, 0U, NULL, NULL)) {
        check(0, "construct completed native replacement state");
        return;
    }
    decision = classify_recovery_state(slot, stage, backup);
    note("  new canonical: %s\n", recovery_decision_text(decision));
    check(decision == DMS_RECOVERY_KEEP_NEW &&
          equals_text(slot, "REPLACEMENT: VERIFIED\n") &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n") &&
          !exists(stage),
          "completed native replacement retained without mutation");

    /* The interrupted state has no canonical file; we preserve the
       former original under another name plus an independent backup. */
    if (!create_fixture(folder, "state-absent", slot, stage, backup) ||
        !CopyFileA(slot, backup, TRUE) ||
        !make_path(moved, folder, "state-absent-moved-original.tmp") ||
        !MoveFileA(slot, moved)) {
        check(0, "construct missing-canonical synthetic state");
        return;
    }
    decision = classify_recovery_state(slot, stage, backup);
    note("  missing canonical: %s\n", recovery_decision_text(decision));
    check(decision == DMS_RECOVERY_COPY_OLD_IF_ABSENT,
          "missing canonical recognized only with exact backup and stage");
    check(recover_missing_slot_without_clobber(slot, stage, backup) &&
          equals_text(moved, "ORIGINAL: DO NOT LOSE\n"),
          "nonclobber recovery restores missing original, preserves backup");

    /* A different file at the canonical name is NEVER overwritten. */
    if (!create_fixture(folder, "state-intruder", slot, stage, backup) ||
        !CopyFileA(slot, backup, TRUE) ||
        !make_path(moved, folder, "state-intruder-moved-original.tmp") ||
        !MoveFileA(slot, moved) ||
        !create_text_file(slot, "INTRUDER: DIFFERENT CANONICAL FILE\n")) {
        check(0, "construct unexpected canonical state");
        return;
    }
    decision = classify_recovery_state(slot, stage, backup);
    note("  unknown canonical: %s\n", recovery_decision_text(decision));
    check(decision == DMS_RECOVERY_MANUAL_REVIEW &&
          !recover_missing_slot_without_clobber(slot, stage, backup) &&
          equals_text(slot, "INTRUDER: DIFFERENT CANONICAL FILE\n") &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "unknown canonical never overwritten by recovery");

    /* A fake or corrupted backup cannot be trusted, even if the
       canonical name has disappeared. Preserve everything for review. */
    if (!create_fixture(folder, "state-badbackup", slot, stage, backup) ||
        !create_text_file(backup, "CORRUPT: NOT THE ORIGINAL\n") ||
        !make_path(moved, folder, "state-badbackup-moved-original.tmp") ||
        !MoveFileA(slot, moved)) {
        check(0, "construct invalid-backup synthetic state");
        return;
    }
    decision = classify_recovery_state(slot, stage, backup);
    note("  invalid backup: %s\n", recovery_decision_text(decision));
    check(decision == DMS_RECOVERY_MANUAL_REVIEW &&
          !recover_missing_slot_without_clobber(slot, stage, backup) &&
          !exists(slot) &&
          equals_text(backup, "CORRUPT: NOT THE ORIGINAL\n") &&
          equals_text(moved, "ORIGINAL: DO NOT LOSE\n"),
          "invalid independent backup never used for recovery");

    /* With a missing stage, even a byte-exact backup is insufficient
       to assert that the intended transaction can be completed. */
    if (!create_fixture(folder, "state-no-stage", slot, stage, backup) ||
        !CopyFileA(slot, backup, TRUE) ||
        !make_path(moved, folder, "state-no-stage-moved-original.tmp") ||
        !MoveFileA(slot, moved) ||
        !DeleteFileA(stage)) {
        check(0, "construct missing stage and missing canonical state");
        return;
    }
    decision = classify_recovery_state(slot, stage, backup);
    note("  absent stage and canonical: %s\n",
         recovery_decision_text(decision));
    check(decision == DMS_RECOVERY_MANUAL_REVIEW &&
          !recover_missing_slot_without_clobber(slot, stage, backup) &&
          !exists(slot) &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "unrecognized absent-stage state stays untouched for review");
}

static void test_baseline(const char *folder)
{
    char slot[MAX_PATH], stage[MAX_PATH], backup[MAX_PATH];

    note("\nCASE: existing two-MoveFileA baseline (missing-name interval)\n");
    if (!create_fixture(folder, "baseline", slot, stage, backup)) {
        check(0, "create exclusive baseline fixtures");
        return;
    }
    if (!MoveFileA(slot, backup)) {
        check(0, "baseline first rename to backup");
        return;
    }
    check(!exists(slot) && equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "between renames canonical name is absent, original at backup");
    if (!MoveFileA(stage, slot)) {
        check(0, "baseline second rename to canonical slot");
        return;
    }
    check(equals_text(slot, "REPLACEMENT: VERIFIED\n") &&
          equals_text(backup, "ORIGINAL: DO NOT LOSE\n"),
          "baseline completes with both byte-exact files");
}

static int inspect_volume(const char *directory, int *eligible)
{
    char absolute[MAX_PATH];
    char root[4];
    char filesystem[64];
    DWORD fs_flags = 0U;
    DWORD length;
    UINT drive_type;
    OSVERSIONINFOA version;

    *eligible = 0;
    length = GetFullPathNameA(directory, sizeof(absolute), absolute, NULL);
    if (length == 0U || length >= sizeof(absolute) ||
        strlen(absolute) > MAX_PATH - 78U) {
        note("ERROR: invalid or too-long working directory\n");
        return 0;
    }
    note("Directory: %s\n", absolute);
    if (absolute[1] != ':' || absolute[2] != '\\') {
        note("ERROR: only local drive-letter paths are supported; no UNC\n");
        return 0;
    }
    root[0] = absolute[0];
    root[1] = ':';
    root[2] = '\\';
    root[3] = '\0';
    drive_type = GetDriveTypeA(root);
    if (!GetVolumeInformationA(root, NULL, 0U, NULL, NULL, &fs_flags,
                               filesystem, sizeof(filesystem))) {
        note("ERROR: GetVolumeInformationA failed: %lu\n",
             (unsigned long)GetLastError());
        return 0;
    }
    memset(&version, 0, sizeof(version));
    version.dwOSVersionInfoSize = sizeof(version);
    /* Deprecated on modern Windows, but is supported by our actual
       Windows 2000 / XP test targets. Host can virtualize newer versions. */
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4996)
#endif
    if (GetVersionExA(&version)) {
        note("Host-reported Windows version: %lu.%lu build %lu\n",
             (unsigned long)version.dwMajorVersion,
             (unsigned long)version.dwMinorVersion,
             (unsigned long)version.dwBuildNumber);
    }
#ifdef _MSC_VER
#pragma warning(pop)
#endif
    note("Volume: %s drive_type=%u flags=0x%08lX\n",
         filesystem, (unsigned int)drive_type, (unsigned long)fs_flags);
    note("Kernel32 exports: ReplaceFileA=%s MoveFileExA=%s\n",
         replace_api != NULL ? "yes" : "no",
         move_api != NULL ? "yes" : "no");

    *eligible = drive_type == DRIVE_FIXED &&
                lstrcmpiA(filesystem, "NTFS") == 0;
    if (!*eligible) {
        note("NOT ELIGIBLE: only a fixed local NTFS volume may run tests.\n");
    }
    return 1;
}

static int unique_scratch(const char *parent, char *scratch)
{
    char absolute[MAX_PATH];
    char leaf[72];
    DWORD length;
    unsigned int i;

    length = GetFullPathNameA(parent, sizeof(absolute), absolute, NULL);
    if (length == 0U || length >= sizeof(absolute)) {
        return 0;
    }
    for (i = 0U; i < 100U; ++i) {
        sprintf(leaf, "DmsNtfsProbe-%lu-%lu-%u",
                (unsigned long)GetCurrentProcessId(),
                (unsigned long)GetTickCount(), i);
        if (!make_path(scratch, absolute, leaf)) {
            return 0;
        }
        if (CreateDirectoryA(scratch, NULL)) {
            return 1;
        }
        if (GetLastError() != ERROR_ALREADY_EXISTS) {
            return 0;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    HMODULE kernel = GetModuleHandleA("kernel32.dll");
    int eligible;
    char scratch[MAX_PATH];
    char log_path[MAX_PATH];

    if (kernel == NULL) {
        fprintf(stderr, "ERROR: Kernel32 not available\n");
        return 2;
    }
    replace_api = (DmsReplaceFileA)GetProcAddress(kernel, "ReplaceFileA");
    move_api = (DmsMoveFileExA)GetProcAddress(kernel, "MoveFileExA");

    if (argc == 2 && strcmp(argv[1], "--probe") == 0) {
        note("MODE: read-only capability probe (current directory)\n");
        return inspect_volume(".", &eligible) ? 0 : 2;
    }
    if (argc != 3 || (strcmp(argv[1], "--run") != 0 &&
                       strcmp(argv[1], "--probe") != 0)) {
        fprintf(stderr, "Usage: DmsReplaceProbe.exe --probe [directory]\n");
        fprintf(stderr, "   or: DmsReplaceProbe.exe --run <LOCAL-NTFS-DIRECTORY>\n");
        fprintf(stderr, "--probe never writes. --run creates only a fresh\n");
        fprintf(stderr, "DmsNtfsProbe-* child folder with disposable files.\n");
        return 2;
    }
    if (!inspect_volume(argv[2], &eligible)) {
        return 2;
    }
    if (strcmp(argv[1], "--probe") == 0) {
        return 0;
    }
    if (!eligible || replace_api == NULL || move_api == NULL) {
        note("REFUSED: local NTFS plus both exported APIs required.\n");
        return 3;
    }
    if (!unique_scratch(argv[2], scratch) ||
        !make_path(log_path, scratch, "RESULTS.txt")) {
        note("ERROR: cannot create independent scratch folder\n");
        return 3;
    }
    transcript = fopen(log_path, "wb");
    note("MODE: disposable-file NTFS replacement experiments\n");
    note("Scratch (NOT deleted): %s\n", scratch);
    note("All fixtures synthetic; NEVER point this at real game files.\n");
    note("NOTE: CI runs on a modern host, not on actual W2K or XP.\n");

    test_acl_accesscheck_model();
    test_replace_success(scratch);
    test_move_replace(scratch);
    test_locked_replace(scratch);
    test_readonly_replace(scratch);
    test_replace_metadata(scratch);
    test_backup_collision(scratch);
    test_preverified_backup_no_api_backup(scratch);
    test_guarded_backup_replace(scratch);
    test_source_changed_after_backup(scratch);
    test_guarded_name_swap(scratch);
    test_copy_backup_collision_guard(scratch);
    test_locked_stage(scratch);
    test_interrupted_state(scratch);
    test_recovery_state_matrix(scratch);
    test_baseline(scratch);

    note("\nSummary: %u checks, %u failures. Results and files retained:\n%s\n",
         checks, failed, scratch);
    if (transcript != NULL) {
        fclose(transcript);
        transcript = NULL;
    }
    return failed == 0U ? 0 : 1;
}
