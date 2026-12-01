#ifndef DMS_PROBE_H
#define DMS_PROBE_H

/* Portable C89 code: no Windows or DOS-specific types. */

typedef enum DmsProbeStatus {
    DMS_PROBE_OK = 0,
    DMS_PROBE_INVALID_ARGUMENT,
    DMS_PROBE_OPEN_FAILED,
    DMS_PROBE_SEEK_FAILED,
    DMS_PROBE_READ_FAILED,
    DMS_PROBE_TOO_SHORT
} DmsProbeStatus;

typedef struct DmsProbeResult {
    unsigned long file_size;
    unsigned char magic[4];
    unsigned char version[4];
    unsigned int version_bytes;
} DmsProbeResult;

DmsProbeStatus dms_probe_file(const char *file_name, DmsProbeResult *result);
void dms_format_magic(const unsigned char magic[4], char text[5]);
const char *dms_probe_status_text(DmsProbeStatus status);

#endif
