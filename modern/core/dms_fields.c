#include "dms_fields.h"

#include <stdio.h>
#include <string.h>

/* All offsets are zero-based, relative to the start of a DGSS file. */
#define DMS_DESCRIPTION_OFFSET 0x0008L
#define DMS_DESCRIPTION_LENGTH 20U
#define DMS_MISSION_LENGTH 9U

#define DMS_D1_MISSION_OFFSET 0x13A8L
#define DMS_D1_LEVEL_OFFSET   0x13B1L
#define DMS_D1_ENERGY_OFFSET  0x13DDL
#define DMS_D1_SHIELDS_OFFSET 0x13E1L
#define DMS_D1_LIVES_OFFSET   0x13E5L

#define DMS_D2_MISSION_OFFSET 0x16A8L
#define DMS_D2_LEVEL_OFFSET   0x16B1L
#define DMS_D2_ENERGY_OFFSET  0x16DDL
#define DMS_D2_SHIELDS_OFFSET 0x16E1L
#define DMS_D2_LIVES_OFFSET   0x16E5L

static int read_at(FILE *input, long offset, unsigned char *buffer,
                   size_t length)
{
    if (fseek(input, offset, SEEK_SET) != 0) {
        return 0;
    }
    return fread(buffer, 1U, length, input) == length;
}

static unsigned long read_unsigned_le32(const unsigned char bytes[4])
{
    return (unsigned long)bytes[0]
         | ((unsigned long)bytes[1] << 8)
         | ((unsigned long)bytes[2] << 16)
         | ((unsigned long)bytes[3] << 24);
}

/* Do not cast out-of-range unsigned long to signed long: that is
   implementation-defined, especially on historical 16-bit compilers. */
static long read_signed_le32(const unsigned char bytes[4])
{
    unsigned long raw = read_unsigned_le32(bytes);

    if ((raw & 0x80000000UL) != 0UL) {
        return -1L - (long)((~raw) & 0x7FFFFFFFUL);
    }
    return (long)raw;
}

static void copy_display_text(char *destination, const unsigned char *bytes,
                              unsigned int count)
{
    unsigned int index;

    for (index = 0U; index < count; ++index) {
        unsigned char value = bytes[index];
        if (value == 0U) {
            break;
        }
        destination[index] = (char)((value >= 32U && value <= 126U) ?
                                    value : '.');
    }
    destination[index] = '\0';
}

DmsFieldsStatus dms_read_save_fields(const char *file_name,
                                     DmsSaveFields *fields)
{
    DmsProbeResult probe;
    DmsProbeStatus probe_status;
    DmsFormatKind kind;
    FILE *input;
    unsigned long version;
    long mission_offset;
    long level_offset;
    long energy_offset;
    long shields_offset;
    long lives_offset;
    long file_length;
    unsigned char header[8];
    unsigned char description[DMS_DESCRIPTION_LENGTH];
    unsigned char mission[DMS_MISSION_LENGTH];
    unsigned char level[4];
    unsigned char energy[4];
    unsigned char shields[4];
    unsigned char lives[1];
    DmsFieldsStatus status;

    if (file_name == NULL || fields == NULL || file_name[0] == '\0') {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    memset(fields, 0, sizeof(*fields));

    probe_status = dms_probe_file(file_name, &probe);
    if (probe_status == DMS_PROBE_TOO_SHORT) {
        return DMS_FIELDS_TOO_SHORT;
    }
    if (probe_status != DMS_PROBE_OK) {
        return DMS_FIELDS_IO_ERROR;
    }

    kind = dms_identify_format(&probe, &version);
    if (kind == DMS_FORMAT_TRUNCATED) {
        return DMS_FIELDS_TOO_SHORT;
    }
    if (kind != DMS_FORMAT_DESCENT1_SAVE &&
        kind != DMS_FORMAT_DESCENT2_SAVE) {
        return DMS_FIELDS_UNSUPPORTED_FORMAT;
    }

    if (kind == DMS_FORMAT_DESCENT1_SAVE) {
        mission_offset = DMS_D1_MISSION_OFFSET;
        level_offset = DMS_D1_LEVEL_OFFSET;
        energy_offset = DMS_D1_ENERGY_OFFSET;
        shields_offset = DMS_D1_SHIELDS_OFFSET;
        lives_offset = DMS_D1_LIVES_OFFSET;
    } else {
        mission_offset = DMS_D2_MISSION_OFFSET;
        level_offset = DMS_D2_LEVEL_OFFSET;
        energy_offset = DMS_D2_ENERGY_OFFSET;
        shields_offset = DMS_D2_SHIELDS_OFFSET;
        lives_offset = DMS_D2_LIVES_OFFSET;
    }

    if (probe.file_size < (unsigned long)(lives_offset + 1L)) {
        return DMS_FIELDS_TOO_SHORT;
    }

    input = fopen(file_name, "rb");
    if (input == NULL) {
        return DMS_FIELDS_IO_ERROR;
    }

    status = DMS_FIELDS_OK;
    if (fseek(input, 0L, SEEK_END) != 0 ||
        (file_length = ftell(input)) < 0L) {
        status = DMS_FIELDS_IO_ERROR;
    } else if ((unsigned long)file_length < (unsigned long)(lives_offset + 1L)) {
        status = DMS_FIELDS_TOO_SHORT;
    } else if (!read_at(input, 0L, header, sizeof(header))) {
        status = DMS_FIELDS_IO_ERROR;
    } else if (memcmp(header, probe.magic, 4U) != 0 ||
               memcmp(header + 4, probe.version, 4U) != 0) {
        status = DMS_FIELDS_CHANGED_DURING_READ;
    } else if (!read_at(input, DMS_DESCRIPTION_OFFSET, description,
                        sizeof(description)) ||
               !read_at(input, mission_offset, mission, sizeof(mission)) ||
               !read_at(input, level_offset, level, sizeof(level)) ||
               !read_at(input, energy_offset, energy, sizeof(energy)) ||
               !read_at(input, shields_offset, shields, sizeof(shields)) ||
               !read_at(input, lives_offset, lives, sizeof(lives))) {
        status = DMS_FIELDS_IO_ERROR;
    } else {
        fields->format = kind;
        copy_display_text(fields->description, description,
                          DMS_DESCRIPTION_LENGTH);
        copy_display_text(fields->mission, mission, DMS_MISSION_LENGTH);
        fields->current_level = read_signed_le32(level);
        fields->lives = (unsigned int)lives[0];
        fields->energy = (double)read_signed_le32(energy) / 65536.0;
        fields->shields = (double)read_signed_le32(shields) / 65536.0;
    }

    if (fclose(input) != 0 && status == DMS_FIELDS_OK) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK) {
        memset(fields, 0, sizeof(*fields));
    }
    return status;
}

const char *dms_fields_status_text(DmsFieldsStatus status)
{
    switch (status) {
        case DMS_FIELDS_OK: return "Read-only save fields loaded";
        case DMS_FIELDS_INVALID_ARGUMENT: return "Invalid file or output";
        case DMS_FIELDS_UNSUPPORTED_FORMAT: return "Unsupported save format";
        case DMS_FIELDS_TOO_SHORT: return "Save file is incomplete";
        case DMS_FIELDS_IO_ERROR: return "Could not read save fields";
        case DMS_FIELDS_CHANGED_DURING_READ: return "Save file changed while reading";
        default: return "Unknown save-field error";
    }
}
