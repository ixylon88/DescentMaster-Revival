#ifndef DMS_D1_EDIT_INTENT_INTERNAL_H
#define DMS_D1_EDIT_INTENT_INTERNAL_H

#include "dms_d1_edit_integrity.h"

/* Source-independent part of the edit contract. The stream check must
   still enforce ownership, preserved bits, equipped weapons and time. */
static int dms_d1_edit_intent_in_range(const DmsD1EditIntent *r)
{
    unsigned int g, i;
    if (!r) return 0;
    g = r->groups;
    if (g > 31U || r->lives > 255U ||
        ((g & DMS_D1_EDIT_PRIMARY) && !(g & DMS_D1_EDIT_STATS)) ||
        ((g & DMS_D1_EDIT_AMMO) && !(g & DMS_D1_EDIT_PRIMARY)) ||
        ((g & (DMS_D1_EDIT_EFFECTS | DMS_D1_EDIT_LASER)) && !(g & DMS_D1_EDIT_AMMO)))
        return 0;
    if ((g & DMS_D1_EDIT_STATS) &&
        (r->energy < (-2147483647L - 1L) || r->energy > 2147483647L ||
         r->shields < (-2147483647L - 1L) || r->shields > 2147483647L)) return 0;
    if ((g & DMS_D1_EDIT_PRIMARY) && r->primary > 255U) return 0;
    if (g & DMS_D1_EDIT_AMMO) {
        if (r->secondary > 255U || r->inventory > 0xffffffffUL ||
            r->vulcan > 65535UL) return 0;
        for (i = 0U; i < 5U; ++i)
            if (r->secondary_ammo[i] > 65535UL) return 0;
    }
    if ((g & DMS_D1_EDIT_EFFECTS) &&
        (r->cloak > 2U || r->invulnerable > 2U)) return 0;
    if ((g & DMS_D1_EDIT_LASER) && r->laser > 255U) return 0;
    return 1;
}

#endif
