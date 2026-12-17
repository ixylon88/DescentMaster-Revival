#ifndef DMS_RECOVERY_BINDING_WIN32_H
#define DMS_RECOVERY_BINDING_WIN32_H

#include "dms_read_scope.h"
#include "dms_recovery_review.h"

/* Modern Win32-only read-only diagnostic. No outcome grants permission
   to rename, delete, archive or edit. */
typedef enum DmsBoundRecoveryStatus {
    DMS_BOUND_ARGUMENT = 0,
    DMS_BOUND_DISCOVERY_HELD,
    DMS_BOUND_NAMESPACE_HELD,
    DMS_BOUND_SCOPE_HELD,
    DMS_BOUND_EVIDENCE_HELD,
    DMS_BOUND_PAIR_HELD,
    DMS_BOUND_INCOMPLETE
} DmsBoundRecoveryStatus;

typedef struct DmsBoundRecoveryReport {
    DmsBoundRecoveryStatus status;
    DmsRecoveryDiscovery discovery;
    DmsRecoveryState state;
    DmsRecoveryPairSelection selection;
    DmsD1PairStatus pair_status;
    DmsD1InstallationPairReport pair;
    DmsReadScopeReport scope;
    int evidence_matched; /* exact reobservation during the same scope */
} DmsBoundRecoveryReport;

/* Explicit local save and game directories. Derive operation and roles
   from the active receipt; independently validate both recorded files
   using the very FILE streams used for their SHA-256 fingerprints.
   Reobserve receipt and hashes after parsing; finish checks bindings
   and closes all streams. No lease after return or UI confirmation. */
DmsBoundRecoveryStatus dms_d1_bound_recovery(const char *save_dir,
    const char *game_dir, DmsBoundRecoveryReport *report);

#endif
