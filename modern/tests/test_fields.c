#include "../core/dms_fields.h"
#include "../core/dms_d1_edit_integrity.h"

#include <stdio.h>
#include <string.h>

/* Synthetic fixture buffer is static to avoid the limited 16-bit stack. */
static unsigned char fixture[8192];
static int checks = 0;
static int failures = 0;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void put_i32(unsigned int offset, long value)
{
    unsigned long bits = (unsigned long)value;
    fixture[offset] = (unsigned char)(bits & 0xFFUL);
    fixture[offset + 1U] = (unsigned char)((bits >> 8) & 0xFFUL);
    fixture[offset + 2U] = (unsigned char)((bits >> 16) & 0xFFUL);
    fixture[offset + 3U] = (unsigned char)((bits >> 24) & 0xFFUL);
}

static void put_i16(unsigned int offset, unsigned int value)
{
    fixture[offset] = (unsigned char)(value & 0xFFU);
    fixture[offset + 1U] = (unsigned char)((value >> 8) & 0xFFU);
}

static int write_fixture(unsigned int length)
{
    FILE *output = fopen("dms_fields_test.tmp", "wb");
    if (output == NULL) {
        return 0;
    }
    if (fwrite(fixture, 1U, (size_t)length, output) != (size_t)length) {
        fclose(output);
        return 0;
    }
    return fclose(output) == 0;
}

static void prepare_fixture(int descent2)
{
    unsigned int offset = descent2 ? 0x16A4U : 0x13A4U;

    memset(fixture, 0, sizeof(fixture));
    memcpy(fixture, "DGSS", 4U);
    put_i32(4U, descent2 ? 22L : 7L);
    memcpy(fixture + 8U, "Test save", 9U);
    memcpy(fixture + offset + 4U, descent2 ? "d2" : "ABYSS", descent2 ? 2U : 5U);
    put_i32(offset + 13U, descent2 ? -3L : 27L);
    put_i32(offset + 57U, descent2 ? 98304L : 13107200L); /* 1.5 / 200.0 */
    put_i32(offset + 61U, descent2 ? -65536L : 32768L);   /* -1 / 0.5 */
    fixture[offset + 65U] = (unsigned char)(descent2 ? 145U : 3U);

    /* The rest of the actual player struct, independently of the
       original historical executables and any private game saves. */
    {
        unsigned int base = descent2 ? 0x16BDU : 0x13BDU;
        unsigned int mask_offset = base + 46U;
        unsigned int ammo_offset = base + (descent2 ? 50U : 48U);
        unsigned int count = descent2 ? 10U : 5U;
        unsigned int stats = base + (descent2 ? 92U : 68U);
        unsigned int i;

        memcpy(fixture + base, descent2 ? "D2PLAYER" : "D1PLAYER", 8U);
        put_i32(base + 28U, descent2 ? 0x3CCFUL : 0x00000C47L);
        fixture[base + 41U] = (unsigned char)(descent2 ? 0xFD : 0x02);
        fixture[base + 42U] = (unsigned char)(descent2 ? 31U : 32U);
        if (descent2) {
            put_i16(mask_offset, 0x0243U);
            put_i16(mask_offset + 2U, 0x0309U);
        } else {
            fixture[mask_offset] = 0x15U;
            fixture[mask_offset + 1U] = 0x0DU;
        }
        for (i = 0U; i < count; ++i) {
            put_i16(ammo_offset + i * 2U,
                    i == 1U ? 1175U : 100U + i);
            put_i16(ammo_offset + count * 2U + i * 2U,
                    i == 3U ? 65535U : 5U + i);
        }
        put_i32(stats + 4U, descent2 ? 8010650L : 23470L);
        put_i32(stats + 8U, 65L * 65536L);
        put_i32(stats + 12U, 1543L * 65536L);
        fixture[base + (descent2 ? 140U : 114U)] = 2U;
        fixture[base + (descent2 ? 141U : 115U)] = 3U;

        /* D1 uses a packed 116-byte record; D2 uses 144 bytes.
           Settings follow the record without additional padding. */
        {
            unsigned int settings = base + (descent2 ? 144U : 116U);
            fixture[settings] = (unsigned char)(descent2 ? 7U : 247U);
            fixture[settings + 1U] = (unsigned char)(descent2 ? 9U : 3U);
            put_i32(settings + 2U, descent2 ? 2L : 4L);
            put_i32(settings + 6U, descent2 ? 0L : 1L);
            if (!descent2) {
                put_i32(settings + 10U, 1L);
            }
        }
    }
}

static void test_valid(int descent2)
{
    DmsSaveFields values;
    DmsFieldsStatus status;
    unsigned int size = descent2 ? 0x1757U : 0x143FU;
    unsigned char verify[6000];
    FILE *input;

    prepare_fixture(descent2);
    check(write_fixture(size), "fixture created");

    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_OK, "field reader accepted synthetic save");
    if (status == DMS_FIELDS_OK) {
        check(values.format == (descent2 ? DMS_FORMAT_DESCENT2_SAVE :
                                 DMS_FORMAT_DESCENT1_SAVE), "game identified");
        check(strcmp(values.description, "Test save") == 0,
              "description extracted");
        check(strcmp(values.mission, descent2 ? "d2" : "ABYSS") == 0,
              "mission extracted");
        check(values.current_level == (descent2 ? -3L : 27L),
              "signed level extracted");
        check(values.lives == (descent2 ? 145U : 3U), "lives extracted");
        check(values.energy == (descent2 ? 1.5 : 200.0), "energy decoded");
        check(values.shields == (descent2 ? -1.0 : 0.5), "shields decoded");
        check(strcmp(values.callsign, descent2 ? "D2PLAYER" : "D1PLAYER") == 0,
              "callsign extracted");
        check(values.player_flags == (descent2 ? 0x3CCFUL : 0x0C47UL),
              "player inventory flags extracted");
        check(values.player_level == (descent2 ? -3 : 2),
              "signed player level decoded");
        check(values.laser_level == (descent2 ? 31U : 32U),
              "nonstandard raw laser byte preserved");
        check(values.weapon_count == (descent2 ? 10U : 5U),
              "correct game-specific weapon count");
        check(values.primary_weapon_flags ==
              (descent2 ? 0x0243U : 0x15U), "primary weapon ownership");
        check(values.secondary_weapon_flags ==
              (descent2 ? 0x0309U : 0x0DU), "secondary weapon ownership");
        check(values.primary_ammo[1] == 1175U, "vulcan ammo decoded");
        check(values.secondary_ammo[3] == 65535U,
              "maximum unsigned missile ammo preserved");
        check(values.primary_ammo[descent2 ? 9 : 4] ==
              (unsigned int)(100 + (descent2 ? 9 : 4)),
              "last primary ammo slot decoded");
        check(values.secondary_ammo[descent2 ? 9 : 4] ==
              (unsigned int)(5 + (descent2 ? 9 : 4)),
              "last secondary ammo slot decoded");
        check(values.score == (descent2 ? 8010650L : 23470L),
              "signed player score extracted");
        check(values.time_level_seconds == 65.0, "level time 16.16 decoded");
        check(values.time_total_seconds == 1543.0, "total time 16.16 decoded");
        check(values.hours_level == 2U && values.hours_total == 3U,
              "hours counters preserved");
        check(values.primary_ammo[9] == (descent2 ? 109U : 0U),
              "D1 unused weapon slots remain clear");
        check(values.selected_primary_weapon == (descent2 ? 7U : 247U),
              "selected primary weapon preserves unknown raw slot");
        check(values.selected_secondary_weapon == (descent2 ? 9U : 3U),
              "selected secondary weapon extracted");
        check(values.difficulty_level == (descent2 ? 2L : 4L),
              "difficulty level extracted without normalization");
        check(values.cheats_enabled == (descent2 ? 0L : 1L),
              "cheat status decoded independently of score");
        check(values.game_turbo_mode == (descent2 ? 0L : 1L),
              "D1 turbo status and D2 absence distinguished");
        check(values.has_d2_charge_data == 0,
              "optional D2 charges absent without verified footer");
        check(dms_infer_save_edition(&values) ==
              (descent2 ? DMS_SAVE_EDITION_UNKNOWN :
                          DMS_SAVE_EDITION_D1_REGISTERED_STYLE),
              "header alone does not claim D2 demo or registered");
        check(values.score == (descent2 ? 8010650L : 23470L),
              "stored score retained even if cheat status is on");
    }

    input = fopen("dms_fields_test.tmp", "rb");
    check(input != NULL, "fixture still exists after reading");
    if (input != NULL) {
        check(fread(verify, 1U, size, input) == (size_t)size,
              "fixture re-read");
        check(memcmp(verify, fixture, (size_t)size) == 0,
              "file contents byte-exact and unchanged");
        check(fclose(input) == 0, "read handle closed");
    }
    check(remove("dms_fields_test.tmp") == 0, "fixture removed");
}

