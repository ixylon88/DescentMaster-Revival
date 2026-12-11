#ifndef DMS_LEVEL_H
#define DMS_LEVEL_H

#include "dms_d1_geometry.h"

/* Read-only D1 Registered compiled RDL metadata, not a full level validator. */
typedef enum DmsLevelStatus {
    DMS_LEVEL_OK = 0,
    DMS_LEVEL_INVALID_ARGUMENT,
    DMS_LEVEL_OPEN_FAILED,
    DMS_LEVEL_IO_ERROR,
    DMS_LEVEL_MALFORMED,
    DMS_LEVEL_UNSUPPORTED,
    DMS_LEVEL_NOT_FOUND,
    DMS_LEVEL_AMBIGUOUS,
    DMS_LEVEL_FILE_MISSING
} DmsLevelStatus;

typedef struct DmsLevelMetadata {
    unsigned int vertices;
    unsigned int segments;
} DmsLevelMetadata;

/* A NULL entry name means a loose RDL. Otherwise path is a HOG and entry
   is an explicit DOS RDL filename, matched case-insensitively. On failure
   the result is cleared. Mission resolution belongs to a higher layer. */
DmsLevelStatus dms_read_d1_level_metadata(const char *path, const char *entry,
                                          DmsLevelMetadata *result);
/* Same bounded HOG/RDL lookup; additionally walk compiled segment records. */
DmsLevelStatus dms_read_d1_level_geometry(const char *path, const char *entry,
    DmsLevelMetadata *result, DmsD1Geometry *geometry);
const char *dms_level_status_text(DmsLevelStatus status);

#endif
