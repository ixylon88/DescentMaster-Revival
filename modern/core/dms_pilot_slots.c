#include "dms_pilot_slots.h"

#include <string.h>

static int ascii_lower(int ch)
{
    if (ch >= 'A' && ch <= 'Z') {
        return ch - 'A' + 'a';
    }
    return ch;
}

static const char *path_basename(const char *path)
{
    const char *start = path;
    const char *cursor;
    for (cursor = path; *cursor != '\0'; ++cursor) {
        if (*cursor == '/' || *cursor == '\\') {
            start = cursor + 1;
        }
    }
    return start;
}

DmsPilotStatus dms_pilot_open(const char *file_name, DmsPilotInfo *pilot)
{
    DmsProbeResult probe;
    DmsProbeStatus status;
    DmsFormatKind kind;
    unsigned long version;
    const char *name;
    unsigned int length;
    unsigned int path_length;
    unsigned int i;

    if (pilot == NULL) {
        return DMS_PILOT_INVALID_ARGUMENT;
    }
    memset(pilot, 0, sizeof(*pilot));
    if (file_name == NULL || file_name[0] == '\0') {
        return DMS_PILOT_INVALID_ARGUMENT;
    }
    path_length = (unsigned int)strlen(file_name);
    if (path_length >= DMS_PILOT_PATH_CAPACITY) {
        return DMS_PILOT_BAD_NAME;
    }

    name = path_basename(file_name);
    length = (unsigned int)strlen(name);
    if (length < 5U || length > 12U ||
        name[length - 4U] != '.' ||
        ascii_lower(name[length - 3U]) != 'p' ||
        ascii_lower(name[length - 2U]) != 'l' ||
        ascii_lower(name[length - 1U]) != 'r') {
        return DMS_PILOT_BAD_NAME;
    }
    length -= 4U;
    if (length == 0U || length > 8U) {
        return DMS_PILOT_BAD_NAME;
    }

    for (i = 0U; i < length; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (c < 32U || c == '*' || c == '?' || c == ':' ||
            c == '<' || c == '>' || c == '"' || c == '|') {
            return DMS_PILOT_BAD_NAME;
        }
    }

    status = dms_probe_file(file_name, &probe);
    if (status != DMS_PROBE_OK) {
        return DMS_PILOT_IO_ERROR;
    }
    kind = dms_identify_format(&probe, &version);
    if (kind != DMS_FORMAT_DESCENT1_PLAYER &&
        kind != DMS_FORMAT_DESCENT2_PLAYER) {
        return DMS_PILOT_UNSUPPORTED_FORMAT;
    }
    memcpy(pilot->callsign, name, length);
    pilot->callsign[length] = '\0';
    memcpy(pilot->directory, file_name, (size_t)(name - file_name));
    pilot->directory[name - file_name] = '\0';
    pilot->kind = kind;
    return DMS_PILOT_OK;
}

int dms_pilot_slot_path(const DmsPilotInfo *pilot, unsigned int slot,
                        char *path, unsigned int capacity)
{
    unsigned int prefix_length;
    unsigned int name_length;
    unsigned int full_length;

    if (path == NULL || capacity == 0U) {
        return 0;
    }
    path[0] = '\0';
    if (pilot == NULL || slot >= DMS_PILOT_MAX_SLOTS ||
        (pilot->kind != DMS_FORMAT_DESCENT1_PLAYER &&
         pilot->kind != DMS_FORMAT_DESCENT2_PLAYER)) {
        return 0;
    }
    prefix_length = (unsigned int)strlen(pilot->directory);
    name_length = (unsigned int)strlen(pilot->callsign);
    if (name_length == 0U || name_length > 8U ||
        prefix_length + name_length + 5U > capacity ||
        prefix_length + name_length + 5U > DMS_PILOT_PATH_CAPACITY) {
        return 0;
    }
    full_length = prefix_length + name_length;
    memcpy(path, pilot->directory, prefix_length);
    memcpy(path + prefix_length, pilot->callsign, name_length);
    path[full_length] = '.';
    path[full_length + 1U] = 's';
    path[full_length + 2U] = 'g';
    path[full_length + 3U] = (char)('0' + slot);
    path[full_length + 4U] = '\0';
    return 1;
}

int dms_pilot_is_backup_slot(const DmsPilotInfo *pilot, unsigned int slot)
{
    return pilot != NULL &&
           pilot->kind == DMS_FORMAT_DESCENT2_PLAYER &&
           slot == 9U;
}

const char *dms_pilot_status_text(DmsPilotStatus status)
{
    switch (status) {
        case DMS_PILOT_OK: return "Pilot selected";
        case DMS_PILOT_INVALID_ARGUMENT: return "Invalid pilot path";
        case DMS_PILOT_BAD_NAME: return "Expected an 8-character or shorter .PLR filename";
        case DMS_PILOT_UNSUPPORTED_FORMAT: return "Pilot file version is unsupported";
        case DMS_PILOT_IO_ERROR: return "Could not read pilot file";
        default: return "Unknown pilot error";
    }
}
