#ifndef DMS_D1_REVIEW_INTERNAL_H
#define DMS_D1_REVIEW_INTERNAL_H

#include "dms_d1_validation.h"

/* Internal orchestration shared by explicit-path and installation-bound
   diagnostics. A candidate callback never grants write authorization. */
typedef DmsD1CandidateStatus (*DmsD1ReviewCheck)(const char *path,
    const void *context, int staged, DmsD1ValidationReport *report);

DmsD1ReviewStatus dms_d1_review_common(const char *source, const char *staged,
    int with_output, DmsD1ReviewCheck check, const void *context,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1ReviewReport *report, DmsReadAccess *access);

DmsD1CandidateStatus dms_d1_validate_integrated_candidate_access(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *report, DmsReadAccess *access);

#endif
