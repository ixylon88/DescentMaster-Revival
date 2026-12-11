#include "dms_fields.h"
#include "dms_fixed16.h"

#include <stdio.h>
#include <string.h>

/* All offsets are zero-based, relative to the start of a DGSS file. */
#define DMS_DESCRIPTION_OFFSET 0x0008L
#define DMS_DESCRIPTION_LENGTH 20U
#define DMS_MISSION_LENGTH 9U

#define DMS_D1_MISSION_OFFSET 0x13A8L
#define DMS_D1_LEVEL_OFFSET   0x13B1L
/* Player begins after the 9-byte mission, 2 levels and game time. */
#define DMS_D1_PLAYER_OFFSET  0x13BDL
#define DMS_D2_PLAYER_OFFSET  0x16BDL
/* End at the two stored 8-bit hour counters. D2 trailing padding is ignored. */
#define DMS_D1_PLAYER_BYTES 116U
#define DMS_D2_PLAYER_BYTES 142U

/* Registered D1 v7 reference saves use a packed 116-byte player record.
   D2 v22 uses the existing 144-byte record. The saved settings follow
   immediately: two weapon bytes, difficulty and cheats; D1 adds turbo. */
#define DMS_D1_PLAYER_DISK_SIZE 116L
#define DMS_D2_PLAYER_DISK_SIZE 144L
#define DMS_D1_SETTING_BYTES 14U
#define DMS_D2_SETTING_BYTES 10U

/* Registered D2 v22 footer, in exact original save order:
   afterburner fix(4), two ubyte[10] previous-super arrays (20),
   flash and palette state (5 * i32 = 20), light-subtracted[900],
   First_secret_visit i32(4), omega fix(4).
   Shareware can use MAX_SEGMENTS=800 and is deliberately not decoded. */
#define DMS_D2_REGISTERED_LIGHT_BYTES 900L
#define DMS_D2_SUPER_FLAGS_BYTES 20U
#define DMS_D2_CHARGE_FOOTER_BYTES     (4L + (long)DMS_D2_SUPER_FLAGS_BYTES + 20L +      DMS_D2_REGISTERED_LIGHT_BYTES + 4L + 4L)

#define DMS_D2_MISSION_OFFSET 0x16A8L
#define DMS_D2_LEVEL_OFFSET   0x16B1L

static int read_at(FILE *input, long offset, unsigned char *buffer,
                   size_t length)
{
    if (fseek(input, offset, SEEK_SET) != 0) {
        return 0;
    }
    return fread(buffer, 1U, length, input) == length;
}

static unsigned long read_unsigned_le32(const unsigned char bytes[4])
{
    return (unsigned long)bytes[0]
         | ((unsigned long)bytes[1] << 8)
         | ((unsigned long)bytes[2] << 16)
         | ((unsigned long)bytes[3] << 24);
}

/* Do not cast out-of-range unsigned long to signed long: that is
   implementation-defined, especially on historical 16-bit compilers. */
static long read_signed_le32(const unsigned char bytes[4])
{
    unsigned long raw = read_unsigned_le32(bytes);

    if ((raw & 0x80000000UL) != 0UL) {
        return -1L - (long)((~raw) & 0x7FFFFFFFUL);
    }
    return (long)raw;
}

static void copy_display_text(char *destination, const unsigned char *bytes,
                              unsigned int count)
{
    unsigned int index;

    for (index = 0U; index < count; ++index) {
        unsigned char value = bytes[index];
        if (value == 0U) {
            break;
        }
        destination[index] = (char)((value >= 32U && value <= 126U) ?
                                    value : '.');
    }
    destination[index] = '\0';
}

static unsigned int read_unsigned_le16(const unsigned char bytes[2])
{
    return (unsigned int)bytes[0] | ((unsigned int)bytes[1] << 8);
}

/* Original D1/D2 WEAPON.C Secondary_ammo_max and Primary_ammo_max.
   Only the first five secondary slots are available in Descent I.
   D2's Ammo Rack doubles the pickup limits; D1 bit 0x80 is radar,
   never an ammo rack. The stored u16 values are not changed here. */
int dms_ammo_game_max(DmsFormatKind format, unsigned long player_flags,
                      int secondary, unsigned int slot,
                      unsigned int *max_ammo)
{
    static const unsigned int secondary_max[DMS_MAX_WEAPONS] = {
        20U, 10U, 10U, 5U, 5U, 20U, 20U, 15U, 10U, 10U
    };
    unsigned int count;
    unsigned int maximum;

    if (max_ammo == NULL) {
        return 0;
    }
    if (format == DMS_FORMAT_DESCENT1_SAVE) {
        count = DMS_D1_WEAPONS;
    } else if (format == DMS_FORMAT_DESCENT2_SAVE) {
        count = DMS_D2_WEAPONS;
    } else {
        return 0;
    }
    if (secondary) {
        if (slot >= count) {
            return 0;
        }
        maximum = secondary_max[slot];
    } else {
        if (slot != 1U) {
            return 0;
        }
        maximum = format == DMS_FORMAT_DESCENT1_SAVE
                ? DMS_D1_VULCAN_RAW_MAX : DMS_D2_VULCAN_RAW_MAX;
    }
    if (format == DMS_FORMAT_DESCENT2_SAVE &&
        (player_flags & DMS_D2_FLAG_AMMO_RACK) != 0UL) {
        maximum *= 2U;
    }

    *max_ammo = maximum;
    return 1;
}

int dms_is_d2_bomb_slot(DmsFormatKind format, unsigned int slot)
{
    return format == DMS_FORMAT_DESCENT2_SAVE &&
           (slot == 2U || slot == 7U);
}

/* The original D2 bomb HUD uses a 5-byte buffer for "B:" + two
   decimal digits + the terminating NUL. Keep legacy saves readable,
   but never create an unsafe value via our shared save planner. */
