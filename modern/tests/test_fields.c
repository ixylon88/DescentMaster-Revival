#include "../core/dms_fields.h"

#include <stdio.h>
#include <string.h>

/* Synthetic fixture buffer is static to avoid the limited 16-bit stack. */
static unsigned char fixture[6000];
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
}

static void test_valid(int descent2)
{
    DmsSaveFields values;
    DmsFieldsStatus status;
    unsigned int size = descent2 ? 0x16E6U : 0x13E6U;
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
    unsigned int size = descent2 ? 0x16E6U : 0x13E6U;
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
    unsigned int size = descent2 ? 0x16E6U : 0x13E6U;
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
    unsigned int size = descent2 ? 0x16E6U : 0x13E6U;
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

int main(void)
{
    test_valid(0);
    test_valid(1);
    test_text_boundaries(0);
    test_text_boundaries(1);
    test_empty_mission(0);
    test_empty_mission(1);
    test_signed_boundaries(0);
    test_signed_boundaries(1);
    test_failure_output_cleared();
    test_invalid_cases();

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d of %d checks\n", failures, checks);
        return 1;
    }
    printf("PASS: %d C89 save-field tests\n", checks);
    return 0;
}
