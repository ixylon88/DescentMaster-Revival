#ifndef DMS_RESEARCH_RECEIPT_H
#define DMS_RESEARCH_RECEIPT_H

#include "dms_activation_receipt.h"

/* Research ZIP only: distinct from all DGSS receipts. Win32 file-index
   snapshots are the first identity model. No native writes or authorization. */
#define DMS_RESEARCH_RECEIPT_SIZE 584
#define DMS_RESEARCH_RECEIPT_ENERGY 1U
#define DMS_RESEARCH_RECEIPT_SHIELDS 2U

typedef struct DmsResearchReceipt {
    DmsActivationReceipt pair;
    char basis_leaf[DMS_RECEIPT_LEAF];
    DmsReceiptObject basis;
    /* Restore only: separate, immutable historical source in same directory. */
    char restore_leaf[DMS_RECEIPT_LEAF];
    DmsReceiptObject restore;
    /* Save only: independent requested changes; old words encode signed i32
       as two's complement, new values are nonnegative fix16.16. */
    unsigned int mask;
    unsigned long old_value[2], new_value[2];
} DmsResearchReceipt;

int dms_research_receipt_encode(const DmsResearchReceipt *r,
                               unsigned char *out, size_t size);
int dms_research_receipt_decode(const unsigned char *data, size_t size,
                               DmsResearchReceipt *r);

/* Read-only classification. All observations must come from fresh pinned
   handles. verified_semantics is external independent validation of the
   receipt, basis, original/stage and Save intent or Restore source.
   It is never inferred from CRC, names, size, hash or this codec. */
DmsRecoveryState dms_research_receipt_classify(const DmsResearchReceipt *r,
    const DmsReceiptId *directory, const DmsReceiptObject *basis,
    const DmsReceiptObject *restore, int verified_semantics,
    DmsRecoveryObservation slot, DmsRecoveryObservation backup,
    DmsRecoveryObservation temporary);

#endif