int dms_ammo_value_safe_for_save(DmsFormatKind format, unsigned int slot,
                                 unsigned long raw_ammo)
{
    return raw_ammo <= 65535UL &&
           (!dms_is_d2_bomb_slot(format, slot) ||
            raw_ammo <= DMS_D2_BOMB_SAFE_MAX);
}

/* The UI owns grouping; this helper supplies a validated raw value
   without file I/O, side effects or implicit possession changes.
   D2 bomb Type max is the safe maximum, not the u16 maximum. */
int dms_ammo_preset_value(DmsFormatKind format, unsigned long player_flags,
                          int secondary, unsigned int slot, int type_max,
                          unsigned int *raw_value)
{
    unsigned int capacity;

    if (raw_value == NULL ||
        !dms_ammo_game_max(format, player_flags, secondary, slot,
                           &capacity)) {
        return 0;
    }
    *raw_value = type_max
               ? (secondary && dms_is_d2_bomb_slot(format, slot)
                  ? DMS_D2_BOMB_SAFE_MAX : 65535U)
               : capacity;
    return 1;
}

/* Exact original HUD arithmetic:
   D1 WEAPON.H: VULCAN_AMMO_SCALE = 0x198300/2 (signed fix),
   D2 WEAPON.H: VULCAN_AMMO_SCALE = 0xCC163 (unsigned use).
   The multiplication is effectively modulo 2^32. D1 interprets its
   result as signed 16.16; D2 interprets it as unsigned 16.16.
   Explicit bitwise arithmetic avoids undefined signed overflow and
   matches both 32-bit Windows targets and 64-bit C89 test hosts. */
int dms_vulcan_game_display(DmsFormatKind format, unsigned long raw_ammo,
                            unsigned long player_flags,
                            long *game_shots, int *above_normal_max)
{
    unsigned long scale;
    unsigned long product;
    unsigned int normal_max;

    if (game_shots == NULL || above_normal_max == NULL ||
        raw_ammo > 65535UL) {
        return 0;
    }
    if (!dms_ammo_game_max(format, player_flags, 0, 1U,
                           &normal_max)) {
        return 0;
    }
    scale = format == DMS_FORMAT_DESCENT1_SAVE
          ? 0x198300UL / 2UL : 0xCC163UL;

    product = (raw_ammo * scale) & 0xFFFFFFFFUL;
    if (format == DMS_FORMAT_DESCENT1_SAVE &&
        (product & 0x80000000UL) != 0UL) {
        /* Arithmetic right-shift of a negative signed fix. */
        *game_shots = -1L -
                      (long)(((~product) & 0xFFFFFFFFUL) / 65536UL);
    } else {
        *game_shots = (long)(product / 65536UL);
    }
    *above_normal_max = raw_ammo > (unsigned long)normal_max;
    return 1;
}

/* From PLAYER.H in the released D1 v1.5 and D2 source trees.
   All offsets are relative to the start of the player block.
   Never interpret player layouts by casting disk bytes to a C struct. */
static void decode_player(const unsigned char *data, DmsFormatKind kind,
                          DmsSaveFields *fields)
{
    unsigned int index;
    unsigned int ammo_offset;
    unsigned int stats_offset;
    int descent2 = (kind == DMS_FORMAT_DESCENT2_SAVE);

    copy_display_text(fields->callsign, data, 9U);
    fields->player_flags = read_unsigned_le32(data + 28U);
    fields->player_level = data[41] < 128U ? (int)data[41] : (int)data[41] - 256;
    fields->laser_level = (unsigned int)data[42];
    fields->weapon_count = descent2 ? DMS_D2_WEAPONS : DMS_D1_WEAPONS;

    /* D1 has two u8 weapon masks, D2 has two u16 weapon masks. */
    if (descent2) {
        fields->primary_weapon_flags = read_unsigned_le16(data + 46U);
        fields->secondary_weapon_flags = read_unsigned_le16(data + 48U);
        ammo_offset = 50U;
        stats_offset = 92U;
    } else {
        fields->primary_weapon_flags = (unsigned int)data[46];
        fields->secondary_weapon_flags = (unsigned int)data[47];
        ammo_offset = 48U;
        stats_offset = 68U;
    }

    for (index = 0U; index < fields->weapon_count; ++index) {
        fields->primary_ammo[index] =
            read_unsigned_le16(data + ammo_offset + index * 2U);
        fields->secondary_ammo[index] =
            read_unsigned_le16(data + ammo_offset +
                               fields->weapon_count * 2U + index * 2U);
    }

    fields->score = read_signed_le32(data + stats_offset + 4U);
    fields->time_level_seconds =
        (double)read_signed_le32(data + stats_offset + 8U) / 65536.0;
    fields->time_total_seconds =
        (double)read_signed_le32(data + stats_offset + 12U) / 65536.0;
    fields->cloak_time_raw = read_signed_le32(data + stats_offset + 16U);
    fields->invulnerable_time_raw =
        read_signed_le32(data + stats_offset + 20U);

    /* Packed D1 has 22 bytes after the cloak/invul timers before the
       hour counters. D2 retains its existing independently derived offsets. */
    fields->hours_level = (unsigned int)data[descent2 ? 140U : 114U];
    fields->hours_total = (unsigned int)data[descent2 ? 141U : 115U];

    fields->energy_raw = read_signed_le32(data + 32U);
    fields->shields_raw = read_signed_le32(data + 36U);
    fields->energy = (double)fields->energy_raw / 65536.0;
    fields->shields = (double)fields->shields_raw / 65536.0;
    fields->lives = (unsigned int)data[40];
}

