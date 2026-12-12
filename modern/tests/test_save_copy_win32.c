/* Native Win32 integration tests for exclusive new-file creation.
   Every save is synthetic; no game assets or private player files required. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "../core/dms_fields.h"
#include "../core/dms_fixed16.h"
#include "../win32/dms_save_copy.h"

#include <stdio.h>
#include <string.h>

static unsigned char fixture[8192];
static unsigned char result[8192];
static int failures = 0;
static int checks = 0;

static void check(int condition, const char *label)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", label);
    }
}

static void set_i32(unsigned int index, unsigned long number)
{
    fixture[index] = (unsigned char)(number & 255UL);
    fixture[index + 1U] = (unsigned char)((number >> 8) & 255UL);
    fixture[index + 2U] = (unsigned char)((number >> 16) & 255UL);
    fixture[index + 3U] = (unsigned char)((number >> 24) & 255UL);
}

static unsigned int fixture_length(int d2)
{
    unsigned int size = d2 ? 0x1757U + 952U : 0x143FU;
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int i;

    for (i = 0U; i < sizeof(fixture); ++i) {
        fixture[i] = (unsigned char)((i * 17U + 39U) & 0xFFU);
    }
    memcpy(fixture, "DGSS", 4U);
    set_i32(4U, d2 ? 22UL : 7UL);
    fixture[base + 40U] = 3U;
    set_i32(base + 32U, 98305UL); /* 1.500015258789... */
    set_i32(base + 36U, 0xFFFF8000UL); /* -0.5 exactly. */
    if (d2) {
        unsigned int suffix = size - 952U;
        /* D2 registered v22: 20 previous-super flags and the secret-visit
           sentinel are independently checked by the read-only decoder. */
        memset(fixture + suffix + 4U, 0, 20U);
        set_i32(size - 8U, 1UL);
        set_i32(size - 4U, 65536UL);
    }
    return size;
}

static int save_data(const char *file_name, unsigned int size)
{
    FILE *output = fopen(file_name, "wb");
    int okay;

    if (output == NULL) {
        return 0;
    }
    okay = fwrite(fixture, 1U, size, output) == size;
    if (fclose(output) != 0) {
        okay = 0;
    }
    return okay;
}

static int read_data(const char *file_name, unsigned int size)
{
    FILE *input = fopen(file_name, "rb");
    int okay;

    if (input == NULL) {
        return 0;
    }
    okay = fread(result, 1U, size, input) == size;
    if (okay && fgetc(input) != EOF) {
        okay = 0; /* Reject unexpected size increases. */
    }
    if (fclose(input) != 0) {
        okay = 0;
    }
    return okay;
}

static void test_save_copy(int d2)
{
    const char *source = d2 ? "dms-d2-source.sg0" : "dms-d1-source.sg0";
    const char *destination = d2 ? "dms-d2-copy.sg1" : "dms-d1-copy.sg1";
    const char *corrupt = d2 ? "dms-d2-corrupt.sg0" : "dms-d1-corrupt.sg0";
    const char *outbad = d2 ? "dms-d2-outbad.sg1" : "dms-d1-outbad.sg1";
    unsigned int size = fixture_length(d2);
    unsigned int offset = (d2 ? 0x16BDU : 0x13BDU) + 40U;
    unsigned int i;
    DmsSaveFields fields;
    DmsSaveCopyStatus status;
    unsigned char expected_byte;

    DeleteFileA(source);
    DeleteFileA(destination);
    DeleteFileA(corrupt);
    DeleteFileA(outbad);
    check(save_data(source, size), "create synthetic source");

    status = dms_save_lives_as_copy(source, destination, 255U);
    check(status == DMS_SAVE_COPY_OK, "new destination can be created");
    if (status == DMS_SAVE_COPY_OK) {
        check(read_data(destination, size), "copy retains exact length");
        if (read_data(destination, size)) {
            for (i = 0U; i < size; ++i) {
                expected_byte = i == offset ? 255U : fixture[i];
                if (result[i] != expected_byte) {
                    break;
                }
            }
            check(i == size, "all copied bytes match except edited lives");
        }
        check(dms_read_save_fields(destination, &fields) == DMS_FIELDS_OK,
              "patched save is independently readable");
        check(fields.lives == 255U, "patched save contains 255 lives");
    }

    check(read_data(source, size), "original is readable after editing");
    check(memcmp(fixture, result, size) == 0,
          "original source bytes remain unchanged");

    status = dms_save_lives_as_copy(source, destination, 7U);
    check(status == DMS_SAVE_COPY_DESTINATION_EXISTS,
          "a second request never overwrites an existing copy");
    if (read_data(destination, size)) {
        check(result[offset] == 255U, "existing destination remains intact");
    }

    status = dms_save_lives_as_copy(source, source, 9U);
    check(status == DMS_SAVE_COPY_DESTINATION_EXISTS,
          "using the original path as target is blocked");
    check(read_data(source, size) && result[offset] == 3U,
          "same-path attempt leaves original unchanged");

    status = dms_save_lives_as_copy(source, outbad, 256U);
    check(status == DMS_SAVE_COPY_LIVES_OUT_OF_RANGE,
          "out-of-range lives rejected before creating file");
    check(GetFileAttributesA(outbad) == INVALID_FILE_ATTRIBUTES,
          "out-of-range value does not leave a destination");

    /* Header check happens before output file creation. */
    fixture[4] = 99U;
    check(save_data(corrupt, size), "create corrupt header source");
    status = dms_save_lives_as_copy(corrupt, outbad, 20U);
    check(status == DMS_SAVE_COPY_INVALID_SOURCE,
          "unsupported version cannot be edited");
    check(GetFileAttributesA(outbad) == INVALID_FILE_ATTRIBUTES,
          "unsupported source does not leave a destination");

    check(DeleteFileA(source) != 0, "remove original test source");
    check(DeleteFileA(destination) != 0, "remove edited test copy");
    check(DeleteFileA(corrupt) != 0, "remove invalid test source");
}

