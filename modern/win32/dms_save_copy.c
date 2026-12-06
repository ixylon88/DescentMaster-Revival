/* Conservative Win32 writer: ONLY a new, exclusively created copy may
   be modified. Shared streaming/verification for lives and fixed-point
   player fields; no backup overwrite, no in-place Save. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "../core/dms_fields.h"
#include "dms_save_copy.h"

#define DMS_COPY_BUFFER_SIZE 4096U

#ifdef DMS_SAVE_COPY_TESTING
/* Test-only fault injection: simulate a failed second rename after the
   original was already moved to the timestamped backup. No production
   build includes this flag or global state. */
static int dms_test_fail_stage_move = 0;
void dms_test_fail_next_stage_move(void)
{
    dms_test_fail_stage_move = 1;
}
#endif

static int write_all(HANDLE destination, const unsigned char *buffer,
                     DWORD length)
{
    DWORD done = 0U;
    DWORD written;

    while (done < length) {
        written = 0U;
        if (!WriteFile(destination, buffer + done, length - done,
                       &written, NULL) || written == 0U) {
            return 0;
        }
        done += written;
    }
    return 1;
}

/* The plan is sorted by physical offset, but linear search is sufficient
   for at most nine changed bytes and keeps the implementation clear. */
static int lookup_patch(const DmsStatsPatch *patch, unsigned long position)
{
    unsigned int i;

    for (i = 0U; i < patch->count; ++i) {
        if ((unsigned long)patch->bytes[i].file_offset == position) {
            return (int)i;
        }
    }
    return -1;
}

/* Compare every single byte of the original and newly created file.
   The only permissible differences are the exactly planned patches. */
static int verify_copy(HANDLE source, const char *destination_path,
                       const DmsStatsPatch *patch)
{
    HANDLE destination;
    unsigned char original[DMS_COPY_BUFFER_SIZE];
    unsigned char copied[DMS_COPY_BUFFER_SIZE];
    unsigned char seen[DMS_MAX_STATS_PATCH_BYTES];
    DWORD old_count;
    DWORD new_count;
    DWORD i;
    unsigned int j;
    unsigned long position;
    int index;
    int valid;

    destination = CreateFileA(destination_path, GENERIC_READ,
                              FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, NULL);
    if (destination == INVALID_HANDLE_VALUE) {
        return 0;
    }

    valid = 1;
    position = 0UL;
    for (j = 0U; j < DMS_MAX_STATS_PATCH_BYTES; ++j) {
        seen[j] = 0U;
    }

    SetLastError(NO_ERROR);
    if (SetFilePointer(source, 0L, NULL, FILE_BEGIN) == 0xFFFFFFFFUL &&
        GetLastError() != NO_ERROR) {
        valid = 0;
    }

    while (valid) {
        old_count = 0U;
        new_count = 0U;
        if (!ReadFile(source, original, DMS_COPY_BUFFER_SIZE,
                      &old_count, NULL) ||
            !ReadFile(destination, copied, DMS_COPY_BUFFER_SIZE,
                      &new_count, NULL) || old_count != new_count) {
            valid = 0;
            break;
        }
        if (old_count == 0U) {
            break;
        }
        for (i = 0U; i < old_count; ++i) {
            index = lookup_patch(patch, position + i);
            if (index >= 0) {
                if (original[i] != patch->bytes[index].original_value ||
                    copied[i] != patch->bytes[index].new_value) {
                    valid = 0;
                    break;
                }
                seen[index] = 1U;
            } else if (original[i] != copied[i]) {
                valid = 0;
                break;
            }
        }
        position += old_count;
    }

    for (j = 0U; j < patch->count; ++j) {
        if (seen[j] == 0U) {
            valid = 0;
        }
    }
    if (!CloseHandle(destination)) {
        valid = 0;
    }
    return valid;
}

