#ifndef DMS_ACTIVATION_RECEIPT_H
#define DMS_ACTIVATION_RECEIPT_H

#include <stddef.h>
#include "dms_activation_sequence.h"
#include "../core/dms_d1_edit_integrity.h"

/* Experimental fixed-width receipt; not an activation authorization.
   The caller obtains identities and SHA-256 from pinned handles. */
#define DMS_RECEIPT_SIZE 320
#define DMS_RECEIPT_V2_SIZE 384
#define DMS_RECEIPT_V3_SIZE 948
#define DMS_RECEIPT_RESOURCE_MAX 8U
#define DMS_RECEIPT_RESOURCE_LEAF 13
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

/* Schema 2: independent intent assembled before activation, not
   reconstructed from the Stage or the receipt's object hashes. */
typedef struct DmsRestoreIntent {
    DmsReceiptId parent;
    DmsReceiptObject source;
} DmsRestoreIntent;

typedef struct DmsActivationReceiptV2 {
    DmsActivationReceipt pair;
    union {
        DmsD1EditIntent save;
        DmsRestoreIntent restore;
    } intent;
} DmsActivationReceiptV2;

/* Only wire/shape consistency, not independent stream or intent provenance
   verification. Schema 1 and 2 decoders deliberately reject one another. */
int dms_receipt_v2_encode(const DmsActivationReceiptV2 *r,
                          unsigned char *out, size_t size);
int dms_receipt_v2_decode(const unsigned char *data, size_t size,
                          DmsActivationReceiptV2 *r);

/* Schema 3: exact, bounded set of consulted installation leaves in
   ascending uppercase ASCII order. Missing probes have a zero object.
   The caller must independently capture EVERY consulted path. */
typedef struct DmsReceiptResource {
    char leaf[DMS_RECEIPT_RESOURCE_LEAF];
    unsigned int present; /* exactly 0 or 1 */
    DmsReceiptObject object;
} DmsReceiptResource;

typedef struct DmsActivationReceiptV3 {
    DmsActivationReceiptV2 activation;
    DmsReceiptId game_directory;
    unsigned int resource_count;
    DmsReceiptResource resource[DMS_RECEIPT_RESOURCE_MAX];
} DmsActivationReceiptV3;

/* Codec only: not a native observation, recovery or authorization. */
int dms_receipt_v3_encode(const DmsActivationReceiptV3 *r,
                          unsigned char *out, size_t size);
int dms_receipt_v3_decode(const unsigned char *data, size_t size,
                          DmsActivationReceiptV3 *r);

/* Validate only the three canonical, distinct leaves before any path access. */
int dms_receipt_names_valid(const DmsActivationReceipt *r);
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