/* Only decode the charge footer when its registered-format layout
   is independently recognizable. A corrupt or variant-specific footer
   must not produce plausible but false charge levels. The core never
   changes a save file or interprets random file endings as valid values. */
static void decode_d2_registered_charges(FILE *input, long file_length,
                                          long settings_end, DmsSaveFields *fields)
{
    long start;
    unsigned int i;
    unsigned char fixed_values[12];
    unsigned char super_flags[DMS_D2_SUPER_FLAGS_BYTES];
    long first_secret_visit;

    if (file_length < DMS_D2_CHARGE_FOOTER_BYTES) {
        return;
    }

    start = file_length - DMS_D2_CHARGE_FOOTER_BYTES;
    if (start < settings_end) {
        return;
    }

    if (!read_at(input, start, fixed_values, 4U) ||
        !read_at(input, start + 4L, super_flags,
                 DMS_D2_SUPER_FLAGS_BYTES) ||
        !read_at(input, file_length - 8L, fixed_values + 4U, 8U)) {
        return;
    }

    /* These original arrays store 0 or 1 for each weapon slot. This
       deliberately rejects arbitrary file suffixes and damaged data. */
    for (i = 0U; i < DMS_D2_SUPER_FLAGS_BYTES; ++i) {
        if (super_flags[i] > 1U) {
            return;
        }
    }

    first_secret_visit = read_signed_le32(fixed_values + 4U);
    if (first_secret_visit != 0L && first_secret_visit != 1L) {
        return;
    }

    fields->afterburner_charge_raw = read_signed_le32(fixed_values);
    fields->omega_charge_raw = read_signed_le32(fixed_values + 8U);
    fields->has_d2_charge_data = 1;
}

DmsFieldsStatus dms_read_save_fields(const char *file_name,
                                     DmsSaveFields *fields)
{
    DmsProbeResult probe;
    DmsProbeStatus probe_status;
    DmsFormatKind kind;
    FILE *input;
    unsigned long version;
    long mission_offset;
    long level_offset;
    long player_offset;
    unsigned int player_bytes;
    unsigned int setting_bytes;
    long settings_offset;
    long file_length;
    unsigned char header[8];
    unsigned char description[DMS_DESCRIPTION_LENGTH];
    unsigned char mission[DMS_MISSION_LENGTH];
    unsigned char level[4];
    unsigned char game_time[4];
    unsigned char player[DMS_D2_PLAYER_BYTES];
    unsigned char settings[DMS_D1_SETTING_BYTES];
    DmsFieldsStatus status;

    if (file_name == NULL || fields == NULL || file_name[0] == '\0') {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    memset(fields, 0, sizeof(*fields));

    probe_status = dms_probe_file(file_name, &probe);
    if (probe_status == DMS_PROBE_TOO_SHORT) {
        return DMS_FIELDS_TOO_SHORT;
    }
    if (probe_status != DMS_PROBE_OK) {
        return DMS_FIELDS_IO_ERROR;
    }

    kind = dms_identify_format(&probe, &version);
    if (kind == DMS_FORMAT_TRUNCATED) {
        return DMS_FIELDS_TOO_SHORT;
    }
    if (kind != DMS_FORMAT_DESCENT1_SAVE &&
        kind != DMS_FORMAT_DESCENT2_SAVE) {
        return DMS_FIELDS_UNSUPPORTED_FORMAT;
    }

    if (kind == DMS_FORMAT_DESCENT1_SAVE) {
        mission_offset = DMS_D1_MISSION_OFFSET;
        level_offset = DMS_D1_LEVEL_OFFSET;
        player_offset = DMS_D1_PLAYER_OFFSET;
        player_bytes = DMS_D1_PLAYER_BYTES;
        settings_offset = player_offset + DMS_D1_PLAYER_DISK_SIZE;
        setting_bytes = DMS_D1_SETTING_BYTES;
    } else {
        mission_offset = DMS_D2_MISSION_OFFSET;
        level_offset = DMS_D2_LEVEL_OFFSET;
        player_offset = DMS_D2_PLAYER_OFFSET;
        player_bytes = DMS_D2_PLAYER_BYTES;
        settings_offset = player_offset + DMS_D2_PLAYER_DISK_SIZE;
        setting_bytes = DMS_D2_SETTING_BYTES;
    }

    if (probe.file_size < (unsigned long)(settings_offset + (long)setting_bytes)) {
        return DMS_FIELDS_TOO_SHORT;
    }

    input = fopen(file_name, "rb");
    if (input == NULL) {
        return DMS_FIELDS_IO_ERROR;
    }

    status = DMS_FIELDS_OK;
    if (fseek(input, 0L, SEEK_END) != 0 ||
        (file_length = ftell(input)) < 0L) {
        status = DMS_FIELDS_IO_ERROR;
    } else if ((unsigned long)file_length <
               (unsigned long)(settings_offset + (long)setting_bytes)) {
        status = DMS_FIELDS_TOO_SHORT;
    } else if (!read_at(input, 0L, header, sizeof(header))) {
        status = DMS_FIELDS_IO_ERROR;
    } else if (memcmp(header, probe.magic, 4U) != 0 ||
               memcmp(header + 4, probe.version, 4U) != 0) {
        status = DMS_FIELDS_CHANGED_DURING_READ;
    } else if (!read_at(input, DMS_DESCRIPTION_OFFSET, description,
                        sizeof(description)) ||
               !read_at(input, mission_offset, mission, sizeof(mission)) ||
               !read_at(input, level_offset, level, sizeof(level)) ||
               !read_at(input, player_offset - 4L, game_time,
                        sizeof(game_time)) ||
               !read_at(input, player_offset, player, (size_t)player_bytes) ||
               !read_at(input, settings_offset, settings,
                        (size_t)setting_bytes)) {
        status = DMS_FIELDS_IO_ERROR;
    } else {
        fields->format = kind;
        copy_display_text(fields->description, description,
                          DMS_DESCRIPTION_LENGTH);
        copy_display_text(fields->mission, mission, DMS_MISSION_LENGTH);
        fields->current_level = read_signed_le32(level);
        fields->game_time_raw = read_signed_le32(game_time);
        decode_player(player, kind, fields);
        fields->selected_primary_weapon = (unsigned int)settings[0];
        fields->selected_secondary_weapon = (unsigned int)settings[1];
        fields->difficulty_level = read_signed_le32(settings + 2U);
        fields->cheats_enabled = read_signed_le32(settings + 6U);
        if (kind == DMS_FORMAT_DESCENT1_SAVE) {
            fields->game_turbo_mode = read_signed_le32(settings + 10U);
        }
        if (kind == DMS_FORMAT_DESCENT2_SAVE) {
            decode_d2_registered_charges(
                input, file_length,
                settings_offset + (long)setting_bytes, fields);
        }
    }

    if (fclose(input) != 0 && status == DMS_FIELDS_OK) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK) {
        memset(fields, 0, sizeof(*fields));
    }
    return status;
}

