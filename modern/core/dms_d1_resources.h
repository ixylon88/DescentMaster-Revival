#ifndef DMS_D1_RESOURCES_H
#define DMS_D1_RESOURCES_H

#include "dms_d1_pig.h"

/* Selected save references to independently read DOS Registered PIG metadata. */
int dms_d1_resource_object(const DmsD1PigMetadata *m, const unsigned char p[264]);
/* Draw prerequisites for scheduled explosion stages of a saved polygon target. */
int dms_d1_resource_explosion_target(const DmsD1PigMetadata *m,
    const unsigned char p[264], int spawn, int deletion);
int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24]);
/* Active door clock prerequisite; elapsed is the raw unsigned encoding. */
int dms_d1_door_time(unsigned long elapsed, unsigned int parts, unsigned int state);

#endif
