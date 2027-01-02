#ifndef DMS_RESEARCH_RECEIPT_BIND_H
#define DMS_RESEARCH_RECEIPT_BIND_H
#include "dms_research_receipt.h"
#include "../core/dms_research_review.h"

/* Specific research transaction leaves, all in one selected directory. */
typedef struct DmsResearchReceiptNames {
    const char *original,*basis,*stage,*restore,*backup,*receipt;
} DmsResearchReceiptNames;

/* Native identity and extent observations from the same held streams.
   SHA members are not inputs: build copies independently reviewed digests. */
typedef struct DmsResearchReceiptBindings {
    DmsReceiptId directory;
    DmsReceiptObject original,basis,stage,restore;
} DmsResearchReceiptBindings;

int dms_research_receipt_targets(const DmsResearchReceiptNames *names);
/* Shape/conversion only. The caller must actually have independently
   validated the request, bytes and native identity on held handles.
   Synthetic identity records are useful in tests, not native evidence.
   Output unchanged on failure. No persistence or authorization. */
int dms_research_receipt_build(const DmsResearchReceiptNames *names,
    const DmsResearchReviewRequest *request,const DmsResearchReviewSnapshot *review,
    const DmsResearchReceiptBindings *bindings,DmsResearchReceipt *out);

#endif