/* Plan exactly one byte edit. This C89 function never opens a file for
   writing; GUI/platform code must create a new destination exclusively. */
DmsFieldsStatus dms_prepare_lives_patch(const char *source_path,
                                        unsigned int requested_lives,
                                        DmsLivesPatch *patch)
{
    DmsFieldsStatus status;
    DmsSaveFields fields;

    if (patch == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    memset(patch, 0, sizeof(*patch));
    if (source_path == NULL || source_path[0] == '\0') {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    if (requested_lives > 255U) {
        return DMS_FIELDS_VALUE_OUT_OF_RANGE;
    }

    status = dms_read_save_fields(source_path, &fields);
    if (status != DMS_FIELDS_OK) {
        return status;
    }

    /* A D2 v22 header alone does not distinguish registered single-player
       from demo, shareware or cooperative layouts. Require the previously
       validated registered v22 footer before permitting any mutation. */
    if (fields.format == DMS_FORMAT_DESCENT2_SAVE &&
        !fields.has_d2_charge_data) {
        return DMS_FIELDS_UNSUPPORTED_FORMAT;
    }

    patch->file_offset = fields.format == DMS_FORMAT_DESCENT1_SAVE
                       ? DMS_D1_PLAYER_OFFSET + 40L
                       : DMS_D2_PLAYER_OFFSET + 40L;
    patch->original_value = (unsigned char)fields.lives;
    patch->new_value = (unsigned char)requested_lives;
    return DMS_FIELDS_OK;
}

/* Only changed bytes are included; the patch plan never writes to disk.
   The original source is rechecked during copy and byte-for-byte verification. */
static void add_changed_byte(DmsStatsPatch *patch, long offset,
                             unsigned char old_byte, unsigned char new_byte)
{
    unsigned int position = patch->count;

    if (old_byte == new_byte) {
        return;
    }

    /* Inventory flags are located before the stats bytes on disk.
       Keep one ordered plan even when independent features are added
       later; the writer still checks every exact source byte. */
    while (position > 0U &&
           patch->bytes[position - 1U].file_offset > offset) {
        patch->bytes[position] = patch->bytes[position - 1U];
        --position;
    }
    patch->bytes[position].file_offset = offset;
    patch->bytes[position].original_value = old_byte;
    patch->bytes[position].new_value = new_byte;
    ++patch->count;
}

DmsFieldsStatus dms_prepare_stats_patch(const char *source_path,
                                        unsigned int requested_lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        DmsStatsPatch *patch)
{
    DmsSaveFields fields;
    DmsFieldsStatus status;
    FILE *input;
    long base;
    unsigned char original[9];
    unsigned long energy_bits;
    unsigned long shields_bits;
    long energy_raw;
    long shields_raw;
    unsigned int i;

    if (patch == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    memset(patch, 0, sizeof(*patch));

    if (source_path == NULL || source_path[0] == '\0' ||
        energy_text == NULL || shields_text == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    if (requested_lives > 255U) {
        return DMS_FIELDS_VALUE_OUT_OF_RANGE;
    }
    if (!dms_parse_fixed16(energy_text, &energy_raw) ||
        !dms_parse_fixed16(shields_text, &shields_raw)) {
        return DMS_FIELDS_INVALID_FIXED_VALUE;
    }

    status = dms_read_save_fields(source_path, &fields);
    if (status != DMS_FIELDS_OK) {
        return status;
    }
    if (fields.format == DMS_FORMAT_DESCENT2_SAVE &&
        !fields.has_d2_charge_data) {
        return DMS_FIELDS_UNSUPPORTED_FORMAT;
    }

    base = (fields.format == DMS_FORMAT_DESCENT1_SAVE
            ? DMS_D1_PLAYER_OFFSET : DMS_D2_PLAYER_OFFSET);
    input = fopen(source_path, "rb");
    if (input == NULL) {
        return DMS_FIELDS_IO_ERROR;
    }

    /* Energy and shields are consecutive 32-bit fields; the lives
       byte is at player+40. No compiler-dependent struct casts. */
    status = read_at(input, base + 32L, original, sizeof(original))
           ? DMS_FIELDS_OK : DMS_FIELDS_IO_ERROR;
    if (fclose(input) != 0) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK) {
        return status;
    }
    if (original[8] != (unsigned char)fields.lives) {
        return DMS_FIELDS_CHANGED_DURING_READ;
    }

    energy_bits = (unsigned long)energy_raw;
    shields_bits = (unsigned long)shields_raw;
    patch->energy_raw = energy_raw;
    patch->shields_raw = shields_raw;
    patch->lives = requested_lives;

    for (i = 0U; i < 4U; ++i) {
        add_changed_byte(patch, base + 32L + (long)i, original[i],
                         (unsigned char)((energy_bits >> (8U * i)) & 255UL));
    }
    for (i = 0U; i < 4U; ++i) {
        add_changed_byte(patch, base + 36L + (long)i, original[i + 4U],
                         (unsigned char)((shields_bits >> (8U * i)) & 255UL));
    }
    add_changed_byte(patch, base + 40L, original[8],
                     (unsigned char)requested_lives);
    return DMS_FIELDS_OK;
}

/* Augment the existing stats plan instead of adding another file writer.
   Only five D1 or ten D2 primary weapon slots have defined meanings;
   preserve all other bits exactly as stored. */
DmsFieldsStatus dms_prepare_primary_weapon_patch(
                                        const char *source_path,
                                        unsigned int requested_lives,
                                        const char *energy_text,
                                        const char *shields_text,
                                        unsigned int selected_flags,
                                        DmsStatsPatch *patch)
{
    DmsFieldsStatus status;
    DmsSaveFields fields;
    FILE *input;
    long player_start;
    unsigned char saved[2];
    unsigned int current_mask;
    unsigned int known_mask;
    unsigned int changed_bits;
    unsigned int i;
    unsigned int byte_count;

    if (patch == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }

    status = dms_prepare_stats_patch(source_path, requested_lives,
                                     energy_text, shields_text, patch);
    if (status != DMS_FIELDS_OK) {
        return status;
    }

    status = dms_read_save_fields(source_path, &fields);
    if (status != DMS_FIELDS_OK) {
        memset(patch, 0, sizeof(*patch));
        return status;
    }

    byte_count = fields.format == DMS_FORMAT_DESCENT1_SAVE ? 1U : 2U;
    known_mask = (1U << fields.weapon_count) - 1U;
    current_mask = fields.primary_weapon_flags;
    changed_bits = current_mask ^ selected_flags;

    /* D2 slot 5 is an internal Super Laser pseudo-index. Its real
       power-up changes player.laser_level, never this ownership bit.
       Preserve abnormal pre-existing bit 5, but do not let Save toggle it. */
    if ((fields.format == DMS_FORMAT_DESCENT2_SAVE &&
         (changed_bits & (1U << DMS_D2_SUPER_LASER_SLOT)) != 0U) ||
        (changed_bits & ~known_mask) != 0U ||
        (selected_flags & ~((1U << (byte_count * 8U)) - 1U)) != 0U ||
        (changed_bits & 1U) != 0U ||
        (fields.selected_primary_weapon < fields.weapon_count &&
         (current_mask & (1U << fields.selected_primary_weapon)) != 0U &&
         (selected_flags & (1U << fields.selected_primary_weapon)) == 0U)) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_UNSAFE_WEAPON_SELECTION;
    }

    player_start = (fields.format == DMS_FORMAT_DESCENT1_SAVE)
                 ? DMS_D1_PLAYER_OFFSET : DMS_D2_PLAYER_OFFSET;

    input = fopen(source_path, "rb");
    if (input == NULL) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_IO_ERROR;
    }
    memset(saved, 0, sizeof(saved));
    status = read_at(input, player_start + 46L, saved, byte_count)
           ? DMS_FIELDS_OK : DMS_FIELDS_IO_ERROR;
    if (fclose(input) != 0) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK ||
        (byte_count == 1U
         ? (unsigned int)saved[0]
         : read_unsigned_le16(saved)) != current_mask) {
        memset(patch, 0, sizeof(*patch));
        return status == DMS_FIELDS_OK
             ? DMS_FIELDS_CHANGED_DURING_READ : status;
    }

    for (i = 0U; i < byte_count; ++i) {
        add_changed_byte(patch, player_start + 46L + (long)i,
                         saved[i],
                         (unsigned char)((selected_flags >> (i * 8U)) & 255U));
    }
    patch->primary_weapon_flags = selected_flags;
    patch->primary_weapon_flags_requested = 1;
    return DMS_FIELDS_OK;
}

