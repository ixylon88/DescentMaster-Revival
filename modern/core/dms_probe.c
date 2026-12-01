#include "dms_probe.h"

#include <stdio.h>
#include <string.h>

DmsProbeStatus dms_probe_file(const char *file_name, DmsProbeResult *result)
{
    FILE *input;
    long file_size;
    size_t bytes_read;
    unsigned char header[8];
    unsigned int header_size;

    if (file_name == NULL || result == NULL || file_name[0] == '\0') {
        return DMS_PROBE_INVALID_ARGUMENT;
    }

    memset(result, 0, sizeof(*result));

    input = fopen(file_name, "rb");
    if (input == NULL) {
        return DMS_PROBE_OPEN_FAILED;
    }

    if (fseek(input, 0L, SEEK_END) != 0) {
        fclose(input);
        return DMS_PROBE_SEEK_FAILED;
    }

    file_size = ftell(input);
    if (file_size < 0L || fseek(input, 0L, SEEK_SET) != 0) {
        fclose(input);
        return DMS_PROBE_SEEK_FAILED;
    }

    /* A short header cannot identify a save-file format. */
    if (file_size < 4L) {
        fclose(input);
        return DMS_PROBE_TOO_SHORT;
    }

    /* The format identifier occupies at most eight bytes, never the whole file. */
    header_size = (unsigned int)((file_size < 8L) ? file_size : 8L);
    bytes_read = fread(header, 1U, header_size, input);
    if (bytes_read != (size_t)header_size) {
        fclose(input);
        return DMS_PROBE_READ_FAILED;
    }

    fclose(input);
    result->file_size = (unsigned long)file_size;
    memcpy(result->magic, header, 4U);
    result->version_bytes = header_size - 4U;
    if (result->version_bytes > 0U) {
        memcpy(result->version, header + 4, result->version_bytes);
    }
    return DMS_PROBE_OK;
}

void dms_format_magic(const unsigned char magic[4], char text[5])
{
    int index;

    if (magic == NULL || text == NULL) {
        return;
    }

    for (index = 0; index < 4; ++index) {
        unsigned char ch = magic[index];
        text[index] = (char)((ch >= 32U && ch <= 126U) ? ch : '.');
    }

    text[4] = '\0';
}

const char *dms_probe_status_text(DmsProbeStatus status)
{
    switch (status) {
        case DMS_PROBE_OK: return "File header read successfully";
        case DMS_PROBE_INVALID_ARGUMENT: return "Invalid file name or result buffer";
        case DMS_PROBE_OPEN_FAILED: return "Could not open file";
        case DMS_PROBE_SEEK_FAILED: return "Could not determine file size";
        case DMS_PROBE_READ_FAILED: return "Could not read file header";
        case DMS_PROBE_TOO_SHORT: return "File is too short to contain a 4-byte header";
        default: return "Unknown error";
    }
}
