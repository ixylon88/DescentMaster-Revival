#ifndef DMS_RESEARCH_FORWARD_INTERNAL_H
#define DMS_RESEARCH_FORWARD_INTERNAL_H
#include "dms_research_forward.h"
#include "dms_research_reopen_internal.h"

/* Pure prediction of the one forward transition, not file authority. */
int dms_research_forward_route(DmsRecoveryState state,int *from,int *to,DmsRecoveryState *next);
int dms_research_forward_expected(const DmsResearchObservationEvidence *before,
    DmsResearchObservationEvidence *after);

#ifdef _WIN32
/* Internal action path; only the opaque offer consumer calls it. */
DmsResearchForwardStatus dms_research_forward_native(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    const DmsResearchNativeObservation *offered,DmsResearchForwardReport *report);
#endif
#endif