static DmsSaveCopyStatus status_for_fields(DmsFieldsStatus status)
{
    if (status == DMS_FIELDS_VALUE_OUT_OF_RANGE) {
        return DMS_SAVE_COPY_LIVES_OUT_OF_RANGE;
    }
    if (status == DMS_FIELDS_INVALID_FIXED_VALUE) {
        return DMS_SAVE_COPY_INVALID_FIXED_VALUE;
    }
    if (status == DMS_FIELDS_UNSAFE_WEAPON_SELECTION) {
        return DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION;
    }
    return DMS_SAVE_COPY_INVALID_SOURCE;
}

static DmsSaveCopyStatus write_new_copy(const char *source_path,
                                        const char *destination_path,
                                        unsigned int lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        int stats_mode,
                                        int weapons_mode,
                                        unsigned int primary_weapon_flags)
{
    DmsFieldsStatus field_status;
    DmsStatsPatch plan;
    DmsLivesPatch lives_patch;
    DmsSaveFields result;
    HANDLE source;
    HANDLE destination;
    DWORD source_length;
    DWORD high_length;
    DWORD read_count;
    DWORD i;
    unsigned int j;
    unsigned long offset;
    unsigned char buffer[DMS_COPY_BUFFER_SIZE];
    int index;
    int succeeded;
    int verified;
    DmsSaveCopyStatus status;

    if (source_path == NULL || destination_path == NULL ||
        source_path[0] == '\0' || destination_path[0] == '\0') {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    if (lives > 255U) {
        return DMS_SAVE_COPY_LIVES_OUT_OF_RANGE;
    }
    if (stats_mode && (energy_text == NULL || shields_text == NULL)) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }

    /* Open source READ ONLY first and deny write sharing for the entire
       operation, including the second read and output verification. */
    source = CreateFileA(source_path, GENERIC_READ, FILE_SHARE_READ,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (source == INVALID_HANDLE_VALUE) {
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }

    plan.count = 0U;
    plan.energy_raw = 0L;
    plan.shields_raw = 0L;
    plan.lives = lives;

    if (weapons_mode) {
        field_status = dms_prepare_primary_weapon_patch(
            source_path, lives, energy_text, shields_text,
            primary_weapon_flags, &plan);
    } else if (stats_mode) {
        field_status = dms_prepare_stats_patch(source_path, lives,
                                               energy_text, shields_text,
                                               &plan);
    } else {
        field_status = dms_prepare_lives_patch(source_path, lives,
                                               &lives_patch);
        if (field_status == DMS_FIELDS_OK &&
            lives_patch.original_value != lives_patch.new_value) {
            plan.bytes[0].file_offset = lives_patch.file_offset;
            plan.bytes[0].original_value = lives_patch.original_value;
            plan.bytes[0].new_value = lives_patch.new_value;
            plan.count = 1U;
        }
    }
    if (field_status != DMS_FIELDS_OK) {
        CloseHandle(source);
        return status_for_fields(field_status);
    }

    SetLastError(NO_ERROR);
    high_length = 0U;
    source_length = GetFileSize(source, &high_length);
    if ((source_length == 0xFFFFFFFFUL && GetLastError() != NO_ERROR) ||
        high_length != 0U || source_length > 0x7FFFFFFFUL ||
        plan.count > DMS_MAX_STATS_PATCH_BYTES) {
        CloseHandle(source);
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }
    for (j = 0U; j < plan.count; ++j) {
        if (plan.bytes[j].file_offset < 0L ||
            (unsigned long)plan.bytes[j].file_offset >= source_length) {
            CloseHandle(source);
            return DMS_SAVE_COPY_SOURCE_ERROR;
        }
    }

    /* CREATE_NEW atomically refuses existing destinations, including
       the same source path. No overwrite and no replace/delete of input. */
    destination = CreateFileA(destination_path, GENERIC_WRITE, 0U,
                              NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (destination == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        CloseHandle(source);
        return error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS
             ? DMS_SAVE_COPY_DESTINATION_EXISTS
             : DMS_SAVE_COPY_DESTINATION_ERROR;
    }

    offset = 0UL;
    succeeded = 1;
    status = DMS_SAVE_COPY_OK;
    for (;;) {
        read_count = 0U;
        if (!ReadFile(source, buffer, DMS_COPY_BUFFER_SIZE,
                      &read_count, NULL)) {
            succeeded = 0;
            status = DMS_SAVE_COPY_SOURCE_ERROR;
            break;
        }
        if (read_count == 0U) {
            break;
        }
        for (i = 0U; i < read_count; ++i) {
            index = lookup_patch(&plan, offset + i);
            if (index >= 0) {
                if (buffer[i] != plan.bytes[index].original_value) {
                    succeeded = 0;
                    status = DMS_SAVE_COPY_SOURCE_ERROR;
                    break;
                }
                buffer[i] = plan.bytes[index].new_value;
            }
        }
        if (!succeeded) {
            break;
        }
        if (!write_all(destination, buffer, read_count)) {
            succeeded = 0;
            status = DMS_SAVE_COPY_DESTINATION_ERROR;
            break;
        }
        offset += read_count;
    }

    if (offset != source_length) {
        succeeded = 0;
        if (status == DMS_SAVE_COPY_OK) {
            status = DMS_SAVE_COPY_SOURCE_ERROR;
        }
    }
    if (succeeded && !FlushFileBuffers(destination)) {
        succeeded = 0;
        status = DMS_SAVE_COPY_DESTINATION_ERROR;
    }
    if (!CloseHandle(destination)) {
        succeeded = 0;
        status = DMS_SAVE_COPY_DESTINATION_ERROR;
    }

    if (succeeded) {
        verified = verify_copy(source, destination_path, &plan);
        if (!verified ||
            dms_read_save_fields(destination_path, &result) != DMS_FIELDS_OK ||
            result.lives != lives ||
            (stats_mode &&
             (result.energy_raw != plan.energy_raw ||
              result.shields_raw != plan.shields_raw)) ||
            (weapons_mode &&
             result.primary_weapon_flags != plan.primary_weapon_flags)) {
            succeeded = 0;
            status = DMS_SAVE_COPY_VERIFY_ERROR;
        }
    }
    CloseHandle(source);

    if (!succeeded) {
        /* Output was created exclusively with CREATE_NEW in this call.
           The source and all pre-existing paths have never been touched. */
        DeleteFileA(destination_path);
        return status;
    }
    return DMS_SAVE_COPY_OK;
}

DmsSaveCopyStatus dms_save_lives_as_copy(const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives)
{
    return write_new_copy(source_path, destination_path, new_lives,
                          NULL, NULL, 0, 0, 0U);
}

DmsSaveCopyStatus dms_save_stats_as_copy(const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text)
{
    return write_new_copy(source_path, destination_path, new_lives,
                          energy_text, shields_text, 1, 0, 0U);
}

DmsSaveCopyStatus dms_save_primary_weapons_as_copy(
                                         const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags)
{
    return write_new_copy(source_path, destination_path, new_lives,
                          energy_text, shields_text,
                          1, 1, primary_weapon_flags);
}

/* Verify against exactly the source-side plan; do not trust the output
   simply because a regular save reader can reopen its header. */
static int verify_patch_paths(const char *original_path,
                              const char *modified_path,
                              const DmsStatsPatch *plan)
{
    HANDLE original;
    int valid;

    original = CreateFileA(original_path, GENERIC_READ, FILE_SHARE_READ,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (original == INVALID_HANDLE_VALUE) {
        return 0;
    }
    valid = verify_copy(original, modified_path, plan);
    if (!CloseHandle(original)) {
        valid = 0;
    }
    return valid;
}

static int verify_saved_stats(const char *path, const DmsStatsPatch *plan)
{
    DmsSaveFields fields;

    if (dms_read_save_fields(path, &fields) != DMS_FIELDS_OK) {
        return 0;
    }
    return fields.lives == plan->lives &&
           fields.energy_raw == plan->energy_raw &&
           fields.shields_raw == plan->shields_raw &&
           fields.primary_weapon_flags == plan->primary_weapon_flags;
}

/* In case the new save failed verification, move the just-created output
   back to the unique staging name and restore the timestamped original.
   NEVER delete the backup when a rollback step cannot be completed. */
static int restore_backup(const char *source_path, const char *backup_path,
                          const char *stage_path, int new_file_at_source)
{
    if (new_file_at_source &&
        !MoveFileA(source_path, stage_path)) {
        return 0;
    }
    if (!MoveFileA(backup_path, source_path)) {
        return 0;
    }

    /* stage_path can only identify our own exclusive CREATE_NEW output;
       the original has already been restored under its normal name. */
    if (new_file_at_source) {
        DeleteFileA(stage_path);
    }
    return 1;
}

/* The original bytes survive at a UTC timestamp-suffixed path:
     PILOT.sg0 -> PILOT.sg0-2026-12-06T09-44-22Z
   If that exact backup exists, append -1, -2, etc. without overwriting.
   This operation is NOT transactionally atomic on Windows 95/2000.
   If the system loses power between two moves, the named backup remains
   recoverable and the source slot may temporarily be absent. */
DmsSaveCopyStatus dms_save_primary_weapons_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         char *backup_path,
                                         unsigned int backup_capacity)
{
    DmsStatsPatch plan;
    DmsFieldsStatus plan_status;
    DmsSaveCopyStatus status;
    SYSTEMTIME utc;
    char suffix[40];
    char base_backup[MAX_PATH];
    char staged[MAX_PATH];
    DWORD attributes;
    unsigned int index;
    unsigned int source_length;
    int unique;

    if (backup_path == NULL || backup_capacity == 0U) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    backup_path[0] = '\0';
    if (source_path == NULL || source_path[0] == '\0' ||
        energy_text == NULL || shields_text == NULL) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }

    /* Need space for both a UTC suffix and a staging suffix without
       silently truncating Windows 9x MAX_PATH names. */
    source_length = (unsigned int)strlen(source_path);
    if (source_length > MAX_PATH - 46U) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    attributes = GetFileAttributesA(source_path);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_DIRECTORY))
            != 0U) {
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }

    plan_status = dms_prepare_primary_weapon_patch(
        source_path, new_lives, energy_text, shields_text,
        primary_weapon_flags, &plan);
    if (plan_status != DMS_FIELDS_OK) {
        return status_for_fields(plan_status);
    }
    if (plan.count == 0U) {
        return DMS_SAVE_COPY_NO_CHANGES;
    }

    /* GetSystemTime is UTC, so the trailing Z in this name is accurate. */
    GetSystemTime(&utc);
    sprintf(suffix, "-%04u-%02u-%02uT%02u-%02u-%02uZ",
            (unsigned int)utc.wYear, (unsigned int)utc.wMonth,
            (unsigned int)utc.wDay, (unsigned int)utc.wHour,
            (unsigned int)utc.wMinute, (unsigned int)utc.wSecond);
    strcpy(base_backup, source_path);
    strcat(base_backup, suffix);

    unique = 0;
    for (index = 0U; index < 100U; ++index) {
        char ordinal[8];
        strcpy(staged, base_backup);
        if (index != 0U) {
            sprintf(ordinal, "-%u", index);
            strcat(staged, ordinal);
        }

        if (GetFileAttributesA(staged) == INVALID_FILE_ATTRIBUTES) {
            unique = 1;
            break;
        }
    }
    if (!unique || strlen(staged) + 1U > backup_capacity) {
        return DMS_SAVE_COPY_DESTINATION_EXISTS;
    }
    strcpy(backup_path, staged);

    /* The staging file lives beside the original so MoveFileA never needs
       a cross-volume move. Its suffix isn't an original-game SG extension. */
    strcat(staged, ".dms-new");
    if (GetFileAttributesA(staged) != INVALID_FILE_ATTRIBUTES) {
        backup_path[0] = '\0';
        return DMS_SAVE_COPY_DESTINATION_EXISTS;
    }

    status = dms_save_primary_weapons_as_copy(
        source_path, staged, new_lives,
        energy_text, shields_text, primary_weapon_flags);
    if (status != DMS_SAVE_COPY_OK) {
        backup_path[0] = '\0';
        return status;
    }

    /* Verify again immediately before rotating the original; the
       stage writer has already completed its own full verification. */
    if (!verify_patch_paths(source_path, staged, &plan)) {
        DeleteFileA(staged);
        backup_path[0] = '\0';
        return DMS_SAVE_COPY_VERIFY_ERROR;
    }

    /* CREATE_NEW already checked staging, and MoveFileA never replaces an
       existing backup. The original name is unavailable between moves. */
    if (!MoveFileA(source_path, backup_path)) {
        DeleteFileA(staged);
        backup_path[0] = '\0';
        return DMS_SAVE_COPY_REPLACE_FAILED;
    }

    /* Re-check after renaming to ensure the preserved original really
       matches the planned bytes. If not, restore it without any edit. */
    if (!verify_patch_paths(backup_path, staged, &plan)) {
        status = restore_backup(source_path, backup_path, staged, 0)
               ? DMS_SAVE_COPY_VERIFY_ERROR
               : DMS_SAVE_COPY_ROLLBACK_FAILED;
        if (status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
            DeleteFileA(staged);
            backup_path[0] = '\0';
        }
        return status;
    }

    /* The second rename is deliberately injectable in integration tests.
       A failure here must restore the original name and remove our stage. */
    {
        int stage_move_succeeded;
#ifdef DMS_SAVE_COPY_TESTING
        if (dms_test_fail_stage_move) {
            dms_test_fail_stage_move = 0;
            stage_move_succeeded = 0;
        } else
#endif
        {
            stage_move_succeeded = MoveFileA(staged, source_path) != 0;
        }
        if (!stage_move_succeeded) {
            status = restore_backup(source_path, backup_path, staged, 0)
               ? DMS_SAVE_COPY_REPLACE_FAILED
               : DMS_SAVE_COPY_ROLLBACK_FAILED;
        if (status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
            DeleteFileA(staged);
            backup_path[0] = '\0';
        }
            return status;
        }
    }

    if (!verify_patch_paths(backup_path, source_path, &plan) ||
        !verify_saved_stats(source_path, &plan)) {
        status = restore_backup(source_path, backup_path, staged, 1)
               ? DMS_SAVE_COPY_VERIFY_ERROR
               : DMS_SAVE_COPY_ROLLBACK_FAILED;
        if (status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
            backup_path[0] = '\0';
        }
        return status;
    }

    /* backup_path deliberately remains populated, even on success. */
    return DMS_SAVE_COPY_OK;
}

