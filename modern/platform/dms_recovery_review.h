#ifndef DMS_RECOVERY_REVIEW_H
#define DMS_RECOVERY_REVIEW_H

#include "dms_activation_receipt.h"

/* Experimental convention: one outstanding intent per explicitly selected
   directory. A distinctive 8.3-compatible leaf, not a wildcard scan.
   No editor integration; older synthetic receipts used receipt.bin. */
#define DMS_RECOVERY_RECEIPT_LEAF "DMSRCV.BIN"

typedef enum DmsRecoveryLookup {
    DMS_LOOKUP_UNKNOWN = 0,
    DMS_LOOKUP_ABSENT,
    DMS_LOOKUP_OBJECT
} DmsRecoveryLookup;

typedef struct DmsRecoveryCandidate {
    DmsRecoveryLookup lookup;
    DmsReceiptObject object;
} DmsRecoveryCandidate;

/* Evidence, not capabilities. An adapter must obtain the directory,
   receipt and object evidence via held handles, distinguish genuine
   absence from access failure, and check name/handle binding. Receipt
   size may exceed the array capacity to signal invalid length; only
   the exact size of the explicitly selected schema is decoded. */
typedef struct DmsRecoveryProbe {
    int directory_verified;
    DmsReceiptId directory;
    DmsRecoveryLookup receipt_lookup;
    DmsReceiptId receipt_id;
    size_t receipt_size;
    unsigned char receipt_wire[DMS_RECEIPT_V3_SIZE];
    DmsRecoveryCandidate name[3];
} DmsRecoveryProbe;

typedef enum DmsRecoveryDiscovery {
    DMS_DISC_DIRECTORY_UNVERIFIED = 0,
    DMS_DISC_NO_RECEIPT,
    DMS_DISC_RECEIPT_UNREADABLE,
    DMS_DISC_RECEIPT_INVALID,
    DMS_DISC_WRONG_DIRECTORY,
    DMS_DISC_OBSERVED
} DmsRecoveryDiscovery;

typedef enum DmsRecoveryOffer {
    DMS_OFFER_NONE = 0,
    DMS_OFFER_RETURN_ORIGINAL
} DmsRecoveryOffer;

typedef struct DmsRecoveryReview {
    DmsRecoveryDiscovery discovery;
    DmsRecoveryState state;
    DmsRecoveryObservation observed[3];
    DmsRecoveryOffer offer;
} DmsRecoveryReview;

/* Pure read-only startup/directory-selection review. NO_RECEIPT does
   not imply edit safety or the absence of orphaned artifacts. */
DmsRecoveryReview dms_recovery_review(const DmsRecoveryProbe *probe);

/* Explicit schema 2: no fallback and no actionable offer, even in the gap.
   If decoded is supplied, it is populated only on OBSERVED discovery. */
DmsRecoveryReview dms_recovery_review_v2(const DmsRecoveryProbe *probe,
    DmsActivationReceiptV2 *decoded);

/* Explicit schema 3: receipt/role discovery only; the fresh game-resource
   set is a separate native check. Never an offer. */
DmsRecoveryReview dms_recovery_review_v3(const DmsRecoveryProbe *probe,
    DmsActivationReceiptV3 *decoded);

/* Map only the two terminal states and the recoverable gap to the
   original/stage name indices. The operation is read from the verified
   receipt, never supplied by the caller. No offer or authorization. */
typedef struct DmsRecoveryPairSelection {
    unsigned int operation;
    DmsActivationName original, staged;
} DmsRecoveryPairSelection;

int dms_recovery_select_pair(const DmsRecoveryProbe *probe,
                             DmsRecoveryPairSelection *selection);
int dms_recovery_select_pair_v2(const DmsRecoveryProbe *probe,
                                DmsRecoveryPairSelection *selection);

int dms_recovery_select_pair_v3(const DmsRecoveryProbe *probe,
                                DmsRecoveryPairSelection *selection);

/* Exact known evidence equality, including separately observed receipt ID.
   A copy of a snapshot is not proof of fresh I/O. May also compare a
   held archived receipt with the original active receipt; caller binds
   the actual leaves. Unknown evidence never matches. */
int dms_recovery_same_evidence(const DmsRecoveryProbe *shown,
                               const DmsRecoveryProbe *fresh);
int dms_recovery_same_evidence_v2(const DmsRecoveryProbe *shown,
                                  const DmsRecoveryProbe *fresh);

/* Includes all V3 receipt bytes, not a fresh resource observation. */
int dms_recovery_same_evidence_v3(const DmsRecoveryProbe *shown,
                                  const DmsRecoveryProbe *fresh);

typedef enum DmsRecoveryChoice {
    DMS_CHOICE_CANCEL = 0,
    DMS_CHOICE_RETURN_ORIGINAL
} DmsRecoveryChoice;

typedef enum DmsRecoveryConfirmation {
    DMS_CONFIRM_CANCELLED = 0,
    DMS_CONFIRM_UNAVAILABLE,
    DMS_CONFIRM_STALE,
    DMS_CONFIRM_MATCHED
} DmsRecoveryConfirmation;

/* MATCHED means the explicitly selected proposal still matches fresh
   evidence. It is NOT permission to move: the adapter must keep the
   fresh handles (not reuse the UI snapshot), fully validate required game data and enforce
   handle-based no-replace, final checks and directory binding. Never
   delete a receipt, stage or backup as part of this comparison. */
DmsRecoveryConfirmation dms_recovery_confirm(const DmsRecoveryProbe *shown,
    const DmsRecoveryProbe *fresh, DmsRecoveryChoice choice);

/* Explicit schema-specific gap-return postcondition: same receipt and directory,
   same original and stage objects, original in slot and backup absent.
   The adapter must independently bind the actual new/vacated names. */
int dms_recovery_return_completed_v2(const DmsRecoveryProbe *before,
    const DmsRecoveryProbe *after);
/* V3 also requires identical complete 948-byte receipt. Actual resource
   fingerprints must still be independently checked by the native adapter. */
int dms_recovery_return_completed_v3(const DmsRecoveryProbe *before,
    const DmsRecoveryProbe *after);

#endif
