#include "../core/dms_laser_labels.h"

#include <stdio.h>
#include <string.h>

/* Verify displayed raw-byte descriptions independently of Save/Restore.
   These names are a snapshot of the maintainer's corrected reference;
   game data and raw numeric IDs must not change with a textual rename. */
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
          "unsupported or unlisted raw number remains unlabelled");
}

int main(void)
{
    static const char *const normal_lasers[4] = {
        "Laser 1", "Laser 2", "Laser 3", "Laser 4"
    };
    unsigned int e, raw;

    check(dms_laser_entry_count(DMS_LASER_D1_SHAREWARE) == 25U,
          "all D1 shareware descriptions retained");
    check(dms_laser_entry_count(DMS_LASER_D1_REGISTERED) == 30U,
          "D1 registered descriptors plus historical crash warning");
    check(dms_laser_entry_count(DMS_LASER_D2_DEMO) == 19U,
          "all D2 demo descriptors retained");
    check(dms_laser_entry_count(DMS_LASER_D2_REGISTERED) == 36U,
          "all D2 registered descriptors retained");

    /* The first four laser levels are zero-based in both engines. */
    for (e = 0U; e < 4U; ++e) {
        for (raw = 0U; raw < 4U; ++raw) {
            check_label((DmsLaserEdition)e, raw, normal_lasers[raw]);
        }
    }

    /* D1 Shareware's old list numbered special IDs one higher, but
       the actual game projectile ID (and our raw selector) starts at 0. */
    check_label(DMS_LASER_D1_SHAREWARE, 4U, "Blue plasma balls");
    check_label(DMS_LASER_D1_SHAREWARE, 5U, "Yellow drone's fireballs");
    check_absent(DMS_LASER_D1_SHAREWARE, 7U);
    check_label(DMS_LASER_D1_SHAREWARE, 8U, "Concussion missiles");
    check_label(DMS_LASER_D1_SHAREWARE, 11U, "Vulcan cannon projectiles");
    check_label(DMS_LASER_D1_SHAREWARE, 12U, "Weak spreadfire bullets");
    check_label(DMS_LASER_D1_SHAREWARE, 17U, "Smart missiles");
    check_label(DMS_LASER_D1_SHAREWARE, 20U, "Spreadfire bullets");
    check_label(DMS_LASER_D1_SHAREWARE, 23U, "Silent spreadfire bullets");
    check_label(DMS_LASER_D1_SHAREWARE, 25U, "Slow green lasers");
    check_absent(DMS_LASER_D1_SHAREWARE, 26U);
    check_absent(DMS_LASER_D1_SHAREWARE, 27U);

    /* D1 Registered raw 4 is a genuine Blue plasma projectile.
       The historical crashing raw 7 remains labelled as a warning. */
    check_label(DMS_LASER_D1_REGISTERED, 4U, "Blue plasma balls");
    check_label(DMS_LASER_D1_REGISTERED, 7U, "Screw up");
    check_label(DMS_LASER_D1_REGISTERED, 8U, "Concussion missiles");
    check_label(DMS_LASER_D1_REGISTERED, 9U, "Flares");
    check_label(DMS_LASER_D1_REGISTERED, 11U, "Vulcan cannon projectiles");
    check_label(DMS_LASER_D1_REGISTERED, 12U, "Weak spreadfire bullets");
    check_label(DMS_LASER_D1_REGISTERED, 17U, "Smart missiles");
    check_label(DMS_LASER_D1_REGISTERED, 20U, "Spreadfire bullets");
    check_label(DMS_LASER_D1_REGISTERED, 23U, "Silent spreadfire bullets");
    check_label(DMS_LASER_D1_REGISTERED, 26U, "Slow Plasma cannon");
    check_label(DMS_LASER_D1_REGISTERED, 27U, "Strong yellow drone's fireballs");
    check_label(DMS_LASER_D1_REGISTERED, 28U, "Boss mega missiles");
    check_label(DMS_LASER_D1_REGISTERED, 29U, "Robot smart missile trackers");
    check_absent(DMS_LASER_D1_REGISTERED, 30U);
    check_absent(DMS_LASER_D1_REGISTERED, 31U);

    /* D2 raw 4/5 fire Super Laser 5/6 (projectiles 30/31).
       Other stored D2 HAM IDs 4..29 are not this dropdown's raw IDs. */
    check_label(DMS_LASER_D2_REGISTERED, 4U, "Super laser 5");
    check_label(DMS_LASER_D2_REGISTERED, 5U, "Super laser 6");
    check_label(DMS_LASER_D2_REGISTERED, 6U, "Gauss cannon bullets");
    check_label(DMS_LASER_D2_REGISTERED, 8U, "Phoenix cannon bullets");
    check_label(DMS_LASER_D2_REGISTERED, 14U, "Earthshaker missiles");
    check_label(DMS_LASER_D2_REGISTERED, 18U, "Slow Phoenix cannon bullets");
    check_label(DMS_LASER_D2_REGISTERED, 19U, "Medium speed Phoenix cannon bullets");
    check_label(DMS_LASER_D2_REGISTERED, 21U, "Smart mine trackers");
    check_label(DMS_LASER_D2_REGISTERED, 22U, "Green plasma balls");
    check_label(DMS_LASER_D2_REGISTERED, 23U, "Robot smart mine trackers");
    check_label(DMS_LASER_D2_REGISTERED, 27U, "Robot smart mines");
    check_label(DMS_LASER_D2_REGISTERED, 28U, "Earthshaker missile trackers");
    check_label(DMS_LASER_D2_REGISTERED, 32U, "Enemy earthshaker missiles");
    check_label(DMS_LASER_D2_REGISTERED, 33U, "Enemy earthshaker missile trackers");
    check_label(DMS_LASER_D2_REGISTERED, 35U, "Homing flash missiles");
    check_absent(DMS_LASER_D2_REGISTERED, 36U);

    check_label(DMS_LASER_D2_DEMO, 4U, "Super laser 5");
    check_label(DMS_LASER_D2_DEMO, 6U, "Gauss cannon bullets");
    check_label(DMS_LASER_D2_DEMO, 18U, "Slow Phoenix cannon bullets");
    check_label(DMS_LASER_D2_DEMO, 21U, "Smart mine trackers");
    check_label(DMS_LASER_D2_DEMO, 22U, "Green plasma balls");
    check_absent(DMS_LASER_D2_DEMO, 23U);
    check_label(DMS_LASER_D2_DEMO, 24U, "Enemy flash missiles");
    check_absent(DMS_LASER_D2_DEMO, 26U);

    check_absent(DMS_LASER_D1_REGISTERED, 255U);
    check_absent(DMS_LASER_D2_REGISTERED, 255U);
    check_absent(DMS_LASER_D2_REGISTERED, 256U);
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
    printf("PASS: %d C89 laser raw-label checks\n", checks);
    return 0;
}
