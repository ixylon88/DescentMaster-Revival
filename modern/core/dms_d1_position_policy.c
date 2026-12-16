#include "dms_d1_position_policy.h"
#include <string.h>

static int partition(unsigned int total, unsigned int outside,
    unsigned int alternative, unsigned int unmatched)
{
    /* Subtraction avoids overflow on 16-bit unsigned int targets. */
    return outside <= total && alternative <= outside &&
           unmatched == outside - alternative;
}

DmsD1PositionDecision dms_d1_position_decision(DmsD1StructureStatus status,
    const DmsD1StructureReport *structure, const DmsD1PositionReport *positions,
    const DmsD1LocationReport *locations)
{
    if (status != DMS_D1_STRUCTURE_OK || !structure || !positions || !locations ||
        structure->between_levels || !structure->section ||
        strcmp(structure->section, "end of file") != 0 ||
        !positions->objects || positions->objects > 350U || positions->ai_points > 2500U ||
        locations->ai_portal_witness > locations->ai_alternative ||
        !partition(positions->objects, positions->objects_outside,
            locations->objects_alternative, locations->objects_unmatched) ||
        !partition(positions->ai_points, positions->ai_outside,
            locations->ai_alternative, locations->ai_unmatched))
        return DMS_D1_POSITION_UNAVAILABLE;
    if (locations->objects_unmatched || locations->ai_unmatched)
        return DMS_D1_POSITION_HOLD_UNMATCHED;
    if (locations->objects_alternative || locations->ai_alternative != locations->ai_portal_witness)
        return DMS_D1_POSITION_HOLD_ALTERNATIVE;
    return DMS_D1_POSITION_ACCEPTED;
}