static void test_invalid_cases(void)
{
    DmsSaveFields fields;
    DmsFieldsStatus status;

    check(dms_read_save_fields(NULL, &fields) == DMS_FIELDS_INVALID_ARGUMENT,
          "null path rejected");
    check(dms_read_save_fields("", &fields) == DMS_FIELDS_INVALID_ARGUMENT,
          "empty path rejected");
    check(dms_read_save_fields("nonexistent_dms_file", NULL) ==
          DMS_FIELDS_INVALID_ARGUMENT, "null output rejected");
    check(dms_read_save_fields("nonexistent_dms_file", &fields) ==
          DMS_FIELDS_IO_ERROR, "missing file rejected");

    prepare_fixture(0);
    check(write_fixture(8U), "short header fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_TOO_SHORT, "short save rejected");
    check(remove("dms_fields_test.tmp") == 0, "short fixture removed");

    prepare_fixture(1);
    check(write_fixture(0x16E5U), "one-byte-truncated fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_TOO_SHORT, "one-byte-truncated save rejected");
    check(remove("dms_fields_test.tmp") == 0, "truncated fixture removed");

    prepare_fixture(0);
    fixture[4] = 23U;
    check(write_fixture(0x13E6U), "unsupported version fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_UNSUPPORTED_FORMAT, "unsupported SG version rejected");
    check(remove("dms_fields_test.tmp") == 0, "unsupported fixture removed");

    prepare_fixture(0);
    memcpy(fixture, "RLPD", 4U);
    check(write_fixture(0x13E6U), "PLR fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_UNSUPPORTED_FORMAT, "player files not decoded as saves");
    check(remove("dms_fields_test.tmp") == 0, "PLR fixture removed");

    check(strlen(dms_fields_status_text(DMS_FIELDS_TOO_SHORT)) > 0U,
          "error description available");
}


/* Boundary cases must work on both 32-bit Watcom and modern C89 compilers. */
static void test_text_boundaries(int descent2)
{
    DmsSaveFields values;
    DmsFieldsStatus status;
    unsigned int size = descent2 ? 0x1757U : 0x143FU;
    unsigned int mission_offset = descent2 ? 0x16A8U : 0x13A8U;
    char expected_description[21];
    char expected_mission[10];

    prepare_fixture(descent2);
    memset(fixture + 8U, 'X', 20U);
    memset(fixture + mission_offset, 'M', 9U);
    check(write_fixture(size), "full-length text fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_OK, "full-length text save accepted");

    memset(expected_description, 'X', 20U);
    expected_description[20] = '\0';
    memset(expected_mission, 'M', 9U);
    expected_mission[9] = '\0';

    if (status == DMS_FIELDS_OK) {
        check(strcmp(values.description, expected_description) == 0,
              "20-byte description is terminated safely");
        check(strcmp(values.mission, expected_mission) == 0,
              "9-byte mission is terminated safely");
    }
    check(remove("dms_fields_test.tmp") == 0, "full-length fixture removed");

    prepare_fixture(descent2);
    fixture[8U] = 1U;
    fixture[9U] = 127U;
    fixture[10U] = (unsigned char)'Q';
    fixture[11U] = 0U;
    fixture[mission_offset] = 31U;
    fixture[mission_offset + 1U] = 0U;

    check(write_fixture(size), "control-character fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_OK, "control-character save accepted");
    if (status == DMS_FIELDS_OK) {
        check(strcmp(values.description, "..Q") == 0,
              "non-printable description bytes replaced safely");
        check(strcmp(values.mission, ".") == 0,
              "non-printable mission byte replaced safely");
    }
    check(remove("dms_fields_test.tmp") == 0, "control-character fixture removed");
}

/* An empty mission must be returned as empty, never guessed by the reader. */
static void test_empty_mission(int descent2)
{
    DmsSaveFields values;
    DmsFieldsStatus status;
    unsigned int size = descent2 ? 0x1757U : 0x143FU;
    unsigned int offset = descent2 ? 0x16A8U : 0x13A8U;

    prepare_fixture(descent2);
    memset(fixture + offset, 0, 9U);
    check(write_fixture(size), "empty mission fixture created");

    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_OK, "empty mission save accepted");
    if (status == DMS_FIELDS_OK) {
        check(values.mission[0] == '\0',
              "absent mission kept empty, not replaced with guessed text");
        check(strcmp(values.description, "Test save") == 0,
              "description remains readable with empty mission");
        check(values.current_level == (descent2 ? -3L : 27L),
              "current level remains readable with empty mission");
    }

    check(remove("dms_fields_test.tmp") == 0, "empty mission fixture removed");
}

static void test_signed_boundaries(int descent2)
{
    DmsSaveFields values;
    DmsFieldsStatus status;
    unsigned int size = descent2 ? 0x1757U : 0x143FU;
    unsigned int block_offset = descent2 ? 0x16A4U : 0x13A4U;

    prepare_fixture(descent2);
    put_i32(block_offset + 13U, -2147483647L - 1L);
    put_i32(block_offset + 57U, -2147483647L - 1L);
    put_i32(block_offset + 61U, 2147483647L);

    check(write_fixture(size), "signed 32-bit boundary fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_OK, "signed boundary save accepted");
    if (status == DMS_FIELDS_OK) {
        check(values.current_level == (-2147483647L - 1L),
              "minimum signed 32-bit level preserved");
        check(values.energy == -32768.0,
              "minimum signed 16.16 energy decoded");
        check(values.shields == 2147483647.0 / 65536.0,
              "maximum signed 16.16 shields decoded");
    }
    check(remove("dms_fields_test.tmp") == 0, "signed boundary fixture removed");
}

static void test_full_player_truncation(int descent2)
{
    DmsSaveFields values;
    unsigned int end = descent2 ? 0x174BU : 0x1431U;

    prepare_fixture(descent2);
    check(write_fixture(end - 1U), "one byte missing in player block");
    check(dms_read_save_fields("dms_fields_test.tmp", &values) ==
          DMS_FIELDS_TOO_SHORT, "incomplete player data rejected");
    check(remove("dms_fields_test.tmp") == 0, "truncated player fixture removed");
}

static void test_settings_boundaries(int descent2)
{
    DmsSaveFields values;
    DmsFieldsStatus status;
    unsigned int end = descent2 ? 0x1757U : 0x143FU;

    prepare_fixture(descent2);
    check(write_fixture(end - 1U), "truncated final settings byte created");
    memset(&values, 0xA5, sizeof(values));
    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_TOO_SHORT,
          "truncated cheat or turbo setting rejected");
    check(values.format == 0 && values.score == 0L,
          "failed settings read never leaks old save values");
    check(remove("dms_fields_test.tmp") == 0,
          "truncated settings fixture removed");

    prepare_fixture(descent2);
    check(write_fixture(end), "exact-size settings fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_OK, "exact-size settings accepted");
    check(remove("dms_fields_test.tmp") == 0,
          "exact-size settings fixture removed");

    if (!descent2) {
        /* Independent absolute offsets: a nonzero object count must not
           be decoded as the turbo switch (the previous four-byte error). */
        prepare_fixture(0);
        fixture[0x142FU] = 11U;
        fixture[0x1430U] = 12U;
        fixture[0x1431U] = 2U;
        fixture[0x1432U] = 3U;
        put_i32(0x1433U, 4L);
        put_i32(0x1437U, 0L);
        put_i32(0x143BU, 1L);
        put_i32(0x143FU, 300L);
        check(write_fixture(0x1443U), "packed D1 settings and object count fixture");
        status = dms_read_save_fields("dms_fields_test.tmp", &values);
        check(status == DMS_FIELDS_OK, "packed D1 prefix readable");
        check(values.hours_level == 11U && values.hours_total == 12U,
              "packed D1 hour offsets precede selected weapons");
        check(values.selected_primary_weapon == 2U &&
              values.selected_secondary_weapon == 3U,
              "packed D1 weapon slots use the correct offsets");
        check(values.difficulty_level == 4L && values.cheats_enabled == 0L,
              "packed D1 difficulty and cheats use the correct offsets");
        check(values.game_turbo_mode == 1L,
              "D1 turbo is independent of object count");
        check(remove("dms_fields_test.tmp") == 0,
              "packed D1 settings fixture removed");
    }
}

static void test_d1_cheat_status_independent_of_score(void)
{
    DmsSaveFields values;
    unsigned int offset = 0x13BDU + 116U;

    prepare_fixture(0);
    put_i32(offset + 6U, 1L);
    put_i32(0x13BDU + 68U + 4U, 7654321L);
    check(write_fixture(0x143FU), "cheat-enabled nonzero-score fixture created");

    check(dms_read_save_fields("dms_fields_test.tmp", &values) ==
          DMS_FIELDS_OK, "cheat-enabled save accepted");
    check(values.cheats_enabled == 1L && values.score == 7654321L,
          "reader preserves stored score rather than forcing zero");
    check(remove("dms_fields_test.tmp") == 0,
          "cheat-enabled fixture removed");
}

/* The D2 registered v22 footer is structurally validated before any
   charge is shown; the normal player preview still works without it. */
static void test_d2_charge_footer(void)
{
    unsigned int size = 0x1757U + 952U;
    unsigned int start = size - 952U;
    unsigned int index;
    unsigned char verify[8192];
    FILE *input;
    DmsSaveFields fields;
    DmsFieldsStatus status;

    prepare_fixture(1);
    put_i32(start, 32768L);  /* 50% afterburner. */
    for (index = 0U; index < 20U; ++index) {
        fixture[start + 4U + index] =
            (unsigned char)(index % 3U == 0U ? 1U : 0U);
    }
    put_i32(size - 8U, 1L);       /* First_secret_visit */
    put_i32(size - 4U, 98304L);   /* 150% Omega, never clamp. */

    check(write_fixture(size), "registered D2 charge fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_OK, "registered D2 charge fixture accepted");
    if (status == DMS_FIELDS_OK) {
        check(fields.has_d2_charge_data == 1,
              "valid registered footer identified");
        check(dms_infer_save_edition(&fields) ==
              DMS_SAVE_EDITION_D2_REGISTERED_FOOTER,
              "verified D2 900-byte footer strongly indicates registered");
        check(fields.afterburner_charge_raw == 32768L,
              "afterburner signed 16.16 preserved");
        check(fields.omega_charge_raw == 98304L,
              "Omega overfilled value preserved without clamp");
        check(fields.score == 8010650L,
              "ordinary player data remains readable");
    }

    input = fopen("dms_fields_test.tmp", "rb");
    check(input != NULL, "charge fixture can be reopened");
    if (input != NULL) {
        check(fread(verify, 1U, size, input) == (size_t)size,
              "entire registered fixture can be re-read");
        check(memcmp(verify, fixture, (size_t)size) == 0,
              "charge detection never modifies the save");
        check(fclose(input) == 0, "charge fixture handle closed");
    }
    check(remove("dms_fields_test.tmp") == 0,
          "registered charge fixture removed");

    /* Invalid previous-super flags mean the footer might not use the
       expected registered format. Do not claim random data as charges. */
    fixture[start + 4U] = 255U;
    check(write_fixture(size), "unrecognized D2 footer created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_OK, "ordinary fields survive bad D2 footer");
    if (status == DMS_FIELDS_OK) {
        check(fields.has_d2_charge_data == 0,
              "unrecognized D2 footer not displayed");
        check(fields.afterburner_charge_raw == 0L &&
              fields.omega_charge_raw == 0L,
              "unrecognized footer never leaks charge values");
    }
    check(remove("dms_fields_test.tmp") == 0,
          "unrecognized D2 footer removed");

    /* Shareware's 800-segment footer cannot be assumed to have the
       registered release's 900-segment layout. */
    prepare_fixture(1);
    check(write_fixture(0x1757U + 852U),
          "alternate segment count fixture created");
    status = dms_read_save_fields("dms_fields_test.tmp", &fields);
    check(status == DMS_FIELDS_OK, "alternate footer save still readable");
    if (status == DMS_FIELDS_OK) {
        check(fields.has_d2_charge_data == 0,
              "alternate footer is not silently interpreted as registered");
    }
    check(remove("dms_fields_test.tmp") == 0,
          "alternate footer fixture removed");
}

static void test_d2_nonboolean_cheat_value(void)
{
    DmsSaveFields fields;
    unsigned int settings = 0x16BDU + 144U;

    prepare_fixture(1);
    put_i32(settings + 6U, 16909060L);
    check(write_fixture(0x1757U), "nonboolean D2 cheat fixture created");
    check(dms_read_save_fields("dms_fields_test.tmp", &fields) ==
          DMS_FIELDS_OK, "unusual D2 cheat value readable");
    check(fields.cheats_enabled == 16909060L,
          "nonboolean cheat raw value preserved for diagnosis");
    check(fields.score == 8010650L,
          "reading cheats never zeroes saved score");
    check(remove("dms_fields_test.tmp") == 0,
          "nonboolean D2 cheat fixture removed");
}

static void test_d2_demo_edition_hint(void)
{
    DmsSaveFields fields;

    prepare_fixture(1);
    memcpy(fixture + 0x16A8U, "d2demo", 7U);
    check(write_fixture(0x1757U), "D2 demo mission fixture created");
    check(dms_read_save_fields("dms_fields_test.tmp", &fields) ==
          DMS_FIELDS_OK, "D2 demo mission preview readable");
    check(dms_infer_save_edition(&fields) ==
          DMS_SAVE_EDITION_D2_DEMO_MISSION,
          "D2 d2demo mission yields only a demo hint");
    check(remove("dms_fields_test.tmp") == 0,
          "D2 demo mission fixture removed");

    memset(&fields, 0, sizeof(fields));
    check(dms_infer_save_edition(NULL) == DMS_SAVE_EDITION_UNKNOWN,
          "null fields cannot determine edition");
    check(dms_infer_save_edition(&fields) == DMS_SAVE_EDITION_UNKNOWN,
          "unknown save cannot determine edition");
}

static void test_stats_patch_plan(int descent2)
{
    DmsStatsPatch patch;
    DmsFieldsStatus status;
    unsigned int base = descent2 ? 0x16BDU : 0x13BDU;
    unsigned int size = descent2 ? 0x1757U + 952U : 0x143FU;

    prepare_fixture(descent2);
    if (descent2) {
        /* Recognized registered tail, including previous-super flags=0
           and a valid First_secret_visit field. */
        put_i32(size - 8U, 1L);
        put_i32(size - 4U, 65536L);
    }
    check(write_fixture(size), "stats patch fixture created");

    status = dms_prepare_stats_patch(
        "dms_fields_test.tmp", 4U,
        descent2 ? "1.50000" : "200.00000",
        descent2 ? "-0.50000" : "0.25000", &patch);

    check(status == DMS_FIELDS_OK,
          "stats plan accepts source-verified signed 16.16 values");
    if (status == DMS_FIELDS_OK) {
        check(patch.count == 2U,
              "unchanged energy omitted and exactly two bytes patched");
        if (patch.count == 2U) {
            check(patch.bytes[0].file_offset == (long)base + 37L,
                  "shields change at exact offset");
            check(patch.bytes[1].file_offset == (long)base + 40L,
                  "lives change at exact offset");
            check(patch.bytes[1].new_value == 4U,
                  "new lives byte is four");
        }
        check(patch.energy_raw ==
              (descent2 ? 98304L : 13107200L),
              "energy preserved without conversion or rounding");
        check(patch.shields_raw ==
              (descent2 ? -32768L : 16384L),
              "signed shields decoded to exact raw target");
    }

    memset(&patch, 0xA5, sizeof(patch));
    check(dms_prepare_stats_patch("dms_fields_test.tmp", 4U,
                                  "1,5", "2", &patch) ==
          DMS_FIELDS_INVALID_FIXED_VALUE,
          "ambiguous locale comma rejected");
    check(patch.count == 0U, "bad stats input clears entire patch");
    check(dms_prepare_stats_patch("dms_fields_test.tmp", 4U,
                                  "-32768.001", "0", &patch) ==
          DMS_FIELDS_INVALID_FIXED_VALUE,
          "negative 16.16 overflow rejected");
    check(dms_prepare_stats_patch("dms_fields_test.tmp", 4U,
                                  "0", "0", NULL) ==
          DMS_FIELDS_INVALID_ARGUMENT,
          "null patch pointer rejected");

    check(remove("dms_fields_test.tmp") == 0,
          "stats patch fixture removed");
}

static void test_primary_weapon_patch_plan(int d2)
{
    DmsStatsPatch patch;
    DmsFieldsStatus status;
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int settings = base + (d2 ? 144U : 116U);
    unsigned int size = d2 ? 0x1757U + 952U : 0x143FU;
    unsigned int before_mask = d2 ? 0xA243U : 0x95U;
    unsigned int after_mask = d2 ? 0xA247U : 0x97U;
    const char *energy = d2 ? "1.50000" : "200";
    const char *shields = d2 ? "-1" : "0.5";

    prepare_fixture(d2);
    fixture[base + 46U] = (unsigned char)(before_mask & 255U);
    if (d2) {
        fixture[base + 47U] = (unsigned char)(before_mask >> 8);
        put_i32(size - 8U, 1L); /* Recognized registered D2 suffix. */
    }
    fixture[settings] = 0U; /* Laser currently selected. */
    check(write_fixture(size), "primary patch test fixture created");

    status = dms_prepare_primary_weapon_patch(
        "dms_fields_test.tmp", d2 ? 145U : 3U,
        energy, shields, after_mask, &patch);
    check(status == DMS_FIELDS_OK, "known primary slot can be granted");
    if (status == DMS_FIELDS_OK) {
        check(patch.count == 1U, "only one changed mask byte planned");
        if (patch.count == 1U) {
            check(patch.bytes[0].file_offset == (long)base + 46L,
                  "mask byte offset is correct");
            check(patch.bytes[0].original_value ==
                  (unsigned char)(before_mask & 255U),
                  "original mask byte preserved in plan");
            check(patch.bytes[0].new_value ==
                  (unsigned char)(after_mask & 255U),
                  "new mask byte exact");
        }
        check(patch.primary_weapon_flags == after_mask,
              "chosen full mask includes all unknown bits");
        check(patch.primary_weapon_flags_requested,
              "plan indicates optional primary ownership validation");
    }

    check(dms_prepare_primary_weapon_patch(
              "dms_fields_test.tmp", d2 ? 145U : 3U,
              energy, shields, before_mask ^ 1U, &patch) ==
          DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
          "standard Laser bit may not be removed");
    check(patch.count == 0U, "invalid mask clears patch");
    check(dms_prepare_primary_weapon_patch(
              "dms_fields_test.tmp", d2 ? 145U : 3U,
              energy, shields,
              before_mask ^ (d2 ? 0x4000U : 0x80U), &patch) ==
          DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
          "unrecognized bit changes rejected");

    if (d2) {
        unsigned int super_bit = 1U << DMS_D2_SUPER_LASER_SLOT;
        unsigned int unusual_mask = before_mask | super_bit;

        /* The D2 pseudo-weapon bit is not a possession upgrade. */
        check(dms_prepare_primary_weapon_patch(
                  "dms_fields_test.tmp", 145U,
                  energy, shields, unusual_mask, &patch) ==
              DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
              "D2 Super Laser pseudo-bit cannot be granted");
        check(patch.count == 0U, "pseudo-bit rejection clears patch plan");

        /* A historic save may already have this bit set. Normal edits
           must preserve it; clearing it is equally forbidden. */
        fixture[base + 46U] = (unsigned char)(unusual_mask & 255U);
        check(write_fixture(size), "D2 unusual Super Laser mask fixture created");
        status = dms_prepare_primary_weapon_patch(
            "dms_fields_test.tmp", 145U, energy, shields,
            after_mask | super_bit, &patch);
        check(status == DMS_FIELDS_OK &&
              patch.primary_weapon_flags == (after_mask | super_bit) &&
              patch.count == 1U,
              "ordinary primary edit preserves historical D2 pseudo-bit");
        check(dms_prepare_primary_weapon_patch(
                  "dms_fields_test.tmp", 145U,
                  energy, shields, after_mask, &patch) ==
              DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
              "existing D2 Super Laser pseudo-bit cannot be cleared");
        check(patch.count == 0U, "pseudo-bit clearing creates no patch");
        fixture[base + 46U] = (unsigned char)(before_mask & 255U);
        check(write_fixture(size), "restore original D2 primary mask fixture");
    }

    fixture[settings] = 0U; /* Check the currently selected laser. */
    check(write_fixture(size), "rewrite primary selection fixture");
    check(dms_prepare_primary_weapon_patch(
              "dms_fields_test.tmp", d2 ? 145U : 3U,
              energy, shields, before_mask ^ 1U, &patch) ==
          DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
          "equipped Laser bit cannot be toggled");

    check(remove("dms_fields_test.tmp") == 0,
          "primary patch fixture removed");
}

static void test_ammunition_patch_plan(int d2)
{
    DmsStatsPatch patch;
    DmsFieldsStatus status;
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int count = d2 ? DMS_D2_WEAPONS : DMS_D1_WEAPONS;
    unsigned int ammo_start = base + (d2 ? 50U : 48U);
    unsigned int size = d2 ? 0x1757U + 952U : 0x143FU;
    unsigned int mask = d2 ? 0x0243U : 0x15U;
    unsigned int secondary_before = d2 ? 0x0309U : 0x0DU;
    unsigned int secondary_after = secondary_before | 0x02U;
    unsigned long original_inventory = d2 ? 0x3CCFUL : 0x0C47UL;
    unsigned int secondary_mask_offset = base + (d2 ? 48U : 47U);
    const char *energy = d2 ? "1.50000" : "200";
    const char *shields = d2 ? "-1" : "0.5";
    unsigned int lives = d2 ? 145U : 3U;
    unsigned long secondary[DMS_MAX_WEAPONS];
    unsigned int i;
    unsigned int vulcan_changes = 0U;
    unsigned int secondary_changes = 0U;
    unsigned int mask_changes = 0U;

    prepare_fixture(d2);
    if (d2) {
        put_i32(size - 8U, 1L); /* Registered D2, not unverified demo. */
    }
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        secondary[i] = i < count
                     ? (i == 3U ? 65535UL : 5UL + i) : 0UL;
    }
    secondary[0] = 0UL;
    secondary[count - 1U] = 65535UL;

    check(write_fixture(size), "ammo patch synthetic source created");
    status = dms_prepare_ammunition_patch(
        "dms_fields_test.tmp", lives, energy, shields,
        mask, secondary_after, original_inventory, 65535UL, secondary, &patch);
    check(status == DMS_FIELDS_OK, "ammo patch accepted D1/D2 u16 values");
    if (status == DMS_FIELDS_OK) {
        check(patch.ammunition_requested == 1 &&
              patch.primary_weapon_flags == mask &&
              patch.secondary_weapon_flags == secondary_after &&
              patch.secondary_weapon_flags_requested,
              "ammo patch retains primary mask and independently updates secondary flag");
        check(patch.vulcan_ammo == 65535U &&
              patch.secondary_ammo[count - 1U] == 65535U,
              "ammo patch retains intended maximum counts");
        check(patch.count <= DMS_MAX_STATS_PATCH_BYTES,
              "ammo patch remains inside fixed C89 plan capacity");
        for (i = 0U; i < patch.count; ++i) {
            long offset = patch.bytes[i].file_offset;
            if (offset == (long)secondary_mask_offset ||
                (d2 && offset == (long)secondary_mask_offset + 1L)) {
                ++mask_changes;
            } else if (offset == (long)ammo_start + 2L ||
                offset == (long)ammo_start + 3L) {
                ++vulcan_changes;
            } else if (offset >=
                       (long)ammo_start + (long)count * 2L &&
                       offset < (long)ammo_start + (long)count * 4L) {
                ++secondary_changes;
            }
        }
        check(patch.count == mask_changes + vulcan_changes +
                              secondary_changes &&
              mask_changes == 1U && vulcan_changes == 2U &&
              secondary_changes > 0U,
              "ammo patch touches only secondary mask, Vulcan and missile u16 bytes");
        for (i = 1U; i < patch.count; ++i) {
            check(patch.bytes[i].file_offset >
                  patch.bytes[i-1U].file_offset,
                  "new ammo plan retains increasing disk offsets");
        }
    }

    if (d2) {
        unsigned long previous;
        unsigned int bomb_slots[2];
        unsigned int k;

        bomb_slots[0] = 2U;
        bomb_slots[1] = 7U;
        for (k = 0U; k < 2U; ++k) {
            unsigned int bomb = bomb_slots[k];
            previous = secondary[bomb];
            secondary[bomb] = 99UL;
            check(dms_prepare_ammunition_patch(
                "dms_fields_test.tmp", lives, energy, shields,
                mask, secondary_after, original_inventory,
                65535UL, secondary, &patch) == DMS_FIELDS_OK,
                "D2 bomb count 99 accepted by shared C89 patch planner");
            secondary[bomb] = 100UL;
            check(dms_prepare_ammunition_patch(
                "dms_fields_test.tmp", lives, energy, shields,
                mask, secondary_after, original_inventory,
                65535UL, secondary, &patch) == DMS_FIELDS_INVALID_AMMUNITION &&
                  patch.count == 0U,
                "D2 bomb 100 rejects complete unsafe patch without bytes");
            secondary[bomb] = 65535UL;
            check(dms_prepare_ammunition_patch(
                "dms_fields_test.tmp", lives, energy, shields,
                mask, secondary_after, original_inventory,
                65535UL, secondary, &patch) == DMS_FIELDS_INVALID_AMMUNITION &&
                  patch.count == 0U,
                "D2 bomb 65535 rejected by shared save planner");
            secondary[bomb] = previous;
        }
    }

    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_after, original_inventory, 65536UL, secondary, &patch) ==
          DMS_FIELDS_INVALID_AMMUNITION,
          "u16 Vulcan overflow is rejected");
    check(patch.count == 0U, "invalid Vulcan clears whole patch plan");
    secondary[0] = 65536UL;
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_after, original_inventory, 0UL, secondary, &patch) ==
          DMS_FIELDS_INVALID_AMMUNITION,
          "u16 secondary overflow is rejected");
    check(patch.count == 0U, "invalid missiles clear whole patch plan");

    /* The selected secondary has a protected flag, independently of ammo. */
    secondary[0] = 0UL;
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before & ~(d2 ? 0x0200U : 0x08U),
              original_inventory, 0UL, secondary, &patch) ==
          DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
          "selected secondary ownership cannot be removed");
    check(patch.count == 0U, "unsafe secondary mask clears entire plan");

    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before ^ (d2 ? 0x4000U : 0x80U),
              original_inventory, 0UL, secondary, &patch) ==
          DMS_FIELDS_UNSAFE_WEAPON_SELECTION,
          "unknown secondary mask bits cannot be changed");

    /* Owned with zero ammo is serializable but the original game
       cannot use the weapon until ammo is available. */
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before, original_inventory,
              1175UL, secondary, &patch) ==
          DMS_FIELDS_OK,
          "zero ammunition does not implicitly clear owned flag");

    /* Restore all synthetic ammo values before asserting that the
       inventory-only edit changes just one flag byte. */
    for (i = 0U; i < count; ++i) {
        secondary[i] = i == 3U ? 65535UL : 5UL + i;
    }

    /* Inventory is one common u32 player.flags; only approved
       persistent bits may be changed. No other offsets may move. */
    status = dms_prepare_ammunition_patch(
        "dms_fields_test.tmp", lives, energy, shields,
        mask, secondary_before,
        original_inventory ^ DMS_FLAG_BLUE_KEY,
        1175UL, secondary, &patch);
    check(status == DMS_FIELDS_OK,
          "safe inventory key bit change is accepted");
    if (status == DMS_FIELDS_OK) {
        check(patch.player_flags_requested &&
              patch.player_flags ==
                  (original_inventory ^ DMS_FLAG_BLUE_KEY),
              "plan verifies exact requested full inventory mask");
        check(patch.count == 1U,
              "inventory-only edit changes exactly one byte");
        if (patch.count == 1U) {
            check(patch.bytes[0].file_offset == (long)base + 28L &&
                  patch.bytes[0].original_value ==
                      (unsigned char)(original_inventory & 255UL) &&
                  patch.bytes[0].new_value ==
                      (unsigned char)((original_inventory ^
                                       DMS_FLAG_BLUE_KEY) & 255UL),
                  "inventory byte offset, original and new value exact");
        }
    }
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before,
              original_inventory ^ DMS_FLAG_CLOAKED,
              1175UL, secondary, &patch) ==
          DMS_FIELDS_UNSAFE_INVENTORY_SELECTION,
          "timed cloak cannot be changed without its timestamp");
    check(patch.count == 0U,
          "invalid inventory choice leaves no partial patch");
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before,
              original_inventory ^ DMS_FLAG_INVULNERABLE,
              1175UL, secondary, &patch) ==
          DMS_FIELDS_UNSAFE_INVENTORY_SELECTION,
          "timed invulnerability cannot be changed alone");
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before,
              original_inventory ^ 0x80000000UL,
              1175UL, secondary, &patch) ==
          DMS_FIELDS_UNSAFE_INVENTORY_SELECTION,
          "high unknown inventory bits are preserved");
    check(dms_prepare_ammunition_patch(
              "dms_fields_test.tmp", lives, energy, shields,
              mask, secondary_before,
              original_inventory ^ 0x80UL,
              1175UL, secondary, &patch) ==
          (d2 ? DMS_FIELDS_OK : DMS_FIELDS_UNSAFE_INVENTORY_SELECTION),
          "bit 0x80 is D2 ammo rack but D1 radar; do not conflate");

    check(remove("dms_fields_test.tmp") == 0,
          "ammo patch synthetic fixture removed");
}

