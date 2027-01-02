#ifndef DMS_RESEARCH_REVIEW_FILES_H
#define DMS_RESEARCH_REVIEW_FILES_H
#include "../core/dms_research_review.h"
#include "dms_read_scope.h"

/* Closed diagnostic, not activation. Strict ordinary retained readers,
   selected directory and distinct leaves; no creation, rename or DELETE.
   POSIX detects observed mutations but cannot exclude concurrent writers.
   Win32 denies competing ordinary write/delete opens while held.
   Snapshot unchanged on refusal; no lease or native receipt ID escapes. */
DmsResearchReviewStatus dms_research_review_files(const char *directory,
    const char *original,const char *basis,const char *stage,const char *restore,
    const DmsResearchReviewRequest *request,DmsResearchReviewSnapshot *snapshot,
    DmsReadScopeReport *scope);

#endif
