#ifndef DMS_D1_PIG_H
#define DMS_D1_PIG_H

#include "dms_read_access.h"

/* Caller-specific capacity proofs for the polygon texture override. */
#define DMS_D1_OVERRIDE_PARTS 1U
#define DMS_D1_OVERRIDE_WHOLE 2U

/* DOS Registered PIG metadata only, not a complete resource validator. */
typedef struct DmsD1PigMetadata {
    unsigned int textures, robots, weapons, powerups, models;
    unsigned char vclip_frames[70], wall_frames[30], homing[30];
    unsigned char boss_flags[30]; /* raw active robot metadata */
    unsigned char robot_joint_min[30], model_submodels[85];
    unsigned char vclip_positive_time[70]; /* defined clips with signed frame_time > 0 */
    unsigned char vclip_play_time[70][4]; /* raw little-endian signed play_time */
    unsigned char weapon_vclip[30]; /* raw signed-byte encodings for declared weapons */
    unsigned char wall_play_time[30][4]; /* raw little-endian signed play_time */
    unsigned char model_override_modes[85]; /* flags above; zero for undeclared models */
    unsigned char weapon_inner_model[30]; /* raw signed byte; zero for undeclared weapons */
    /* 0 = absent/unused; 1..85 = target ID + 1. */
    unsigned char model_dying[85];
    /* For all physical Dead source slots: 0 = -1, 1..85 = raw
       value + 1, 255 = another present value. Declared source
       slots still require actual declared model targets. */
    unsigned char model_dead[85];
} DmsD1PigMetadata;

/* Optional consumer-specific extension; the existing metadata ABI stays
   unchanged for earlier diagnostic readers. */
typedef struct DmsD1ExplosionMetadata {
    /* Resolved stage-2 clip (0..69, 255 outside physical array).
       The signed negative selector maps to the default clip 2. */
    unsigned char robot_exp2_vclip[30], player_exp_vclip;
    /* Signed negative sound is silent; otherwise both mapping modes
       must fit the physical arrays. Includes undeclared robot slots. */
    unsigned char robot_exp2_sound_ok[30];
} DmsD1ExplosionMetadata;

/* Consumer-specific frame predicates; preserve both earlier metadata ABIs.
   Paging uses the raw nonnegative robot stage-2 selector, independently
   of play_time. Drawing uses the selected clip and its VF_ROD flag. */
typedef struct DmsD1ExplosionBitmapMetadata {
    unsigned char robot_exp2_pages[30], vclip_pages_ok[70], vclip_draw_ok[70];
} DmsD1ExplosionBitmapMetadata;

/* Secondary contained-object producer. Raw signed robot fields in disk
   order (id, count, probability, type); invalid selectors encode as 255.
   The radius model comes from the physical ObjId[OBJ_ROBOT] path. */
typedef struct DmsD1ContainedMetadata {
    unsigned char robot_contents[30][4], powerup_vclip[29], radius_model;
} DmsD1ContainedMetadata;

/* Powerup draw ignores VF_ROD. The global level paging loop instead
   visits every nonnegative selector of a declared powerup, regardless
   of whether it is instantiated. Preserve earlier metadata ABIs. */
typedef struct DmsD1PowerupBitmapMetadata {
    unsigned char vclip_blob_ok[70], declared_pages_ok;
} DmsD1PowerupBitmapMetadata;

/* The fixed disappearance Vclip uses a signed logical sound ID.
   Its sound predicate is separate from unconditional paging. */
typedef struct DmsD1PowerupExpiryMetadata {
    unsigned char disappearance_sound_ok;
} DmsD1PowerupExpiryMetadata;

/* Physical weapon rows consumed by negative-life routing. Impact:
   0 = zero radius; 1..70 = clip ID + 1; 71 = signed negative
   selector; 255 = other out-of-range positive selector. Strength
   bits mark the five signed positive difficulty-specific strengths. */
typedef struct DmsD1LifeDeathMetadata {
    unsigned char impact[30], positive_strength[30], sound_ok;
} DmsD1LifeDeathMetadata;

/* Optional summary of only the two fixed Smart child rows (19,29).
   No old metadata ABI changes. All raw multibyte fields are LE. */
/* Shared visual row layout; physics_ok is reserved for Smart children. */
typedef struct DmsD1SmartChildRow {
    unsigned char render, model, flash, wall, bitmap[2], picture[2], life[4];
    unsigned char sound_ok, flash_size_ok, shape_ok, physics_ok, paging_ok;
} DmsD1SmartChildRow;
typedef struct DmsD1SmartChildMetadata {
    DmsD1SmartChildRow row[2];
} DmsD1SmartChildMetadata;

/* All declared weapon row summaries (unused rows remain zero).
   Reuse the Smart visual layout; the physics mask is zero here.
   Picture paging is also tracked separately for the cockpit. */
typedef struct DmsD1ProjectileMetadata {
    DmsD1SmartChildRow row[30];
    unsigned char picture_ok[30];
} DmsD1ProjectileMetadata;

/* Optional physical Wclip summaries. The count is sparse; a -1 frame
   count has no paging iterations, but cannot animate a door or wall.
   All declared texture destinations already pass the shared bitmap
   validation, so these predicates need only check the texture IDs.
   Frame writes additionally exclude zero for secondary textures. */