static void test_ammunition_capacities(void)
{
    static const unsigned int d1_caps[DMS_D1_WEAPONS] = {
        20U, 10U, 10U, 5U, 5U
    };
    static const unsigned int d2_caps[DMS_D2_WEAPONS] = {
        20U, 10U, 10U, 5U, 5U, 20U, 20U, 15U, 10U, 10U
    };
    unsigned int max_value;
    unsigned int preset;
    unsigned int i;
    int d2;

    for (d2 = 0; d2 <= 1; ++d2) {
        DmsFormatKind format = d2 ? DMS_FORMAT_DESCENT2_SAVE :
                                   DMS_FORMAT_DESCENT1_SAVE;
        unsigned int count = d2 ? DMS_D2_WEAPONS : DMS_D1_WEAPONS;
        unsigned int expected_vulcan =
            d2 ? DMS_D2_VULCAN_RAW_MAX : DMS_D1_VULCAN_RAW_MAX;
        unsigned long rack_flags = DMS_D2_FLAG_AMMO_RACK;

        check(dms_ammo_game_max(format, 0UL, 0, 1U, &max_value) &&
              max_value == expected_vulcan,
              "Game max Vulcan uses source-derived original capacity");
        check(dms_ammo_game_max(format, rack_flags, 0, 1U,
                                &max_value) &&
              max_value == expected_vulcan * (d2 ? 2U : 1U),
              "D2 rack doubles Vulcan cap; D1 radar does not");
        check(dms_ammo_preset_value(format, rack_flags, 0, 1U,
                                    1, &preset) && preset == 65535U,
              "Type max Vulcan writes precise unsigned u16 maximum");
        check(!dms_ammo_game_max(format, 0UL, 0, 0U, &max_value),
              "game max does not invent Laser ammunition");
        check(!dms_ammo_preset_value(format, 0UL, 0, 6U,
                                    0, &preset),
              "preset rejects invalid primary-ammo slot");

        for (i = 0U; i < count; ++i) {
            unsigned int base = d2 ? d2_caps[i] : d1_caps[i];
            check(dms_ammo_game_max(format, 0UL, 1, i, &max_value) &&
                  max_value == base,
                  "original-game secondary max matches source array");
            check(dms_ammo_game_max(format, rack_flags, 1, i,
                                    &max_value) &&
                  max_value == base * (d2 ? 2U : 1U),
                  "rack doubles each D2 secondary but leaves D1 alone");
            check(dms_ammo_preset_value(format, rack_flags, 1, i,
                                        0, &preset) &&
                  preset == base * (d2 ? 2U : 1U),
                  "Game max preset matches the current carrying capacity");
            check(dms_ammo_preset_value(format, rack_flags, 1, i,
                                        1, &preset) &&
                  preset == (d2 && (i == 2U || i == 7U)
                         ? DMS_D2_BOMB_SAFE_MAX : 65535U),
                  "Type max uses 99 for D2 bombs, raw u16 max otherwise");
            check(dms_ammo_value_safe_for_save(format, i, 0UL) &&
                  dms_ammo_value_safe_for_save(format, i, 99UL),
                  "0 and 99 are safe for all secondary slots");
            check(dms_ammo_value_safe_for_save(format, i, 100UL) ==
                  !(d2 && (i == 2U || i == 7U)),
                  "100 is rejected only for D2 proximity and smart mines");
            check(dms_ammo_value_safe_for_save(format, i, 65535UL) ==
                  !(d2 && (i == 2U || i == 7U)),
                  "full u16 count is rejected only for D2 bomb slots");
        }
        for (; i < DMS_MAX_WEAPONS; ++i) {
            preset = 12345U;
            check(!dms_ammo_preset_value(format, rack_flags, 1, i,
                                         0, &preset) &&
                  preset == 12345U,
                  "unsupported D1 secondary slot is never modified");
        }
        check(!dms_ammo_game_max(format, rack_flags, 1,
                                 count, &max_value),
              "invalid secondary slot rejected regardless of equipment");
        check(!dms_ammo_game_max(format, 0UL, 1, 0U, NULL),
              "null capacity pointer rejected");
        check(!dms_ammo_preset_value(format, 0UL, 1, 0U,
                                     0, NULL),
              "null preset output rejected");
    }

    check(dms_is_d2_bomb_slot(DMS_FORMAT_DESCENT2_SAVE, 2U) &&
          dms_is_d2_bomb_slot(DMS_FORMAT_DESCENT2_SAVE, 7U) &&
          !dms_is_d2_bomb_slot(DMS_FORMAT_DESCENT2_SAVE, 3U) &&
          !dms_is_d2_bomb_slot(DMS_FORMAT_DESCENT1_SAVE, 2U),
          "only original D2 proximity and smart mine HUD slots are restricted");
    check(!dms_ammo_value_safe_for_save(DMS_FORMAT_DESCENT2_SAVE,
                                        2U, 65536UL),
          "u16 overflow always rejected independent of HUD limit");
    check(!dms_ammo_game_max(DMS_FORMAT_UNKNOWN, 0UL, 1, 0U,
                             &max_value),
          "unknown format cannot supply a guessed missile maximum");
    check(!dms_ammo_preset_value(DMS_FORMAT_UNKNOWN, 0UL, 0, 1U,
                                 1, &preset),
          "unknown format cannot supply type-max presets");
}

