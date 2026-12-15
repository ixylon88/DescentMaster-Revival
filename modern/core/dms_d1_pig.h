#ifndef DMS_D1_PIG_H
#define DMS_D1_PIG_H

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
    /* 0 = absent/undeclared; otherwise target ID + 1 (1..85). */
    unsigned char model_dying[85], model_dead[85];
} DmsD1PigMetadata;

/* Return nonzero on a bounded metadata read; no writes. */
int dms_d1_pig_metadata(const char *path, DmsD1PigMetadata *out);

#endif
