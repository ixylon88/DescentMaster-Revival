/* Conservative Win32 writer: only a newly created copy may be modified. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "../core/dms_fields.h"
#include "dms_save_copy.h"

#define DMS_COPY_BUFFER_SIZE 4096U

static int write_all(HANDLE destination, const unsigned char *buffer,
                     DWORD length)
{
    DWORD done;
    DWORD written;

    done = 0U;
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

/* Source is held open without FILE_SHARE_WRITE for the full operation.
   Verify every output byte against it, including the edited offset. */
static int verify_copy(HANDLE source, const char *destination_path,
                       const DmsLivesPatch *patch)
{
    HANDLE destination;
    unsigned char before[DMS_COPY_BUFFER_SIZE];
    unsigned char after[DMS_COPY_BUFFER_SIZE];
    DWORD read_before;
    DWORD read_after;
    DWORD i;
    unsigned long position;
    int seen;
    int valid;

    destination = CreateFileA(destination_path, GENERIC_READ, FILE_SHARE_READ,
                              NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (destination == INVALID_HANDLE_VALUE) {
        return 0;
    }

    valid = 1;
    seen = 0;
    position = 0UL;

    if (SetFilePointer(source, 0L, NULL, FILE_BEGIN) == 0xFFFFFFFFUL &&
        GetLastError() != NO_ERROR) {
        valid = 0;
    }

    while (valid) {
        read_before = 0U;
        read_after = 0U;
        if (!ReadFile(source, before, DMS_COPY_BUFFER_SIZE,
                      &read_before, NULL) ||
            !ReadFile(destination, after, DMS_COPY_BUFFER_SIZE,
                      &read_after, NULL) || read_before != read_after) {
            valid = 0;
            break;
        }
        if (read_before == 0U) {
            break;
        }
        for (i = 0U; i < read_before; ++i) {
            if (position + i == (unsigned long)patch->file_offset) {
                if (before[i] != patch->original_value ||
                    after[i] != patch->new_value) {
                    valid = 0;
                    break;
                }
                seen = 1;
            } else if (before[i] != after[i]) {
                valid = 0;
                break;
            }
        }
        position += read_before;
    }

    if (!seen) {
        valid = 0;
    }
    if (!CloseHandle(destination)) {
        valid = 0;
    }
    return valid;
}

DmsSaveCopyStatus dms_save_lives_as_copy(const char *source_path,
                                         const char *destination_path,
                                         unsigned int new_lives)
{
    DmsFieldsStatus field_status;
    DmsSaveFields result_fields;
    DmsLivesPatch patch;
    HANDLE source;
    HANDLE destination;
    DWORD source_length;
    DWORD high_length;
    DWORD read_count;
    DWORD i;
    unsigned long offset;
    unsigned char buffer[DMS_COPY_BUFFER_SIZE];
    int edited;
    int succeeded;
    int verified;
    DmsSaveCopyStatus status;

    if (source_path == NULL || destination_path == NULL ||
        source_path[0] == '\0' || destination_path[0] == '\0') {
        return DMS_SAVE_COPY_INVALID_ARGUMENT;
    }
    if (new_lives > 255U) {
        return DMS_SAVE_COPY_LIVES_OUT_OF_RANGE;
    }

    /* Keep the original handle open before the parser sees it. Deny writers
       for this operation so source bytes cannot silently change mid-copy. */
    source = CreateFileA(source_path, GENERIC_READ, FILE_SHARE_READ,
                         NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (source == INVALID_HANDLE_VALUE) {
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }

    status = DMS_SAVE_COPY_OK;
    destination = INVALID_HANDLE_VALUE;
    succeeded = 0;
    field_status = dms_prepare_lives_patch(source_path, new_lives, &patch);
    if (field_status != DMS_FIELDS_OK) {
        status = field_status == DMS_FIELDS_VALUE_OUT_OF_RANGE
               ? DMS_SAVE_COPY_LIVES_OUT_OF_RANGE
               : DMS_SAVE_COPY_INVALID_SOURCE;
        CloseHandle(source);
        return status;
    }

    SetLastError(NO_ERROR);
    high_length = 0U;
    source_length = GetFileSize(source, &high_length);
    if ((source_length == 0xFFFFFFFFUL && GetLastError() != NO_ERROR) ||
        high_length != 0U || source_length > 0x7FFFFFFFUL ||
        (unsigned long)patch.file_offset >= source_length) {
        CloseHandle(source);
        return DMS_SAVE_COPY_SOURCE_ERROR;
    }

    /* CREATE_NEW also rejects using source_path as destination_path.
       No overwrite prompt and no overwrite path exist in this writer. */
    destination = CreateFileA(destination_path, GENERIC_WRITE, 0U, NULL,
                              CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (destination == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        CloseHandle(source);
        return error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS
             ? DMS_SAVE_COPY_DESTINATION_EXISTS
             : DMS_SAVE_COPY_DESTINATION_ERROR;
    }

    offset = 0UL;
    edited = 0;
    succeeded = 1;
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
            if (offset + i == (unsigned long)patch.file_offset) {
                if (buffer[i] != patch.original_value) {
                    succeeded = 0;
                    status = DMS_SAVE_COPY_SOURCE_ERROR;
                    break;
                }
                buffer[i] = patch.new_value;
                edited = 1;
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

    if (offset != source_length || !edited) {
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
        verified = verify_copy(source, destination_path, &patch);
        if (!verified ||
            dms_read_save_fields(destination_path, &result_fields) !=
                DMS_FIELDS_OK || result_fields.lives != new_lives) {
            succeeded = 0;
            status = DMS_SAVE_COPY_VERIFY_ERROR;
        }
    }

    CloseHandle(source);
    if (!succeeded) {
        /* Never delete a pre-existing file: we only get here after
           exclusive CREATE_NEW succeeded for this destination. */
        DeleteFileA(destination_path);
        return status;
    }
    return DMS_SAVE_COPY_OK;
}

const char *dms_save_copy_status_text(DmsSaveCopyStatus status)
{
    switch (status) {
        case DMS_SAVE_COPY_OK: return "New save copy created and verified";
        case DMS_SAVE_COPY_INVALID_ARGUMENT: return "Invalid source or output path";
        case DMS_SAVE_COPY_INVALID_SOURCE: return "Unsupported or incomplete source save";
        case DMS_SAVE_COPY_LIVES_OUT_OF_RANGE: return "Lives must be between 0 and 255";
        case DMS_SAVE_COPY_SOURCE_ERROR: return "Source file could not be read safely";
        case DMS_SAVE_COPY_DESTINATION_EXISTS: return "Destination already exists; no file overwritten";
        case DMS_SAVE_COPY_DESTINATION_ERROR: return "Could not create or write new save copy";
        case DMS_SAVE_COPY_VERIFY_ERROR: return "Byte-for-byte verification of the new copy failed";
        default: return "Unknown copy error";
    }
}
