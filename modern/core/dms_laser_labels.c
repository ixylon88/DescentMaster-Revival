#include "dms_laser_labels.h"

#include <stddef.h>

/* Independent fixed, sparse numeric lookup transcribed from the user's
   historical DMLASERS.TXT. Do not ship or parse the original file at runtime.
   Descriptive game-content identifiers are not a decoder of projectile IDs.
   Gaps in the old file stay gaps; the number is not an array index. */
typedef struct LaserEntry {
    unsigned int list_number;
    const char *name;
} LaserEntry;

static const LaserEntry d1_shareware[] = {
    { 1U, "Laser 1" },
    { 2U, "Laser 2" },
    { 3U, "Laser 3" },
    { 4U, "Laser 4" },
    { 5U, "Blue plasma balls" },
    { 6U, "Yellow drone's fireballs" },
    { 7U, "Reactor's red fireballs" },
    { 9U, "Concussion missiles" },
    { 10U, "Flares" },
    { 11U, "Blue drone's lasers" },
    { 12U, "Vulcan cannon" },
    { 13U, "Spreadfire cannon" },
    { 14U, "Plasma cannon" },
    { 15U, "Fusion cannon" },
    { 16U, "Homing missiles" },
    { 17U, "Proximity mines" },
    { 18U, "Smart missiles" },
    { 19U, "Mega missiles" },
    { 20U, "Smart missile's trackers" },
    { 21U, "Spreadfire shots" },
    { 22U, "Slow homing missiles" },
    { 23U, "Slow concussion missiles" },
    { 24U, "Spreadfire shots" },
    { 25U, "Slow red lasers" },
    { 26U, "Slow green lasers" }
};

static const LaserEntry d1_registered[] = {
    { 1U, "Laser 1" },
    { 2U, "Laser 2" },
    { 3U, "Laser 3" },
    { 4U, "Laser 4" },
    { 5U, "Yellow drone's fireballs" },
    { 6U, "Reactor's red fireballs" },
    { 7U, "Screw up" },
    { 8U, "Concussion missiles" },
    { 9U, "Flares" },
    { 10U, "Blue drone lasers" },
    { 11U, "Vulcan cannon" },
    { 12U, "Spreadfire cannon" },
    { 13U, "Plasma cannon" },
    { 14U, "Fusion cannon" },
    { 15U, "Homing missiles" },
    { 16U, "Proximity bombs" },
    { 17U, "Smart missiles" },
    { 18U, "Mega missiles" },
    { 19U, "Smart missile's trackers" },
    { 20U, "Spreadfire shots" },
    { 21U, "Slow homing missiles" },
    { 22U, "Slow concussion missiles" },
    { 23U, "Spreadfire shots" },
    { 24U, "Slow red lasers" },
    { 25U, "Slow green lasers" },
    { 26U, "Plasma balls" },
    { 27U, "Enemy fireballs" },
    { 28U, "Mega missiles" },
    { 29U, "Smart missile blobs" },
    { 30U, "Laser 1" }
};

static const LaserEntry d2_demo[] = {
    { 1U, "Laser 1" },
    { 2U, "Laser 2" },
    { 3U, "Laser 3" },
    { 4U, "Laser 4" },
    { 5U, "Super laser 5" },
    { 6U, "Super laser 6" },
    { 7U, "Gauss cannon" },
    { 8U, "Helix cannon" },
    { 11U, "Flash missiles" },
    { 12U, "Guided missiles" },
    { 13U, "Smart mines" },
    { 16U, "Weak red bullets" },
    { 17U, "Fire balls" },
    { 18U, "Weak white laser" },
    { 19U, "Bouncing fire balls" },
    { 22U, "Smart mine glowballs" },
    { 23U, "Glowballs" },
    { 25U, "Enemy flash missiles" },
    { 26U, "Enemy mines" }
};

