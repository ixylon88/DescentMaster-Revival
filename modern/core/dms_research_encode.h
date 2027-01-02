#ifndef DMS_RESEARCH_ENCODE_H
#define DMS_RESEARCH_ENCODE_H

#include "dms_research_edit.h"

/* Experimental canonical JSON member only, NOT a ZIP or file transaction. */
typedef enum DmsResearchEncodeStatus {
    DMS_ENCODE_DELTA_ONLY=0, DMS_ENCODE_ARGUMENT, DMS_ENCODE_SOURCE,
    DMS_ENCODE_RELATION, DMS_ENCODE_EXTENT, DMS_ENCODE_SINK
} DmsResearchEncodeStatus;

typedef struct DmsResearchEncodeInfo {
    unsigned scalar_count, collection_count, collection_leaf_count;
    unsigned long delta_size;
} DmsResearchEncodeInfo;

/* The sink receives borrowed canonical ASCII fragments synchronously.
   Return zero to abort. Bytes are provisional until DELTA_ONLY; a
   refusing sink may have consumed a prefix, which MUST be discarded.
   The sink must not release or mutate the inputs or reenter encoding.
   Provide a private staging sink, never an active save slot. */
typedef int (*DmsResearchEncodeSink)(void *context,const char *bytes,unsigned size);

/* Reauthenticate original source envelope and registered basis using
   the same consumed bytes. Compare C' directly with B, not with C.
   No callback for invalid source, mismatched provenance, relation or
   extent; on ANY refusal *out is unchanged. No heap allocation, no
   file writes by this module. Caller owns the plan throughout.
   The output is not self-authenticating; wrap and completely reread
   separately before any subsequent admission decision. */
DmsResearchEncodeStatus dms_research_encode_plan(const DmsResearchEditPlan *plan,
    FILE *source_archive,FILE *basis,DmsResearchEncodeSink sink,void *context,
    DmsResearchEncodeInfo *out);

const char *dms_research_encode_status(DmsResearchEncodeStatus status);

#endif
