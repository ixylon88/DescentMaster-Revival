#ifndef DMS_RESEARCH_DELTA_H
#define DMS_RESEARCH_DELTA_H

#include "dms_research_envelope.h"

/* A/P revision-1 logical grammar gate, not a reconstruction or save
   admission API. No gameplay values or mutable objects are published. */
typedef enum DmsResearchDeltaStatus {
    DMS_DELTA_FIELDS_ONLY=0,
    DMS_DELTA_IO, DMS_DELTA_ZIP, DMS_DELTA_MANIFEST, DMS_DELTA_BASIS,
    DMS_DELTA_DIGEST, DMS_DELTA_SYNTAX, DMS_DELTA_TYPE, DMS_DELTA_FIELD,
    DMS_DELTA_EXTENT, DMS_DELTA_ANCHOR, DMS_DELTA_VALUE,
    DMS_DELTA_REDUNDANT, DMS_DELTA_PHASE,
    /* Further stages used only by the optional absolute candidate builder. */
    DMS_DELTA_MEMORY, DMS_DELTA_DOMAIN, DMS_DELTA_GEOMETRY,
    DMS_DELTA_RELATION, DMS_DELTA_PICKUP, DMS_DELTA_CANDIDATE_ONLY
} DmsResearchDeltaStatus;

typedef struct DmsResearchDeltaInfo {
    DmsResearchEnvelope envelope;
    unsigned scalar_count, collection_count, collection_leaf_count;
} DmsResearchDeltaInfo;

/* Same input contract as envelope checker. Exact consumed stream
   bytes are hashed by the envelope. Output is unchanged on refusal. */
DmsResearchDeltaStatus dms_research_check_delta(
    FILE *archive, FILE *basis, DmsResearchDeltaInfo *out);
const char *dms_research_delta_status(DmsResearchDeltaStatus status);

#endif
