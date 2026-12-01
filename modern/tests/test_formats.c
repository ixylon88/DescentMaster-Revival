#include "../core/dms_probe.h"
#include "../core/dms_format.h"

#include <stdio.h>
#include <string.h>

static int assertions = 0;
static int failures = 0;

static void check(int condition, const char *description)
{
    ++assertions;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", description);
    }
}

static void test_file(const unsigned char *header, unsigned int length,
                      DmsFormatKind expected, unsigned long expected_version,
                      const char *description)
{
    const char *name = "dms_format_test.tmp";
    FILE *output;
    DmsProbeResult result;
    DmsProbeStatus status;
    DmsFormatKind kind;
    unsigned long version = 999UL;
    unsigned char compare[8];
    FILE *verify;

    output = fopen(name, "wb");
    if (output == NULL) {
        check(0, "fixture creation");
        return;
    }
    check(fwrite(header, 1U, (size_t)length, output) == (size_t)length,
          "fixture written");
    check(fclose(output) == 0, "fixture closed");

    status = dms_probe_file(name, &result);
    check(status == DMS_PROBE_OK, description);
    if (status == DMS_PROBE_OK) {
        kind = dms_identify_format(&result, &version);
        check(kind == expected, "identified format");
        check(version == expected_version, "detected version");
        check(result.file_size == (unsigned long)length, "size preserved");

        /* Verify that probing never modifies the fixture. */
        verify = fopen(name, "rb");
        if (verify != NULL) {
            check(fread(compare, 1U, (size_t)length, verify) == (size_t)length,
                  "fixture can be re-read");
            check(memcmp(compare, header, (size_t)length) == 0,
                  "fixture bytes unchanged");
            check(fclose(verify) == 0, "verification file closed");
        } else {
            check(0, "verification open");
        }
    }

    check(remove(name) == 0, "fixture removed");
}

int main(void)
{
    static const unsigned char d1_save[8] =
        {'D','G','S','S',7,0,0,0};
    static const unsigned char d2_save[8] =
        {'D','G','S','S',22,0,0,0};
    static const unsigned char d1_player[8] =
        {'R','L','P','D',7,0,0,0};
    static const unsigned char d2_player[8] =
        {'R','L','P','D',24,0,0,0};
    static const unsigned char unknown_save[8] =
        {'D','G','S','S',23,0,0,0};
    static const unsigned char unknown_player[8] =
        {'R','L','P','D',25,0,0,0};
    static const unsigned char wrong_endian[8] =
        {'D','G','S','S',0,0,0,7};
    static const unsigned char unrelated[8] =
        {'N','O','P','E',7,0,0,0};
    static const unsigned char short_save[8] =
        {'D','G','S','S',7,0,0,0};
    static const unsigned char short_player[8] =
        {'R','L','P','D',24,0,0,0};
    unsigned long version;

    test_file(d1_save, 8U, DMS_FORMAT_DESCENT1_SAVE, 7UL, "D1 saved game");
    test_file(d2_save, 8U, DMS_FORMAT_DESCENT2_SAVE, 22UL, "D2 saved game");
    test_file(d1_player, 8U, DMS_FORMAT_DESCENT1_PLAYER, 7UL, "D1 player");
    test_file(d2_player, 8U, DMS_FORMAT_DESCENT2_PLAYER, 24UL, "D2 player");
    test_file(unknown_save, 8U, DMS_FORMAT_UNSUPPORTED_VERSION, 23UL,
              "unknown SG version");
    test_file(unknown_player, 8U, DMS_FORMAT_UNSUPPORTED_VERSION, 25UL,
              "unknown PLR version");
    test_file(wrong_endian, 8U, DMS_FORMAT_UNSUPPORTED_VERSION, 117440512UL,
              "version is little-endian");
    test_file(unrelated, 8U, DMS_FORMAT_UNKNOWN, 0UL, "unknown signature");
    test_file(short_save, 7U, DMS_FORMAT_TRUNCATED, 0UL, "short SG version");
    test_file(short_player, 5U, DMS_FORMAT_TRUNCATED, 0UL, "short PLR version");
    test_file(short_player, 6U, DMS_FORMAT_DESCENT2_PLAYER, 24UL,
              "six-byte PLR header");

    version = 123UL;
    check(dms_identify_format(NULL, &version) == DMS_FORMAT_UNKNOWN,
          "null result rejected");
    check(version == 0UL, "null result resets version");
    check(strlen(dms_format_kind_name(DMS_FORMAT_DESCENT2_SAVE)) > 0U,
          "descriptive label available");

    if (failures != 0) {
        fprintf(stderr, "%d of %d checks failed\n", failures, assertions);
        return 1;
    }

    printf("PASS: %d synthetic C89 format identification checks\n", assertions);
    return 0;
}
