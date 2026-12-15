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
/* Direct restore paging of the actual robot stage-2/ship clip, and
   deferred drawing of the selected secondary explosion. */
int dms_d1_resource_secondary_preload(const DmsD1ExplosionMetadata *e,
    const DmsD1ExplosionBitmapMetadata *v, const unsigned char p[264]);
int dms_d1_resource_explosion_spawn_bitmaps(const DmsD1PigMetadata *m,
    const DmsD1ExplosionMetadata *e, const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264], int spawn);
/* Candidate contained-object dispatch and initial resource lookups.
   No RNG, allocation, future object movement or target history simulation. */
int dms_d1_resource_explosion_contents(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const unsigned char p[264], int spawn);
int dms_d1_resource_explosion_content_bitmaps(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1PowerupBitmapMetadata *v,
    const unsigned char p[264], int spawn);
/* Fixed clip 62 sound/lifetime/draw safety of finite powerup candidates
   and saved CT_POWERUP records. Paging remains an independent check. */
int dms_d1_resource_explosion_content_expiry(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1ExplosionBitmapMetadata *v,
    const DmsD1PowerupExpiryMetadata *x, const unsigned char p[264], int spawn);
int dms_d1_resource_saved_powerup_expiry(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1PowerupExpiryMetadata *x,
    const unsigned char p[264]);
/* Negative-life generic payload, direct declared weapon impact paging,
   and candidate finite child payloads. No world/target simulation. */
int dms_d1_resource_life_death(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const unsigned char p[264], unsigned int difficulty);
/* Fixed child row and direct impact prerequisite for potential saved
   Smart sources (expiry or weapon collision); no child draw/physics yet. */
unsigned int dms_d1_resource_smart_child_id(const DmsD1PigMetadata *m,
    const DmsD1LifeDeathMetadata *d, const unsigned char p[264]);
int dms_d1_resource_smart_child(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const unsigned char p[264], unsigned int difficulty);
/* NULL on success/inactive; otherwise a precise resource diagnostic.
   Initial child prerequisites, not dynamic physics or collision proof. */
const char *dms_d1_resource_smart_creation(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const DmsD1SmartChildMetadata *smart, const unsigned char p[264],
    unsigned int difficulty);
int dms_d1_resource_smart_preload(const DmsD1SmartChildMetadata *smart);
int dms_d1_resource_death_preload(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d);
int dms_d1_resource_explosion_content_death(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const DmsD1ExplosionBitmapMetadata *v,
    const DmsD1LifeDeathMetadata *d, const unsigned char p[264], int spawn,
    unsigned int difficulty);
/* Conservative snapshot envelope, without storing or rereading objects.
   Position extrema are signed-order transformed raw words. */
typedef struct DmsD1ForceLimits {
    unsigned long low[3], high[3], radius, strength;
    unsigned int targets, robots, bad_mass;
} DmsD1ForceLimits;
void dms_d1_force_limits_init(DmsD1ForceLimits *limits);
void dms_d1_force_limits_record(DmsD1ForceLimits *limits, const unsigned char p[264]);
/* Checked quick distance of three nonnegative component magnitudes. */
int dms_d1_force_quick(unsigned long x, unsigned long y, unsigned long z, unsigned long *out);
unsigned long dms_d1_force_sources(const DmsD1PigMetadata *m,
    const DmsD1LifeDeathMetadata *d, const unsigned char p[264]);
const char *dms_d1_force_row(const DmsD1ExplosionForceMetadata *f,
    const DmsD1ForceLimits *limits, unsigned int id, unsigned int difficulty);
int dms_d1_resource_explosion_content_force(const DmsD1PigMetadata *m,
    const DmsD1ContainedMetadata *c, const unsigned char p[264], int spawn,
    unsigned long force_bad);
/* Direct paging of a saved RT_POWERUP uses the saved render union,
   separately from the global declared Powerup_info loop. */
int dms_d1_resource_saved_powerup_preload(const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264]);
/* Model draw / Dead source and clip-union prerequisites of scheduled targets. */
int dms_d1_resource_explosion_target(const DmsD1PigMetadata *m,
    const unsigned char p[264], int spawn, int deletion);
int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24]);
/* Active door clock prerequisite; elapsed is the raw unsigned encoding. */
int dms_d1_door_time(unsigned long elapsed, unsigned int parts, unsigned int state);

#endif
