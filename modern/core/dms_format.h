#ifndef DMS_FORMAT_H
#define DMS_FORMAT_H

#include "dms_probe.h"

/* A recognized header is not proof that the entire file is valid. */
typedef enum DmsFormatKind {
    DMS_FORMAT_UNKNOWN = 0,
    DMS_FORMAT_TRUNCATED,
    DMS_FORMAT_UNSUPPORTED_VERSION,
    DMS_FORMAT_DESCENT1_SAVE,
    DMS_FORMAT_DESCENT2_SAVE,
    DMS_FORMAT_DESCENT1_PLAYER,
    DMS_FORMAT_DESCENT2_PLAYER
} DmsFormatKind;

DmsFormatKind dms_identify_format(const DmsProbeResult *probe,
                                  unsigned long *version);
const char *dms_format_kind_name(DmsFormatKind kind);

#endif