static void test_stats_copy(int d2)
{
    const char *source = d2 ? "dms-d2-stats.sg0" : "dms-d1-stats.sg0";
    const char *destination = d2 ? "dms-d2-stats.sg1" : "dms-d1-stats.sg1";
    const char *same = d2 ? "dms-d2-identical.sg2" : "dms-d1-identical.sg2";
    const char *invalid = d2 ? "dms-d2-invalid.sg3" : "dms-d1-invalid.sg3";
    unsigned int size = fixture_length(d2);
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int i;
    unsigned long energy = 19668992UL; /* 300.125 in signed 16.16. */
    unsigned long shields = 0xFFFF8000UL; /* -0.5; unchanged. */
    unsigned char expected;
    char old_energy[32];
    char old_shields[32];
    DmsSaveCopyStatus status;
    DmsSaveFields values;

    DeleteFileA(source);
    DeleteFileA(destination);
    DeleteFileA(same);
    DeleteFileA(invalid);
    check(save_data(source, size), "create stats source fixture");

    status = dms_save_stats_as_copy(source, destination, 4U,
                                    "300.12500", "-0.50000");
    check(status == DMS_SAVE_COPY_OK, "energy/shields/lives copy created");
    if (status == DMS_SAVE_COPY_OK) {
        check(read_data(destination, size), "stats copy retains source length");
        if (read_data(destination, size)) {
            for (i = 0U; i < size; ++i) {
                expected = fixture[i];
                if (i >= base + 32U && i < base + 36U) {
                    expected = (unsigned char)
                        ((energy >> (8U * (i - (base + 32U)))) & 255UL);
                } else if (i >= base + 36U && i < base + 40U) {
                    expected = (unsigned char)
                        ((shields >> (8U * (i - (base + 36U)))) & 255UL);
                } else if (i == base + 40U) {
                    expected = 4U;
                }
                if (result[i] != expected) {
                    break;
                }
            }
            check(i == size, "only allowed player stats bytes differ");
        }
        check(dms_read_save_fields(destination, &values) ==
              DMS_FIELDS_OK, "stats copy reopens through read-only reader");
        check(values.lives == 4U, "lives changed to four");
        check(values.energy_raw == (long)energy,
              "exact signed 16.16 energy saved");
        check(values.shields_raw == -32768L,
              "unchanged negative shields preserved");
    }

    check(read_data(source, size) && memcmp(result, fixture, size) == 0,
          "original source byte-for-byte untouched by stats write");
    check(dms_save_stats_as_copy(source, destination, 7U,
                                "100", "100") ==
          DMS_SAVE_COPY_DESTINATION_EXISTS,
          "stats writer refuses any existing destination");
    check(dms_save_stats_as_copy(source, source, 7U,
                                "100", "100") ==
          DMS_SAVE_COPY_DESTINATION_EXISTS,
          "stats writer rejects the original path");
    check(read_data(source, size) && memcmp(result, fixture, size) == 0,
          "same-path attempt cannot change source");

    check(dms_format_fixed16(98305L, old_energy,
                             sizeof(old_energy)),
          "format original sub-unit energy exactly");
    check(dms_format_fixed16(-32768L, old_shields,
                             sizeof(old_shields)),
          "format original negative shields exactly");
    status = dms_save_stats_as_copy(source, same, 3U,
                                   old_energy, old_shields);
    check(status == DMS_SAVE_COPY_OK, "unchanged values accepted");
    check(read_data(same, size) &&
          memcmp(result, fixture, size) == 0,
          "unchanged decimal inputs preserve every single source byte");

    check(dms_save_stats_as_copy(source, invalid, 3U,
                                "32768", "0") ==
          DMS_SAVE_COPY_INVALID_FIXED_VALUE,
          "positive 16.16 overflow rejected");
    check(GetFileAttributesA(invalid) == INVALID_FILE_ATTRIBUTES,
          "invalid energy does not create a destination");
    check(dms_save_stats_as_copy(source, invalid, 3U,
                                "0", "-32768.00002") ==
          DMS_SAVE_COPY_INVALID_FIXED_VALUE,
          "negative 16.16 overflow rejected");
    check(dms_save_stats_as_copy(source, invalid, 3U,
                                "1,5", "3") ==
          DMS_SAVE_COPY_INVALID_FIXED_VALUE,
          "ambiguous comma decimal rejected");
    check(dms_save_stats_as_copy(source, invalid, 3U,
                                "0", "1.123456") ==
          DMS_SAVE_COPY_INVALID_FIXED_VALUE,
          "more than five decimal places rejected");
    check(GetFileAttributesA(invalid) == INVALID_FILE_ATTRIBUTES,
          "all invalid fixed-point input leaves no new file");

    check(DeleteFileA(source) != 0, "remove stats source fixture");
    check(DeleteFileA(destination) != 0, "remove stats edited copy");
    check(DeleteFileA(same) != 0, "remove byte-identical stats copy");
}

static void test_primary_weapon_copy(int d2)
{
    const char *source = d2 ? "dms-d2-primary.sg0" : "dms-d1-primary.sg0";
    const char *destination = d2 ? "dms-d2-primary.sg1" : "dms-d1-primary.sg1";
    const char *unchanged = d2 ? "dms-d2-primary-noop.sg2" :
                                "dms-d1-primary-noop.sg2";
    const char *bad = d2 ? "dms-d2-primary-invalid.sg3" :
                           "dms-d1-primary-invalid.sg3";
    unsigned int size = fixture_length(d2);
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int settings = base + (d2 ? 144U : 116U);
    unsigned int before_mask = d2 ? 0xF003U : 0xC3U;
    unsigned int after_mask = d2 ? 0xF005U : 0xC5U;
    unsigned int i;
    unsigned char expected;
    char energy[40];
    char shields[40];
    DmsSaveFields values;
    DmsSaveCopyStatus status;

    DeleteFileA(source);
    DeleteFileA(destination);
    DeleteFileA(unchanged);
    DeleteFileA(bad);

    fixture_length(d2);
    fixture[base + 46U] = (unsigned char)(before_mask & 255U);
    if (d2) {
        fixture[base + 47U] = (unsigned char)(before_mask >> 8);
    }
    fixture[settings] = 0U; /* Laser remains selected and cannot be disabled. */
    check(save_data(source, size), "primary-weapon fixture created");
    check(dms_format_fixed16(98305L, energy, sizeof(energy)),
          "exact original energy formatted");
    check(dms_format_fixed16(-32768L, shields, sizeof(shields)),
          "exact original shields formatted");

    status = dms_save_primary_weapons_as_copy(
        source, destination, 3U, energy, shields, after_mask);
    check(status == DMS_SAVE_COPY_OK, "primary weapons saved to new copy");
    if (status == DMS_SAVE_COPY_OK) {
        check(read_data(destination, size), "primary copy has same byte count");
        if (read_data(destination, size)) {
            for (i = 0U; i < size; ++i) {
                expected = fixture[i];
                if (i == base + 46U) {
                    expected = (unsigned char)(after_mask & 255U);
                } else if (d2 && i == base + 47U) {
                    expected = (unsigned char)(after_mask >> 8);
                }
                if (result[i] != expected) {
                    break;
                }
            }
            check(i == size,
                  "only primary mask bytes differ; unknown bits preserved");
        }
        check(dms_read_save_fields(destination, &values) == DMS_FIELDS_OK,
              "primary copy parses");
        check(values.primary_weapon_flags == after_mask,
              "new ownership mask reads back exactly");
    }

    check(read_data(source, size) && memcmp(result, fixture, size) == 0,
          "source left byte-exact after primary weapon edit");

    check(dms_save_primary_weapons_as_copy(
              source, unchanged, 3U, energy, shields, before_mask) ==
          DMS_SAVE_COPY_OK, "unchanged primary flags save succeeds");
    check(read_data(unchanged, size) && memcmp(result, fixture, size) == 0,
          "no-op primary flags copy is byte-for-byte identical");

    check(dms_save_primary_weapons_as_copy(
              source, bad, 3U, energy, shields, before_mask ^ 1U) ==
          DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
          "Laser ownership bit cannot be removed");
    check(dms_save_primary_weapons_as_copy(
              source, bad, 3U, energy, shields, before_mask ^ (d2 ? 0x4000U : 0x80U)) ==
          DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
          "D1/D2 unknown bits cannot be changed");
    check(GetFileAttributesA(bad) == INVALID_FILE_ATTRIBUTES,
          "invalid ownership edits create no output");
    if (d2) {
        unsigned int super_bit = 1U << DMS_D2_SUPER_LASER_SLOT;
        unsigned int unusual_mask = before_mask | super_bit;

        check(dms_save_primary_weapons_as_copy(
                  source, bad, 3U, energy, shields, unusual_mask) ==
              DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
              "D2 Save-copy rejects added Super Laser pseudo-bit");
        check(GetFileAttributesA(bad) == INVALID_FILE_ATTRIBUTES,
              "rejected D2 pseudo-bit creates no stage or copy");

        fixture[base + 46U] = (unsigned char)(unusual_mask & 255U);
        check(save_data(source, size), "historical D2 pseudo-bit source created");
        status = dms_save_primary_weapons_as_copy(
            source, bad, 3U, energy, shields, after_mask | super_bit);
        check(status == DMS_SAVE_COPY_OK,
              "D2 Save-copy permits normal edits preserving set pseudo-bit");
        check(read_data(bad, size) &&
              result[base + 46U] == (unsigned char)((after_mask | super_bit) & 255U),
              "copy retains existing D2 Super Laser pseudo-bit exactly");
        check(DeleteFileA(bad) != 0,
              "remove synthetic historical pseudo-bit copy");

        check(dms_save_primary_weapons_as_copy(
                  source, bad, 3U, energy, shields, after_mask) ==
              DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
              "D2 Save-copy refuses to clear existing pseudo-bit");
        check(GetFileAttributesA(bad) == INVALID_FILE_ATTRIBUTES &&
              read_data(source, size) && memcmp(result, fixture, size) == 0,
              "rejected D2 pseudo-bit removal leaves all source bytes intact");

        fixture[base + 46U] = (unsigned char)(before_mask & 255U);
        check(save_data(source, size), "restore original D2 Save-copy fixture");
    }

    /* The currently equipped Vulcan slot must also be protected. */
    fixture[settings] = 1U;
    check(save_data(source, size), "rewrite fixture with Vulcan equipped");
    check(dms_save_primary_weapons_as_copy(
              source, bad, 3U, energy, shields, after_mask) ==
          DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
          "selected primary weapon cannot be removed");
    check(GetFileAttributesA(bad) == INVALID_FILE_ATTRIBUTES,
          "selected weapon rejection cannot create output");

    check(dms_save_primary_weapons_as_copy(
              source, destination, 3U, energy, shields, before_mask) ==
          DMS_SAVE_COPY_DESTINATION_EXISTS,
          "primary writer never overwrites existing output");
    check(DeleteFileA(source) != 0, "remove primary fixture");
    check(DeleteFileA(destination) != 0, "remove primary edited copy");
    check(DeleteFileA(unchanged) != 0, "remove primary no-op copy");
}

