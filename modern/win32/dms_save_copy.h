#ifndef DMS_SAVE_COPY_H
#define DMS_SAVE_COPY_H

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
    DMS_SAVE_COPY_VERIFY_ERROR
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

const char *dms_save_copy_status_text(DmsSaveCopyStatus status);

#endif
