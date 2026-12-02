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

int main(void)
{
    test_valid(0);
    test_valid(1);
    test_invalid_cases();

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d of %d checks\n", failures, checks);
        return 1;
    }
    printf("PASS: %d C89 save-field tests\n", checks);
    return 0;
}
