/* Conservative Win32 persistence: stage new files with CREATE_NEW, fully
   verify their bytes, then preserve the prior slot before activation.
   Shared C89 patch planning remains independent of Win32 filesystem I/O. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "../core/dms_fields.h"
#include "dms_save_copy.h"

#define DMS_COPY_BUFFER_SIZE 4096U

#ifdef DMS_SAVE_COPY_TESTING
/* Test-only fault injection: simulate a failed second rename after the
   original was already moved to the timestamped backup. No production
   build includes this flag or global state. */
static int dms_test_fail_stage_move = 0;
static int dms_test_fail_ntfs_replace = 0;
static int dms_test_used_ntfs_activation = 0;
void dms_test_fail_next_stage_move(void)
{
    dms_test_fail_stage_move = 1;
}
void dms_test_fail_next_ntfs_replace(void)
{
    dms_test_fail_ntfs_replace = 1;
}
int dms_test_last_activation_was_ntfs(void)
{
    return dms_test_used_ntfs_activation;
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
    if (status == DMS_FIELDS_INVALID_AMMUNITION) {
        return DMS_SAVE_COPY_INVALID_AMMUNITION;
    }
    if (status == DMS_FIELDS_UNSAFE_INVENTORY_SELECTION) {
        return DMS_SAVE_COPY_UNSAFE_INVENTORY;
    }
    if (status == DMS_FIELDS_INVALID_EFFECT_EDIT) {
        return DMS_SAVE_COPY_INVALID_EFFECT_EDIT;
    }
    if (status == DMS_FIELDS_INVALID_LASER_LEVEL) {
        return DMS_SAVE_COPY_INVALID_LASER_LEVEL;
    }
    return DMS_SAVE_COPY_INVALID_SOURCE;
}

/* Match every requested decoded ammunition value after writing.
   The exact byte comparison against the patch plan remains the primary
   guard and also protects all unknown/unmodified fields. */
static int verify_ammunition_fields(const DmsSaveFields *fields,
                                    const DmsStatsPatch *plan)
{
    unsigned int i;

    if (!plan->ammunition_requested) {
        return 1;
    }
    if (plan->secondary_weapon_flags_requested &&
        fields->secondary_weapon_flags != plan->secondary_weapon_flags) {
        return 0;
    }
    if (plan->player_flags_requested &&
        fields->player_flags != plan->player_flags) {
        return 0;
    }
    if (plan->laser_level_requested &&
        fields->laser_level != plan->requested_laser_level) {
        return 0;
    }
    if (plan->timed_effects_requested &&
        (fields->cloak_time_raw != plan->requested_cloak_time_raw ||
         fields->invulnerable_time_raw !=
             plan->requested_invulnerable_time_raw)) {
        return 0;
    }
    if (fields->primary_ammo[1] != plan->vulcan_ammo) {
        return 0;
    }
    for (i = 0U; i < fields->weapon_count; ++i) {
        if (fields->secondary_ammo[i] != plan->secondary_ammo[i]) {
            return 0;
        }
    }
    return 1;
}

static DmsSaveCopyStatus write_new_copy(const char *source_path,
                                        const char *destination_path,
                                        unsigned int lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        int stats_mode,
                                        int weapons_mode,
                                        unsigned int primary_weapon_flags,
                                        unsigned int secondary_weapon_flags,
                                        unsigned long player_flags,
                                        int ammunition_mode,
                                        unsigned long vulcan_ammo,
                                        const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                        const DmsTimedEffectEdits *effects,
                                        const unsigned int *laser_level)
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

    if (ammunition_mode) {
        field_status = dms_prepare_ammunition_patch(
            source_path, lives, energy_text, shields_text,
            primary_weapon_flags, secondary_weapon_flags,
            player_flags, vulcan_ammo, secondary_ammo, &plan);
        if (field_status == DMS_FIELDS_OK && effects != NULL) {
            field_status = dms_extend_timed_effect_patch(
                source_path, effects, &plan);
        }
        if (field_status == DMS_FIELDS_OK && laser_level != NULL) {
            field_status = dms_extend_laser_level_patch(
                source_path, *laser_level, &plan);
        }
    } else if (weapons_mode) {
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
             result.primary_weapon_flags != plan.primary_weapon_flags) ||
            (ammunition_mode &&
             (result.primary_weapon_flags != plan.primary_weapon_flags ||
              !verify_ammunition_fields(&result, &plan)))) {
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
                          NULL, NULL, 0, 0, 0U, 0U, 0UL, 0, 0UL, NULL, NULL, NULL);
}

