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

/* Combine a bounded independently measured fingerprint and same-stream
   extent. Empty ordinary foreign files are representable; the receipt
   encoder still rejects empty participating payloads. */
int dms_research_receipt_object(const DmsReceiptObject *meta,
    const DmsResearchFingerprint *fp,unsigned long limit,DmsReceiptObject *out);

int dms_research_receipt_targets(const DmsResearchReceiptNames *names);
int dms_research_active_receipt_targets(const DmsResearchReceiptNames *names);
int dms_research_archive_targets(const DmsResearchReceiptNames *active,const char *archive);
/* Shape/conversion only. The caller must actually have independently
   validated the request, bytes and native identity on held handles.
   Synthetic identity records are useful in tests, not native evidence.
   Output unchanged on failure. No persistence or authorization. */
int dms_research_receipt_build(const DmsResearchReceiptNames *names,
    const DmsResearchReviewRequest *request,const DmsResearchReviewSnapshot *review,
    const DmsResearchReceiptBindings *bindings,DmsResearchReceipt *out);

#endif
