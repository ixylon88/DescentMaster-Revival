#ifndef DMS_SAVE_COPY_H
#define DMS_SAVE_COPY_H

#include "../core/dms_fields.h"

/* Platform-specific persistence. The portable C89 core prepares bounded
   byte patches; Win32 creates a new output and never overwrites files. */
typedef enum DmsSaveCopyStatus {
    DMS_SAVE_COPY_OK = 0,
    DMS_SAVE_COPY_INVALID_ARGUMENT,
    DMS_SAVE_COPY_INVALID_SOURCE,
    DMS_SAVE_COPY_LIVES_OUT_OF_RANGE,
    DMS_SAVE_COPY_INVALID_FIXED_VALUE,
    DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
    DMS_SAVE_COPY_SOURCE_ERROR,
    DMS_SAVE_COPY_DESTINATION_EXISTS,
    DMS_SAVE_COPY_DESTINATION_ERROR,
    DMS_SAVE_COPY_VERIFY_ERROR,
    DMS_SAVE_COPY_NO_CHANGES,
    DMS_SAVE_COPY_REPLACE_FAILED,
    DMS_SAVE_COPY_ROLLBACK_FAILED,
    DMS_SAVE_COPY_INVALID_BACKUP,
    DMS_SAVE_COPY_INVALID_AMMUNITION,
    DMS_SAVE_COPY_UNSAFE_INVENTORY,
    DMS_SAVE_COPY_INVALID_EFFECT_EDIT,
    DMS_SAVE_COPY_INVALID_LASER_LEVEL
} DmsSaveCopyStatus;

/* Writes a NEW file only (Win32 CREATE_NEW), byte-identical to source
   apart from the lives byte. No source file is ever opened for writing.
   Failed destination copies are deleted; existing files are untouched. */
DmsSaveCopyStatus dms_save_lives_as_copy(const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives);

/* New fields are input as decimal strings to keep a locale-independent
   representation. Five digits after '.' allow exact signed 16.16 round trips.
   The writer creates a new file only; lives-only entry remains supported. */
DmsSaveCopyStatus dms_save_stats_as_copy(const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text);
/* Same exclusive new-copy and byte-verification engine, with primary
   ownership bits chosen from the on-screen checkboxes. */
DmsSaveCopyStatus dms_save_primary_weapons_as_copy(
                                         const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags);

/* Safely stage and verify a NEW version, preserve the previous save
   under a unique UTC timestamped backup (<save>.sg0-YYYY-MM-DDTHH-MM-SSZ),
   and activate the verified staged file.

   Suitable local NTFS on Windows 2000+ uses a separately flushed and
   byte-verified no-overwrite backup plus one native ReplaceFileA call,
   when supported. Win9x/NT4, FAT, network and unsupported paths keep
   the conservative two-MoveFileA implementation and its tested rollback.

   A native replacement failure is never blindly retried or rolled back:
   the independently verified backup remains available in backup_path,
   and the user must inspect ambiguous paths before any further changes.
   Neither path guarantees power-loss durability or complete protection
   against concurrent pathname replacement. Close the game first. */
DmsSaveCopyStatus dms_save_primary_weapons_with_backup(
                                         const char *source_path,
                                         unsigned int new_lives,
                                         const char *energy_text,
                                         const char *shields_text,
                                         unsigned int primary_weapon_flags,
                                         char *backup_path,
                                         unsigned int backup_capacity);

/* Extended Save and Save-copy use exactly the same existing
   CREATE_NEW, full byte-verification, UTC backup and rollback code.
   Only Vulcan/Gauss primary ammo (u16 slot 1) and each supported
   secondary ammo count (D1: 5, D2: 10) are additionally editable.
   Values are raw 0..65535, with no automatic ownership changes. */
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
                                         const unsigned long secondary_ammo[DMS_MAX_WEAPONS]);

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
                                         unsigned int backup_capacity);

/* Exact same shared C89 planner and one verified writer/backup/restore
   engine. Optional timed actions: KEEP (preserve all bits), OFF (clear
   only effect flag), RENEW_30 (set flag and GameTime start timestamp).
   These actions are never inferred from display-only on/off text. */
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
                                         const DmsTimedEffectEdits *effects);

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
                                         unsigned int backup_capacity);

/* Raw laser-level edition-independent u8 field at player+42. Retains
   the same C89 plan and all existing Win32 Save, backup and Restore
   semantics; timed actions may be supplied or NULL. */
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
                                         unsigned int laser_level);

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
                                         unsigned int backup_capacity);

/* Restore a previous UTC-suffixed copy of this precise SG slot.
   Stage, byte-verify and retain the current slot as a NEW UTC backup
   before activation. The selected historical backup is never changed.
   Only valid, compatible and already-populated canonical slots are
   accepted. Returns the new backup path on success or rollback failure. */
DmsSaveCopyStatus dms_restore_save_from_backup(const char *slot_path,
                                                const char *selected_backup,
                                                char *current_backup_path,
                                                unsigned int backup_capacity);

#ifdef DMS_SAVE_COPY_TESTING
/* Available only in synthetic Win32 test binaries. */
void dms_test_fail_next_stage_move(void);
void dms_test_fail_next_ntfs_replace(void);
int dms_test_last_activation_was_ntfs(void);
#endif

const char *dms_save_copy_status_text(DmsSaveCopyStatus status);

#endif