static void test_d2_unrecognized_variant_refused(void)
{
    const char *source = "dms-d2-unverified.sg0";
    const char *output = "dms-d2-unverified-copy.sg1";
    unsigned int size = fixture_length(1);
    DmsLivesPatch patch;

    DeleteFileA(source);
    DeleteFileA(output);
    /* Strip the registered footer: the file remains readable, but its
       historical D2 edition cannot safely be established for writing. */
    check(save_data(source, size - 952U),
          "create unsupported D2 save variant");
    check(dms_prepare_lives_patch(source, 5U, &patch) ==
          DMS_FIELDS_UNSUPPORTED_FORMAT,
          "unrecognized D2 variant is rejected by patch planner");
    check(dms_save_lives_as_copy(source, output, 5U) ==
          DMS_SAVE_COPY_INVALID_SOURCE,
          "unverified D2 source cannot be written");
    check(GetFileAttributesA(output) == INVALID_FILE_ATTRIBUTES,
          "unverified D2 attempt produces no file");
    check(DeleteFileA(source) != 0, "remove unverified D2 fixture");
}

static void test_direct_save_with_backup(int d2)
{
    const char *source = d2 ? "dms-d2-direct.sg0" : "dms-d1-direct.sg0";
    unsigned int size = fixture_length(d2);
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int mask = (unsigned int)fixture[base + 46U];
    char energy[40];
    char shields[40];
    char backup1[MAX_PATH];
    char backup2[MAX_PATH];
    char failure_backup[MAX_PATH];
    char staged[MAX_PATH];
    DmsSaveCopyStatus status;

    if (d2) {
        mask |= (unsigned int)fixture[base + 47U] << 8U;
    }
    DeleteFileA(source);
    check(save_data(source, size), "direct save source fixture created");
    check(dms_format_fixed16(98305L, energy, sizeof(energy)),
          "source energy formatted exactly for direct save");
    check(dms_format_fixed16(-32768L, shields, sizeof(shields)),
          "source shields formatted exactly for direct save");

    if (d2) {
        char rejected_backup[MAX_PATH];
        rejected_backup[0] = '\0';
        check(dms_save_primary_weapons_with_backup(
                  source, 9U, energy, shields,
                  mask ^ (1U << DMS_D2_SUPER_LASER_SLOT),
                  rejected_backup, sizeof(rejected_backup)) ==
              DMS_SAVE_COPY_UNSAFE_WEAPON_SELECTION,
              "D2 Direct Save rejects attempted pseudo-bit change");
        check(rejected_backup[0] == '\0' &&
              read_data(source, size) &&
              memcmp(result, fixture, size) == 0,
              "rejected Direct Save leaves canonical bytes and backup path intact");
    }

    backup1[0] = '\0';
    status = dms_save_primary_weapons_with_backup(
        source, 9U, energy, shields, mask, backup1, sizeof(backup1));
    check(status == DMS_SAVE_COPY_OK, "direct save creates verified version");
    check(strncmp(backup1, source, strlen(source)) == 0 &&
          strstr(backup1, ".sg0-") != NULL &&
          strstr(backup1, "T") != NULL &&
          strstr(backup1, "Z") != NULL,
          "backup uses UTC timestamp suffix on original filename");
    check(read_data(backup1, size) &&
          memcmp(result, fixture, size) == 0,
          "first backup preserves original bytes exactly");
    check(read_data(source, size) &&
          result[base + 40U] == 9U,
          "original SG slot path now holds validated edit");

    backup2[0] = '\0';
    status = dms_save_primary_weapons_with_backup(
        source, 10U, energy, shields, mask, backup2, sizeof(backup2));
    check(status == DMS_SAVE_COPY_OK, "repeated direct save succeeds");
    check(strcmp(backup1, backup2) != 0,
          "timestamp collision never overwrites an older backup");
    check(read_data(backup2, size) &&
          result[base + 40U] == 9U,
          "second backup contains preceding version");
    check(read_data(backup1, size) &&
          memcmp(result, fixture, size) == 0,
          "first backup remains untouched after further saves");

    status = dms_save_primary_weapons_with_backup(
        source, 10U, energy, shields, mask,
        failure_backup, sizeof(failure_backup));
    check(status == DMS_SAVE_COPY_NO_CHANGES,
          "clean values create no superfluous backup");
    check(failure_backup[0] == '\0',
          "no-op save has no backup path");

    /* Deliberately fail after original -> timestamp backup has succeeded.
       The algorithm must restore original -> original name and remove
       only the newly created staging file. */
    dms_test_fail_next_stage_move();
    failure_backup[0] = '\0';
    status = dms_save_primary_weapons_with_backup(
        source, 11U, energy, shields, mask,
        failure_backup, sizeof(failure_backup));
    check(status == DMS_SAVE_COPY_REPLACE_FAILED,
          "injected second-rename failure reported");
    check(failure_backup[0] == '\0',
          "automatic rollback leaves no recovery-only backup path");
    check(read_data(source, size) &&
          result[base + 40U] == 10U,
          "failed replacement restores original slot filename and bytes");
    check(read_data(backup1, size) &&
          memcmp(result, fixture, size) == 0,
          "rollback does not destroy an earlier backup");

    strcpy(staged, backup2);
    strcat(staged, ".dms-new");
    check(GetFileAttributesA(staged) == INVALID_FILE_ATTRIBUTES,
          "no temporary file left after success or rollback");
    check(dms_save_primary_weapons_with_backup(
        source, 12U, "40000", shields, mask,
        failure_backup, sizeof(failure_backup)) ==
        DMS_SAVE_COPY_INVALID_FIXED_VALUE,
        "invalid edit does not begin file rotation");
    check(read_data(source, size) && result[base + 40U] == 10U,
          "invalid numeric input preserves original slot");

    check(DeleteFileA(source) != 0, "remove edited direct-save source");
    check(DeleteFileA(backup1) != 0, "remove first synthetic timestamp backup");
    check(DeleteFileA(backup2) != 0, "remove second synthetic timestamp backup");
}

