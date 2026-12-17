#ifndef DMS_RECOVERY_ARCHIVE_H
#define DMS_RECOVERY_ARCHIVE_H

#include "dms_recovery_review.h"

/* Bounded same-directory archive namespace. No directory scan; a
   caller selects and probes one candidate, never silently retries. */
#define DMS_ARCHIVE_COUNT 10000U
#define DMS_ARCHIVE_LEAF_SIZE 13

int dms_recovery_archive_leaf(unsigned int number,
                              char leaf[DMS_ARCHIVE_LEAF_SIZE]);

typedef enum DmsArchiveValidation {
    DMS_ARCHIVE_NOT_VALIDATED = 0,
    DMS_ARCHIVE_VALIDATED
} DmsArchiveValidation;

typedef struct DmsArchiveProbe {
    DmsRecoveryProbe recovery;
    unsigned int number;
    DmsRecoveryLookup destination;
    /* Adapter must independently validate the actual held terminal
       files and resources for this observation. Not inferred from CRC,
       identity, or the namespace state. Synthetic tests use one byte. */
    DmsArchiveValidation validation;
} DmsArchiveProbe;

typedef enum DmsArchiveOffer {
    DMS_ARCHIVE_NONE = 0,
    DMS_ARCHIVE_KEEP_ORIGINAL,
    DMS_ARCHIVE_KEEP_STAGE
} DmsArchiveOffer;

/* Sole possible mutation is renaming the active receipt itself to
   the selected empty archive leaf (same directory, NO REPLACE).
   Neither terminal game object may be moved or discarded. */
DmsArchiveOffer dms_recovery_archive_offer(const DmsArchiveProbe *probe);

typedef enum DmsArchiveChoice {
    DMS_ARCHIVE_CANCEL = 0,
    DMS_ARCHIVE_ACCEPT_ORIGINAL,
    DMS_ARCHIVE_ACCEPT_STAGE
} DmsArchiveChoice;

DmsRecoveryConfirmation dms_recovery_archive_confirm(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice);

/* Post-move evidence: receipt observed at the *selected archive leaf*
   rather than the active name. The adapter observes active-name
   absence separately in the same pinned directory. */
typedef struct DmsArchiveAfter {
    DmsRecoveryProbe archived;
    unsigned int number;
    DmsRecoveryLookup active;
} DmsArchiveAfter;

/* Observed completion, not an authorization, durability guarantee or
   deletion instruction. No automatic retry even if this fails. */
int dms_recovery_archive_completed(const DmsArchiveProbe *before,
                                    const DmsArchiveAfter *after);

/* Explicit schema 2 only, with the same terminal rules and namespace.
   The adapter must repeat the full stored Save/Restore contract before
   setting VALIDATED. No legacy fallback and no write authorization. */
DmsArchiveOffer dms_recovery_archive_offer_v2(const DmsArchiveProbe *probe);
DmsRecoveryConfirmation dms_recovery_archive_confirm_v2(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice);
int dms_recovery_archive_completed_v2(const DmsArchiveProbe *before,
    const DmsArchiveAfter *after);

/* Schema 3: independently validated persistent manifest, exact wire
   and terminal disposition. Completion remains an observed-layout
   model; the native adapter must separately recheck the manifest. */
DmsArchiveOffer dms_recovery_archive_offer_v3(const DmsArchiveProbe *probe);
DmsRecoveryConfirmation dms_recovery_archive_confirm_v3(const DmsArchiveProbe *shown,
    const DmsArchiveProbe *fresh, DmsArchiveChoice choice);

int dms_recovery_archive_completed_v3(const DmsArchiveProbe *before,
    const DmsArchiveAfter *after);

#endif