static void test_vulcan_game_display(int d2)
{
    DmsFormatKind format = d2 ? DMS_FORMAT_DESCENT2_SAVE :
                               DMS_FORMAT_DESCENT1_SAVE;
    unsigned int cap = d2 ? DMS_D2_VULCAN_RAW_MAX :
                             DMS_D1_VULCAN_RAW_MAX;
    unsigned int raw;
    long displayed;
    int above_max;

    check(dms_vulcan_game_display(format, 0UL, 0UL, &displayed, &above_max) &&
          displayed == 0L && !above_max,
          "zero raw Vulcan is zero displayed shots");
    check(dms_vulcan_game_display(format, 784UL, 0UL, &displayed, &above_max) &&
          displayed == 10000L && !above_max,
          "raw 784 stays raw in save but displays 10000 in both games");
    check(dms_vulcan_game_display(format, (unsigned long)cap,
                                  0UL, &displayed, &above_max) &&
          displayed == (d2 ? 20000L : 10000L) && !above_max,
          "original game-specific raw cap reports correct HUD maximum");
    check(dms_vulcan_game_display(format, 10000UL,
                                  0UL, &displayed, &above_max) &&
          displayed == (d2 ? 62018L : -3514L) && above_max,
          "raw 10000 reproduces original D1/D2 32-bit HUD wraparound");
    check(dms_vulcan_game_display(format, 65535UL,
                                  0UL, &displayed, &above_max) &&
          displayed == (d2 ? 49494L : -16013L) && above_max,
          "full unsigned 16-bit raw range is accepted and previewed");
    check(!dms_vulcan_game_display(format, 65536UL,
                                   0UL, &displayed, &above_max),
          "raw 65536 is rejected by u16 game-display preview");
    check(!dms_vulcan_game_display(format, 784UL, 0UL, NULL, &above_max),
          "null HUD output is rejected");
    check(!dms_vulcan_game_display(format, 784UL, 0UL, &displayed, NULL),
          "null above-limit pointer is rejected");
    check(!dms_vulcan_game_display(DMS_FORMAT_UNKNOWN, 784UL,
                                   0UL, &displayed, &above_max),
          "unrecognized game format cannot invent Vulcan HUD scaling");

    /* In D2 the Ammo Rack doubles the normal carrying capacity,
       while D1's same 0x80 bit is radar-related, not an ammo rack.
       The underlying raw value and 16.16 HUD calculation do not change. */
    check(dms_vulcan_game_display(format, 1569UL,
                                  DMS_D2_FLAG_AMMO_RACK,
                                  &displayed, &above_max) &&
          above_max == (!d2),
          "D2 rack raises capacity, D1 radar bit does not");
    check(dms_vulcan_game_display(format, 3136UL,
                                  DMS_D2_FLAG_AMMO_RACK,
                                  &displayed, &above_max) &&
          above_max == (!d2) &&
          displayed == (d2 ? 40000L : -25534L),
          "raw 3136 uses unsigned D2 HUD but overflows signed D1 HUD");
    check(dms_vulcan_game_display(format, 3137UL,
                                  DMS_D2_FLAG_AMMO_RACK,
                                  &displayed, &above_max) && above_max,
          "raw above doubled D2 rack capacity is over max");

    for (raw = 0U; raw <= 65535U; ++raw) {
        check(dms_vulcan_game_display(format, (unsigned long)raw,
                                      0UL, &displayed, &above_max) &&
              above_max == (raw > cap),
              "every legal u16 raw Vulcan value has a game HUD preview");
        if (d2) {
            check(dms_vulcan_game_display(format, (unsigned long)raw,
                                          DMS_D2_FLAG_AMMO_RACK,
                                          &displayed, &above_max) &&
                  above_max == (raw > 2U * DMS_D2_VULCAN_RAW_MAX),
                  "D2 Ammo Rack doubles raw warning threshold");
        }
    }
}