/* Restore a historical backup without changing it, while preserving
   the current slot under a fresh UTC backup. Both games use only
   synthetic save fixtures; no copyrighted game data is required. */
static void test_backup_restore(int d2)
{
    const char *source = d2 ? "dms-d2-restore.sg0" : "dms-d1-restore.sg0";
    unsigned int size = fixture_length(d2);
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int mask = (unsigned int)fixture[base + 46U];
    char initial_backup[MAX_PATH];
    char current_backup[MAX_PATH];
    char next_backup[MAX_PATH];
    char energy[40];
    char shields[40];
    DmsSaveCopyStatus status;

    if (d2) {
        mask |= (unsigned int)fixture[base + 47U] << 8U;
    }
    check(save_data(source, size), "restore input fixture created");
    check(dms_format_fixed16(98305L, energy, sizeof(energy)),
          "restore source energy formatted");
    check(dms_format_fixed16(-32768L, shields, sizeof(shields)),
          "restore source shields formatted");

    initial_backup[0] = '\0';
    status = dms_save_primary_weapons_with_backup(
        source, 9U, energy, shields, mask,
        initial_backup, sizeof(initial_backup));
    check(status == DMS_SAVE_COPY_OK, "restore setup: direct save creates original backup");
    check(read_data(source, size) && result[base + 40U] == 9U,
          "restore setup: current slot contains edited lives");

    current_backup[0] = '\0';
    status = dms_restore_save_from_backup(
        source, initial_backup, current_backup, sizeof(current_backup));
    check(status == DMS_SAVE_COPY_OK, "selected UTC backup restores successfully");
    check(current_backup[0] != '\0' &&
          strcmp(current_backup, initial_backup) != 0,
          "restoring creates a fresh backup for the current slot");
    check(read_data(source, size) &&
          memcmp(result, fixture, size) == 0,
          "restored canonical slot equals chosen backup byte for byte");
    check(read_data(initial_backup, size) &&
          memcmp(result, fixture, size) == 0,
          "selected historical backup is never changed");
    check(read_data(current_backup, size) &&
          result[base + 40U] == 9U,
          "new backup contains the previous current slot");

    next_backup[0] = '\0';
    status = dms_restore_save_from_backup(
        source, initial_backup, next_backup, sizeof(next_backup));
    check(status == DMS_SAVE_COPY_NO_CHANGES && next_backup[0] == '\0',
          "restoring already-identical data does not create another backup");

    status = dms_restore_save_from_backup(
        source, "not-this-pilot.sg0-2026-12-06T00-00-00Z",
        next_backup, sizeof(next_backup));
    check(status == DMS_SAVE_COPY_INVALID_BACKUP,
          "backup from unrelated pilot is rejected");
    check(read_data(source, size) && memcmp(result, fixture, size) == 0,
          "bad backup selection leaves current slot untouched");

    /* Simulate a failure after the previous current slot has been renamed:
       it must be moved back, and the selected historical version survives. */
    dms_test_fail_next_stage_move();
    next_backup[0] = '\0';
    status = dms_restore_save_from_backup(
        source, current_backup, next_backup, sizeof(next_backup));
    check(status == DMS_SAVE_COPY_REPLACE_FAILED,
          "restore second-rename failure is reported");
    check(next_backup[0] == '\0',
          "successful restore rollback clears emergency recovery path");
    check(read_data(source, size) &&
          memcmp(result, fixture, size) == 0,
          "failed restore keeps exact original canonical slot bytes");
    check(read_data(current_backup, size) &&
          result[base + 40U] == 9U,
          "failed restore leaves selected backup intact");
    check(read_data(initial_backup, size) &&
          memcmp(result, fixture, size) == 0,
          "restore failure preserves still-older backup");

    check(DeleteFileA(source) != 0, "remove restored canonical synthetic save");
    check(DeleteFileA(initial_backup) != 0,
          "remove historical synthetic backup");
    check(DeleteFileA(current_backup) != 0,
          "remove previous-current synthetic backup");
}

/* Absolute local NTFS fixtures exercise the production native activation
   in BOTH Direct Save and Restore. Legacy relative-path tests above still
   exercise the original two-MoveFileA rollback and are unchanged.
   All test files live in a fresh, uniquely named directory. */
static void test_native_ntfs_save_restore(int d2)
{
    char cwd[MAX_PATH];
    char folder[MAX_PATH];
    char source[MAX_PATH];
    char first_backup[MAX_PATH];
    char interrupted_backup[MAX_PATH];
    char current_backup[MAX_PATH];
    char stage[MAX_PATH];
    char energy[40];
    char shields[40];
    DWORD length;
    unsigned int size = fixture_length(d2);
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int mask = (unsigned int)fixture[base + 46U];
    DmsSaveCopyStatus status;

    length = GetCurrentDirectoryA(sizeof(cwd), cwd);
    if (length == 0U || length >= sizeof(cwd) ||
        strlen(cwd) > MAX_PATH - 92U) {
        check(0, "native NTFS fixture directory path is short enough");
        return;
    }
    sprintf(folder, "%s\\dms-ntfs-%lu-%lu-%u", cwd,
            (unsigned long)GetCurrentProcessId(),
            (unsigned long)GetTickCount(), (unsigned int)d2);
    if (!CreateDirectoryA(folder, NULL)) {
        check(0, "create exclusive native NTFS test directory");
        return;
    }
    sprintf(source, "%s\\slot.sg0", folder);
    if (d2) {
        mask |= (unsigned int)fixture[base + 47U] << 8U;
    }
    check(save_data(source, size), "native: create synthetic DGSS source");
    check(dms_format_fixed16(98305L, energy, sizeof(energy)) &&
          dms_format_fixed16(-32768L, shields, sizeof(shields)),
          "native: exact player values prepared");

    first_backup[0] = '\0';
    status = dms_save_primary_weapons_with_backup(
        source, 9U, energy, shields, mask,
        first_backup, sizeof(first_backup));
    check(status == DMS_SAVE_COPY_OK &&
          dms_test_last_activation_was_ntfs(),
          "native: direct Save uses guarded local-NTFS activation");
    if (status != DMS_SAVE_COPY_OK) {
        return; /* Do not blindly delete unexpectedly retained evidence. */
    }
    check(read_data(first_backup, size) &&
          memcmp(result, fixture, size) == 0,
          "native: independent UTC backup is byte-exact original");
    check(read_data(source, size) && result[base + 40U] == 9U,
          "native: canonical slot contains saved edit");

    /* Simulate failure at the native commit boundary, AFTER the fresh
       independent original backup was flushed and fully verified.
       A genuine partial native error is not induced by this hook. */
    dms_test_fail_next_ntfs_replace();
    interrupted_backup[0] = '\0';
    status = dms_save_primary_weapons_with_backup(
        source, 10U, energy, shields, mask,
        interrupted_backup, sizeof(interrupted_backup));
    check(status == DMS_SAVE_COPY_ROLLBACK_FAILED &&
          dms_test_last_activation_was_ntfs() &&
          interrupted_backup[0] != '\0',
          "native: injected commit failure requires manual recovery review");
    check(read_data(source, size) && result[base + 40U] == 9U,
          "native: pre-commit failure leaves current canonical unchanged");
    check(read_data(interrupted_backup, size) &&
          result[base + 40U] == 9U,
          "native: failed commit retains exact independent original backup");
    check(read_data(first_backup, size) &&
          memcmp(result, fixture, size) == 0,
          "native: failed commit retains older backup generation");

    strcpy(stage, interrupted_backup);
    strcat(stage, ".dms-new");
    check(read_data(stage, size) && result[base + 40U] == 10U,
          "native: failed commit keeps verified staged output for review");

    /* All failure evidence was checked above and belongs to this
       exclusive disposable fixture. Remove only those test files. */
    check(DeleteFileA(stage) != 0, "native: clean synthetic failed stage");
    check(DeleteFileA(interrupted_backup) != 0,
          "native: clean synthetic independent failure backup");

    /* Exercise the same failure boundary during RESTORE, preserving
       the current canonical and selected historical backup unchanged. */
    dms_test_fail_next_ntfs_replace();
    current_backup[0] = '\0';
    status = dms_restore_save_from_backup(
        source, first_backup, current_backup, sizeof(current_backup));
    check(status == DMS_SAVE_COPY_ROLLBACK_FAILED &&
          dms_test_last_activation_was_ntfs() &&
          current_backup[0] != '\0',
          "native: injected Restore failure reports independent backup");
    check(read_data(source, size) && result[base + 40U] == 9U,
          "native: failed Restore retains exact previous current slot");
    check(read_data(current_backup, size) &&
          result[base + 40U] == 9U,
          "native: failed Restore leaves byte-exact current-slot backup");
    check(read_data(first_backup, size) &&
          memcmp(result, fixture, size) == 0,
          "native: failed Restore never changes selected historical backup");
    strcpy(stage, current_backup);
    strcat(stage, ".dms-new");
    check(read_data(stage, size) &&
          memcmp(result, fixture, size) == 0,
          "native: failed Restore keeps exact staged historical bytes");
    check(DeleteFileA(stage) != 0,
          "native: remove inspected synthetic Restore failed stage");
    check(DeleteFileA(current_backup) != 0,
          "native: remove inspected synthetic Restore backup");

    current_backup[0] = '\0';
    status = dms_restore_save_from_backup(
        source, first_backup, current_backup, sizeof(current_backup));
    check(status == DMS_SAVE_COPY_OK &&
          dms_test_last_activation_was_ntfs(),
          "native: Restore shares the exact same NTFS activation");
    check(read_data(source, size) &&
          memcmp(result, fixture, size) == 0,
          "native: canonical Restore returns exact historical original");
    check(read_data(current_backup, size) &&
          result[base + 40U] == 9U,
          "native: Restore preserves previous current slot in fresh backup");
    check(read_data(first_backup, size) &&
          memcmp(result, fixture, size) == 0,
          "native: selected historical backup untouched by Restore");

    check(DeleteFileA(source) != 0, "native: remove synthetic canonical");
    check(DeleteFileA(first_backup) != 0,
          "native: remove synthetic first backup");
    check(DeleteFileA(current_backup) != 0,
          "native: remove synthetic Restore backup");
    check(RemoveDirectoryA(folder) != 0,
          "native: remove exclusive empty fixture folder");
}

