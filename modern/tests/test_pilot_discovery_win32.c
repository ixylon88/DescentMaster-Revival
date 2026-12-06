/* Win32 integration tests: real directory enumeration, no writes to
   existing profiles, no unsupported file inclusion, deterministic ordering. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "../win32/dms_pilot_discovery.h"

#include <stdio.h>
#include <string.h>

static int checks = 0;
static int failures = 0;

static void check(int correct, const char *message)
{
    ++checks;
    if (!correct) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static int make_pilot(const char *path, unsigned int version)
{
    FILE *out;
    unsigned char head[8];
    int okay;

    memcpy(head, "RLPD", 4U);
    head[4] = (unsigned char)(version & 255U);
    head[5] = (unsigned char)(version >> 8);
    head[6] = head[7] = 0U;

    out = fopen(path, "wb");
    if (out == NULL) {
        return 0;
    }
    okay = fwrite(head, 1U, sizeof(head), out) == sizeof(head);
    if (fclose(out) != 0) {
        okay = 0;
    }
    return okay;
}

int main(void)
{
    const char *folder = "dms-test-pilot-directory";
    DmsPilotCatalog catalog;
    DmsPilotInfo *pilot;
    char generated[DMS_PILOT_PATH_CAPACITY];
    HANDLE handle;

    CreateDirectoryA(folder, NULL);
    CreateDirectoryA("dms-test-pilot-directory\\Players", NULL);
    check(make_pilot("dms-test-pilot-directory\\ZULU.PLR", 24U),
          "create D2 pilot in root");
    check(make_pilot("dms-test-pilot-directory\\ALPHA.PLR", 7U),
          "create D1 pilot in root");
    check(make_pilot("dms-test-pilot-directory\\Players\\BETA.PLR", 24U),
          "create D2 pilot in Players folder");
    check(make_pilot("dms-test-pilot-directory\\UNSUPPORTED.PLR", 99U),
          "create unsupported pilot");
    check(make_pilot("dms-test-pilot-directory\\FAKE.PLT", 7U),
          "create non-PLR file");

    check(dms_discover_pilots(folder, &catalog),
          "directory list generated successfully");
    check(catalog.count == 3U, "three recognized PLR pilots found");
    check(!catalog.truncated, "catalog not truncated");
    if (catalog.count == 3U) {
        check(strcmp(catalog.entries[0].callsign, "ALPHA") == 0,
              "case-insensitive pilot list is sorted");
        check(strcmp(catalog.entries[1].callsign, "BETA") == 0,
              "Players subdirectory is scanned");
        check(strcmp(catalog.entries[2].callsign, "ZULU") == 0,
              "root directory pilot included");
        pilot = &catalog.entries[1];
        check(dms_pilot_slot_path(pilot, 4U, generated,
                                  sizeof(generated)),
              "slot path constructed for subfolder pilot");
        check(strcmp(generated,
             "dms-test-pilot-directory\\Players\\BETA.sg4") == 0,
             "pilot uses its actual folder");
        check(dms_pilot_is_backup_slot(pilot, 9U),
              "D2 backup slot retained");
    }

    check(!dms_discover_pilots("missing-dms-directory", &catalog),
          "missing directory rejected");
    check(catalog.count == 0U, "failure clears previous pilot catalog");
    check(!dms_discover_pilots(folder, NULL),
          "null catalog rejected");

    check(DeleteFileA("dms-test-pilot-directory\\ZULU.PLR") != 0,
          "remove synthetic D2 profile");
    check(DeleteFileA("dms-test-pilot-directory\\ALPHA.PLR") != 0,
          "remove synthetic D1 profile");
    check(DeleteFileA("dms-test-pilot-directory\\Players\\BETA.PLR") != 0,
          "remove synthetic subfolder profile");
    check(DeleteFileA("dms-test-pilot-directory\\UNSUPPORTED.PLR") != 0,
          "remove synthetic unsupported profile");
    check(DeleteFileA("dms-test-pilot-directory\\FAKE.PLT") != 0,
          "remove non-PLR fixture");
    check(RemoveDirectoryA("dms-test-pilot-directory\\Players") != 0,
          "remove synthetic Players folder");
    check(RemoveDirectoryA(folder) != 0,
          "remove synthetic game folder");

    /* Never leave a handle open in this test runner. */
    handle = INVALID_HANDLE_VALUE;
    (void)handle;

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d of %d pilot discovery checks\n",
                failures, checks);
        return 1;
    }
    printf("PASS: %d Win32 pilot directory discovery checks\n", checks);
    return 0;
}
