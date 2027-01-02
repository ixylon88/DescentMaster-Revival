#ifndef DMS_RESEARCH_ARCHIVE_INTERNAL_H
#define DMS_RESEARCH_ARCHIVE_INTERNAL_H
#include "dms_research_archive.h"
#include "dms_research_reopen_internal.h"

/* Exact observed presence (not I/O failure). No automatic fallback. */
int dms_research_archive_choice(int active_present,int archive_present);
/* Pure terminal witness prediction. Only the receipt leaf changes. */
int dms_research_archive_expected(const DmsResearchObservationEvidence *before,
    const DmsResearchReceiptNames *active,const char *archive,DmsResearchObservationEvidence *after);

#ifdef _WIN32
/* Captures both names and the whole native binding witness in one scope.
   Contents describe the selected one; physical scope records BOTH names. */
DmsResearchArchiveStatus dms_research_archive_capture_native(const char *directory,
    const DmsResearchReceiptNames *active,const char *archive,
    const DmsResearchReviewRequest *request,DmsResearchArchiveReport *report,
    DmsResearchNativeObservation *evidence);
DmsResearchArchiveStatus dms_research_archive_move_native(const char *directory,
    const DmsResearchReceiptNames *active,const char *archive,
    const DmsResearchReviewRequest *request,const DmsResearchNativeObservation *offered,
    DmsResearchArchiveReport *report);
#endif
#endif