/* Byte-exact D1 and registered D2 ammunition tests.
   The selected primary and possession masks never change implicitly. */
static void test_ammunition_write_and_restore(int d2)
{
    const char *source = d2 ? "dms-d2-ammo.sg0" : "dms-d1-ammo.sg0";
    const char *copy = d2 ? "dms-d2-ammo-copy.sg1" :
                            "dms-d1-ammo-copy.sg1";
    unsigned int size = fixture_length(d2);
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int count = d2 ? DMS_D2_WEAPONS : DMS_D1_WEAPONS;
    unsigned int ammo_start = base + (d2 ? 50U : 48U);
    unsigned int i;
    unsigned int j;
    unsigned int mask;
    unsigned int secondary_before;
    unsigned int secondary_after;
    unsigned long player_flags_original;
    unsigned long player_flags_after;
    unsigned int secondary_mask_offset = base + (d2 ? 48U : 47U);
    unsigned int expected;
    unsigned int before_vulcan;
    unsigned int new_vulcan;
    unsigned int original_missiles[DMS_MAX_WEAPONS];
    unsigned long missiles[DMS_MAX_WEAPONS];
    char energy[40];
    char shields[40];
    char backup[MAX_PATH];
    char newer_backup[MAX_PATH];
    DmsSaveFields fields;
    DmsSaveCopyStatus status;

    DeleteFileA(source);
    DeleteFileA(copy);
    fixture_length(d2);
    if (d2) {
        unsigned int proximity = ammo_start + count * 2U + 2U * 2U;
        unsigned int smart_mine = ammo_start + count * 2U + 7U * 2U;

        /* This random-byte fixture previously contained unsafe D2 bomb
           counts. Normalize only synthetic test data (never user saves),
           so later tests can isolate one bomb limit at a time. */
        fixture[proximity] = 7U;
        fixture[proximity + 1U] = 0U;
        fixture[smart_mine] = 8U;
        fixture[smart_mine + 1U] = 0U;
    }
    /* A valid selected secondary in both games. No ammo count change
       should create or remove any flags by itself. */
    fixture[secondary_mask_offset] = 0x09U;
    if (d2) {
        fixture[secondary_mask_offset + 1U] = 0x02U;
    }
    fixture[base + (d2 ? 144U : 116U) + 1U] = 0U;
    check(save_data(source, size), "ammunition fixture created");
    check(dms_read_save_fields(source, &fields) == DMS_FIELDS_OK,
          "read ammunition fixture");
    mask = fields.primary_weapon_flags;
    secondary_before = fields.secondary_weapon_flags;
    secondary_after = secondary_before | 0x02U;
    player_flags_original = fields.player_flags;
    player_flags_after = player_flags_original ^ DMS_FLAG_BLUE_KEY;
    before_vulcan = fields.primary_ammo[1];
    new_vulcan = before_vulcan == 65535U ? 0U : 65535U;
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        original_missiles[i] = fields.secondary_ammo[i];
        missiles[i] = (unsigned long)fields.secondary_ammo[i];
    }
    missiles[0] = original_missiles[0] == 65535U ? 0UL : 65535UL;
    missiles[count - 1U] =
        original_missiles[count - 1U] == 0U ? 1UL : 0UL;
    check(dms_format_fixed16(fields.energy_raw, energy, sizeof(energy)),
          "ammunition energy retains exact fixed16 raw value");
    check(dms_format_fixed16(fields.shields_raw, shields, sizeof(shields)),
          "ammunition shields retain exact fixed16 raw value");

    if (d2) {
        unsigned int bomb_slots[2];
        unsigned int index;
        const char *safe_copy = "dms-d2-bombs-safe-copy.sg7";

        bomb_slots[0] = 2U; /* Proximity */
        bomb_slots[1] = 7U; /* Smart Mines */
        DeleteFileA(safe_copy);
        for (index = 0U; index < 2U; ++index) {
            unsigned int slot = bomb_slots[index];
            unsigned long saved_value = missiles[slot];

            missiles[slot] = 99UL;
            status = dms_save_ammunition_as_copy(
                source, safe_copy, fields.lives, energy, shields, mask,
                secondary_after, player_flags_after,
                (unsigned long)new_vulcan, missiles);
            check(status == DMS_SAVE_COPY_OK,
                  "D2 bomb 99 accepted by the shared Win32 copy writer");
            check(DeleteFileA(safe_copy) != 0,
                  "D2 safe bomb test copy removed");

            missiles[slot] = 100UL;
            status = dms_save_ammunition_as_copy(
                source, safe_copy, fields.lives, energy, shields, mask,
                secondary_after, player_flags_after,
                (unsigned long)new_vulcan, missiles);
            check(status == DMS_SAVE_COPY_INVALID_AMMUNITION &&
                  GetFileAttributesA(safe_copy) == INVALID_FILE_ATTRIBUTES,
                  "D2 bomb 100 rejected before creating staged output");
            backup[0] = '\0';
            status = dms_save_ammunition_with_backup(
                source, fields.lives, energy, shields, mask,
                secondary_after, player_flags_after,
                (unsigned long)new_vulcan, missiles, backup, sizeof(backup));
            check(status == DMS_SAVE_COPY_INVALID_AMMUNITION &&
                  backup[0] == '\0',
                  "D2 bomb 100 rejected before backup rotation");

            missiles[slot] = 65535UL;
            status = dms_save_ammunition_as_copy(
                source, safe_copy, fields.lives, energy, shields, mask,
                secondary_after, player_flags_after,
                (unsigned long)new_vulcan, missiles);
            check(status == DMS_SAVE_COPY_INVALID_AMMUNITION &&
                  GetFileAttributesA(safe_copy) == INVALID_FILE_ATTRIBUTES,
                  "D2 bomb 65535 rejected without creating a copy");
            missiles[slot] = saved_value;
        }
        check(read_data(source, size) &&
              memcmp(result, fixture, size) == 0,
              "D2 bomb safety checks never modify the original save");
    }

    status = dms_save_ammunition_as_copy(
        source, copy, fields.lives, energy, shields, mask,
        secondary_after, player_flags_after, (unsigned long)new_vulcan, missiles);
    check(status == DMS_SAVE_COPY_OK,
          "ammunition new-copy writer verified output");
    if (status == DMS_SAVE_COPY_OK) {
        check(read_data(copy, size), "read exact-length ammo copy");
        if (read_data(copy, size)) {
            for (i = 0U; i < size; ++i) {
                expected = (unsigned int)fixture[i];
                if (i >= base + 28U && i < base + 32U) {
                    expected = (unsigned int)(
                        (player_flags_after >> ((i - base - 28U) * 8U))
                         & 255UL);
                }
                if (i == secondary_mask_offset ||
                    (d2 && i == secondary_mask_offset + 1U)) {
                    expected = (secondary_after >>
                        ((i - secondary_mask_offset) * 8U)) & 255U;
                }
                if (i == ammo_start + 2U || i == ammo_start + 3U) {
                    j = i - ammo_start - 2U;
                    expected = (new_vulcan >> (j * 8U)) & 255U;
                }
                for (j = 0U; j < count; ++j) {
                    unsigned int slot = ammo_start + count * 2U + j * 2U;
                    if (i == slot || i == slot + 1U) {
                        expected = (unsigned int)((missiles[j] >>
                                        ((i - slot) * 8U)) & 255UL);
                    }
                }
                if ((unsigned int)result[i] != expected) {
                    break;
                }
            }
            check(i == size,
                  "ammo copy changes only allowed u16 bytes");
        }
        check(dms_read_save_fields(copy, &fields) == DMS_FIELDS_OK &&
              fields.primary_ammo[1] == new_vulcan &&
              fields.secondary_ammo[0] == (unsigned int)missiles[0] &&
              fields.secondary_ammo[count - 1U] ==
                  (unsigned int)missiles[count - 1U] &&
              fields.primary_weapon_flags == mask &&
              fields.secondary_weapon_flags == secondary_after &&
              fields.player_flags == player_flags_after,
              "ammo copy reopens with exact intended values and mask");
    }
    check(read_data(source, size) && memcmp(result, fixture, size) == 0,
          "ammunition new-copy did not modify source");

    status = dms_save_ammunition_as_copy(
        source, copy, fields.lives, energy, shields, mask,
        secondary_after, player_flags_after, 65536UL, missiles);
    check(status == DMS_SAVE_COPY_INVALID_AMMUNITION ||
          status == DMS_SAVE_COPY_DESTINATION_EXISTS,
          "invalid or colliding ammo copy never replaces output");
    backup[0] = '\0';
    status = dms_save_ammunition_with_backup(
        source, fields.lives, energy, shields, mask,
        secondary_after, player_flags_after, 65536UL, missiles, backup, sizeof(backup));
    check(status == DMS_SAVE_COPY_INVALID_AMMUNITION &&
          backup[0] == '\0', "out-of-range Vulcan rejected before rotation");
    {
        unsigned long preserved = missiles[0];
        missiles[0] = 65536UL;
        status = dms_save_ammunition_with_backup(
            source, fields.lives, energy, shields, mask,
            secondary_after, player_flags_after, (unsigned long)new_vulcan, missiles,
            backup, sizeof(backup));
        check(status == DMS_SAVE_COPY_INVALID_AMMUNITION &&
              backup[0] == '\0',
              "out-of-range secondary ammo rejected before rotation");
        check(read_data(source, size) &&
              memcmp(result, fixture, size) == 0,
              "invalid secondary value cannot modify canonical save");
        missiles[0] = preserved;
    }

    backup[0] = '\0';
    status = dms_save_ammunition_with_backup(
        source, fields.lives, energy, shields, mask,
        secondary_after, player_flags_after, (unsigned long)new_vulcan, missiles,
        backup, sizeof(backup));
    check(status == DMS_SAVE_COPY_OK, "ammo direct Save succeeds");
    check(read_data(backup, size) &&
          memcmp(result, fixture, size) == 0,
          "ammo direct Save preserves exact previous SG as UTC backup");
    check(dms_read_save_fields(source, &fields) == DMS_FIELDS_OK &&
          fields.primary_ammo[1] == new_vulcan &&
          fields.secondary_ammo[0] == (unsigned int)missiles[0] &&
          fields.secondary_weapon_flags == secondary_after &&
          fields.player_flags == player_flags_after,
          "ammo direct Save decodes exact changed values and inventory");
    newer_backup[0] = '\0';
    status = dms_save_ammunition_with_backup(
        source, fields.lives, energy, shields, mask,
        secondary_after, player_flags_after, (unsigned long)new_vulcan, missiles,
        newer_backup, sizeof(newer_backup));
    check(status == DMS_SAVE_COPY_NO_CHANGES &&
          newer_backup[0] == '\0',
          "ammunition no-op creates no duplicate backup");

    /* Test-only failure after preserving current slot in a new
       backup. Rollback must restore the edited version exactly. */
    dms_test_fail_next_stage_move();
    newer_backup[0] = '\0';
    status = dms_save_ammunition_with_backup(
        source, fields.lives, energy, shields, mask,
        secondary_after, player_flags_after, (unsigned long)before_vulcan, missiles,
        newer_backup, sizeof(newer_backup));
    check(status == DMS_SAVE_COPY_REPLACE_FAILED &&
          newer_backup[0] == '\0',
          "ammunition injected rename failure rolls back safely");
    check(dms_read_save_fields(source, &fields) == DMS_FIELDS_OK &&
          fields.primary_ammo[1] == new_vulcan,
          "ammunition rollback retains previously edited SG");
    check(read_data(backup, size) &&
          memcmp(result, fixture, size) == 0,
          "ammunition rollback preserves older UTC backup");

    newer_backup[0] = '\0';
    status = dms_restore_save_from_backup(
        source, backup, newer_backup, sizeof(newer_backup));
    check(status == DMS_SAVE_COPY_OK,
          "ammunition change can be restored from UTC backup");
    check(read_data(source, size) &&
          memcmp(result, fixture, size) == 0,
          "ammo Restore reinstates exact original bytes and inventory bits");
    check(read_data(newer_backup, size) &&
          result[ammo_start + 2U] ==
              (unsigned char)(new_vulcan & 255U),
          "Restore retains previous edited ammo as another backup");

    /* User-observed D1/D2 behavior: the game treats a zero-ammo
       missile as unavailable even if the stored ownership bit is set.
       This editor must preserve both fields independently; zero ammo
       must not silently alter the ownership mask. */
    check(DeleteFileA(copy) != 0,
          "remove first ammo copy before zero-ammo flag test");
    missiles[0] = 0UL;
    status = dms_save_ammunition_as_copy(
        source, copy, fields.lives, energy, shields, mask,
        secondary_before, player_flags_original, (unsigned long)before_vulcan, missiles);
    check(status == DMS_SAVE_COPY_OK,
          "zero secondary ammo with owned flag is a valid unchanged-mask edit");
    check(dms_read_save_fields(copy, &fields) == DMS_FIELDS_OK &&
          fields.secondary_ammo[0] == 0U &&
          fields.secondary_weapon_flags == secondary_before,
          "zero ammo retains independently stored ownership bit");

    /* A timed flag cannot be patched without its time field. Ensure
       the source remains untouched and no stage file is created. */
    {
        const char *invalid = d2 ? "dms-d2-inventory-invalid.sg3"
                                 : "dms-d1-inventory-invalid.sg3";
        DeleteFileA(invalid);
        status = dms_save_ammunition_as_copy(
            source, invalid, fields.lives, energy, shields, mask,
            secondary_before,
            player_flags_original ^ DMS_FLAG_CLOAKED,
            (unsigned long)before_vulcan, missiles);
        check(status == DMS_SAVE_COPY_UNSAFE_INVENTORY,
              "unsupported timed inventory flag change is refused");
        check(GetFileAttributesA(invalid) == INVALID_FILE_ATTRIBUTES,
              "invalid inventory patch creates no output");
    }

    check(DeleteFileA(source) != 0, "remove restored ammo SG fixture");
    check(DeleteFileA(copy) != 0, "remove ammo zero-count copy fixture");
    check(DeleteFileA(backup) != 0, "remove first ammo UTC backup");
    check(DeleteFileA(newer_backup) != 0,
          "remove previous edited ammo UTC backup");
}

