#include "dms_format.h"

#include <string.h>

static unsigned long read_u16_le(const unsigned char *bytes)
{
    return (unsigned long)bytes[0] | ((unsigned long)bytes[1] << 8);
}

static unsigned long read_u32_le(const unsigned char *bytes)
{
    return (unsigned long)bytes[0]
         | ((unsigned long)bytes[1] << 8)
         | ((unsigned long)bytes[2] << 16)
         | ((unsigned long)bytes[3] << 24);
}

DmsFormatKind dms_identify_format(const DmsProbeResult *probe,
                                  unsigned long *version)
{
    unsigned long detected_version;

    if (version != NULL) {
        *version = 0UL;
    }
    if (probe == NULL) {
        return DMS_FORMAT_UNKNOWN;
    }

    if (memcmp(probe->magic, "DGSS", 4U) == 0) {
        if (probe->version_bytes < 4U) {
            return DMS_FORMAT_TRUNCATED;
        }

        detected_version = read_u32_le(probe->version);
        if (version != NULL) {
            *version = detected_version;
        }
        if (detected_version == 7UL) {
            return DMS_FORMAT_DESCENT1_SAVE;
        }
        if (detected_version == 22UL) {
            return DMS_FORMAT_DESCENT2_SAVE;
        }
        return DMS_FORMAT_UNSUPPORTED_VERSION;
    }

    if (memcmp(probe->magic, "RLPD", 4U) == 0) {
        if (probe->version_bytes < 2U) {
            return DMS_FORMAT_TRUNCATED;
        }

        detected_version = read_u16_le(probe->version);
        if (version != NULL) {
            *version = detected_version;
        }
        if (detected_version == 7UL) {
            return DMS_FORMAT_DESCENT1_PLAYER;
        }
        if (detected_version == 24UL) {
            return DMS_FORMAT_DESCENT2_PLAYER;
        }
        return DMS_FORMAT_UNSUPPORTED_VERSION;
    }

    return DMS_FORMAT_UNKNOWN;
}

const char *dms_format_kind_name(DmsFormatKind kind)
{
    switch (kind) {
        case DMS_FORMAT_DESCENT1_SAVE: return "Descent I saved game (SG)";
        case DMS_FORMAT_DESCENT2_SAVE: return "Descent II saved game (SG)";
        case DMS_FORMAT_DESCENT1_PLAYER: return "Descent I player file (PLR)";
        case DMS_FORMAT_DESCENT2_PLAYER: return "Descent II player file (PLR)";
        case DMS_FORMAT_TRUNCATED: return "Incomplete known header";
        case DMS_FORMAT_UNSUPPORTED_VERSION: return "Recognized signature, unsupported version";
        default: return "Unknown file header";
    }
}
