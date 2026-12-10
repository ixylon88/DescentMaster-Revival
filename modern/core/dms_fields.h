#ifndef DMS_FIELDS_H
#define DMS_FIELDS_H

#include "dms_format.h"

/* Read-only DGSS v7/v22 player summary; no disk writes or game assets. */
#define DMS_MAX_WEAPONS 10U
#define DMS_D1_WEAPONS 5U
#define DMS_D2_WEAPONS 10U
/* D2's Super Laser is a laser_level upgrade, not a separate owned gun. */
#define DMS_D2_SUPER_LASER_SLOT 5U

/* The actual on-disk ammo is an unsigned 16-bit raw value.
   Game HUD shots are derived with a 16.16 multiplier, not stored.
   Normal gameplay limits are 784 (D1) and 1568 (D2), or 3136 in
   D2 when the Ammo Rack possession flag doubles the carrying capacity.
   The editor accepts all u16 raw values, but warns above the
   format-and-equipment-specific pickup maximum. */
#define DMS_D1_VULCAN_RAW_MAX 784U
#define DMS_D2_VULCAN_RAW_MAX 1568U

/* Show what the original D1 (signed) or D2 (unsigned) HUD arithmetic
   computes, including its 32-bit wraparound for large raw values.
   The warning respects the D2 Ammo Rack flag in player_flags.
   D1's 0x80 radar bit must NOT act as an ammo rack.
   No runtime/compiler-dependent signed-overflow conversions are used. */
int dms_vulcan_game_display(DmsFormatKind format, unsigned long raw_ammo,
                            unsigned long player_flags,
                            long *game_shots, int *above_normal_max);

/* These are the shared player flags from the released game headers. */
#define DMS_FLAG_INVULNERABLE 1UL
#define DMS_FLAG_BLUE_KEY 2UL
#define DMS_FLAG_RED_KEY 4UL
#define DMS_FLAG_GOLD_KEY 8UL
#define DMS_FLAG_FULL_MAP 64UL
#define DMS_FLAG_QUAD_LASERS 1024UL
#define DMS_FLAG_CLOAKED 2048UL
/* Descent II only; bit 128 means radar-enemies in Descent I. */
#define DMS_D2_FLAG_AMMO_RACK 128UL
#define DMS_D2_FLAG_CONVERTER 256UL
#define DMS_D2_FLAG_AFTERBURNER 4096UL
#define DMS_D2_FLAG_HEADLIGHT 8192UL
#define DMS_D2_FLAG_HEADLIGHT_ON 16384UL

/* One source-derived capacity policy shared by both ammo previews and
   Game max buttons. secondary=0 supports only Vulcan/Gauss (slot 1).
   secondary=1 supports the 5 D1 or 10 D2 missile indices. D2's
   Ammo Rack doubles the pickup cap; no saved value is ever clamped. */
int dms_ammo_game_max(DmsFormatKind format, unsigned long player_flags,
                      int secondary, unsigned int slot,
                      unsigned int *max_ammo);

/* D2's original GAUGES.C formats the bomb count into char txt[5]
   with "B:%02d". Only values 0..99 fit. Both bomb types, Proximity
   (slot 2) and Smart Mine (slot 7), use this dedicated counter.
   The protective limit does NOT apply to D1 or other D2 ammo slots. */
#define DMS_D2_BOMB_SAFE_MAX 99U
int dms_is_d2_bomb_slot(DmsFormatKind format, unsigned int slot);
int dms_ammo_value_safe_for_save(DmsFormatKind format, unsigned int slot,
                                 unsigned long raw_ammo);

/* Side-effect-free value for Game max / Type max action.
   Type max uses 65535 (u16), EXCEPT D2 bombs which safely stop at 99.
   Caller owns grouping; no ownership bits or files are changed. */
int dms_ammo_preset_value(DmsFormatKind format, unsigned long player_flags,
                          int secondary, unsigned int slot, int type_max,
                          unsigned int *raw_value);
/* Only stable inventory/ownership bits may be toggled by the first
   inventory editor. Cloak/invulnerability have separate expiration
   timestamps; D2 HEADLIGHT_ON is a distinct preserved state bit. */
#define DMS_INVENTORY_D1_EDITABLE_MASK (DMS_FLAG_BLUE_KEY | \
    DMS_FLAG_RED_KEY | DMS_FLAG_GOLD_KEY | DMS_FLAG_FULL_MAP | \
    DMS_FLAG_QUAD_LASERS)
