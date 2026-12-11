#include "dms_laser_labels.h"

#include <stddef.h>

/* Independent sparse descriptions derived from original weapon-ID data
   and the maintainer's private, corrected DMLASERS list.
   All keys below are the actual stored raw laser_level values, not
   ordinal dropdown positions or historical one-based reference numbers.
   Neither game data nor the private third-party list is shipped. */
typedef struct LaserEntry {
    unsigned int raw_value;
    const char *name;
} LaserEntry;

static const LaserEntry d1_shareware[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Blue plasma balls" },
    { 5U, "Yellow drone's fireballs" },
    { 6U, "Reactor's red fireballs" },
    { 8U, "Concussion missiles" },
    { 9U, "Flares" },
    { 10U, "Blue drone's lasers" },
    { 11U, "Vulcan cannon projectiles" },
    { 12U, "Weak spreadfire bullets" },
    { 13U, "Plasma cannon" },
    { 14U, "Fusion cannon" },
    { 15U, "Homing missiles" },
    { 16U, "Proximity mines" },
    { 17U, "Smart missiles" },
    { 18U, "Mega missiles" },
    { 19U, "Smart missile trackers" },
    { 20U, "Spreadfire bullets" },
    { 21U, "Slow homing missiles" },
    { 22U, "Slow concussion missiles" },
    { 23U, "Silent spreadfire bullets" },
    { 24U, "Slow red lasers" },
    { 25U, "Slow green lasers" }
};

static const LaserEntry d1_registered[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Blue plasma balls" },
    { 5U, "Yellow drone's fireballs" },
    { 6U, "Reactor's red fireballs" },
    { 7U, "Screw up" },
    { 8U, "Concussion missiles" },
    { 9U, "flares" },
    { 10U, "Blue drone's lasers" },
    { 11U, "Vulcan cannon projectiles" },
    { 12U, "Weak spreadfire bullets" },
    { 13U, "Plasma cannon" },
    { 14U, "Fusion cannon" },
    { 15U, "Homing missiles" },
    { 16U, "Proximity bombs" },
    { 17U, "Smart missiles" },
    { 18U, "Mega missiles" },
    { 19U, "Smart missile trackers" },
    { 20U, "Spreadfire bullets" },
    { 21U, "Slow homing missiles" },
    { 22U, "Slow concussion missiles" },
    { 23U, "Silent spreadfire bullets" },
    { 24U, "Slow red lasers" },
    { 25U, "Slow green lasers" },
    { 26U, "Slow Plasma cannon" },
    { 27U, "Strong yellow drone's fireballs" },
    { 28U, "Boss mega missiles" },
    { 29U, "Robot smart missile trackers" }
};

static const LaserEntry d2_demo[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Super laser 5" },
    { 5U, "Super laser 6" },
    { 6U, "Gauss cannon bullets" },
    { 7U, "Helix cannon bullets" },
    { 10U, "Flash missiles" },
    { 11U, "Guided missiles" },
    { 12U, "Smart mines" },
    { 15U, "Weak red bullets" },
    { 16U, "Fire balls" },
    { 17U, "Weak white laser" },
    { 18U, "Slow Phoenix cannon bullets" },
    { 21U, "Smart mine trackers" },
    { 22U, "Green plasma balls" },
    { 24U, "Enemy flash missiles" },
    { 25U, "Enemy mines" }
};

static const LaserEntry d2_registered[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Super laser 5" },
    { 5U, "Super laser 6" },
    { 6U, "Gauss cannon bullets" },
    { 7U, "Helix cannon bullets" },
    { 8U, "Phoenix cannon bullets" },
    { 9U, "Omega cannon bullets" },
    { 10U, "Flash missiles" },
    { 11U, "Guided missiles" },
    { 12U, "Smart mines" },
    { 13U, "Mercury missiles" },
    { 14U, "Earthshaker missiles" },
    { 15U, "Weak red bullets" },
    { 16U, "Fire balls" },
    { 17U, "Weak white laser" },
    { 18U, "Slow Phoenix cannon bullets" },
    { 19U, "Medium speed Phoenix cannon bullets" },
    { 20U, "Enemy spreadfire cannon bullets" },
    { 21U, "Smart mine trackers" },
    { 22U, "Green plasma balls" },
    { 23U, "Robot smart mine trackers" },
    { 24U, "Enemy flash missiles" },
    { 25U, "Enemy mines" },
    { 26U, "Enemy gauss cannon bullets" },
    { 27U, "Robot smart mines" },
    { 28U, "Earthshaker missile trackers" },
    { 29U, "Enemy mercury missiles" },
    { 30U, "Slow smart mine trackers" },
    { 31U, "Enemy smart missiles" },
    { 32U, "Enemy earthshaker missiles" },
    { 33U, "Enemy earthshaker missile trackers" },
    { 34U, "Enemy omega cannon bullets" },
    { 35U, "Homing flash missiles" }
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
    unsigned int i;
    const LaserTable *table;

    if ((int)edition < 0 || (int)edition >= 4 || stored_value > 255U) {
        return NULL;
    }

    /* Every entry is indexed by the stored RAW byte, not its ordinal
       position or an old one-based DMLASERS reference number.
       D1 Shareware source list numbers special projectiles one higher;
       the conversion was performed when defining that static table.
       D1/D2 0..3 are normal Laser 1..4. D2 raw 4+ maps to
       projectile ID raw+26, which is already reflected in the labels.
       This display lookup never modifies a save file. */
    table = &tables[(unsigned int)edition];
    for (i = 0U; i < table->count; ++i) {
        if (table->entries[i].raw_value == stored_value) {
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
