#ifndef DMS_RESEARCH_ARCHIVE_H
#define DMS_RESEARCH_ARCHIVE_H
#include "dms_research_reopen.h"

/* Experimental same-directory receipt retirement. No payload moves,
   backup removal, write admission or automatic reuse of the active name. */
typedef enum DmsResearchArchiveStatus {
    DMS_ARCHIVE_ARGUMENT=0,DMS_ARCHIVE_UNSUPPORTED,DMS_ARCHIVE_BINDING_HELD,
    DMS_ARCHIVE_OBSERVATION_HELD,DMS_ARCHIVE_STATE_HELD,DMS_ARCHIVE_DIFFERENT,
    DMS_ARCHIVE_MEMORY_HELD,DMS_ARCHIVE_RECOVERY_REQUIRED,
    DMS_ARCHIVE_ACTIVE_COMPLETE,DMS_ARCHIVE_ARCHIVED_COMPLETE,
    DMS_ARCHIVE_OFFERED_ONLY,DMS_ARCHIVE_MOVED_ONLY
} DmsResearchArchiveStatus;
typedef struct DmsResearchArchiveReport {
    DmsResearchArchiveStatus status;
    DmsResearchReopenReport observation;
    DmsReadScopeReport scope;
    unsigned long native_error;
    int attempted,native_succeeded;
} DmsResearchArchiveReport;
typedef struct DmsResearchArchiveOffer DmsResearchArchiveOffer;

/* Both explicit leaves must be examined in ONE native scope. Exactly
   one may exist; full independent semantic reconstruction must prove
   STAGE_IN_SLOT. No fallback from an occupied or corrupt active leaf.
   Results are current observations, not historical attestations. */
DmsResearchArchiveStatus dms_research_archive_inspect(const char *directory,
    const DmsResearchReceiptNames *active,const char *archive,
    const DmsResearchReviewRequest *request,DmsResearchArchiveReport *report);
/* Separate process-local offer, only for ACTIVE_COMPLETE. */
DmsResearchArchiveStatus dms_research_archive_offer(const char *directory,
    const DmsResearchReceiptNames *active,const char *archive,
    const DmsResearchReviewRequest *request,DmsResearchArchiveOffer **offer,
    DmsResearchArchiveReport *report);
void dms_research_archive_discard(DmsResearchArchiveOffer **offer);
/* Consume the offer even on refusal. Reacquire both leaves (DELETE only
   on active), compare complete observation and ancestry, rename without
   replacement, reconstruct under the archived name and close checked.
   RECOVERY_REQUIRED means inspect both names anew, never retry blindly. */
DmsResearchArchiveStatus dms_research_archive_move(const char *directory,
    const DmsResearchReceiptNames *active,const char *archive,
    const DmsResearchReviewRequest *request,DmsResearchArchiveOffer **offer,
    DmsResearchArchiveReport *report);
#endif
