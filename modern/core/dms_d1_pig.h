#ifndef DMS_D1_PIG_H
#define DMS_D1_PIG_H

/* DOS Registered PIG metadata only, not a complete resource validator. */
typedef struct DmsD1PigMetadata {
    unsigned int textures, robots, weapons, powerups, models;
    unsigned char vclip_frames[70], wall_frames[30], homing[30];
    unsigned char boss_flags[30]; /* raw active robot metadata */
    unsigned char robot_joint_min[30], model_submodels[85];
    unsigned char vclip_positive_time[70]; /* defined clips with signed frame_time > 0 */
    unsigned char vclip_positive_play[70]; /* defined clips with signed play_time > 0 */
    unsigned char weapon_vclip[30]; /* raw signed-byte encodings for declared weapons */
} DmsD1PigMetadata;

/* Return nonzero on a bounded metadata read; no writes. */
int dms_d1_pig_metadata(const char *path, DmsD1PigMetadata *out);

#endif
