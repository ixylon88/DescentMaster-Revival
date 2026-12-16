#ifndef DMS_D1_RESOURCES_H
#define DMS_D1_RESOURCES_H

#include "dms_d1_pig.h"

/* One potential player firing route, not a simulation or write gate.
   Actions 0..4 primary slots, 5..9 secondary slots, 10 flare, 11
   dedicated proximity key. The caller supplies the 116-byte player
   record and difficulty. Availability is player_has_weapon's bit
   evidence (only for normal slots); FIRST_TEST is the separate
   firing branch condition, before timing/death/geometry. */
#define DMS_D1_PLAYER_OWNED       1U
#define DMS_D1_PLAYER_ENERGY      2U
#define DMS_D1_PLAYER_AMMO        4U
#define DMS_D1_PLAYER_BILL_DECLARED  1U
#define DMS_D1_PLAYER_SHOT_DECLARED  2U
#define DMS_D1_PLAYER_SHOT_PHYSICAL  4U
#define DMS_D1_PLAYER_COUNT_POSITIVE 8U
#define DMS_D1_PLAYER_WAIT_POSITIVE 16U
#define DMS_D1_PLAYER_FIRST_TEST    32U
#define DMS_D1_PLAYER_SELECTABLE    64U
typedef struct DmsD1PlayerWeaponEvidence {
    unsigned char bill, requested, constructor_row, availability, flags;
} DmsD1PlayerWeaponEvidence;
/* constructor_row is the selected index or original fallback zero
   (even if no row is declared). The fallback does NOT normalize the caller's later
   Weapon_info[laser_type].homing_flag access. */
int dms_d1_player_weapon_evidence(const DmsD1PigMetadata *m,
    const DmsD1PlayerWeaponMetadata *w, const unsigned char player[116],
    unsigned int action, unsigned int difficulty, DmsD1PlayerWeaponEvidence *out);

/* Direct picture, renderer, possible flash, first sound and positive
   Vclip play_time for a potential player action; no time/geometry,
   inventory simulation or actual firing decision. Undeclared
   requests are diagnostic failures, even when physical fallback
   is possible; action 10/11 do not draw a new cockpit picture. */
const char *dms_d1_resource_player_projectile(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1PlayerWeaponMetadata *equipment,
    const DmsD1ProjectileMetadata *projectiles, const unsigned char player[116],
    unsigned int action, unsigned int difficulty, int may_flash);
/* Separate direct global declared-row paging loop (including separately
   calculated nonzero-radius impact pages). */
int dms_d1_resource_projectile_rows_preload(const DmsD1PigMetadata *m,
    const DmsD1ProjectileMetadata *projectiles);
int dms_d1_resource_projectile_preload(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *d,
    const DmsD1ProjectileMetadata *projectiles);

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
/* Standalone direct actor diagnostics; not yet wired into write permission. */
int dms_d1_resource_saved_sprite(const DmsD1PigMetadata *m,
    const DmsD1PowerupBitmapMetadata *powerups, const DmsD1ActorMetadata *actors,
    const unsigned char p[264]);
int dms_d1_resource_saved_sprite_paging(const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264]);
int dms_d1_resource_saved_pickup_sound(const DmsD1PigMetadata *m,
    const DmsD1ActorMetadata *actors, const unsigned char p[264]);
const char *dms_d1_resource_robot_direct(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1LifeDeathMetadata *death,
    const DmsD1ProjectileMetadata *projectiles, const DmsD1ActorMetadata *actors,
    unsigned int id);
const char *dms_d1_resource_robot_drop(const DmsD1PigMetadata *m,
    const DmsD1ExplosionBitmapMetadata *v, const DmsD1ContainedMetadata *c,
    const DmsD1LifeDeathMetadata *death, const DmsD1ProjectileMetadata *projectiles,
    const DmsD1ActorMetadata *actors, const unsigned char p[264], int spawn);

/* Per-snapshot cache: initialized from one stable resource set and
   difficulty. A successfully checked robot row is not revisited. */
typedef struct DmsD1IntegratedChecks {
    unsigned long robots, death_bad;
    int morph, expiry_ok;
} DmsD1IntegratedChecks;
void dms_d1_integrated_checks_init(const DmsD1ResourceSet *s,
    unsigned int difficulty, DmsD1IntegratedChecks *checks);
const char *dms_d1_resource_robot_set(const DmsD1ResourceSet *s,
    DmsD1IntegratedChecks *checks, unsigned long mask, int morph);
const char *dms_d1_resource_integrated_contents(const DmsD1ResourceSet *s,
    DmsD1IntegratedChecks *checks, const unsigned char p[264], int spawn,
    unsigned long force_bad);
const char *dms_d1_resource_integrated_player(const DmsD1ResourceSet *s,
    const unsigned char player[116], unsigned int difficulty);

int dms_d1_resource_saved_powerup_preload(const DmsD1ExplosionBitmapMetadata *v,
    const unsigned char p[264]);
/* Model draw / Dead source and clip-union prerequisites of scheduled targets. */
int dms_d1_resource_explosion_target(const DmsD1PigMetadata *m,
    const unsigned char p[264], int spawn, int deletion);
/* Paging consumes any nonnegative signed wall clip selector, even
   on a nonanimated wall. Separate from future wall actions. */
int dms_d1_resource_wall_paging(const DmsD1WallMetadata *walls,
    const unsigned char wall[24]);

#define DMS_D1_WALL_OPEN  0U
#define DMS_D1_WALL_CLOSE 1U
#define DMS_D1_WALL_BLAST 2U
/* Diagnose a potential action (not whether the action will occur).
   Check an animated wall's defined clip, frame references, destination
   and only the sound of the selected action. Exploding blastable walls
   also require the fixed explosion resources. No geometry or state
   simulation; this is not write authorization. */
const char *dms_d1_resource_wall_action(const DmsD1PigMetadata *m,
    const DmsD1WallMetadata *walls, const DmsD1ExplosionBitmapMetadata *bitmaps,
    const unsigned char wall[24], unsigned int action);

int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24]);
/* Active door clock prerequisite; elapsed is the raw unsigned encoding. */
int dms_d1_door_time(unsigned long elapsed, unsigned int parts, unsigned int state);

#endif
