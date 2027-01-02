#ifndef DMS_RESEARCH_RECEIPT_FILES_H
#define DMS_RESEARCH_RECEIPT_FILES_H
#include "dms_research_receipt_bind.h"
#include "dms_read_scope.h"

typedef enum DmsResearchRecordStatus {
    DMS_RECORD_ARGUMENT=0,DMS_RECORD_UNSUPPORTED,DMS_RECORD_BINDING_HELD,
    DMS_RECORD_REVIEW_HELD,DMS_RECORD_BUILD_HELD,DMS_RECORD_CREATE_HELD,
    DMS_RECORD_READBACK_HELD,DMS_RECORD_CHANGED,DMS_RECORD_RECORDED_ONLY
} DmsResearchRecordStatus;
typedef struct DmsResearchRecordReport {
    DmsResearchRecordStatus status;
    DmsReadScopeReport scope;
    DmsResearchReviewStatus review_status;
    int receipt_created,receipt_flushed,receipt_readback,rechecked;
    DmsReceiptId receipt_identity;
} DmsResearchRecordReport;

/* Win32 only. Opens fresh ordinary retained readers and the directory,
   validates independent request and full bytes, acquires native identity,
   exclusively creates only a distinct .d1rx, commits and reads it back.
   Then repeats review/identity, receipt and namespace checks before close.
   Backup must remain absent. On refusal a created receipt stays in place;
   never delete/reuse it automatically. No DELETE, rename or activation.
   RECORDED_ONLY is closed diagnostic evidence, not a lease or durability
   guarantee. Other platforms refuse rather than fabricate Win32 IDs. */
DmsResearchRecordStatus dms_research_record_receipt(const char *directory,
    const DmsResearchReceiptNames *names,const DmsResearchReviewRequest *request,
    DmsResearchRecordReport *report);
#endif