static void test_patch_plan(int d2)
{
    const char *source = "dms-patch-plan.sg0";
    DmsLivesPatch patch;
    unsigned int size = fixture_length(d2);

    DeleteFileA(source);
    check(save_data(source, size), "create patch-planning fixture");
    check(dms_prepare_lives_patch(source, 0U, &patch) == DMS_FIELDS_OK,
          "prepare a patch without changing source");
    check(patch.file_offset == (d2 ? 0x16BDL : 0x13BDL) + 40L,
          "patch offset matches player's lives byte");
    check(patch.original_value == 3U && patch.new_value == 0U,
          "patch old and new byte are exact");
    check(dms_prepare_lives_patch(source, 256U, &patch) ==
          DMS_FIELDS_VALUE_OUT_OF_RANGE, "invalid patch never accepted");
    check(patch.file_offset == 0L, "failed patch clears plan");
    check(read_data(source, size) && memcmp(result, fixture, size) == 0,
          "planning alone never writes any byte");
    check(DeleteFileA(source) != 0, "remove patch-planning fixture");
}

/* Synthetic regression for the same Save/Restore pipeline used by the
   existing ammo and persistent-inventory editor. */
static void test_timed_effect_writes(int d2)
{
    const char *source = d2 ? "dms-d2-effects.sg0" : "dms-d1-effects.sg0";
    const char *copy = d2 ? "dms-d2-effects-copy.sg1" :
                              "dms-d1-effects-copy.sg1";
    const char *invalid = d2 ? "dms-d2-effects-invalid.sg1" :
                                 "dms-d1-effects-invalid.sg1";
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int count = d2 ? DMS_D2_WEAPONS : DMS_D1_WEAPONS;
    unsigned int stamp = base + (d2 ? 108U : 84U);
    unsigned int size = fixture_length(d2);
    DmsSaveFields fields;
    DmsSaveFields updated;
    DmsTimedEffectEdits edits;
    unsigned long ammo[DMS_MAX_WEAPONS];
    char energy[40];
    char shields[40];
    char backup[MAX_PATH];
    char rotated[MAX_PATH];
    DmsSaveCopyStatus status;
    unsigned int i;

    DeleteFileA(source);
    DeleteFileA(copy);
    DeleteFileA(invalid);

    set_i32(base - 4U, 100UL * 65536UL);
    set_i32(base + 28U, DMS_FLAG_BLUE_KEY |
            DMS_FLAG_CLOAKED | DMS_FLAG_INVULNERABLE);
    set_i32(stamp, 90UL * 65536UL);
    set_i32(stamp + 4U, 95UL * 65536UL);
    if (d2) {
        unsigned int start = base + 50U + count * 2U;
        fixture[start + 4U] = 7U;
        fixture[start + 5U] = 0U;
        fixture[start + 14U] = 8U;
        fixture[start + 15U] = 0U;
    }
    check(save_data(source, size), "timed-effect fixture created");
    check(dms_read_save_fields(source, &fields) == DMS_FIELDS_OK,
          "timed-effect source parsed");
    check(dms_format_fixed16(fields.energy_raw, energy, sizeof(energy)) &&
          dms_format_fixed16(fields.shields_raw, shields, sizeof(shields)),
          "unrelated stats retained exactly");
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        ammo[i] = fields.secondary_ammo[i];
    }

    edits.invulnerable = DMS_EFFECT_OFF;
    edits.cloaked = DMS_EFFECT_RENEW_30;
    status = dms_save_timed_effects_as_copy(
        source, copy, fields.lives, energy, shields,
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, fields.primary_ammo[1], ammo, &edits);
    check(status == DMS_SAVE_COPY_OK,
          "timed effects pass exclusive CREATE_NEW + full byte verification");
    if (status == DMS_SAVE_COPY_OK) {
        check(dms_read_save_fields(copy, &updated) == DMS_FIELDS_OK &&
              updated.player_flags ==
                  (fields.player_flags & ~DMS_FLAG_INVULNERABLE) &&
              updated.cloak_time_raw == fields.game_time_raw &&
              updated.invulnerable_time_raw == fields.invulnerable_time_raw,
              "only desired timed flag and timestamp change");
        if (read_data(copy, size)) {
            for (i = 0U; i < size; ++i) {
                unsigned char expected = fixture[i];
                if (i == base + 28U) {
                    expected = (unsigned char)
                        ((fields.player_flags & ~DMS_FLAG_INVULNERABLE) & 255UL);
                } else if (i >= stamp && i < stamp + 4U) {
                    expected = (unsigned char)
                        (((unsigned long)fields.game_time_raw >>
                          (8U * (i - stamp))) & 255UL);
                }
                if (result[i] != expected) {
                    break;
                }
            }
            check(i == size,
                  "only single flag byte and four timer bytes may change");
        }
    }
    check(read_data(source, size) &&
          memcmp(result, fixture, size) == 0,
          "timed-effect source remains completely unchanged after copy");

    edits.cloaked = 99U;
    status = dms_save_timed_effects_as_copy(
        source, invalid, fields.lives, energy, shields,
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, fields.primary_ammo[1], ammo, &edits);
    check(status == DMS_SAVE_COPY_INVALID_EFFECT_EDIT &&
          GetFileAttributesA(invalid) == INVALID_FILE_ATTRIBUTES,
          "invalid action rejected before creating output");
    edits.cloaked = DMS_EFFECT_RENEW_30;

    backup[0] = '\0';
    status = dms_save_timed_effects_with_backup(
        source, fields.lives, energy, shields,
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, fields.primary_ammo[1], ammo, &edits,
        backup, sizeof(backup));
    check(status == DMS_SAVE_COPY_OK,
          "timed effects reuse direct Save/UTC backup");
    if (status == DMS_SAVE_COPY_OK) {
        check(read_data(backup, size) &&
              memcmp(result, fixture, size) == 0,
              "UTC backup preserves all original bytes");
        rotated[0] = '\0';
        status = dms_restore_save_from_backup(
            source, backup, rotated, sizeof(rotated));
        check(status == DMS_SAVE_COPY_OK,
              "timed effects reuse byte-exact Restore");
        if (status == DMS_SAVE_COPY_OK) {
            check(read_data(source, size) &&
                  memcmp(result, fixture, size) == 0,
                  "restored original timestamp and flags are exact");
            DeleteFileA(rotated);
        }
        DeleteFileA(backup);
    }
    DeleteFileA(source);
    DeleteFileA(copy);
    DeleteFileA(invalid);
}

