#ifndef DMS_RESEARCH_SUCCESSOR_H
#define DMS_RESEARCH_SUCCESSOR_H
#include "dms_research_reopen.h"

/* Read-only handover from a completed archived transaction to an already
   prepared independent candidate. No creation, activation, offer, release
   of older backups, or permission to write a prospective receipt. */
typedef enum DmsResearchSuccessorStatus {
    DMS_SUCCESSOR_ARGUMENT=0,DMS_SUCCESSOR_UNSUPPORTED,DMS_SUCCESSOR_BINDING_HELD,
    DMS_SUCCESSOR_PREDECESSOR_HELD,DMS_SUCCESSOR_STATE_HELD,DMS_SUCCESSOR_NEXT_HELD,
    DMS_SUCCESSOR_CHANGED,DMS_SUCCESSOR_REVIEWED_ONLY
} DmsResearchSuccessorStatus;
typedef struct DmsResearchSuccessorReport {
    DmsResearchSuccessorStatus status;
    DmsResearchReopenReport predecessor;
    DmsResearchReviewStatus next_review;
    DmsReadScopeReport scope;
    unsigned matched;
    unsigned char prospective[DMS_RESEARCH_RECEIPT_SIZE]; /* only REVIEWED_ONLY */
    /* Captured, not inferred from a name or the supplied request. */
    unsigned char prior_wire[DMS_RESEARCH_RECEIPT_SIZE];
    DmsReceiptObject prior_archive;
    char prior_active[DMS_RECEIPT_LEAF], archive[DMS_RECEIPT_LEAF],
         next_active[DMS_RECEIPT_LEAF];
} DmsResearchSuccessorReport;

/* Caller holds all streams simultaneously in one directory. The old
   receipt stream is the explicitly selected archive, not the active
   name. Presence flags must be independently observed 0 (absent);
   an error or unknown value is never absence. The old slot and basis
   streams are reused for the next review, not reopened by name. */
typedef struct DmsResearchSuccessorStreams {
    DmsResearchRecoveryStreams predecessor;
    int prior_active_present,next_backup_present,next_receipt_present;
    FILE *next_stage,*next_restore;
    DmsReceiptObject stage_meta,restore_meta;
} DmsResearchSuccessorStreams;

/* Exact same slot and registered basis; all other roles disjoint
   under conservative case folding. Even an absent previous temp or
   active receipt name is reserved. A new Restore source must be a
   separately bound object, not an alias of a predecessor dependency. */
int dms_research_successor_targets(const DmsResearchReceiptNames *prior,
    const char *archive,const DmsResearchReceiptNames *next);
DmsResearchSuccessorStatus dms_research_successor_streams(const DmsResearchReceiptNames *prior,
    const char *archive,const DmsResearchReviewRequest *prior_request,
    const DmsResearchReceiptNames *next,const DmsResearchReviewRequest *next_request,
    const DmsResearchSuccessorStreams *streams,DmsResearchSuccessorReport *report);
/* Win32 only: hold old active/archived names and all participating and
   missing successor leaves in one strict read-only scope, then close.
   Other platforms explicitly refuse native identity evidence. */
DmsResearchSuccessorStatus dms_research_successor_inspect(const char *directory,
    const DmsResearchReceiptNames *prior,const char *archive,const DmsResearchReviewRequest *prior_request,
    const DmsResearchReceiptNames *next,const DmsResearchReviewRequest *next_request,
    DmsResearchSuccessorReport *report);
#endif