DmsSaveCopyStatus dms_save_stats_as_copy(const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text)
{
    return write_new_copy(source_path, destination_path, new_lives,
                          energy_text, shields_text, 1, 0, 0U,
                          0U, 0UL, 0, 0UL, NULL, NULL, NULL);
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
                          1, 1, primary_weapon_flags, 0U, 0UL,
                          0, 0UL, NULL, NULL, NULL);
}

DmsSaveCopyStatus dms_save_ammunition_as_copy(
                                         const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS])
{
    return write_new_copy(source_path, destination_path, new_lives,
                          energy_text, shields_text, 1, 1,
                          primary_weapon_flags, secondary_weapon_flags,
                          player_flags, 1, vulcan_ammo, secondary_ammo, NULL, NULL);
}

DmsSaveCopyStatus dms_save_timed_effects_as_copy(
                                         const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                         const DmsTimedEffectEdits *effects)
{
    if (effects == NULL) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    return write_new_copy(source_path, destination_path, new_lives,
                          energy_text, shields_text, 1, 1,
                          primary_weapon_flags, secondary_weapon_flags,
                          player_flags, 1, vulcan_ammo, secondary_ammo,
                          effects, NULL);
}

/* Exact same new-copy engine for a requested raw u8 laser level.
   Effects may be KEEP/OFF/RENEW_30, or NULL for no timed edits. */