#define DMS_INVENTORY_D2_EDITABLE_MASK (DMS_INVENTORY_D1_EDITABLE_MASK | \
    DMS_D2_FLAG_AMMO_RACK | DMS_D2_FLAG_CONVERTER | \
    DMS_D2_FLAG_AFTERBURNER | DMS_D2_FLAG_HEADLIGHT)
typedef enum DmsFieldsStatus {
    DMS_FIELDS_OK = 0,
    DMS_FIELDS_INVALID_ARGUMENT,
    DMS_FIELDS_UNSUPPORTED_FORMAT,
    DMS_FIELDS_TOO_SHORT,
    DMS_FIELDS_IO_ERROR,
    DMS_FIELDS_CHANGED_DURING_READ,
    DMS_FIELDS_VALUE_OUT_OF_RANGE,
    DMS_FIELDS_INVALID_FIXED_VALUE,
    DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
    DMS_FIELDS_INVALID_AMMUNITION,
    DMS_FIELDS_UNSAFE_INVENTORY_SELECTION,
    DMS_FIELDS_INVALID_EFFECT_EDIT,
    DMS_FIELDS_INVALID_LASER_LEVEL
} DmsFieldsStatus;

/* Hints rather than claims: DGSS magic/version do not encode edition.
   D1 v7 is found in the non-SHAREWARE writer; D2 demo uses 'd2demo';
   the registered 900-segment D2 footer has a distinct layout. */
typedef enum DmsSaveEditionHint {
    DMS_SAVE_EDITION_UNKNOWN = 0,
    DMS_SAVE_EDITION_D1_REGISTERED_STYLE,
    DMS_SAVE_EDITION_D2_DEMO_MISSION,
    DMS_SAVE_EDITION_D2_REGISTERED_FOOTER
} DmsSaveEditionHint;

typedef struct DmsSaveFields {
    DmsFormatKind format;
    char description[21];
    char mission[10];
    long current_level;
    unsigned int lives;
    double energy;
    double shields;
    long energy_raw;       /* Exact signed 16.16 stored bits. */
    long shields_raw;

    /* Player struct, different fixed layout in D1 and D2. */
    char callsign[10];
    unsigned long player_flags;
    long game_time_raw;      /* GameTime fix immediately before the player. */
    long cloak_time_raw;     /* Effect starting timestamp, signed 16.16. */
    long invulnerable_time_raw;
    unsigned int weapon_count;
    unsigned int laser_level;    /* Exact stored byte; never normalize. */
    unsigned int primary_weapon_flags;
    unsigned int secondary_weapon_flags;
    unsigned int primary_ammo[DMS_MAX_WEAPONS];
    unsigned int secondary_ammo[DMS_MAX_WEAPONS];
    long score;
    double time_level_seconds;    /* Original signed 16.16 fixed point. */
    double time_total_seconds;
    unsigned int hours_level;
    unsigned int hours_total;
    int player_level;

    /* Immediately after the serialized player structure in DGSS saves.
       Values remain unmodified, including an unknown weapon slot. */
    unsigned int selected_primary_weapon;
    unsigned int selected_secondary_weapon;
    long difficulty_level;
    long cheats_enabled;
    long game_turbo_mode;        /* Only stored by D1; zero for D2. */

    /* Optional D2 registered-format footer, not part of the player block. */
    int has_d2_charge_data;
    long afterburner_charge_raw;  /* Signed 16.16; never clamped. */
    long omega_charge_raw;        /* Signed 16.16; never clamped. */
} DmsSaveFields;

/* A single byte patch plan, without any file writes. Before/after values
   are checked again by the Win32 copy writer during streaming. */
typedef struct DmsLivesPatch {
    long file_offset;
    unsigned char original_value;
    unsigned char new_value;
} DmsLivesPatch;

DmsFieldsStatus dms_prepare_lives_patch(const char *source_path,
                                        unsigned int requested_lives,
                                        DmsLivesPatch *patch);

/* One shared byte-level plan for stats, inventory, weapon ownership
   and ammunition. Worst D2 case: 9 ship bytes + 2 primary mask +
   2 secondary mask + 2 Vulcan ammo + 20 secondary ammo +
   4 player flags = 39. Unchanged bytes are
   omitted; no source file is opened for writing by the C89 planner. */
