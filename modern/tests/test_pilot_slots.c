#include "../core/dms_pilot_slots.h"

#include <stdio.h>
#include <string.h>

static int checks = 0;
static int errors = 0;

static void check(int yes, const char *message)
{
    ++checks;
    if (!yes) {
        ++errors;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static int write_pilot(const char *path, unsigned int version)
{
    unsigned char header[8];
    FILE *out;
    int ok;

    memcpy(header, "RLPD", 4U);
    header[4] = (unsigned char)(version & 255U);
    header[5] = (unsigned char)(version >> 8);
    header[6] = 0U;
    header[7] = 0U;
    out = fopen(path, "wb");
    if (out == NULL) {
        return 0;
    }
    ok = fwrite(header, 1U, sizeof(header), out) == sizeof(header);
    if (fclose(out) != 0) {
        ok = 0;
    }
    return ok;
}

static void test_pilot(unsigned int version, DmsFormatKind kind)
{
    DmsPilotInfo pilot;
    char slot_path[DMS_PILOT_PATH_CAPACITY];
    unsigned int slot;

    check(write_pilot("PILOT.PLR", version), "synthetic pilot header created");
    check(dms_pilot_open("PILOT.PLR", &pilot) == DMS_PILOT_OK,
          "pilot header accepted");
    check(pilot.kind == kind, "pilot game distinguished by file version");
    check(strcmp(pilot.callsign, "PILOT") == 0, "pilot callsign from basename");
    check(strcmp(pilot.directory, "") == 0, "relative pilot directory accepted");

    for (slot = 0U; slot < 10U; ++slot) {
        check(dms_pilot_slot_path(&pilot, slot, slot_path,
                                  sizeof(slot_path)),
              "slot filename generated");
        check(slot_path[5] == '.' && slot_path[8] == (char)('0' + slot),
              "slot named from pilot plus fixed slot number");
    }

    check(dms_pilot_is_backup_slot(&pilot, 9U) ==
          (kind == DMS_FORMAT_DESCENT2_PLAYER),
          "only D2 reserves SG9 as autosave backup");
    check(!dms_pilot_is_backup_slot(&pilot, 8U),
          "slot SG8 remains a normal slot");

    check(!dms_pilot_slot_path(&pilot, 10U, slot_path,
                               sizeof(slot_path)),
          "slot 10 not invented");
    check(!dms_pilot_slot_path(&pilot, 1U, slot_path, 8U),
          "too-small path buffer rejected");
    check(remove("PILOT.PLR") == 0, "synthetic pilot removed");
}

int main(void)
{
    DmsPilotInfo pilot;
    char slot[DMS_PILOT_PATH_CAPACITY];

    test_pilot(7U, DMS_FORMAT_DESCENT1_PLAYER);
    test_pilot(24U, DMS_FORMAT_DESCENT2_PLAYER);

    check(write_pilot("PILOT.PLR", 99U),
          "unsupported version pilot created");
    check(dms_pilot_open("PILOT.PLR", &pilot) ==
          DMS_PILOT_UNSUPPORTED_FORMAT,
          "unsupported player format safely rejected");
    check(pilot.callsign[0] == '\0', "failed pilot selection clears output");
    check(remove("PILOT.PLR") == 0, "unsupported pilot removed");

    check(dms_pilot_open("TOOLONGNAME.PLR", &pilot) ==
          DMS_PILOT_BAD_NAME, "9+ character pilot rejected");
    check(dms_pilot_open("PILOT.PLT", &pilot) ==
          DMS_PILOT_BAD_NAME, "PLT is not a normal source-game pilot file");
    check(dms_pilot_open(NULL, &pilot) == DMS_PILOT_INVALID_ARGUMENT,
          "null input rejected");
    check(dms_pilot_open("PILOT.PLR", NULL) == DMS_PILOT_INVALID_ARGUMENT,
          "null output rejected");
    check(!dms_pilot_slot_path(&pilot, 0U, slot, sizeof(slot)),
          "uninitialized pilot cannot produce game slot");

    if (errors) {
        fprintf(stderr, "FAIL: %d of %d pilot checks\n", errors, checks);
        return 1;
    }
    printf("PASS: %d C89 pilot and slot path tests\n", checks);
    return 0;
}