DmsSaveCopyStatus dms_save_laser_level_as_copy(
                                         const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                         const DmsTimedEffectEdits *effects,
                                         unsigned int laser_level)
{
    return write_new_copy(source_path, destination_path, new_lives,
                          energy_text, shields_text, 1, 1,
                          primary_weapon_flags, secondary_weapon_flags,
                          player_flags, 1, vulcan_ammo, secondary_ammo,
                          effects, &laser_level);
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
           fields.primary_weapon_flags == plan->primary_weapon_flags &&
           verify_ammunition_fields(&fields, plan);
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

/* Construct a collision-free UTC backup path and its adjacent stage.
   Never overwrite previous generations, including .dms-new leftovers. */
static DmsSaveCopyStatus choose_rotation_paths(const char *source_path,
                                                char *backup_path,
                                                unsigned int backup_capacity,
                                                char *stage_path)
{
    SYSTEMTIME utc;
    char suffix[40];
    char prefix[MAX_PATH];
    char ordinal[8];
    unsigned int index;

    if (source_path == NULL || backup_path == NULL ||
        backup_capacity == 0U || stage_path == NULL) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    backup_path[0] = '\0';
    stage_path[0] = '\0';

    if (strlen(source_path) > MAX_PATH - 46U) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    GetSystemTime(&utc);
    sprintf(suffix, "-%04u-%02u-%02uT%02u-%02u-%02uZ",
            (unsigned int)utc.wYear, (unsigned int)utc.wMonth,
            (unsigned int)utc.wDay, (unsigned int)utc.wHour,
            (unsigned int)utc.wMinute, (unsigned int)utc.wSecond);
    strcpy(prefix, source_path);
    strcat(prefix, suffix);

    for (index = 0U; index < 100U; ++index) {
        strcpy(stage_path, prefix);
        if (index != 0U) {
            sprintf(ordinal, "-%u", index);
            strcat(stage_path, ordinal);
        }
        if (strlen(stage_path) + 9U >= MAX_PATH ||
            strlen(stage_path) + 1U > backup_capacity) {
            return DMS_SAVE_COPY_INVALID_ARGUMENT;
        }
        strcpy(backup_path, stage_path);
        strcat(stage_path, ".dms-new");
        if (GetFileAttributesA(backup_path) == INVALID_FILE_ATTRIBUTES &&
            GetFileAttributesA(stage_path) == INVALID_FILE_ATTRIBUTES) {
            return DMS_SAVE_COPY_OK;
        }
    }

    backup_path[0] = '\0';
    stage_path[0] = '\0';
    return DMS_SAVE_COPY_DESTINATION_EXISTS;
}

/* A backup belongs to precisely one slot and uses our UTC naming
   convention. Reject unrelated files even when they have valid DGSS data. */
static int belongs_to_slot(const char *slot, const char *backup)
{
    const char *suffix;
    char backup_slot[MAX_PATH];
    unsigned int i;
    size_t length;

    if (slot == NULL || backup == NULL) {
        return 0;
    }
    length = strlen(slot);
    if (length >= MAX_PATH || strlen(backup) < length + 21U) {
        return 0;
    }

    /* Win32 paths are normally case-insensitive. Compare only the exact
       canonical prefix; suffix parsing below rejects other slot names. */
    memcpy(backup_slot, backup, length);
    backup_slot[length] = '\0';
    if (lstrcmpiA(slot, backup_slot) != 0) {
        return 0;
    }
    suffix = backup + length;
    if (strlen(suffix) < 21U ||
        suffix[0] != '-' || suffix[5] != '-' || suffix[8] != '-' ||
        suffix[11] != 'T' || suffix[14] != '-' ||
        suffix[17] != '-' || suffix[20] != 'Z') {
        return 0;
    }
    for (i = 1U; i < 21U; ++i) {
        if (i == 5U || i == 8U || i == 11U || i == 14U ||
            i == 17U || i == 20U) {
            continue;
        }
        if (suffix[i] < '0' || suffix[i] > '9') {
            return 0;
        }
    }
    if (suffix[21] == '\0') {
        return 1;
    }
    if (suffix[21] != '-' || suffix[22] < '1' ||
        suffix[22] > '9') {
        return 0;
    }
    for (i = 22U; suffix[i] != '\0'; ++i) {
        if (suffix[i] < '0' || suffix[i] > '9' || i > 23U) {
            return 0;
        }
    }
    return 1;
}

/* Compare whole files, including their lengths. Neither file is writable
   while the test handles are open (FILE_SHARE_READ only). */
static int files_equal(const char *first_path, const char *second_path)
{
    HANDLE first;
    HANDLE second;
    unsigned char a[DMS_COPY_BUFFER_SIZE];
    unsigned char b[DMS_COPY_BUFFER_SIZE];
    DWORD count_a;
    DWORD count_b;
    int same;

    first = CreateFileA(first_path, GENERIC_READ, FILE_SHARE_READ,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (first == INVALID_HANDLE_VALUE) {
        return 0;
    }
    second = CreateFileA(second_path, GENERIC_READ, FILE_SHARE_READ,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (second == INVALID_HANDLE_VALUE) {
        CloseHandle(first);
        return 0;
    }
    same = 1;
    while (same) {
        count_a = 0U;
        count_b = 0U;
        if (!ReadFile(first, a, sizeof(a), &count_a, NULL) ||
            !ReadFile(second, b, sizeof(b), &count_b, NULL) ||
            count_a != count_b ||
            memcmp(a, b, count_a) != 0) {
            same = 0;
            break;
        }
        if (count_a == 0U) {
            break;
        }
    }
    if (!CloseHandle(second)) {
        same = 0;
    }
    if (!CloseHandle(first)) {
        same = 0;
    }
    return same;
}

/* Restore uses a raw byte-for-byte snapshot, never a new interpretation
   or a patch that might silently discard unrecognized savegame fields. */
static int copy_backup_to_stage(const char *backup_path, const char *stage_path)
{
    HANDLE source;
    HANDLE target;
    unsigned char buffer[DMS_COPY_BUFFER_SIZE];
    DWORD count;
    int succeeded;

    source = CreateFileA(backup_path, GENERIC_READ, FILE_SHARE_READ,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (source == INVALID_HANDLE_VALUE) {
        return 0;
    }
    target = CreateFileA(stage_path, GENERIC_WRITE, 0U, NULL, CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL, NULL);
    if (target == INVALID_HANDLE_VALUE) {
        CloseHandle(source);
        return 0;
    }
    succeeded = 1;
    for (;;) {
        count = 0U;
        if (!ReadFile(source, buffer, sizeof(buffer), &count, NULL)) {
            succeeded = 0;
            break;
        }
        if (count == 0U) {
            break;
        }
        if (!write_all(target, buffer, count)) {
            succeeded = 0;
            break;
        }
    }
    if (succeeded && !FlushFileBuffers(target)) {
        succeeded = 0;
    }
    if (!CloseHandle(target)) {
        succeeded = 0;
    }
    if (!CloseHandle(source)) {
        succeeded = 0;
    }
    if (!succeeded) {
        DeleteFileA(stage_path);
    }
    return succeeded;
}

typedef int (*DmsStageValidator)(const char *, const char *, const void *);

static int validate_patch_stage(const char *preserved_old,
                                 const char *candidate, const void *context)
{
    const DmsStatsPatch *plan = (const DmsStatsPatch *)context;
    return verify_patch_paths(preserved_old, candidate, plan) &&
           verify_saved_stats(candidate, plan);
}

static int validate_restore_stage(const char *preserved_old,
                                   const char *candidate, const void *context)
{
    const char *selected_backup = (const char *)context;
    DmsSaveFields fields;

    (void)preserved_old;
    return files_equal(selected_backup, candidate) &&
           dms_read_save_fields(candidate, &fields) == DMS_FIELDS_OK;
}

/* Windows 2000+ / local NTFS only. All Windows 9x/NT4 and FAT/remote
   configurations retain the original reversible two-rename sequence.
   This is a runtime capability check, not an import-time dependency. */
typedef BOOL (WINAPI *DmsReplaceFileProc)(LPCSTR, LPCSTR, LPCSTR,
                                          DWORD, LPVOID, LPVOID);

#ifndef FILE_ATTRIBUTE_REPARSE_POINT
#define FILE_ATTRIBUTE_REPARSE_POINT 0x00000400UL
#endif

static DmsReplaceFileProc find_ntfs_replacement(const char *slot_path)
{
#if defined(DMS_TARGET_WIN9XNT4)
    (void)slot_path;
    return NULL;
#else
    OSVERSIONINFOA os;
    char full[MAX_PATH];
    char root[4];
    char fs[32];
    char *part;
    DWORD length;
    DWORD attrs;
    HMODULE kernel;
    DmsReplaceFileProc replace_file;

    if (slot_path == NULL || strlen(slot_path) < 4U ||
        slot_path[1] != ':' || slot_path[2] != '\\') {
        return NULL;
    }
    length = GetFullPathNameA(slot_path, sizeof(full), full, NULL);
    if (length == 0U || length >= sizeof(full) ||
        lstrcmpiA(full, slot_path) != 0) {
        return NULL; /* Reject relative, dot-segment and noncanonical paths. */
    }

    memset(&os, 0, sizeof(os));
    os.dwOSVersionInfoSize = sizeof(os);
    /* Windows 2000/XP require this legacy native version API.
       Modern Windows may compatibility-virtualize its major/minor. */
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4996)
#endif
    length = GetVersionExA(&os) != 0 ? 1U : 0U;
#ifdef _MSC_VER
#pragma warning(pop)
#endif
    if (length == 0U ||
        os.dwPlatformId != VER_PLATFORM_WIN32_NT ||
        os.dwMajorVersion < 5U) {
        return NULL;
    }
    root[0] = full[0];
    root[1] = ':';
    root[2] = '\\';
    root[3] = '\0';
    if (GetDriveTypeA(root) != DRIVE_FIXED ||
        !GetVolumeInformationA(root, NULL, 0U, NULL, NULL,
                               NULL, fs, sizeof(fs)) ||
        lstrcmpiA(fs, "NTFS") != 0) {
        return NULL;
    }

    /* On a drive-letter NTFS root, explicitly reject junctions, mounted
       directories, symbolic links and files with reparse attributes.
       GetVolumeInformation(root) alone does not establish the target
       filesystem across a mount-point boundary. */
    part = full + 3;
    while (*part != '\0') {
        if (*part == '\\') {
            *part = '\0';
            attrs = GetFileAttributesA(full);
            *part = '\\';
            if (attrs == INVALID_FILE_ATTRIBUTES ||
                (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0U ||
                (attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0U) {
                return NULL;
            }
        }
        ++part;
    }
    attrs = GetFileAttributesA(full);
    if (attrs == INVALID_FILE_ATTRIBUTES ||
        (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY |
                  FILE_ATTRIBUTE_REPARSE_POINT)) != 0U) {
        return NULL;
    }

    kernel = GetModuleHandleA("kernel32.dll");
    if (kernel == NULL) {
        return NULL;
    }
    replace_file = (DmsReplaceFileProc)GetProcAddress(kernel,
                                                       "ReplaceFileA");
    return replace_file;
#endif
}

static int same_file_identity(HANDLE held, const char *path)
{
    HANDLE current;
    BY_HANDLE_FILE_INFORMATION before;
    BY_HANDLE_FILE_INFORMATION now;
    int equal = 0;

    current = CreateFileA(path, GENERIC_READ,
                          FILE_SHARE_READ | FILE_SHARE_DELETE,
                          NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (current == INVALID_HANDLE_VALUE) {
        return 0;
    }
    if (GetFileInformationByHandle(held, &before) &&
        GetFileInformationByHandle(current, &now) &&
        before.dwVolumeSerialNumber == now.dwVolumeSerialNumber &&
        before.nFileIndexHigh == now.nFileIndexHigh &&
        before.nFileIndexLow == now.nFileIndexLow) {
        equal = 1;
    }
    CloseHandle(current);
    return equal;
}

static int flush_verified_backup(const char *backup_path)
{
    HANDLE file;
    int valid;

    file = CreateFileA(backup_path, GENERIC_WRITE,
                       FILE_SHARE_READ, NULL, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    valid = FlushFileBuffers(file) != 0;
    if (!CloseHandle(file)) {
        valid = 0;
    }
    return valid;
}

/* Native commit is used only after the stage was independently verified.
   A read guard blocks in-place writers on tested W2K/XP installations,
   but FILE_SHARE_DELETE also permits name changes; verify exact bytes
   and file identity immediately before commit. This is NOT a kernel-
   level compare-and-swap and does not promise race-free namespace changes.

   A no-overwrite CopyFileA creates an independent UTC backup. NEVER pass
   its name to ReplaceFileA: the native backup parameter can overwrite an
   older backup. After an attempted native commit, never automatically
   retry, rename or delete anything if a path/byte state is uncertain. */
static DmsSaveCopyStatus activate_ntfs_stage(
    const char *slot_path, const char *backup_path, const char *stage_path,
    DmsStageValidator validator, const void *context,
    DmsReplaceFileProc replace_file)
{
    HANDLE guard;
    DWORD error;
    int backed_up;
    int replaced;

    guard = CreateFileA(slot_path, GENERIC_READ,
                        FILE_SHARE_READ | FILE_SHARE_DELETE,
                        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (guard == INVALID_HANDLE_VALUE) {
        DeleteFileA(stage_path);
        return DMS_SAVE_COPY_REPLACE_FAILED;
    }
    backed_up = CopyFileA(slot_path, backup_path, TRUE) != 0;
    if (!backed_up) {
        error = GetLastError();
        CloseHandle(guard);
        if (error == ERROR_FILE_EXISTS ||
            error == ERROR_ALREADY_EXISTS) {
            DeleteFileA(stage_path);
            return DMS_SAVE_COPY_DESTINATION_EXISTS;
        }
        /* The original has NOT been replaced. An unverified partial
           copy may remain; never describe it as a preserved backup. */
        return DMS_SAVE_COPY_REPLACE_FAILED;
    }

    if (!flush_verified_backup(backup_path) ||
        !files_equal(slot_path, backup_path)) {
        CloseHandle(guard);
        /* The original remains canonical; this backup has NOT passed
           verification and must never be presented as trustworthy. */
        return DMS_SAVE_COPY_REPLACE_FAILED;
    }
    if (!same_file_identity(guard, slot_path) ||
        !validator(backup_path, stage_path, context)) {
        CloseHandle(guard);
        /* The independent backup is now flushed and byte-verified;
           retain it and the stage for inspection, without fallback. */
        return DMS_SAVE_COPY_ROLLBACK_FAILED;
    }

#ifdef DMS_SAVE_COPY_TESTING
    if (dms_test_fail_ntfs_replace) {
        dms_test_fail_ntfs_replace = 0;
        replaced = 0;
    } else
#endif
    {
        replaced = replace_file(slot_path, stage_path, NULL,
                                0U, NULL, NULL) != 0;
    }
    CloseHandle(guard);

    /* Original is still at the independent UTC backup even if the
       native kernel call reported a partially completed replacement.
       No blind second rename, copy, rollback or deletion is safe. */
    if (!replaced || !validator(backup_path, slot_path, context)) {
        return DMS_SAVE_COPY_ROLLBACK_FAILED;
    }
    return DMS_SAVE_COPY_OK;
}

/* One common activation and rollback sequence for ordinary Save and
   Restore. The validator checks either the planned patch or exact bytes.
   The backup remains discoverable if automatic rollback fails. */
static DmsSaveCopyStatus activate_verified_stage(const char *slot_path,
                                                  const char *backup_path,
                                                  const char *stage_path,
                                                  DmsStageValidator validator,
                                                  const void *context)
{
    DmsSaveCopyStatus status;
    DmsReplaceFileProc native_replace;
    int moved;

#ifdef DMS_SAVE_COPY_TESTING
    dms_test_used_ntfs_activation = 0;
#endif
    native_replace = find_ntfs_replacement(slot_path);
    if (native_replace != NULL) {
#ifdef DMS_SAVE_COPY_TESTING
        dms_test_used_ntfs_activation = 1;
#endif
        return activate_ntfs_stage(slot_path, backup_path, stage_path,
                                   validator, context, native_replace);
    }

    if (!MoveFileA(slot_path, backup_path)) {
        DeleteFileA(stage_path);
        return DMS_SAVE_COPY_REPLACE_FAILED;
    }
    if (!validator(backup_path, stage_path, context)) {
        status = restore_backup(slot_path, backup_path, stage_path, 0)
               ? DMS_SAVE_COPY_VERIFY_ERROR
               : DMS_SAVE_COPY_ROLLBACK_FAILED;
        if (status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
            DeleteFileA(stage_path);
        }
        return status;
    }

#ifdef DMS_SAVE_COPY_TESTING
    if (dms_test_fail_stage_move) {
        dms_test_fail_stage_move = 0;
        moved = 0;
    } else
#endif
    {
        moved = MoveFileA(stage_path, slot_path) != 0;
    }
    if (!moved) {
        status = restore_backup(slot_path, backup_path, stage_path, 0)
               ? DMS_SAVE_COPY_REPLACE_FAILED
               : DMS_SAVE_COPY_ROLLBACK_FAILED;
        if (status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
            DeleteFileA(stage_path);
        }
        return status;
    }
    if (!validator(backup_path, slot_path, context)) {
        return restore_backup(slot_path, backup_path, stage_path, 1)
             ? DMS_SAVE_COPY_VERIFY_ERROR
             : DMS_SAVE_COPY_ROLLBACK_FAILED;
    }
    return DMS_SAVE_COPY_OK;
}

/* Direct Save: stage an exact planned patch, independently verify it,
   then activate it with the shared reversible rotation. */
static DmsSaveCopyStatus save_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         char *backup_path,
                                         unsigned int backup_capacity,
                                         int ammunition_mode,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                         const DmsTimedEffectEdits *effects,
                                         const unsigned int *laser_level)
{
    DmsStatsPatch plan;
    DmsFieldsStatus plan_status;
    DmsSaveCopyStatus status;
    char staged[MAX_PATH];
    DWORD attributes;

    if (backup_path == NULL || backup_capacity == 0U) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    backup_path[0] = '\0';
    if (source_path == NULL || source_path[0] == '\0' ||
        energy_text == NULL || shields_text == NULL) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    attributes = GetFileAttributesA(source_path);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_DIRECTORY))
            != 0U) {
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }
    if (ammunition_mode) {
        plan_status = dms_prepare_ammunition_patch(
            source_path, new_lives, energy_text, shields_text,
            primary_weapon_flags, secondary_weapon_flags,
            player_flags, vulcan_ammo, secondary_ammo, &plan);
        if (plan_status == DMS_FIELDS_OK && effects != NULL) {
            plan_status = dms_extend_timed_effect_patch(
                source_path, effects, &plan);
        }
        if (plan_status == DMS_FIELDS_OK && laser_level != NULL) {
            plan_status = dms_extend_laser_level_patch(
                source_path, *laser_level, &plan);
        }
    } else {
        plan_status = dms_prepare_primary_weapon_patch(
            source_path, new_lives, energy_text, shields_text,
            primary_weapon_flags, &plan);
    }
    if (plan_status != DMS_FIELDS_OK) {
        return status_for_fields(plan_status);
    }
    if (plan.count == 0U) {
        return DMS_SAVE_COPY_NO_CHANGES;
    }
    status = choose_rotation_paths(source_path, backup_path,
                                   backup_capacity, staged);
    if (status != DMS_SAVE_COPY_OK) {
        return status;
    }
    if (ammunition_mode) {
        if (laser_level != NULL) {
            status = dms_save_laser_level_as_copy(
                source_path, staged, new_lives,
                energy_text, shields_text, primary_weapon_flags,
                secondary_weapon_flags, player_flags,
                vulcan_ammo, secondary_ammo, effects, *laser_level);
        } else if (effects != NULL) {
            status = dms_save_timed_effects_as_copy(
                source_path, staged, new_lives,
                energy_text, shields_text, primary_weapon_flags,
                secondary_weapon_flags, player_flags,
                vulcan_ammo, secondary_ammo, effects);
        } else {
            status = dms_save_ammunition_as_copy(
                source_path, staged, new_lives,
                energy_text, shields_text, primary_weapon_flags,
                secondary_weapon_flags, player_flags,
                vulcan_ammo, secondary_ammo);
        }
    } else {
        status = dms_save_primary_weapons_as_copy(
            source_path, staged, new_lives,
            energy_text, shields_text, primary_weapon_flags);
    }
    if (status != DMS_SAVE_COPY_OK) {
        backup_path[0] = '\0';
        return status;
    }
    if (!validate_patch_stage(source_path, staged, &plan)) {
        DeleteFileA(staged);
        backup_path[0] = '\0';
        return DMS_SAVE_COPY_VERIFY_ERROR;
    }
    status = activate_verified_stage(source_path, backup_path, staged,
                                     validate_patch_stage, &plan);
    if (status != DMS_SAVE_COPY_OK &&
        status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
        backup_path[0] = '\0';
    }
    return status;
}

/* The older API remains available for legacy integration tests and any
   callers that still edit only Lives, Energy, Shields and ownership. */
DmsSaveCopyStatus dms_save_primary_weapons_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         char *backup_path,
                                         unsigned int backup_capacity)
{
    return save_with_backup(source_path, new_lives, energy_text,
                            shields_text, primary_weapon_flags, 0U, 0UL,
                            backup_path, backup_capacity, 0, 0UL, NULL, NULL, NULL);
}

DmsSaveCopyStatus dms_save_ammunition_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                         char *backup_path,
                                         unsigned int backup_capacity)
{
    return save_with_backup(source_path, new_lives, energy_text,
                            shields_text, primary_weapon_flags,
                            secondary_weapon_flags, player_flags,
                            backup_path, backup_capacity, 1,
                            vulcan_ammo, secondary_ammo, NULL, NULL);
}

DmsSaveCopyStatus dms_save_timed_effects_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                         const DmsTimedEffectEdits *effects,
                                         char *backup_path,
                                         unsigned int backup_capacity)
{
    if (effects == NULL) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    return save_with_backup(source_path, new_lives, energy_text,
                            shields_text, primary_weapon_flags,
                            secondary_weapon_flags, player_flags,
                            backup_path, backup_capacity, 1,
                            vulcan_ammo, secondary_ammo, effects, NULL);
}

