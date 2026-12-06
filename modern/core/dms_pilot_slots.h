#ifndef DMS_PILOT_SLOTS_H
#define DMS_PILOT_SLOTS_H

#include "dms_format.h"

#define DMS_PILOT_PATH_CAPACITY 260U
#define DMS_PILOT_MAX_SLOTS 10U

/* A pilot file contains preferences and campaign progress. D1 v7 and
   D2 v24 do NOT contain the SG0..SG9 files or a saved-game directory.
   The game derives each slot filename from the current pilot callsign. */
typedef struct DmsPilotInfo {
    DmsFormatKind kind;
    char callsign[9];
    char directory[DMS_PILOT_PATH_CAPACITY];
} DmsPilotInfo;

typedef enum DmsPilotStatus {
    DMS_PILOT_OK = 0,
    DMS_PILOT_INVALID_ARGUMENT,
    DMS_PILOT_BAD_NAME,
    DMS_PILOT_UNSUPPORTED_FORMAT,
    DMS_PILOT_IO_ERROR
} DmsPilotStatus;

DmsPilotStatus dms_pilot_open(const char *file_name, DmsPilotInfo *pilot);
int dms_pilot_slot_path(const DmsPilotInfo *pilot, unsigned int slot,
                        char *path, unsigned int capacity);
int dms_pilot_is_backup_slot(const DmsPilotInfo *pilot, unsigned int slot);
const char *dms_pilot_status_text(DmsPilotStatus status);

#endif