/* Laser level is an independent u8 at player+42. No list index
   arithmetic or unrelated primary-weapon/ownership writes are allowed. */
static void test_laser_level_save_restore(int d2)
{
    const char *source = d2 ? "dms-d2-laser.sg0" : "dms-d1-laser.sg0";
    const char *copy = d2 ? "dms-d2-laser-copy.sg1" :
                              "dms-d1-laser-copy.sg1";
    unsigned int base = d2 ? 0x16BDU : 0x13BDU;
    unsigned int count = d2 ? DMS_D2_WEAPONS : DMS_D1_WEAPONS;
    unsigned int size = fixture_length(d2);
    unsigned int selections[] = { 0U, 4U, 5U, 17U, 32U, 255U };
    unsigned long missiles[DMS_MAX_WEAPONS];
    DmsSaveFields fields;
    DmsSaveFields output;
    DmsTimedEffectEdits keep;
    char energy[40];
    char shields[40];
    char backup[MAX_PATH];
    char rotated[MAX_PATH];
    DmsSaveCopyStatus status;
    unsigned int i;
    unsigned int j;

    DeleteFileA(source);
    DeleteFileA(copy);
    fixture[base + 42U] = 3U;
    if (d2) {
        unsigned int start = base + 50U + count * 2U;
        /* Legacy pseudo-bit is intentionally set: changing raw levels
           must not rewrite the independent primary ownership mask. */
        fixture[base + 46U] |=
            (unsigned char)(1U << DMS_D2_SUPER_LASER_SLOT);
        /* Both D2 bomb slots must satisfy the existing safety policy. */
        fixture[start + 4U] = 7U;
        fixture[start + 5U] = 0U;
        fixture[start + 14U] = 8U;
        fixture[start + 15U] = 0U;
    }
    check(save_data(source, size), "laser fixture created");
    check(dms_read_save_fields(source, &fields) == DMS_FIELDS_OK,
          "raw laser source decoded");
    check(fields.laser_level == 3U, "initial raw laser value recognized");
    check(dms_format_fixed16(fields.energy_raw, energy, sizeof(energy)) &&
          dms_format_fixed16(fields.shields_raw, shields, sizeof(shields)),
          "unrelated laser fixture fixed16 values formatted");
    for (i = 0U; i < DMS_MAX_WEAPONS; ++i) {
        missiles[i] = fields.secondary_ammo[i];
    }
    keep.invulnerable = DMS_EFFECT_KEEP;
    keep.cloaked = DMS_EFFECT_KEEP;

    for (j = 0U; j < sizeof(selections) / sizeof(selections[0]); ++j) {
        unsigned int raw = selections[j];

        status = dms_save_laser_level_as_copy(
            source, copy, fields.lives, energy, shields,
            fields.primary_weapon_flags, fields.secondary_weapon_flags,
            fields.player_flags, fields.primary_ammo[1], missiles,
            &keep, raw);
        check(status == DMS_SAVE_COPY_OK,
              "u8 laser Save-copy verified by existing writer");
        if (status == DMS_SAVE_COPY_OK) {
            check(dms_read_save_fields(copy, &output) == DMS_FIELDS_OK &&
                  output.laser_level == raw &&
                  output.selected_primary_weapon ==
                      fields.selected_primary_weapon &&
                  output.player_flags == fields.player_flags &&
                  output.primary_weapon_flags == fields.primary_weapon_flags,
                  "laser 0/4/5/17/32/255 round-trips without ownership drift");
            if (read_data(copy, size)) {
                for (i = 0U; i < size; ++i) {
                    unsigned char expected = i == base + 42U
                                            ? (unsigned char)raw : fixture[i];
                    if (result[i] != expected) {
                        break;
                    }
                }
                check(i == size,
                      "new laser save changes exactly one player byte");
            }
        }
        check(DeleteFileA(copy) != 0,
              "laser test copy removed before next boundary");
    }
    status = dms_save_laser_level_as_copy(
        source, copy, fields.lives, energy, shields,
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, fields.primary_ammo[1], missiles,
        &keep, 256U);
    check(status == DMS_SAVE_COPY_INVALID_LASER_LEVEL &&
          GetFileAttributesA(copy) == INVALID_FILE_ATTRIBUTES,
          "raw laser 256 rejected before output creation");

    backup[0] = '\0';
    status = dms_save_laser_level_with_backup(
        source, fields.lives, energy, shields,
        fields.primary_weapon_flags, fields.secondary_weapon_flags,
        fields.player_flags, fields.primary_ammo[1], missiles,
        &keep, 17U, backup, sizeof(backup));
    check(status == DMS_SAVE_COPY_OK,
          "raw laser 17 uses existing UTC backup writer");
    if (status == DMS_SAVE_COPY_OK) {
        check(dms_read_save_fields(source, &output) == DMS_FIELDS_OK &&
              output.laser_level == 17U,
              "direct Save stores precisely raw 17");
        check(read_data(backup, size) &&
              memcmp(result, fixture, size) == 0,
              "backup still contains original laser and unrelated bytes");
        rotated[0] = '\0';
        status = dms_restore_save_from_backup(
            source, backup, rotated, sizeof(rotated));
        check(status == DMS_SAVE_COPY_OK,
              "raw laser writer retains original Restore behavior");
        if (status == DMS_SAVE_COPY_OK) {
            check(read_data(source, size) &&
                  memcmp(result, fixture, size) == 0,
                  "Restore reinstates exact original raw laser byte");
            DeleteFileA(rotated);
        }
        DeleteFileA(backup);
    }
    DeleteFileA(source);
    DeleteFileA(copy);
}

