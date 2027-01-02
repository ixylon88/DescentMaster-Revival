#ifndef DMS_RESEARCH_CANDIDATE_INTERNAL_H
#define DMS_RESEARCH_CANDIDATE_INTERNAL_H

#include "dms_research_candidate.h"

/* Internal only: the edit policy checks membership, type, syntax,
   stale old value and allowlist before supplying these overrides.
   No candidate metadata is attached to a modified view. */
#define DMS_RESEARCH_OVERRIDE_LIMIT 2U

typedef struct DmsResearchOverride {
    const char *key,*value;
} DmsResearchOverride;

int dms_research_candidate_lookup(const DmsResearchCandidate *source,
    const char *name,const char **key,const char **type,const char **value);
int dms_research_candidate_retain(DmsResearchCandidate *source);
DmsResearchDeltaStatus dms_research_candidate_validate_overlay(
    const DmsResearchCandidate *source,const DmsResearchOverride *overrides,unsigned count);
int dms_research_candidate_overlay_rows(const DmsResearchCandidate *source,
    const DmsResearchOverride *overrides,unsigned count,
    DmsResearchCandidateRow row,void *context);

/* Exact linear comparison of an independently validated candidate with
   a producer of canonical rows (e.g. immutable planned view). */
typedef int (*DmsResearchRowsProducer)(const void *source,DmsResearchCandidateRow row,void *context);
int dms_research_candidate_matches_rows(const DmsResearchCandidate *candidate,
    DmsResearchRowsProducer produce,const void *source,unsigned *matched);

#endif
