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

    /* Normal laser levels are zero-based in both original engines.
       Display names follow raw projectile behaviour, not list labels. */
    check_label(DMS_LASER_D1_SHAREWARE, 0U, "Laser 1");
    check_label(DMS_LASER_D1_REGISTERED, 0U, "Laser 1");
    check_label(DMS_LASER_D2_DEMO, 0U, "Laser 1");
    check_label(DMS_LASER_D2_REGISTERED, 0U, "Laser 1");
    check_label(DMS_LASER_D1_REGISTERED, 1U, "Laser 2");
    check_label(DMS_LASER_D1_REGISTERED, 2U, "Laser 3");
    check_label(DMS_LASER_D1_REGISTERED, 3U, "Laser 4");
    check_label(DMS_LASER_D1_SHAREWARE, 3U, "Laser 4");
    check_label(DMS_LASER_D2_REGISTERED, 1U, "Laser 2");
    check_label(DMS_LASER_D2_REGISTERED, 2U, "Laser 3");
    check_label(DMS_LASER_D2_REGISTERED, 3U, "Laser 4");
    check_absent(DMS_LASER_D1_REGISTERED, 4U);
    check_absent(DMS_LASER_D1_SHAREWARE, 4U);

    /* D2's first Super Laser levels are raw 4/5; raw 6 is the
       Gauss projectile. Never confuse levels with ownership flags. */
    check_label(DMS_LASER_D2_REGISTERED, 4U, "Super laser 5");
    check_label(DMS_LASER_D2_REGISTERED, 5U, "Super laser 6");
    check_label(DMS_LASER_D2_REGISTERED, 6U, "Gauss cannon");
    check_label(DMS_LASER_D2_DEMO, 4U, "Super laser 5");
    check_label(DMS_LASER_D2_DEMO, 5U, "Super laser 6");
    check_label(DMS_LASER_D2_DEMO, 6U, "Gauss cannon");

    /* D1 special projectile IDs remain unchanged: raw 17 is already
       Smart missiles. Do not globally shift the D1 descriptor list. */
    check_absent(DMS_LASER_D1_SHAREWARE, 8U);
    check_label(DMS_LASER_D1_SHAREWARE, 9U, "Concussion missiles");
    check_label(DMS_LASER_D1_REGISTERED, 8U, "Concussion missiles");
    check_label(DMS_LASER_D1_REGISTERED, 17U, "Smart missiles");
    check_label(DMS_LASER_D1_SHAREWARE, 17U, "Proximity mines");
    check_label(DMS_LASER_D1_SHAREWARE, 18U, "Smart missiles");
    check_label(DMS_LASER_D1_REGISTERED, 30U, "Laser 1");
    check_absent(DMS_LASER_D1_REGISTERED, 31U);
    check_label(DMS_LASER_D1_REGISTERED, 7U, "Screw up");
    check_label(DMS_LASER_D1_REGISTERED, 9U, "Flares");
    check_label(DMS_LASER_D1_REGISTERED, 11U, "Vulcan cannon");
    check_label(DMS_LASER_D1_REGISTERED, 20U, "Spreadfire shots");
    check_label(DMS_LASER_D1_REGISTERED, 23U, "Spreadfire shots");
    check_label(DMS_LASER_D1_REGISTERED, 26U, "Plasma balls");
    check_label(DMS_LASER_D1_SHAREWARE, 26U, "Slow green lasers");

    /* D2 descriptions are historical one-based references, so the
       original engine's raw projectile selection uses entry raw+1. */
    check_absent(DMS_LASER_D2_DEMO, 8U);
    check_absent(DMS_LASER_D2_DEMO, 9U);
    check_label(DMS_LASER_D2_DEMO, 10U, "Flash missiles");
    check_label(DMS_LASER_D2_REGISTERED, 8U, "Phoenix cannon");
    check_label(DMS_LASER_D2_REGISTERED, 9U, "Omega cannon");
    check_label(DMS_LASER_D2_DEMO, 18U, "Bouncing fire balls");
    check_absent(DMS_LASER_D2_DEMO, 19U);
    check_label(DMS_LASER_D2_REGISTERED, 18U,
                "Slow bouncing bullets");
    check_label(DMS_LASER_D2_REGISTERED, 28U, "Earthshaker trackers");
    check_label(DMS_LASER_D2_REGISTERED, 17U, "Weak white laser");
    check_label(DMS_LASER_D2_REGISTERED, 31U, "Enemy smart missiles");
    check_label(DMS_LASER_D2_REGISTERED, 32U, "Enemy earthshakers");
    check_absent(DMS_LASER_D2_DEMO, 32U);
    check_label(DMS_LASER_D2_REGISTERED, 35U, "Homing flash missiles");
    check_absent(DMS_LASER_D2_REGISTERED, 36U);
    check_absent(DMS_LASER_D2_REGISTERED, 37U);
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
