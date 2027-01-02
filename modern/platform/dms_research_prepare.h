#ifndef DMS_RESEARCH_PREPARE_H
#define DMS_RESEARCH_PREPARE_H

#include "../core/dms_research_stage.h"
#include "dms_read_scope.h"

/* Research-only; even REVIEWED means quarantine, never permission to
   activate. Only a selected private directory and three distinct leaves
   are supported. Neither input is opened for writing. */
typedef enum DmsResearchPrepareStatus {
    DMS_RESEARCH_PREPARE_ARGUMENT=0,
    DMS_RESEARCH_PREPARE_BINDING_HELD,
    DMS_RESEARCH_PREPARE_SOURCE_HELD,
    DMS_RESEARCH_PREPARE_PLAN_HELD,
    DMS_RESEARCH_PREPARE_CREATE_HELD,
    DMS_RESEARCH_PREPARE_WRITE_HELD,
    DMS_RESEARCH_PREPARE_SEAL_HELD,
    DMS_RESEARCH_PREPARE_READBACK_HELD,
    DMS_RESEARCH_PREPARE_REVIEWED
} DmsResearchPrepareStatus;

typedef struct DmsResearchPrepareReport {
    DmsResearchPrepareStatus status;
    DmsReadScopeReport scope;
    DmsResearchDeltaStatus source_status;
    DmsResearchEditStatus plan_status;
    DmsResearchStageStatus write_status, readback_status;
    int source_checked, plan_checked, write_checked, readback_checked;
    int directory_observed, stage_created, stage_sealed, source_rechecked;
    unsigned matched;
} DmsResearchPrepareReport;

/* Caller chooses a trusted private scratch directory, absolute path.
   Source, basis and .tmp are single ASCII components (no paths).
   New stage is exclusively created only after full candidate and plan
   validation. The retained stage is flushed/committed and independently
   reread through the same stream before scope finish. A failed stage may
   remain quarantined. No deletion, rename, retry, slot access, directory
   durability guarantee or identity lease after this call. */
DmsResearchPrepareStatus dms_research_prepare(const char *directory,
    const char *source, const char *basis, const char *stage,
    const DmsResearchEditRequest *requests, unsigned count,
    DmsResearchPrepareReport *report);

#endif
