#ifndef DMS_RESEARCH_STAGE_H
#define DMS_RESEARCH_STAGE_H

#include "dms_research_encode.h"

/* Research-only revision-1 staged ZIP, not save-slot activation. */
typedef enum DmsResearchStageStatus {
    DMS_STAGE_STAGED_ONLY=0, DMS_STAGE_VERIFIED_STAGE, DMS_STAGE_ARGUMENT,
    DMS_STAGE_SOURCE, DMS_STAGE_ENCODING, DMS_STAGE_SINK,
    DMS_STAGE_READBACK, DMS_STAGE_MISMATCH
} DmsResearchStageStatus;

typedef struct DmsResearchStageInfo {
    DmsResearchEncodeInfo delta;
    unsigned long archive_size;
    char delta_sha256[65];
} DmsResearchStageInfo;

/* The sink must be private, fresh and distinct from BOTH input files
   (including aliases), take bytes in order in binary mode, not reenter,
   release or mutate inputs. It may have consumed a prefix on refusal.
   The caller must discard the entire staging on ANY failed result,
   flush or close failure. This API has no path or filesystem identity
   checks, locks, activation, or authorization. *out unchanged on failure.
   No large delta buffer: one measuring/hash pass, then one output pass. */
DmsResearchStageStatus dms_research_stage_plan(const DmsResearchEditPlan *plan,
    FILE *source_archive,FILE *basis,DmsResearchEncodeSink sink,void *context,
    DmsResearchStageInfo *out);

/* After successful flush and close, reopen actual private staging bytes
   for read-only validation; alternatively retain the exclusive native
   update stream, flush/commit and seek to zero before read-only borrows.
   Stable distinct binary read streams as in envelope contract. Independently parse/validate the complete candidate
   and compare exact rows against the immutable plan, including all
   unchanged fields. Receipt is only a cross-check, not an authority.
   The caller must keep both file identity and plan stable. *matched
   unchanged on failure. Even VERIFIED_STAGE is NOT write admission or
   a certificate of later path identity/durability. */
DmsResearchStageStatus dms_research_verify_stage(const DmsResearchEditPlan *plan,
    FILE *staged_archive,FILE *basis,const DmsResearchStageInfo *receipt,unsigned *matched);

const char *dms_research_stage_status(DmsResearchStageStatus status);

#endif
