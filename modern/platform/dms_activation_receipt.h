#ifndef DMS_ACTIVATION_RECEIPT_H
#define DMS_ACTIVATION_RECEIPT_H

#include <stddef.h>
#include "dms_activation_sequence.h"

/* Experimental fixed-width receipt; not an activation authorization.
   The caller obtains identities and SHA-256 from pinned handles. */
#define DMS_RECEIPT_SIZE 320
#define DMS_RECEIPT_LEAF 64
#define DMS_RECEIPT_DIGEST 32

typedef struct DmsReceiptId {
    unsigned long volume, high, low;
} DmsReceiptId;

typedef struct DmsReceiptObject {
    DmsReceiptId id;
    unsigned long size_high, size_low;
    unsigned char sha256[DMS_RECEIPT_DIGEST];
} DmsReceiptObject;

typedef struct DmsActivationReceipt {
    unsigned int operation; /* 1 = Save; 2 = Restore (staged copy) */
    char leaf[3][DMS_RECEIPT_LEAF]; /* slot, backup, temporary */
    DmsReceiptId directory;
    DmsReceiptObject original, stage;
} DmsActivationReceipt;

int dms_receipt_id_equal(const DmsReceiptId *a, const DmsReceiptId *b);
/* Equality of two already verified object snapshots, not validity. */
int dms_receipt_object_equal(const DmsReceiptObject *a, const DmsReceiptObject *b);
int dms_receipt_encode(const DmsActivationReceipt *r,
                       unsigned char *out, size_t size);
int dms_receipt_decode(const unsigned char *data, size_t size,
                       DmsActivationReceipt *r);
/* Only for a successfully decoded receipt and a fresh, successfully
   observed ordinary single-link object. Absent/unknown is the caller's
   responsibility. Same identity but changed bytes is UNKNOWN. */
DmsRecoveryObservation dms_receipt_observe(const DmsActivationReceipt *r,
                                          const DmsReceiptObject *actual);

#endif