static void test_lives_patch_plan(int descent2)
{
    DmsLivesPatch patch;
    DmsFieldsStatus status;
    unsigned int end = descent2 ? 0x1757U : 0x143FU;

    prepare_fixture(descent2);
    check(write_fixture(end), "lives patch fixture created");
    memset(&patch, 0xA5, sizeof(patch));
    status = dms_prepare_lives_patch("dms_fields_test.tmp", 255U, &patch);
    if (!descent2) {
        check(status == DMS_FIELDS_OK, "D1 lives patch plan accepted");
        if (status == DMS_FIELDS_OK) {
            check(patch.file_offset == 0x13E5L,
                  "D1 lives patch offset is exactly one byte");
            check(patch.original_value == 3U && patch.new_value == 255U,
                  "D1 lives patch retains exact old and new bytes");
        }
    } else {
        check(status == DMS_FIELDS_UNSUPPORTED_FORMAT,
              "D2 without verified registered suffix cannot be edited");
        check(patch.file_offset == 0L &&
              patch.original_value == 0U && patch.new_value == 0U,
              "unverified D2 patch plan remains cleared");
    }

    check(dms_prepare_lives_patch("dms_fields_test.tmp", 256U, &patch) ==
          DMS_FIELDS_VALUE_OUT_OF_RANGE,
          "out-of-range lives rejected by portable planner");
    check(dms_prepare_lives_patch(NULL, 2U, &patch) ==
          DMS_FIELDS_INVALID_ARGUMENT, "null path rejected by patch planner");
    check(dms_prepare_lives_patch("dms_fields_test.tmp", 2U, NULL) ==
          DMS_FIELDS_INVALID_ARGUMENT, "null patch output rejected");

    check(remove("dms_fields_test.tmp") == 0, "lives plan fixture removed");
}

