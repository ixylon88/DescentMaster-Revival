#ifndef DMS_FIELDS_H
#define DMS_FIELDS_H

#include "dms_format.h"

/* Small, read-only overview for the two recognized DGSS save formats. */
typedef enum DmsFieldsStatus {
    DMS_FIELDS_OK = 0,
    DMS_FIELDS_INVALID_ARGUMENT,
    DMS_FIELDS_UNSUPPORTED_FORMAT,
    DMS_FIELDS_TOO_SHORT,
    DMS_FIELDS_IO_ERROR,
    DMS_FIELDS_CHANGED_DURING_READ
} DmsFieldsStatus;

typedef struct DmsSaveFields {
    DmsFormatKind format;
    char description[21];
    char mission[10];
    long current_level;
    unsigned int lives;
    double energy;
    double shields;
} DmsSaveFields;

DmsFieldsStatus dms_read_save_fields(const char *file_name,
                                     DmsSaveFields *fields);
const char *dms_fields_status_text(DmsFieldsStatus status);

#endif