int main(int argc, char **argv)
{
    /* The legacy integration suite uses fixed fixture names and belongs
       ONLY in its isolated CI build directory. The opt-in --native-only
       variant exclusively uses new unique subdirectories and never
       deletes files outside them; suitable for real W2K/XP VM testing.
       Without an explicit mode, never touch the filesystem. */
    if (argc == 2 && strcmp(argv[1], "--native-only") == 0) {
        test_native_ntfs_save_restore(0);
        test_native_ntfs_save_restore(1);
    } else if (argc == 2 && strcmp(argv[1], "--run-all-ci") == 0) {
    test_patch_plan(0);
    test_patch_plan(1);
    test_save_copy(0);
    test_save_copy(1);
    test_stats_copy(0);
    test_stats_copy(1);
    test_primary_weapon_copy(0);
    test_primary_weapon_copy(1);
    test_d2_unrecognized_variant_refused();
    test_direct_save_with_backup(0);
    test_direct_save_with_backup(1);
    test_ammunition_write_and_restore(0);
    test_ammunition_write_and_restore(1);
    test_timed_effect_writes(0);
    test_timed_effect_writes(1);
    test_laser_level_save_restore(0);
    test_laser_level_save_restore(1);
    test_backup_restore(0);
    test_backup_restore(1);
    test_native_ntfs_save_restore(0);
    test_native_ntfs_save_restore(1);
    } else {
        fprintf(stderr,
            "Usage: dms-save-copy-tests.exe --native-only\n"
            "       (safe for W2K/XP VMs; creates only unique scratch files)\n"
            "   or: dms-save-copy-tests.exe --run-all-ci\n"
            "       (CI ISOLATION ONLY: fixed filenames, deletes fixtures!)\n");
        return 2;
    }
    if (failures) {
        fprintf(stderr, "FAIL: %d of %d Win32 save-copy checks\n",
                failures, checks);
        return 1;
    }
    printf("PASS: %d Win32 exclusive save-copy checks\n", checks);
    return 0;
}