/* Two timed effects share the inventory flag word but have independent
   signed 16.16 start timestamps. A successful plan must never contain
   duplicate file offsets or touch unrelated bytes. */
static void test_timed_effects(int d2)
{
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int size = d2 ? 0x1757U + 952U : 0x143FU;
    unsigned int timer_offset = base + (d2 ? 108U : 84U);
    unsigned long secondary[DMS_MAX_WEAPONS];
    DmsTimedEffectEdits actions;
    DmsStatsPatch patch;
    DmsSaveFields fields;
    DmsFieldsStatus status;
    unsigned int i;
    unsigned int seconds;
    unsigned long requested_flags;

    prepare_fixture(d2);
    put_i32(base - 4U, 100L * 65536L);
    put_i32(timer_offset, 90L * 65536L);
    put_i32(timer_offset + 4U, 95L * 65536L);
    if (d2) {
        put_i32(size - 8U, 1L);
    }
    check(write_fixture(size), "timed effects synthetic source created");
    check(dms_read_save_fields("dms_fields_test.tmp", &fields) ==
          DMS_FIELDS_OK, "timed fields read");
    check(fields.game_time_raw == 100L * 65536L &&
          fields.cloak_time_raw == 90L * 65536L &&
          fields.invulnerable_time_raw == 95L * 65536L,
          "D1/D2 fixed16 game and effect timestamps decoded");
    check(dms_effect_remaining_seconds(
              fields.game_time_raw, fields.cloak_time_raw, &seconds) &&
          seconds == 20U, "cloak 20 seconds remaining");
    check(dms_effect_remaining_seconds(
              fields.game_time_raw, fields.invulnerable_time_raw, &seconds) &&
          seconds == 25U, "invulnerability 25 seconds remaining");
    check(!dms_effect_remaining_seconds(
              fields.game_time_raw, fields.game_time_raw + 65536L, &seconds),
          "future timestamp cannot be mistaken for remaining time");
    check(!dms_effect_remaining_seconds(
              fields.game_time_raw, 0L, &seconds),
          "expired timestamp does not claim a remaining duration");
    check(!dms_effect_remaining_seconds(
              fields.game_time_raw, fields.cloak_time_raw, NULL),
          "null timer preview rejected");

    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        secondary[i] = (unsigned long)fields.secondary_ammo[i];
    }
    requested_flags = fields.player_flags ^ DMS_FLAG_BLUE_KEY;
    status = dms_prepare_ammunition_patch(
        "dms_fields_test.tmp", fields.lives,
        d2 ? "1.5" : "200", d2 ? "-1" : "0.5",
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        requested_flags, (unsigned long)fields.primary_ammo[1],
        secondary, &patch);
    check(status == DMS_FIELDS_OK,
          "shared ammo planner accepts independent persistent flag change");
    actions.invulnerable = DMS_EFFECT_OFF;
    actions.cloaked = DMS_EFFECT_RENEW_30;
    if (status == DMS_FIELDS_OK) {
        status = dms_extend_timed_effect_patch(
            "dms_fields_test.tmp", &actions, &patch);
        check(status == DMS_FIELDS_OK,
              "timed effect extension follows original planner");
        check(patch.timed_effects_requested &&
              patch.player_flags == (requested_flags & ~DMS_FLAG_INVULNERABLE) &&
              patch.requested_cloak_time_raw == fields.game_time_raw &&
              patch.requested_invulnerable_time_raw ==
                  fields.invulnerable_time_raw,
              "Off clears only its flag; Renew sets GameTime; other stamp kept");
        check(patch.count <= DMS_MAX_STATS_PATCH_BYTES,
              "timed effect plan fits bounded C89 array");
        for (i = 0U; i < patch.count; ++i) {
            unsigned long offset = (unsigned long)patch.bytes[i].file_offset;
            check((i == 0U ||
                   patch.bytes[i - 1U].file_offset <
                       patch.bytes[i].file_offset) &&
                  ((offset >= (unsigned long)base + 28UL &&
                    offset < (unsigned long)base + 32UL) ||
                   (offset >= (unsigned long)timer_offset &&
                    offset < (unsigned long)timer_offset + 4UL)),
                  "only sorted flag and cloak timestamp bytes patched");
        }
    }
    check(dms_read_save_fields("dms_fields_test.tmp", &fields) ==
          DMS_FIELDS_OK &&
          fields.cloak_time_raw == 90L * 65536L,
          "portable planner never writes source");

    /* An invalid action must invalidate the entire combined plan. */
    status = dms_prepare_ammunition_patch(
        "dms_fields_test.tmp", fields.lives,
        d2 ? "1.5" : "200", d2 ? "-1" : "0.5",
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, (unsigned long)fields.primary_ammo[1],
        secondary, &patch);
    actions.cloaked = 99U;
    check(status == DMS_FIELDS_OK &&
          dms_extend_timed_effect_patch(
              "dms_fields_test.tmp", &actions, &patch) ==
              DMS_FIELDS_INVALID_EFFECT_EDIT &&
          patch.count == 0U,
          "invalid effect choice rejects all patched bytes");
    actions.cloaked = DMS_EFFECT_KEEP;
    actions.invulnerable = DMS_EFFECT_KEEP;
    status = dms_prepare_ammunition_patch(
        "dms_fields_test.tmp", fields.lives,
        d2 ? "1.5" : "200", d2 ? "-1" : "0.5",
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, (unsigned long)fields.primary_ammo[1],
        secondary, &patch);
    check(status == DMS_FIELDS_OK &&
          dms_extend_timed_effect_patch(
              "dms_fields_test.tmp", &actions, &patch) == DMS_FIELDS_OK &&
          patch.count == 0U && !patch.timed_effects_requested,
          "Keep both effects preserves even preexisting timestamps and bits");
    check(remove("dms_fields_test.tmp") == 0,
          "timed effects synthetic source removed");
}

