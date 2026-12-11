#ifndef DMS_MISSION_H
#define DMS_MISSION_H

#include "dms_level.h"

/* Mapping only: no validation of the level contents or write authorization. */
typedef enum DmsMissionStatus {
    DMS_MISSION_OK = 0,
    DMS_MISSION_INVALID_ARGUMENT,
    DMS_MISSION_SAVE_ERROR,
    DMS_MISSION_UNSUPPORTED,
    DMS_MISSION_DESCRIPTOR_MISSING,
    DMS_MISSION_DESCRIPTOR_INVALID,
    DMS_MISSION_IO_ERROR,
    DMS_MISSION_LEVEL_NOT_FOUND
} DmsMissionStatus;

typedef struct DmsMissionTarget {
    char mission[9];
    char level_file[13];
    char alternate_hog[13]; /* empty for built-in mission */
    int level;
    int between_levels;
} DmsMissionTarget;

DmsMissionStatus dms_read_d1_mission_target(const char *save_path,
    const char *game_dir, DmsMissionTarget *result);
const char *dms_mission_status_text(DmsMissionStatus status);

typedef enum DmsLevelSource {
    DMS_LEVEL_SOURCE_NONE = 0,
    DMS_LEVEL_SOURCE_LOOSE,
    DMS_LEVEL_SOURCE_MISSION_HOG,
    DMS_LEVEL_SOURCE_BASE_HOG
} DmsLevelSource;

typedef struct DmsResolvedLevel {
    DmsLevelSource source; /* set only on success */
    char asset_file[13]; /* basename of last attempted asset, for diagnostics */
    DmsLevelMetadata metadata;
} DmsResolvedLevel;

/* Use the original lookup order. Only a missing file or absent HOG entry
   permits fallback. A malformed or inaccessible higher-priority asset
   fails closed. Successful metadata resolution is not write permission. */
DmsLevelStatus dms_resolve_d1_level(const char *game_dir,
    const DmsMissionTarget *target, DmsResolvedLevel *result);

#endif