/* The original player struct stores arrays of unsigned 16-bit
   ammunition counts. Vulcan/Gauss uses primary_ammo[1] for both guns.
   All secondary slots are serialized consecutively after primary ammo.
   Build onto the same ordered, size-bounded byte patch as the other edits. */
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
                                        DmsStatsPatch *patch)
{
    DmsFieldsStatus status;
    DmsSaveFields fields;
    unsigned char raw_ammo[DMS_MAX_WEAPONS * 4U];
    unsigned char player_flag_bytes[4];
    unsigned char secondary_mask_bytes[2];
    unsigned int count;
    unsigned int secondary_mask_bytes_count;
    unsigned int existing_secondary_flags;
    unsigned int known_mask;
    unsigned long allowed_inventory_mask;
    unsigned int i;
    unsigned int j;
    long base;
    long ammo_start;
    FILE *input;

    if (patch == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    memset(patch, 0, sizeof(*patch));
    if (secondary_ammo == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    if (vulcan_ammo > 65535UL) {
        return DMS_FIELDS_INVALID_AMMUNITION;
    }

    status = dms_prepare_primary_weapon_patch(
        source_path, requested_lives, energy_text, shields_text,
        selected_primary_flags, patch);
    if (status != DMS_FIELDS_OK) {
        return status;
    }

    status = dms_read_save_fields(source_path, &fields);
    if (status != DMS_FIELDS_OK) {
        memset(patch, 0, sizeof(*patch));
        return status;
    }

    /* Inventory uses the common player.flags u32 at player + 28.
       Most bits (including timed cloak/invulnerability) are deliberately
       *not* writable. Preserve them even when an approved bit changes. */
    allowed_inventory_mask = fields.format == DMS_FORMAT_DESCENT1_SAVE
                           ? DMS_INVENTORY_D1_EDITABLE_MASK
                           : DMS_INVENTORY_D2_EDITABLE_MASK;
    if ((selected_player_flags & ~0xFFFFFFFFUL) != 0UL ||
        ((selected_player_flags ^ fields.player_flags) &
         ~allowed_inventory_mask) != 0UL) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_UNSAFE_INVENTORY_SELECTION;
    }

    count = fields.weapon_count;
    if (count != DMS_D1_WEAPONS && count != DMS_D2_WEAPONS) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_UNSUPPORTED_FORMAT;
    }
    secondary_mask_bytes_count =
        fields.format == DMS_FORMAT_DESCENT1_SAVE ? 1U : 2U;
    existing_secondary_flags = fields.secondary_weapon_flags;
    known_mask = (1U << count) - 1U;

    /* Ownership and quantities are two different serialized fields.
       Do not infer a flag from ammo (even when nonzero). Do not allow
       unknown flags to change, or remove the currently equipped missile. */
    if (((existing_secondary_flags ^ selected_secondary_flags) &
         ~known_mask) != 0U ||
        (selected_secondary_flags &
         ~((1U << (secondary_mask_bytes_count * 8U)) - 1U)) != 0U ||
        (fields.selected_secondary_weapon < count &&
         (existing_secondary_flags &
          (1U << fields.selected_secondary_weapon)) != 0U &&
         (selected_secondary_flags &
          (1U << fields.selected_secondary_weapon)) == 0U)) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_UNSAFE_WEAPON_SELECTION;
    }

    for (i = 0U; i < count; ++i) {
        /* Prevent the D2 original-game bomb HUD buffer overflow on
           every writer entry point, not just on the Type max button.
           No implicit clamping or silent alteration of old saves. */
        if (!dms_ammo_value_safe_for_save(fields.format, i,
                                         secondary_ammo[i])) {
            memset(patch, 0, sizeof(*patch));
            return DMS_FIELDS_INVALID_AMMUNITION;
        }
    }

    base = fields.format == DMS_FORMAT_DESCENT1_SAVE
         ? DMS_D1_PLAYER_OFFSET : DMS_D2_PLAYER_OFFSET;
    ammo_start = base + (fields.format == DMS_FORMAT_DESCENT1_SAVE
                       ? 48L : 50L);
    input = fopen(source_path, "rb");
    if (input == NULL) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_IO_ERROR;
    }
    status = read_at(input, base + 28L,
                     player_flag_bytes, sizeof(player_flag_bytes)) &&
             read_at(input, base + (fields.format ==
                                  DMS_FORMAT_DESCENT1_SAVE ? 47L : 48L),
                     secondary_mask_bytes, secondary_mask_bytes_count) &&
             read_at(input, ammo_start, raw_ammo, (size_t)count * 4U)
           ? DMS_FIELDS_OK : DMS_FIELDS_IO_ERROR;
    if (fclose(input) != 0) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK ||
        read_unsigned_le32(player_flag_bytes) != fields.player_flags ||
        (secondary_mask_bytes_count == 1U
            ? (unsigned int)secondary_mask_bytes[0]
            : read_unsigned_le16(secondary_mask_bytes)) !=
                existing_secondary_flags ||
        read_unsigned_le16(raw_ammo + 2U) != fields.primary_ammo[1]) {
        memset(patch, 0, sizeof(*patch));
        return status == DMS_FIELDS_OK
             ? DMS_FIELDS_CHANGED_DURING_READ : status;
    }

    /* Reject a source changed since the first field decoding, before
       making any plan or allowing an output file to be created. */
    for (i = 0U; i < count; ++i) {
        if (read_unsigned_le16(raw_ammo + count * 2U + i * 2U) !=
            fields.secondary_ammo[i]) {
            memset(patch, 0, sizeof(*patch));
            return DMS_FIELDS_CHANGED_DURING_READ;
        }
    }

    for (j = 0U; j < 4U; ++j) {
        add_changed_byte(patch, base + 28L + (long)j,
                         player_flag_bytes[j],
                         (unsigned char)((selected_player_flags >>
                                          (j * 8U)) & 255UL));
    }
    patch->player_flags = selected_player_flags;
    patch->player_flags_requested = 1;

    for (j = 0U; j < secondary_mask_bytes_count; ++j) {
        add_changed_byte(patch, base +
                         (fields.format == DMS_FORMAT_DESCENT1_SAVE
                            ? 47L : 48L) + (long)j,
                         secondary_mask_bytes[j],
                         (unsigned char)((selected_secondary_flags >>
                                         (j * 8U)) & 255U));
    }
    patch->secondary_weapon_flags = selected_secondary_flags;
    patch->secondary_weapon_flags_requested = 1;

    for (j = 0U; j < 2U; ++j) {
        add_changed_byte(patch, ammo_start + 2L + (long)j,
                         raw_ammo[2U + j],
                         (unsigned char)((vulcan_ammo >> (j * 8U)) & 255UL));
    }
    for (i = 0U; i < count; ++i) {
        unsigned int slot = count * 2U + i * 2U;

        for (j = 0U; j < 2U; ++j) {
            add_changed_byte(patch, ammo_start + (long)slot + (long)j,
                             raw_ammo[slot + j],
                             (unsigned char)((secondary_ammo[i] >>
                                               (j * 8U)) & 255UL));
        }
        patch->secondary_ammo[i] = (unsigned int)secondary_ammo[i];
    }
    patch->vulcan_ammo = (unsigned int)vulcan_ammo;
    patch->ammunition_requested = 1;
    return DMS_FIELDS_OK;
}

