#ifndef DMS_RESEARCH_CANDIDATE_H
#define DMS_RESEARCH_CANDIDATE_H

#include "dms_research_delta.h"

/* Complete logical map of the narrow registered A/P fixture, not a
   native runtime checkpoint, product editor admission, or write right. */
typedef struct DmsResearchCandidate DmsResearchCandidate;

/* Caller owns the success object; on failure *out is unchanged.
   Streams obey the envelope input contract. No file writes. */
DmsResearchDeltaStatus dms_research_build_candidate(
    FILE *archive,FILE *basis,DmsResearchCandidate **out);
/* Release the caller's reference; a separately owned plan may retain
   the immutable data. No concurrent ownership operations. */
void dms_research_free_candidate(DmsResearchCandidate *candidate);
const DmsResearchDeltaInfo *dms_research_candidate_info(
    const DmsResearchCandidate *candidate);
unsigned dms_research_candidate_count(const DmsResearchCandidate *candidate);
unsigned long dms_research_candidate_allocated(const DmsResearchCandidate *candidate);

/* Lexicographic canonical row order, not the native numeric sequence.
   Callback arguments are immutable borrowed strings owned by candidate.
   Return zero to stop iteration; no callback before successful build. */
typedef int (*DmsResearchCandidateRow)(void *context,const char *key,
                                        const char *type,const char *value);
int dms_research_candidate_rows(const DmsResearchCandidate *candidate,
                                DmsResearchCandidateRow row,void *context);

#endif