const char *dms_save_copy_status_text(DmsSaveCopyStatus status)
{
    switch (status) {
        case DMS_SAVE_COPY_OK: return "New save copy created and verified";
        case DMS_SAVE_COPY_INVALID_ARGUMENT: return "Invalid source or output path";
        case DMS_SAVE_COPY_INVALID_SOURCE: return "Unsupported or incomplete source save";
        case DMS_SAVE_COPY_LIVES_OUT_OF_RANGE: return "Lives must be between 0 and 255";
        case DMS_SAVE_COPY_INVALID_FIXED_VALUE: return "Energy/shields: signed number, max 5 decimals, -32768..32767.99998";
        case DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION: return "Cannot disable Laser, the selected weapon, or change unknown weapon bits";
        case DMS_SAVE_COPY_SOURCE_ERROR: return "Source file could not be read safely";
        case DMS_SAVE_COPY_DESTINATION_EXISTS: return "Destination already exists; no file overwritten";
        case DMS_SAVE_COPY_DESTINATION_ERROR: return "Could not create or write new save copy";
        case DMS_SAVE_COPY_VERIFY_ERROR: return "Byte-for-byte verification of the new copy failed";
        case DMS_SAVE_COPY_NO_CHANGES: return "There are no edited values to save";
        case DMS_SAVE_COPY_REPLACE_FAILED: return "Could not replace original slot; original was restored where possible";
        case DMS_SAVE_COPY_ROLLBACK_FAILED: return "RESTORE FAILED: Original is preserved at the timestamped backup path";
        default: return "Unknown copy error";
    }
}