/* The original code uses fix (signed 16.16), 30 seconds and the
   difference GameTime - start_time. Do not overflow signed long when
   examining corrupt, future, or wrapped timestamps. */
int dms_effect_remaining_seconds(long game_time_raw, long effect_start_raw,
                                 unsigned int *seconds_remaining)
{
    double elapsed;

    if (seconds_remaining == NULL) {
        return 0;
    }
    elapsed = (double)game_time_raw - (double)effect_start_raw;
    if (elapsed < 0.0 || elapsed > 30.0 * 65536.0) {
        return 0;
    }
    *seconds_remaining =
        30U - (unsigned int)(elapsed / 65536.0);
    return 1;
}

/* Update an existing flag byte instead of adding the same offset twice
   when the persistent inventory and timed effects share that byte.
   A reversion to the original byte removes the no-op from the plan. */
static void replace_planned_byte(DmsStatsPatch *patch, long offset,
                                 unsigned char old_byte,
                                 unsigned char new_byte)
{
    unsigned int i;
    unsigned int j;

    for (i = 0U; i < patch->count; ++i) {
        if (patch->bytes[i].file_offset == offset) {
            if (new_byte == patch->bytes[i].original_value) {
                for (j = i + 1U; j < patch->count; ++j) {
                    patch->bytes[j - 1U] = patch->bytes[j];
                }
                --patch->count;
            } else {
                patch->bytes[i].new_value = new_byte;
            }
            return;
        }
    }
    add_changed_byte(patch, offset, old_byte, new_byte);
}

