#include "dms_d1_installation.h"
#include <string.h>

DmsD1CandidateStatus dms_d1_validate_installation_candidate(const char *save_path,
    const char *game_dir, DmsD1InstallationReport *out)
{
    DmsD1ResourcePaths paths;
    if (!out) return DMS_D1_CANDIDATE_FAILED;
    memset(out, 0, sizeof(*out));
    out->candidate.pending = DMS_D1_PENDING_ALL;
    out->candidate.status = DMS_D1_CANDIDATE_FAILED;
    out->candidate.structure_status = DMS_D1_STRUCTURE_ARGUMENT;
    if (dms_resolve_d1_installation(save_path, game_dir, &out->resources) !=
        DMS_D1_RESOLUTION_SELECTED) return out->candidate.status;

    paths.pig_path = out->resources.pig_path;
    paths.level_path = out->resources.level_path;
    paths.level_entry = out->resources.level.source == DMS_LEVEL_SOURCE_LOOSE ?
        NULL : out->resources.target.level_file;
    out->candidate_checked = 1;
    return dms_d1_validate_integrated_candidate(save_path, &paths, &out->candidate);
}
