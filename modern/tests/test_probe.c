#include "../core/dms_probe.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

int main(void)
{
    const char *file_name = "dms_probe_test.tmp";
    FILE *output;
    DmsProbeResult result;
    DmsProbeStatus status;
    unsigned char sample[6] = {'D', 'G', 'S', 'S', 0, 7};
    char formatted[5];

    check(dms_probe_file(NULL, &result) == DMS_PROBE_INVALID_ARGUMENT,
          "null path rejected");
    check(dms_probe_file("", &result) == DMS_PROBE_INVALID_ARGUMENT,
          "empty path rejected");
    check(dms_probe_file(file_name, NULL) == DMS_PROBE_INVALID_ARGUMENT,
          "null result rejected");

    remove(file_name);
    check(dms_probe_file(file_name, &result) == DMS_PROBE_OPEN_FAILED,
          "missing file rejected");

    output = fopen(file_name, "wb");
    if (output == NULL) {
        fprintf(stderr, "FAIL: cannot create test fixture\n");
        return 1;
    }
    check(fwrite(sample, 1U, 3U, output) == 3U, "write short fixture");
    check(fclose(output) == 0, "close short fixture");

    check(dms_probe_file(file_name, &result) == DMS_PROBE_TOO_SHORT,
          "short file rejected");

    output = fopen(file_name, "wb");
    if (output == NULL) {
        fprintf(stderr, "FAIL: cannot recreate test fixture\n");
        return 1;
    }
    check(fwrite(sample, 1U, sizeof(sample), output) == sizeof(sample),
          "write complete fixture");
    check(fclose(output) == 0, "close complete fixture");

    status = dms_probe_file(file_name, &result);
    check(status == DMS_PROBE_OK, "complete fixture accepted");
    if (status == DMS_PROBE_OK) {
        check(result.file_size == 6UL, "file size measured");
        check(memcmp(result.magic, "DGSS", 4U) == 0, "magic read correctly");
        dms_format_magic(result.magic, formatted);
        check(strcmp(formatted, "DGSS") == 0, "magic displayed correctly");
    }

    {
        unsigned char bytes[4] = {0U, 31U, 127U, 255U};
        dms_format_magic(bytes, formatted);
        check(strcmp(formatted, "....") == 0, "nonprintable characters escaped");
    }

    check(strlen(dms_probe_status_text(DMS_PROBE_OPEN_FAILED)) > 0U,
          "error message available");
    check(remove(file_name) == 0, "test fixture removed");

    if (failures != 0) {
        fprintf(stderr, "%d test(s) failed\n", failures);
        return 1;
    }

    puts("PASS: portable C89 file probe tests");
    return 0;
}
