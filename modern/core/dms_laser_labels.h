#ifndef DMS_LASER_LABELS_H
#define DMS_LASER_LABELS_H

/* English-only historical descriptive names. This table is for display:
   the game save stores a zero-based u8 laser level, not these strings.
   Edition is chosen explicitly because DGSS v7/v22 does not identify it. */
typedef enum DmsLaserEdition {
    DMS_LASER_D1_SHAREWARE = 0,
    DMS_LASER_D1_REGISTERED,
    DMS_LASER_D2_DEMO,
    DMS_LASER_D2_REGISTERED
} DmsLaserEdition;

/* Return NULL for an invalid edition or an unspecified list number.
   Stored 0 maps to historical list number 1, never to list index 0.
   No original VB3 save-time off-by-one logic belongs in this module. */
const char *dms_laser_name(DmsLaserEdition edition, unsigned int stored_value);
unsigned int dms_laser_entry_count(DmsLaserEdition edition);

#endif