static const LaserEntry d2_registered[] = {
    { 1U, "Laser 1" },
    { 2U, "Laser 2" },
    { 3U, "Laser 3" },
    { 4U, "Laser 4" },
    { 5U, "Super laser 5" },
    { 6U, "Super laser 6" },
    { 7U, "Gauss cannon" },
    { 8U, "Helix cannon" },
    { 9U, "Phoenix cannon" },
    { 10U, "Omega cannon" },
    { 11U, "Flash missiles" },
    { 12U, "Guided missiles" },
    { 13U, "Smart mines" },
    { 14U, "Mercury missiles" },
    { 15U, "Earthshaker missiles" },
    { 16U, "Weak red bullets" },
    { 17U, "Fire balls" },
    { 18U, "Weak white laser" },
    { 19U, "Slow bouncing bullets" },
    { 20U, "Bouncing fire bullets" },
    { 21U, "Enemy spreadfire bullets" },
    { 22U, "Smart mine glowballs" },
    { 23U, "Glowballs" },
    { 24U, "Slow smart mine trackers" },
    { 25U, "Enemy flash missiles" },
    { 26U, "Enemy mines" },
    { 27U, "Enemy gauss bullets" },
    { 28U, "Wierd smart mines" },
    { 29U, "Earthshaker trackers" },
    { 30U, "Enemy mercurys" },
    { 31U, "Fast smart mine trackers" },
    { 32U, "Enemy smart missiles" },
    { 33U, "Enemy earthshakers" },
    { 34U, "Enemy earthshaker trackers" },
    { 35U, "Enemy omega bullets" },
    { 36U, "Homing flash missiles" }
};

typedef struct LaserTable {
    const LaserEntry *entries;
    unsigned int count;
} LaserTable;

#define ENTRY_COUNT(table) ((unsigned int)(sizeof(table) / sizeof(table[0])))

static const LaserTable tables[4] = {
    { d1_shareware, ENTRY_COUNT(d1_shareware) },
    { d1_registered, ENTRY_COUNT(d1_registered) },
    { d2_demo, ENTRY_COUNT(d2_demo) },
    { d2_registered, ENTRY_COUNT(d2_registered) }
};

const char *dms_laser_name(DmsLaserEdition edition, unsigned int stored_value)
{
    unsigned int i, number;
    const LaserTable *table;

    if ((int)edition < 0 || (int)edition >= 4 || stored_value > 255U) {
        return NULL;
    }

    /* The original list numbers are descriptive, not uniformly raw
       projectile IDs. D1 passes laser_level directly to the firing
       routine: 0..3 are Lasers 1..4, while later registered IDs such
       as 17 (Smart missiles) already match the numbered references.
       Raw D1 value 4 is not source-verified: never label it Laser 4. */
    if (stored_value <= 3U) {
        static const char *const normal_lasers[4] = {
            "Laser 1", "Laser 2", "Laser 3", "Laser 4"
        };
        return normal_lasers[stored_value];
    }
    if ((edition == DMS_LASER_D1_SHAREWARE ||
         edition == DMS_LASER_D1_REGISTERED) && stored_value == 4U) {
        return NULL;
    }

    /* D2's 0..3 fire ordinary Lasers, then 4/5 fire Super Laser
       projectiles 30/31; from raw 6 the projectile ID is raw+26.
       The historical D2 reference entries are numbered from 1, so
       their entry number is always the raw level plus one.
       This is display-only: the saved raw byte is NEVER offset. */
    number = (edition == DMS_LASER_D2_DEMO ||
              edition == DMS_LASER_D2_REGISTERED)
           ? stored_value + 1U : stored_value;
    table = &tables[(unsigned int)edition];
    for (i = 0U; i < table->count; ++i) {
        if (table->entries[i].list_number == number) {
            return table->entries[i].name;
        }
    }
    return NULL;
}

unsigned int dms_laser_entry_count(DmsLaserEdition edition)
{
    if ((int)edition < 0 || (int)edition >= 4) {
        return 0U;
    }
    return tables[(unsigned int)edition].count;
}