#define DMS_MAX_STATS_PATCH_BYTES (11U + 2U + 2U + 2U * DMS_MAX_WEAPONS + 4U + 8U + 1U)
typedef struct DmsBytePatch {
    long file_offset;
    unsigned char original_value;
    unsigned char new_value;
} DmsBytePatch;

typedef struct DmsStatsPatch {
    unsigned int count;
    DmsBytePatch bytes[DMS_MAX_STATS_PATCH_BYTES];
    long energy_raw;
    long shields_raw;
    unsigned int lives;
    unsigned int primary_weapon_flags;
    int primary_weapon_flags_requested;
    unsigned int secondary_weapon_flags;
    int secondary_weapon_flags_requested;
    unsigned long player_flags;
    int player_flags_requested;
    int laser_level_requested;
    unsigned int requested_laser_level;
    int timed_effects_requested;
    long requested_cloak_time_raw;
    long requested_invulnerable_time_raw;
    int ammunition_requested;
    unsigned int vulcan_ammo;
    unsigned int secondary_ammo[DMS_MAX_WEAPONS];
} DmsStatsPatch;

DmsFieldsStatus dms_prepare_stats_patch(const char *source_path,
                                        unsigned int requested_lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        DmsStatsPatch *patch);

/* Extends the same verified copy plan with the original primary-weapon
   ownership mask (D1 u8, D2 u16). Unknown bits must be preserved.
   Current selected weapon and the Laser bit cannot be deselected. */
DmsFieldsStatus dms_prepare_primary_weapon_patch(
                                        const char *source_path,
                                        unsigned int requested_lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        unsigned int selected_flags,
                                        DmsStatsPatch *patch);

/* Extends the same bounded byte plan with the *raw on-disk* u16 ammo
   counts: one shared Vulcan/Gauss reserve and 5 (D1) or 10 (D2)
   secondary missile counts, independent weapon ownership and approved
   persistent inventory bits. All other player flags, timed-effect bits,
   non-Vulcan primary ammo and unknown mask bits are preserved. Do not invent
   per-game ammo capacities or zero ammo when a weapon is absent. */
DmsFieldsStatus dms_prepare_ammunition_patch(
                                        const char *source_path,
                                        unsigned int requested_lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        unsigned int selected_primary_flags,
                                        unsigned int selected_secondary_flags,
                                        unsigned long selected_player_flags,
                                        unsigned long vulcan_ammo,
                                        const unsigned long secondary_ammo[DMS_MAX_WEAPONS],
                                        DmsStatsPatch *patch);

/* Original POWERUP.C starts both effects at GameTime; GAME.C expires
   each at 30 seconds. Keep is byte-exact; Off clears only its flag;
   Renew30 sets flag and its start timestamp to the saved GameTime.
   Never edit a future/abnormal saved timer unless explicitly requested. */
#define DMS_EFFECT_KEEP 0U
#define DMS_EFFECT_OFF 1U
#define DMS_EFFECT_RENEW_30 2U

typedef struct DmsTimedEffectEdits {
    unsigned int invulnerable;
    unsigned int cloaked;
} DmsTimedEffectEdits;

/* Returns zero if the timestamp would misrepresent a remaining duration.
   A caller separately checks the corresponding player flag. */
int dms_effect_remaining_seconds(long game_time_raw, long effect_start_raw,
                                 unsigned int *seconds_remaining);

/* Extend an existing ammunition/ownership plan, not a second writer.
   Only the two defined effect modes may change timed bits or timestamps.
   The routine checks the original source bytes again before adding changes. */
DmsFieldsStatus dms_extend_timed_effect_patch(
                                    const char *source_path,
                                    const DmsTimedEffectEdits *effects,
                                    DmsStatsPatch *patch);

/* Raw player.laser_level is a single unsigned byte at player+42 for
   both D1 and D2. Extend the same sorted source-verified byte plan.
   Accept 0..255 exactly, including unusual projectile/laser IDs.
   This does NOT change the separately saved active primary weapon. */
DmsFieldsStatus dms_extend_laser_level_patch(
                                    const char *source_path,
                                    unsigned int raw_laser_level,
                                    DmsStatsPatch *patch);

DmsFieldsStatus dms_read_save_fields(const char *file_name,
                                     DmsSaveFields *fields);
DmsSaveEditionHint dms_infer_save_edition(const DmsSaveFields *fields);
const char *dms_fields_status_text(DmsFieldsStatus status);

#endif
