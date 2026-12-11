#ifndef DMS_MISSION_H
#define DMS_MISSION_H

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

#endif
