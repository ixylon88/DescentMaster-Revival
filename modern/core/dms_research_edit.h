#ifndef DMS_RESEARCH_EDIT_H
#define DMS_RESEARCH_EDIT_H

#include "dms_research_candidate.h"

/* Research-only, single-threaded inspection and proposed edit plan.
   Neither an inspection nor PLAN_ONLY authorizes a file write. */
typedef enum DmsResearchEditStatus {
    DMS_EDIT_INSPECTED=0, DMS_EDIT_PLAN_ONLY, DMS_EDIT_ARGUMENT,
    DMS_EDIT_NOT_FIELD, DMS_EDIT_NON_AUTHORITY, DMS_EDIT_LOCKED,
    DMS_EDIT_TYPE, DMS_EDIT_STALE, DMS_EDIT_SYNTAX, DMS_EDIT_VALUE,
    DMS_EDIT_REDUNDANT, DMS_EDIT_DUPLICATE, DMS_EDIT_EXTENT,
    DMS_EDIT_MEMORY, DMS_EDIT_INVALID_CANDIDATE
} DmsResearchEditStatus;

typedef enum DmsResearchFieldRole {
    DMS_FIELD_ENTRY, DMS_FIELD_ANCHOR, DMS_FIELD_ORDERED_OWNER,
    DMS_FIELD_LOCKED_SCALAR, DMS_FIELD_PLAN_RESOURCE
} DmsResearchFieldRole;

typedef struct DmsResearchFieldInfo {
    const char *key,*type,*value;
    DmsResearchFieldRole role;
    /* Only the two allowlisted fixed-point pilot resources have
       edit bounds. All other fields are inspectable, not plannable. */
    const char *min_value,*max_value,*unit;
} DmsResearchFieldInfo;

/* All strings are borrowed from the immutable source or static policy.
   Failed lookup leaves *out unchanged. Excluded namespaces are not
   evidence that any arbitrary name in them exists in the basis. */
DmsResearchEditStatus dms_research_inspect_field(const DmsResearchCandidate *source,
    const char *key,DmsResearchFieldInfo *out);
typedef int (*DmsResearchFieldVisit)(void *context,const DmsResearchFieldInfo *field);
int dms_research_inspect_rows(const DmsResearchCandidate *source,
    DmsResearchFieldVisit visit,void *context);
const char *dms_research_field_role(DmsResearchFieldRole role);

typedef struct DmsResearchEditRequest {
    const char *key,*type,*expected_old,*new_value;
} DmsResearchEditRequest;
typedef struct DmsResearchEditChange {
    const char *key,*type,*old_value,*new_value;
} DmsResearchEditChange;
typedef struct DmsResearchEditPlan DmsResearchEditPlan;

/* One or two distinct allowed scalar changes; all-or-none. Expected
   old value is required and compared exactly. A no-op is refused.
   Source rows never change. The plan retains the source so it remains
   usable after release of the caller's candidate reference. Requests
   and their strings are no longer needed after return. On rejection
   *out is unchanged. No serialization or native activation. */
DmsResearchEditStatus dms_research_make_edit_plan(DmsResearchCandidate *source,
    const DmsResearchEditRequest *requests,unsigned count,DmsResearchEditPlan **out);
void dms_research_free_edit_plan(DmsResearchEditPlan *plan);
unsigned dms_research_edit_plan_count(const DmsResearchEditPlan *plan);
unsigned long dms_research_edit_plan_allocated(const DmsResearchEditPlan *plan);
const DmsResearchEditChange *dms_research_edit_plan_change(const DmsResearchEditPlan *plan,unsigned index);
/* Provenance of the ORIGINAL archive, never a hash of the prospective
   state or a warrant that any on-disk input still has these bytes. */
const DmsResearchDeltaInfo *dms_research_edit_plan_source_info(const DmsResearchEditPlan *plan);
int dms_research_edit_plan_rows(const DmsResearchEditPlan *plan,
    DmsResearchCandidateRow row,void *context);
const char *dms_research_edit_status(DmsResearchEditStatus status);

#endif
