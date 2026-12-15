#ifndef DMS_D1_RESOURCES_H
#define DMS_D1_RESOURCES_H

#include "dms_d1_pig.h"

/* Selected save references to independently read DOS Registered PIG metadata. */
int dms_d1_resource_object(const DmsD1PigMetadata *m, const unsigned char p[264]);
/* Physical Robot_info access in the scheduled secondary explosion. */
int dms_d1_resource_explosion_spawn_index(const unsigned char p[264], int spawn);
/* Actual sound and clip references of a scheduled spawn, not deletion. */
int dms_d1_resource_explosion_spawn_sound(const DmsD1ExplosionMetadata *e,
    const unsigned char p[264], int spawn);
int dms_d1_resource_explosion_spawn_vclip(const DmsD1PigMetadata *m,
    const DmsD1ExplosionMetadata *e, const unsigned char p[264], int spawn);
/* Model draw / Dead source and clip-union prerequisites of scheduled targets. */
int dms_d1_resource_explosion_target(const DmsD1PigMetadata *m,
    const unsigned char p[264], int spawn, int deletion);
int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24]);
/* Active door clock prerequisite; elapsed is the raw unsigned encoding. */
int dms_d1_door_time(unsigned long elapsed, unsigned int parts, unsigned int state);

#endif