DmsFieldsStatus dms_extend_timed_effect_patch(
                                    const char *source_path,
                                    const DmsTimedEffectEdits *effects,
                                    DmsStatsPatch *patch)
{
    DmsSaveFields fields;
    DmsFieldsStatus status;
    unsigned char original_flags[4];
    unsigned char original_cloak[4];
    unsigned char original_invulnerable[4];
    unsigned char original_game_time[4];
    unsigned long flags;
    unsigned long cloak_bits;
    unsigned long invulnerable_bits;
    long base;
    long effect_offset;
    unsigned int i;
    FILE *input;

    if (patch == NULL || effects == NULL || source_path == NULL) {
        return DMS_FIELDS_INVALID_ARGUMENT;
    }
    if (effects->invulnerable > DMS_EFFECT_RENEW_30 ||
        effects->cloaked > DMS_EFFECT_RENEW_30 ||
        !patch->player_flags_requested) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_INVALID_EFFECT_EDIT;
    }
    if (effects->invulnerable == DMS_EFFECT_KEEP &&
        effects->cloaked == DMS_EFFECT_KEEP) {
        return DMS_FIELDS_OK;
    }

    status = dms_read_save_fields(source_path, &fields);
    if (status != DMS_FIELDS_OK) {
        memset(patch, 0, sizeof(*patch));
        return status;
    }
    base = fields.format == DMS_FORMAT_DESCENT1_SAVE
         ? DMS_D1_PLAYER_OFFSET : DMS_D2_PLAYER_OFFSET;
    effect_offset = base + (fields.format == DMS_FORMAT_DESCENT1_SAVE
                          ? 84L : 108L);

    /* Prevent an offered 30-second renewal from crossing a known D2
       GameTime wrap boundary (0x7fff - 600 seconds in GAME.C).
       Use the stricter limit for both variants to avoid rollover claims. */
    if ((effects->invulnerable == DMS_EFFECT_RENEW_30 ||
         effects->cloaked == DMS_EFFECT_RENEW_30) &&
        (fields.game_time_raw < 0L ||
         fields.game_time_raw > 32136L * 65536L)) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_INVALID_EFFECT_EDIT;
    }

    input = fopen(source_path, "rb");
    if (input == NULL) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_IO_ERROR;
    }
    status = read_at(input, base - 4L, original_game_time, 4U) &&
             read_at(input, base + 28L, original_flags, 4U) &&
             read_at(input, effect_offset, original_cloak, 4U) &&
             read_at(input, effect_offset + 4L, original_invulnerable, 4U)
           ? DMS_FIELDS_OK : DMS_FIELDS_IO_ERROR;
    if (fclose(input) != 0) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK ||
        read_signed_le32(original_game_time) != fields.game_time_raw ||
        read_unsigned_le32(original_flags) != fields.player_flags ||
        read_signed_le32(original_cloak) != fields.cloak_time_raw ||
        read_signed_le32(original_invulnerable) !=
            fields.invulnerable_time_raw) {
        memset(patch, 0, sizeof(*patch));
        return status == DMS_FIELDS_OK
             ? DMS_FIELDS_CHANGED_DURING_READ : status;
    }

    /* The existing inventory planner owns every persistent flag bit.
       This extension may change only the exact two timed-effect bits. */
    flags = patch->player_flags;
    if (effects->cloaked == DMS_EFFECT_OFF) {
        flags &= ~DMS_FLAG_CLOAKED;
    } else if (effects->cloaked == DMS_EFFECT_RENEW_30) {
        flags |= DMS_FLAG_CLOAKED;
    }
    if (effects->invulnerable == DMS_EFFECT_OFF) {
        flags &= ~DMS_FLAG_INVULNERABLE;
    } else if (effects->invulnerable == DMS_EFFECT_RENEW_30) {
        flags |= DMS_FLAG_INVULNERABLE;
    }

    for (i = 0U; i < 4U; ++i) {
        replace_planned_byte(patch, base + 28L + (long)i,
                             original_flags[i],
                             (unsigned char)((flags >> (i * 8U)) & 255UL));
    }
    patch->player_flags = flags;
    patch->timed_effects_requested = 1;
    patch->requested_cloak_time_raw = fields.cloak_time_raw;
    patch->requested_invulnerable_time_raw = fields.invulnerable_time_raw;

    /* Switching Off never changes historical timestamps. A renewal
       writes only the corresponding timestamp, never the GameTime. */
    if (effects->cloaked == DMS_EFFECT_RENEW_30) {
        cloak_bits = (unsigned long)fields.game_time_raw;
        for (i = 0U; i < 4U; ++i) {
            replace_planned_byte(patch, effect_offset + (long)i,
                                 original_cloak[i],
                                 (unsigned char)((cloak_bits >>
                                                  (8U * i)) & 255UL));
        }
        patch->requested_cloak_time_raw = fields.game_time_raw;
    }
    if (effects->invulnerable == DMS_EFFECT_RENEW_30) {
        invulnerable_bits = (unsigned long)fields.game_time_raw;
        for (i = 0U; i < 4U; ++i) {
            replace_planned_byte(patch, effect_offset + 4L + (long)i,
                                 original_invulnerable[i],
                                 (unsigned char)((invulnerable_bits >>
                                                  (8U * i)) & 255UL));
        }
        patch->requested_invulnerable_time_raw = fields.game_time_raw;
    }
    return DMS_FIELDS_OK;
}

