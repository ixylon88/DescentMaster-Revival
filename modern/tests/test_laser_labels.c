#include "../core/dms_laser_labels.h"

#include <stdio.h>
#include <string.h>

/* This suite uses descriptive labels only, not any historical executable. */
static int checks = 0;
static int failures = 0;

static void check(int good, const char *message)
{
    ++checks;
    if (!good) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void check_label(DmsLaserEdition edition, unsigned int stored,
                        const char *expected)
{
    const char *actual = dms_laser_name(edition, stored);
    ++checks;
    if (actual == NULL || strcmp(actual, expected) != 0) {
        ++failures;
        fprintf(stderr, "FAIL: edition %d, raw %u, expected %s, got %s\n",
                (int)edition, stored, expected,
                actual == NULL ? "(missing)" : actual);
    }
}

static void check_absent(DmsLaserEdition edition, unsigned int stored)
{
    check(dms_laser_name(edition, stored) == NULL,
          "missing historical number never gets a fabricated name");
}

int main(void)
{
    check(dms_laser_entry_count(DMS_LASER_D1_SHAREWARE) == 25U,
          "all D1 shareware entries represented");
    check(dms_laser_entry_count(DMS_LASER_D1_REGISTERED) == 30U,
          "all D1 registered entries represented");
    check(dms_laser_entry_count(DMS_LASER_D2_DEMO) == 19U,
          "all D2 demo entries represented");
    check(dms_laser_entry_count(DMS_LASER_D2_REGISTERED) == 36U,
          "all D2 registered entries represented");

    check_label(DMS_LASER_D1_SHAREWARE, 0U, "Laser 1");
    check_label(DMS_LASER_D1_REGISTERED, 0U, "Laser 1");
    check_label(DMS_LASER_D2_DEMO, 0U, "Laser 1");
    check_label(DMS_LASER_D2_REGISTERED, 0U, "Laser 1");

    /* Number prefixes in the text file are not list-array positions. */
    check_absent(DMS_LASER_D1_SHAREWARE, 7U);   /* no number 8 */
    check_label(DMS_LASER_D1_SHAREWARE, 8U, "Concussion missiles");
    check_label(DMS_LASER_D1_REGISTERED, 7U, "Concussion missiles");
    check_label(DMS_LASER_D1_REGISTERED, 16U, "Smart missiles");
    check_label(DMS_LASER_D1_SHAREWARE, 17U, "Smart missiles");
    check_label(DMS_LASER_D1_REGISTERED, 29U, "Laser 1");
    check_absent(DMS_LASER_D1_REGISTERED, 30U);
    check_label(DMS_LASER_D1_REGISTERED, 6U, "screw up");

    check_absent(DMS_LASER_D2_DEMO, 8U);       /* no number 9 */
    check_absent(DMS_LASER_D2_DEMO, 9U);       /* no number 10 */
    check_label(DMS_LASER_D2_REGISTERED, 8U, "Phoenix cannon");
    check_label(DMS_LASER_D2_REGISTERED, 9U, "Omega cannon");
    check_label(DMS_LASER_D2_DEMO, 18U, "Bouncing fire balls");
    check_label(DMS_LASER_D2_REGISTERED, 18U,
                "Slow bouncing bullets");
    check_label(DMS_LASER_D2_REGISTERED, 27U, "Wierd smart mines");
    check_label(DMS_LASER_D2_REGISTERED, 31U, "Enemy smart missiles");
    check_absent(DMS_LASER_D2_DEMO, 31U);
    check_label(DMS_LASER_D2_REGISTERED, 35U, "Homing flash missiles");

    check_absent(DMS_LASER_D2_REGISTERED, 36U);
    check_absent(DMS_LASER_D2_REGISTERED, 255U);
    check(dms_laser_name((DmsLaserEdition)-1, 0U) == NULL,
          "negative edition rejected");
    check(dms_laser_name((DmsLaserEdition)4, 0U) == NULL,
          "unknown edition rejected");
    check(dms_laser_entry_count((DmsLaserEdition)4) == 0U,
          "unknown edition has no entries");

    if (failures != 0) {
        fprintf(stderr, "FAIL: %d of %d label checks\n", failures, checks);
        return 1;
    }
    printf("PASS: %d C89 historical laser-label checks\n", checks);
    return 0;
}