/* Raw laser level is a u8 independent of the equipped primary slot.
   Exact numeric entry N must write N, even when N has no reference name. */
static void test_laser_level_edit(int d2)
{
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int size = d2 ? 0x1757U + 952U : 0x143FU;
    unsigned int values[] = { 0U, 1U, 4U, 5U, 17U, 31U, 32U, 255U };
    unsigned long ammo[DMS_MAX_WEAPONS];
    DmsSaveFields fields;
    DmsStatsPatch plan;
    DmsFieldsStatus status;
    unsigned int i;
    unsigned int n;

    prepare_fixture(d2);
    if (d2) {
        put_i32(size - 8U, 1L);
    }
    check(write_fixture(size), "raw laser source fixture created");
    check(dms_read_save_fields("dms_fields_test.tmp", &fields) ==
          DMS_FIELDS_OK, "raw laser source fields decoded");
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        ammo[i] = fields.secondary_ammo[i];
    }
    for (n = 0U; n < sizeof(values) / sizeof(values[0]); ++n) {
        unsigned int raw = values[n];
        status = dms_prepare_ammunition_patch(
            "dms_fields_test.tmp", fields.lives,
            d2 ? "1.5" : "200", d2 ? "-1" : "0.5",
            fields.primary_weapon_flags, fields.secondary_weapon_flags,
            fields.player_flags, fields.primary_ammo[1],
            ammo, &plan);
        check(status == DMS_FIELDS_OK, "laser test base patch accepted");
        if (status != DMS_FIELDS_OK) {
            continue;
        }
        status = dms_extend_laser_level_patch(
            "dms_fields_test.tmp", raw, &plan);
        check(status == DMS_FIELDS_OK &&
              plan.laser_level_requested &&
              plan.requested_laser_level == raw,
              "requested raw laser level preserved verbatim");
        if (status != DMS_FIELDS_OK) {
            continue;
        }
        if (raw == fields.laser_level) {
            check(plan.count == 0U,
                  "unchanged raw laser level produces no byte patch");
        } else {
            check(plan.count == 1U &&
                  plan.bytes[0].file_offset == (long)base + 42L &&
                  plan.bytes[0].original_value ==
                      (unsigned char)fields.laser_level &&
                  plan.bytes[0].new_value == (unsigned char)raw,
                  "only player+42 changes to requested laser byte");
        }
        check(plan.count <= DMS_MAX_STATS_PATCH_BYTES,
              "laser patch stays within bounded plan");
    }
    status = dms_prepare_ammunition_patch(
        "dms_fields_test.tmp", fields.lives,
        d2 ? "1.5" : "200", d2 ? "-1" : "0.5",
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, fields.primary_ammo[1], ammo, &plan);
    check(status == DMS_FIELDS_OK &&
          dms_extend_laser_level_patch(
              "dms_fields_test.tmp", 256U, &plan) ==
              DMS_FIELDS_INVALID_LASER_LEVEL && plan.count == 0U,
          "raw laser 256 invalidates complete byte plan");
    check(dms_read_save_fields("dms_fields_test.tmp", &fields) ==
          DMS_FIELDS_OK &&
          fields.laser_level == (d2 ? 31U : 32U),
          "laser planner never writes or renumbers source");
    check(remove("dms_fields_test.tmp") == 0,
          "laser fixture removed");
}

