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
    { 4U, "Blue plasma shot" },
    { 5U, "Yellow drone fireball" },
    { 6U, "Reactor's red fireball" },
    { 8U, "Concussion missile" },
    { 9U, "Flare" },
    { 10U, "Blue drone laser" },
    { 11U, "Vulcan bullet" },
    { 12U, "Alternate spreadfire bullet" },
    { 15U, "Homing missile" },
    { 16U, "Proximity bomb" },
    { 17U, "Smart missile" },
    { 19U, "Smart missile tracker" },
    { 20U, "Spreadfire bullet" },
    { 21U, "Slow homing missile" },
    { 22U, "Slow concussion missile" },
    { 23U, "Silent spreadfire bullet" },
    { 24U, "Red robot laser" },
    { 25U, "Green robot laser" },
    { 27U, "Strong yellow drone fireball" }
};

static const LaserEntry d1_registered[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Blue plasma shot" },
    { 5U, "Yellow drone fireball" },
    { 6U, "Reactor's red fireball" },
    { 7U, "Screw up" },
    { 8U, "Concussion missile" },
    { 9U, "Flare" },
    { 10U, "Blue drone laser" },
    { 11U, "Vulcan bullet" },
    { 12U, "Alternate spreadfire bullet" },
    { 13U, "Plasma shot" },
    { 14U, "Fusion shot" },
    { 15U, "Homing missile" },
    { 16U, "Proximity bomb" },
    { 17U, "Smart missile" },
    { 18U, "Mega missile" },
    { 19U, "Smart missile tracker" },
    { 20U, "Spreadfire bullet" },
    { 21U, "Slow homing missile" },
    { 22U, "Slow concussion missile" },
    { 23U, "Silent spreadfire bullet" },
    { 24U, "Red robot laser" },
    { 25U, "Green robot laser" },
    { 26U, "Slow plasma shot" },
    { 27U, "Strong yellow drone fireball" },
    { 28U, "Boss mega missile" },
    { 29U, "Robot smart missile tracker" }
};

static const LaserEntry d2_demo[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Super laser 5" },
    { 5U, "Super laser 6" },
    { 6U, "Gauss bullet" },
    { 7U, "Helix bullet" },
    { 10U, "Flash missile" },
    { 11U, "Guided missile" },
    { 12U, "Smart mine" },
    { 15U, "Weak red bullet" },
    { 16U, "Fire ball" },
    { 17U, "Weak white laser" },
    { 18U, "Slow Phoenix bullet" },
    { 21U, "Smart-mine tracker" },
    { 22U, "Green plasma ball" },
    { 24U, "Robot flash missile" },
    { 25U, "Robot mine" },
    { 26U, "Robot gauss bullet" }
};

static const LaserEntry d2_registered[] = {
    { 0U, "Laser 1" },
    { 1U, "Laser 2" },
    { 2U, "Laser 3" },
    { 3U, "Laser 4" },
    { 4U, "Super laser 5" },
    { 5U, "Super laser 6" },
    { 6U, "Gauss bullet" },
    { 7U, "Helix bullet" },
    { 8U, "Phoenix bullet" },
    { 9U, "Omega bullet" },
    { 10U, "Flash missile" },
    { 11U, "Guided missile" },
    { 12U, "Smart mine" },
    { 13U, "Mercury missile" },
    { 14U, "Earthshaker missile" },
    { 15U, "Weak red bullet" },
    { 16U, "Fire ball" },
    { 17U, "Weak white laser" },
    { 18U, "Slow Phoenix bullet" },
    { 19U, "Medium speed Phoenix bullet" },
    { 20U, "Robot spreadfire bullet" },
    { 21U, "Smart-mine tracker" },
    { 22U, "Green plasma ball" },
    { 23U, "Robot smart-mine tracker" },
    { 24U, "Robot flash missile" },
    { 25U, "Robot mine" },
    { 26U, "Robot gauss bullet" },
    { 27U, "Robot smart mine" },
    { 28U, "Earthshaker missile tracker" },
    { 29U, "Robot mercury missile" },
    { 30U, "Slow smart mine tracker" },
    { 31U, "Robot smart missile" },
    { 32U, "Robot earthshaker missile" },
    { 33U, "Robot earthshaker missile tracker" },
    { 34U, "Robot omega bullet" },
    { 35U, "Homing flash missile" }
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
