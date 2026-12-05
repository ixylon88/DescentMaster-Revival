#ifndef DMS_SAVE_COPY_H
#define DMS_SAVE_COPY_H

/* Platform-specific persistence. The portable C89 core only prepares the
   one-byte change; this Win32 writer never overwrites a destination file. */
typedef enum DmsSaveCopyStatus {
    DMS_SAVE_COPY_OK = 0,
    DMS_SAVE_COPY_INVALID_ARGUMENT,
    DMS_SAVE_COPY_INVALID_SOURCE,
    DMS_SAVE_COPY_LIVES_OUT_OF_RANGE,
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
const char *dms_save_copy_status_text(DmsSaveCopyStatus status);

#endif