/* A laser level is an independent raw u8 in player+42, not a
   selected/equipped primary slot. Preserve special projectile values.
   The extension rechecks the source byte before adding one sorted patch. */
DmsFieldsStatus dms_extend_laser_level_patch(
                                    const char *source_path,
                                    unsigned int raw_laser_level,
                                    DmsStatsPatch *patch)
{
    DmsSaveFields fields;
    DmsFieldsStatus status;
    unsigned char original;
    long base;
    FILE *input;

    if (patch == NULL || source_path == NULL ||
        raw_laser_level > 255U || !patch->ammunition_requested) {
        if (patch != NULL) {
            memset(patch, 0, sizeof(*patch));
        }
        return DMS_FIELDS_INVALID_LASER_LEVEL;
    }

    status = dms_read_save_fields(source_path, &fields);
    if (status != DMS_FIELDS_OK) {
        memset(patch, 0, sizeof(*patch));
        return status;
    }

    base = fields.format == DMS_FORMAT_DESCENT1_SAVE
         ? DMS_D1_PLAYER_OFFSET : DMS_D2_PLAYER_OFFSET;
    input = fopen(source_path, "rb");
    if (input == NULL) {
        memset(patch, 0, sizeof(*patch));
        return DMS_FIELDS_IO_ERROR;
    }
    status = read_at(input, base + 42L, &original, 1U)
           ? DMS_FIELDS_OK : DMS_FIELDS_IO_ERROR;
    if (fclose(input) != 0) {
        status = DMS_FIELDS_IO_ERROR;
    }
    if (status != DMS_FIELDS_OK ||
        (unsigned int)original != fields.laser_level) {
        memset(patch, 0, sizeof(*patch));
        return status == DMS_FIELDS_OK
             ? DMS_FIELDS_CHANGED_DURING_READ : status;
    }

    add_changed_byte(patch, base + 42L, original,
                     (unsigned char)raw_laser_level);
    patch->laser_level_requested = 1;
    patch->requested_laser_level = raw_laser_level;
    return DMS_FIELDS_OK;
}

DmsSaveEditionHint dms_infer_save_edition(const DmsSaveFields *fields)
{
    if (fields == NULL) {
        return DMS_SAVE_EDITION_UNKNOWN;
    }

    if (fields->format == DMS_FORMAT_DESCENT1_SAVE) {
        /* The published D1 v7 save writer is under #ifndef SHAREWARE.
           Other game builds are not excluded by this source evidence. */
        return DMS_SAVE_EDITION_D1_REGISTERED_STYLE;
    }
    if (fields->format == DMS_FORMAT_DESCENT2_SAVE) {
        if (fields->has_d2_charge_data) {
            /* Its 900-segment charge footer matches registered layout. */
            return DMS_SAVE_EDITION_D2_REGISTERED_FOOTER;
        }
        if (strcmp(fields->mission, "d2demo") == 0) {
            /* D2 SHAREWARE mission code uses this fixed name; a custom
               mission could reuse it, so this is only a hint. */
            return DMS_SAVE_EDITION_D2_DEMO_MISSION;
        }
    }
    return DMS_SAVE_EDITION_UNKNOWN;
}

const char *dms_fields_status_text(DmsFieldsStatus status)
{
    switch (status) {
        case DMS_FIELDS_OK: return "Read-only save fields loaded";
        case DMS_FIELDS_INVALID_ARGUMENT: return "Invalid file or output";
        case DMS_FIELDS_UNSUPPORTED_FORMAT: return "Unsupported save format";
        case DMS_FIELDS_TOO_SHORT: return "Save file is incomplete";
        case DMS_FIELDS_IO_ERROR: return "Could not read save fields";
        case DMS_FIELDS_CHANGED_DURING_READ: return "Save file changed while reading";
        case DMS_FIELDS_VALUE_OUT_OF_RANGE: return "Lives must be between 0 and 255";
        case DMS_FIELDS_INVALID_FIXED_VALUE: return "Invalid signed 16.16 decimal value";
        case DMS_FIELDS_UNSAFE_WEAPON_SELECTION: return "Cannot change unknown flags, Laser, or the selected weapon";
        case DMS_FIELDS_UNSAFE_INVENTORY_SELECTION: return "Inventory flags may change only known persistent items (not timed effects)";
        case DMS_FIELDS_INVALID_AMMUNITION: return "Ammunition must be a whole number from 0 to 65535";
        case DMS_FIELDS_INVALID_EFFECT_EDIT: return "Timed effect: choose Keep, Off or Renew 30 s (valid GameTime required)";
        case DMS_FIELDS_INVALID_LASER_LEVEL: return "Laser level must be an unsigned raw byte from 0 to 255";
        default: return "Unknown save-field error";
    }
}
