#ifndef DMS_LASER_LABELS_H
#define DMS_LASER_LABELS_H

/* English-only descriptive names from the historical reference file.
   This is a display lookup by the requested RAW unsigned byte value.
   A numeric label is not proof of the game's projectile semantics.
   Edition is user-chosen because DGSS v7/v22 does not identify it. */
typedef enum DmsLaserEdition {
    DMS_LASER_D1_SHAREWARE = 0,
    DMS_LASER_D1_REGISTERED,
    DMS_LASER_D2_DEMO,
    DMS_LASER_D2_REGISTERED
} DmsLaserEdition;

/* Direct lookup: raw byte 17 -> reference entry 17. Never translate via
   combobox position or apply the historical VB3 save-time +1.
   Raw 0 and unlisted entries legitimately return NULL. */
const char *dms_laser_name(DmsLaserEdition edition, unsigned int stored_value);
unsigned int dms_laser_entry_count(DmsLaserEdition edition);

#endif