DmsSaveCopyStatus dms_save_laser_level_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         unsigned int secondary_weapon_flags,
                                         unsigned long player_flags,
                                         unsigned long vulcan_ammo,
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                         const DmsTimedEffectEdits *effects,
                                         unsigned int laser_level,
                                         char *backup_path,
                                         unsigned int backup_capacity)
{
    return save_with_backup(source_path, new_lives, energy_text,
                            shields_text, primary_weapon_flags,
                            secondary_weapon_flags, player_flags,
                            backup_path, backup_capacity, 1,
                            vulcan_ammo, secondary_ammo, effects,
                            &laser_level);
}

/* Reinstall one validated timestamped backup into the canonical SG slot.
   Preserve the current slot under a NEW timestamp; leave selected backup
   completely untouched. A no-op creates no additional backup. */
DmsSaveCopyStatus dms_restore_save_from_backup(const char *slot_path,
                                                const char *selected_backup,
                                                char *current_backup_path,
                                                unsigned int backup_capacity)
{
    DmsSaveFields slot_fields;
    DmsSaveFields backup_fields;
    DmsSaveCopyStatus status;
    char staged[MAX_PATH];
    DWORD attrs;

    if (current_backup_path == NULL || backup_capacity == 0U) {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    current_backup_path[0] = '\0';
    if (slot_path == NULL || slot_path[0] == '\0' ||
        selected_backup == NULL ||
        !belongs_to_slot(slot_path, selected_backup)) {
        return DMS_SAVE_COPY_INVALID_BACKUP;
    }
    attrs = GetFileAttributesA(slot_path);
    if (attrs == INVALID_FILE_ATTRIBUTES ||
        (attrs & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY)) != 0U) {
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }
    attrs = GetFileAttributesA(selected_backup);
    if (attrs == INVALID_FILE_ATTRIBUTES ||
        (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0U ||
        dms_read_save_fields(slot_path, &slot_fields) != DMS_FIELDS_OK ||
        dms_read_save_fields(selected_backup, &backup_fields) != DMS_FIELDS_OK ||
        slot_fields.format != backup_fields.format) {
        return DMS_SAVE_COPY_INVALID_SOURCE;
    }
    if (backup_fields.format == DMS_FORMAT_DESCENT2_SAVE &&
        dms_infer_save_edition(&backup_fields) !=
        DMS_SAVE_EDITION_D2_REGISTERED_FOOTER) {
        return DMS_SAVE_COPY_INVALID_SOURCE;
    }
    if (files_equal(slot_path, selected_backup)) {
        return DMS_SAVE_COPY_NO_CHANGES;
    }
    status = choose_rotation_paths(slot_path, current_backup_path,
                                   backup_capacity, staged);
    if (status != DMS_SAVE_COPY_OK) {
        return status;
    }
    if (!copy_backup_to_stage(selected_backup, staged)) {
        current_backup_path[0] = '\0';
        return DMS_SAVE_COPY_DESTINATION_ERROR;
    }
    if (!validate_restore_stage(slot_path, staged, selected_backup)) {
        DeleteFileA(staged);
        current_backup_path[0] = '\0';
        return DMS_SAVE_COPY_VERIFY_ERROR;
    }
    status = activate_verified_stage(slot_path, current_backup_path,
                                     staged, validate_restore_stage,
                                     selected_backup);
    if (status != DMS_SAVE_COPY_OK &&
        status != DMS_SAVE_COPY_ROLLBACK_FAILED) {
        current_backup_path[0] = '\0';
    }
    return status;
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
        case DMS_SAVE_COPY_UNSAFE_INVENTORY: return "Cannot change timed-effect, headlight-on, or unknown inventory flags";
        case DMS_SAVE_COPY_SOURCE_ERROR: return "Source file could not be read safely";
        case DMS_SAVE_COPY_DESTINATION_EXISTS: return "Destination already exists; no file overwritten";
        case DMS_SAVE_COPY_DESTINATION_ERROR: return "Could not create or write new save copy";
        case DMS_SAVE_COPY_VERIFY_ERROR: return "Byte-for-byte verification of the new copy failed";
        case DMS_SAVE_COPY_NO_CHANGES: return "There are no edited values to save";
        case DMS_SAVE_COPY_REPLACE_FAILED: return "Could not replace original slot; check original and any temporary files before retrying";
        case DMS_SAVE_COPY_ROLLBACK_FAILED: return "Save/Restore could not be safely completed. Check the preserved backup path before retrying";
        case DMS_SAVE_COPY_INVALID_BACKUP: return "The selected file is not a backup for this save slot";
        case DMS_SAVE_COPY_INVALID_AMMUNITION: return "Ammunition must be 0..65535";
        case DMS_SAVE_COPY_INVALID_EFFECT_EDIT: return "Timed effect: choose Keep, Off or Renew 30 s (valid GameTime required)";
        case DMS_SAVE_COPY_INVALID_LASER_LEVEL: return "Laser level must be an unsigned byte from 0 to 255";
        default: return "Unknown copy error";
    }
}
