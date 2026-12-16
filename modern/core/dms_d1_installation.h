#ifndef DMS_D1_INSTALLATION_H
#define DMS_D1_INSTALLATION_H

#include "dms_mission.h"
#include "dms_d1_validation.h"

typedef struct DmsD1InstallationReport {
    DmsD1ResolvedResources resources;
    int candidate_checked;
    DmsD1ValidationReport candidate;
} DmsD1InstallationReport;

/* Read-only diagnostic. Resolves from the saved mission/level and the
   caller's selected directory, then runs the integrated candidate.
   No alternate installation is consulted. Caller must ensure stable
   paths and contents for the entire operation. A successful association
   does not prove historical resource identity; pending remains ALL. */
DmsD1CandidateStatus dms_d1_validate_installation_candidate(const char *save_path,
    const char *game_dir, DmsD1InstallationReport *report);

#endif