static void test_failure_output_cleared(void)
{
    DmsSaveFields values;
    DmsSaveFields empty;
    DmsFieldsStatus status;

    prepare_fixture(0);
    check(write_fixture(0x13E5U), "D1 one-byte-truncated fixture created");

    memset(&values, 0xA5, sizeof(values));
    memset(&empty, 0, sizeof(empty));
    status = dms_read_save_fields("dms_fields_test.tmp", &values);
    check(status == DMS_FIELDS_TOO_SHORT, "D1 one-byte-truncated save rejected");
    check(memcmp(&values, &empty, sizeof(values)) == 0,
          "failed field read leaves no stale results");
    check(remove("dms_fields_test.tmp") == 0, "D1 truncated fixture removed");
}

/* Exercise the existing planner against an independently supplied intent.
   The synthetic prefix is not a fully valid game save. */
static void check_independent_plan(DmsFieldsStatus status,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count)
{
    static unsigned char staged_bytes[8192];
    const unsigned int length = 5500U;
    FILE *source, *staged;
    unsigned int i;
    check(status == DMS_FIELDS_OK, "existing planner succeeded");
    if (status != DMS_FIELDS_OK) return;
    source = fopen("dms_fields_test.tmp", "rb");
    check(source != NULL, "independent source stream");
    if (!source) return;
    status = dms_d1_verify_edit_plan(source, intent, bytes, count) == DMS_D1_INTEGRITY_OK
        ? DMS_FIELDS_OK : DMS_FIELDS_INVALID_ARGUMENT;
    check(status == DMS_FIELDS_OK, "independent intent matches planner");
    if (status == DMS_FIELDS_OK) {
        memcpy(staged_bytes, fixture, length);
        for (i = 0U; i < count; ++i)
            staged_bytes[bytes[i].file_offset] = bytes[i].new_value;
        staged = tmpfile();
        check(staged != NULL, "independent staged stream");
        if (staged) {
            check(fwrite(staged_bytes, 1U, length, staged) == length &&
                fflush(staged) == 0 &&
                dms_d1_verify_edit_output(source, staged, intent) ==
                    DMS_D1_INTEGRITY_OK, "actual staged bytes match independent intent");
            check(fclose(staged) == 0, "close staged stream");
        }
    }
    check(fseek(source, 0L, SEEK_SET) == 0 &&
        fread(staged_bytes, 1U, length, source) == length &&
        fgetc(source) == EOF && !ferror(source) &&
        memcmp(staged_bytes, fixture, length) == 0, "original fixture unchanged");
    check(fclose(source) == 0, "close original stream");
}

static void test_independent_d1_integrity(void)
{
    DmsD1EditIntent intent;
    DmsLivesPatch lives;
    DmsBytePatch byte;
    DmsStatsPatch plan;
    DmsFieldsStatus status;
    DmsTimedEffectEdits effects;
    unsigned long ammo[DMS_MAX_WEAPONS];
    unsigned int i;
    prepare_fixture(0);
    put_i32(0x13b9U, 10L*65536L);
    fixture[5499U] = 0x5aU;
    if (!write_fixture(5500U)) {
        check(0, "independent fixture created");
        return;
    }
    memset(&intent, 0, sizeof(intent));
    intent.lives = 7U;
    status = dms_prepare_lives_patch("dms_fields_test.tmp", 7U, &lives);
    if (status == DMS_FIELDS_OK) {
        byte.file_offset = lives.file_offset;
        byte.original_value = lives.original_value;
        byte.new_value = lives.new_value;
    }
    check_independent_plan(status, &intent, &byte, 1U);

    intent.groups = DMS_D1_EDIT_STATS;
    intent.energy = 8093696L; /* 123.5 */
    intent.shields = -65536L;
    status = dms_prepare_stats_patch("dms_fields_test.tmp", 7U, "123.5", "-1", &plan);
    check_independent_plan(status, &intent, plan.bytes, plan.count);

    intent.groups |= DMS_D1_EDIT_PRIMARY;
    intent.primary = 0x17U;
    status = dms_prepare_primary_weapon_patch("dms_fields_test.tmp",
        7U, "123.5", "-1", 0x17U, &plan);
    check_independent_plan(status, &intent, plan.bytes, plan.count);

    intent.groups |= DMS_D1_EDIT_AMMO;
    intent.secondary = 0x0fU;
    intent.inventory = 0x0c4fUL;
    intent.vulcan = 65535UL;
    memset(ammo, 0, sizeof(ammo));
    for (i = 0U; i < 5U; ++i) {
        ammo[i] = 256UL+i;
        intent.secondary_ammo[i] = 256UL+i;
    }
    status = dms_prepare_ammunition_patch("dms_fields_test.tmp",
        7U, "123.5", "-1", 0x17U, 0x0fU, 0x0c4fUL, 65535UL, ammo, &plan);
    check_independent_plan(status, &intent, plan.bytes, plan.count);
    if (status == DMS_FIELDS_OK) {
        intent.groups |= DMS_D1_EDIT_EFFECTS;
        intent.cloak = DMS_D1_EDIT_RENEW;
        intent.invulnerable = DMS_D1_EDIT_OFF;
        effects.cloaked = DMS_EFFECT_RENEW_30;
        effects.invulnerable = DMS_EFFECT_OFF;
        status = dms_extend_timed_effect_patch("dms_fields_test.tmp", &effects, &plan);
        check_independent_plan(status, &intent, plan.bytes, plan.count);
    }
    if (status == DMS_FIELDS_OK) {
        intent.groups |= DMS_D1_EDIT_LASER;
        intent.laser = 255U;
        status = dms_extend_laser_level_patch("dms_fields_test.tmp", 255U, &plan);
        check_independent_plan(status, &intent, plan.bytes, plan.count);
    }
    check(remove("dms_fields_test.tmp") == 0, "independent fixture removed");
}

int main(void)
{
    test_valid(0);
    test_valid(1);
    test_full_player_truncation(0);
    test_full_player_truncation(1);
    test_settings_boundaries(0);
    test_settings_boundaries(1);
    test_d1_cheat_status_independent_of_score();
    test_d2_nonboolean_cheat_value();
    test_d2_charge_footer();
    test_d2_demo_edition_hint();
    test_lives_patch_plan(0);
    test_lives_patch_plan(1);
    test_stats_patch_plan(0);
    test_stats_patch_plan(1);
    test_primary_weapon_patch_plan(0);
    test_primary_weapon_patch_plan(1);
    test_ammunition_patch_plan(0);
    test_ammunition_patch_plan(1);
    test_ammunition_capacities();
    test_timed_effects(0);
    test_timed_effects(1);
    test_laser_level_edit(0);
    test_laser_level_edit(1);
    test_vulcan_game_display(0);
    test_vulcan_game_display(1);
    test_text_boundaries(0);
    test_text_boundaries(1);
    test_empty_mission(0);
    test_empty_mission(1);
    test_signed_boundaries(0);
    test_signed_boundaries(1);
    test_failure_output_cleared();
    test_independent_d1_integrity();
    test_invalid_cases();

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d of %d checks\n", failures, checks);
        return 1;
    }
    printf("PASS: %d C89 save-field tests\n", checks);
    return 0;
}
