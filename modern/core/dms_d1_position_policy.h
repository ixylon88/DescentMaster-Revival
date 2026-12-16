#ifndef DMS_D1_POSITION_POLICY_H
#define DMS_D1_POSITION_POLICY_H

#include "dms_d1_structure.h"

/* Conservative spatial prerequisite only; never authorizes a write.
   An unmatched center or alternative without a complete exact AI portal
   witness requires review, not repair. Raw alternative counts remain. */
typedef enum DmsD1PositionDecision {
    DMS_D1_POSITION_UNAVAILABLE = 0,
    DMS_D1_POSITION_ACCEPTED,
    DMS_D1_POSITION_HOLD_ALTERNATIVE,
    DMS_D1_POSITION_HOLD_UNMATCHED
} DmsD1PositionDecision;

/* Consume the status and all three reports from the SAME completed
   dms_locate_d1_positions call, with independently matched resources.
   Do not pass reports from the declared-only or shape-only diagnostic.
   Unavailable takes precedence over unmatched, then alternative. */
DmsD1PositionDecision dms_d1_position_decision(DmsD1StructureStatus status,
    const DmsD1StructureReport *structure, const DmsD1PositionReport *positions,
    const DmsD1LocationReport *locations);

#endif