typedef struct DmsD1WallClipRow {
    unsigned char paging_ok, frame_write_ok, open_sound_ok, close_sound_ok, explodes;
} DmsD1WallClipRow;
typedef struct DmsD1WallMetadata {
    DmsD1WallClipRow row[30];
    unsigned char explosion_sound_ok, badass_sound_ok;
} DmsD1WallMetadata;

int dms_d1_pig_metadata_with_walls(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionBitmapMetadata *bitmaps, DmsD1WallMetadata *walls);

/* Direct actor consumers, independently of the saved render union.
   Robot clip selectors: 0..69, 254 = negative (default 2 on death,
   no paging), 255 = invalid positive. Weapon selector stays signed LE. */
typedef struct DmsD1RobotResourceRow {
    unsigned char model, exp1, exp2, hit_sound_ok, death_sound_ok, weapon[2];
} DmsD1RobotResourceRow;
typedef struct DmsD1ActorMetadata {
    unsigned char vclip_rod_ok[70], pickup_sound_ok[29];
    DmsD1RobotResourceRow robot[30];
} DmsD1ActorMetadata;

int dms_d1_pig_metadata_with_actors(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionBitmapMetadata *bitmaps, DmsD1ContainedMetadata *contained,
    DmsD1PowerupBitmapMetadata *powerups, DmsD1LifeDeathMetadata *death,
    DmsD1ProjectileMetadata *projectiles, DmsD1ActorMetadata *actors);

/* Physical weapon force inputs already consumed by the death pass.
   Keep all difficulties and raw signed little-endian values. */
typedef struct DmsD1ExplosionForceMetadata {
    unsigned char strength[30][5][4], radius[30][4];
} DmsD1ExplosionForceMetadata;

/* Physical weapon rows used by player selection and firing. Signed
   byte cost/count encodings and raw little-endian signed 16.16 fields.
   Kept separate from the earlier resource metadata ABI. */
typedef struct DmsD1PlayerWeaponRow {
    unsigned char count, ammo, energy[4], wait[4];
} DmsD1PlayerWeaponRow;
typedef struct DmsD1PlayerWeaponMetadata {
    DmsD1PlayerWeaponRow row[30];
} DmsD1PlayerWeaponMetadata;
int dms_d1_pig_metadata_with_player_weapons(const char *path,
    DmsD1PigMetadata *out, DmsD1PlayerWeaponMetadata *weapons);

int dms_d1_pig_metadata_with_projectiles(const char *path,
    DmsD1PigMetadata *out, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1LifeDeathMetadata *death, DmsD1PlayerWeaponMetadata *equipment,
    DmsD1ProjectileMetadata *projectiles);

/* All already established resource summaries, plus the fixed
   morphing Vclip sound. One PIG open/read, no duplicate table loads.
   Keep the old public metadata layouts and entry points intact. */
/* Only declared Robot_info rows can be selected here. The original
   radius rule uses nonzero, not just attack_type == 1. */
typedef struct DmsD1FviMetadata {
    unsigned char attack_type[30];
    unsigned char weapon_thrust_nonzero[30]; /* declared rows only */
    unsigned char weapon_speed[30][5][4]; /* signed raw LE, by difficulty */
} DmsD1FviMetadata;

typedef struct DmsD1ResourceSet {
    DmsD1PigMetadata basic;
    DmsD1ExplosionMetadata explosion;
    DmsD1ExplosionBitmapMetadata bitmaps;
    DmsD1ContainedMetadata contained;
    DmsD1PowerupBitmapMetadata powerups;
    DmsD1PowerupExpiryMetadata expiry;
    DmsD1LifeDeathMetadata death;
    DmsD1SmartChildMetadata smart;
    DmsD1ExplosionForceMetadata force;
    DmsD1PlayerWeaponMetadata equipment;
    DmsD1ProjectileMetadata projectiles;
    DmsD1WallMetadata walls;
    DmsD1ActorMetadata actors;
    unsigned char morph_sound_ok;
    DmsD1FviMetadata fvi;
} DmsD1ResourceSet;

int dms_d1_pig_resource_set(const char *path, DmsD1ResourceSet *set);
/* Same earlier non-integrated summaries plus the FVI selector, one read. */
int dms_d1_pig_snapshot_set(const char *path, DmsD1ResourceSet *set);

/* Return nonzero on a bounded metadata read; no writes. */
int dms_d1_pig_metadata(const char *path, DmsD1PigMetadata *out);
int dms_d1_pig_metadata_with_explosion(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion);

int dms_d1_pig_metadata_with_explosion_bitmaps(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps);
int dms_d1_pig_metadata_with_contained(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained);
int dms_d1_pig_metadata_with_powerup_bitmaps(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups);

int dms_d1_pig_metadata_with_powerup_expiry(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry);

int dms_d1_pig_metadata_with_life_death(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death);

int dms_d1_pig_metadata_with_smart_children(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1SmartChildMetadata *smart);

int dms_d1_pig_metadata_with_explosion_force(const char *path, DmsD1PigMetadata *out,
    DmsD1ExplosionMetadata *explosion, DmsD1ExplosionBitmapMetadata *bitmaps,
    DmsD1ContainedMetadata *contained, DmsD1PowerupBitmapMetadata *powerups,
    DmsD1PowerupExpiryMetadata *expiry, DmsD1LifeDeathMetadata *death,
    DmsD1SmartChildMetadata *smart, DmsD1ExplosionForceMetadata *force);

int dms_d1_pig_resource_set_access(const char *path, DmsD1ResourceSet *set, DmsReadAccess *access);

#endif
