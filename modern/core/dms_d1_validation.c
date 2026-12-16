#include "dms_d1_review_internal.h"
#include <string.h>

static int nonempty(const char *path)
{
    return path && *path;
}

static DmsD1CandidateStatus validate_candidate(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *r, int integrated, DmsReadAccess *access)
{
    FILE *input;
    int timing_ok;
    if (!r) return DMS_D1_CANDIDATE_FAILED;
    memset(r, 0, sizeof(*r));
    r->pending = DMS_D1_PENDING_ALL;
    r->status = DMS_D1_CANDIDATE_FAILED;
    r->structure_status = DMS_D1_STRUCTURE_ARGUMENT;
    if (!nonempty(path) || !resources || !nonempty(resources->pig_path) ||
        !nonempty(resources->level_path)) return r->status;
    if (integrated)
        r->structure_status = dms_locate_d1_integrated_positions_access(path, resources->pig_path,
            resources->level_path, resources->level_entry, &r->structure,
            &r->positions, &r->locations, access);
    else
        r->structure_status = dms_locate_d1_positions(path, resources->pig_path,
            resources->level_path, resources->level_entry, &r->structure,
            &r->positions, &r->locations);
    r->spatial = dms_d1_position_decision(r->structure_status, &r->structure,
        &r->positions, &r->locations);
    if (r->spatial == DMS_D1_POSITION_ACCEPTED) {
        /* A separate bounded prefix read reuses the standalone timing
           diagnostic. Stable path identity is still a caller obligation. */
        input = DMS_READ_OPEN(access, path);
        if (!input) return r->status;
        timing_ok = dms_d1_read_effect_timing(input, &r->timing);
        if (DMS_READ_CLOSE(access, input) != 0) timing_ok = 0;
        if (!timing_ok) {
            memset(&r->timing, 0, sizeof(r->timing));
            return r->status;
        }
        r->timing_checked = 1;
        r->status = r->timing.cloak.risks || r->timing.invulnerable.risks
            ? DMS_D1_CANDIDATE_TIMING_HOLD : DMS_D1_CANDIDATE_INCOMPLETE;
    }
    else if (r->spatial == DMS_D1_POSITION_HOLD_ALTERNATIVE ||
             r->spatial == DMS_D1_POSITION_HOLD_UNMATCHED)
        r->status = DMS_D1_CANDIDATE_SPATIAL_HOLD;
    return r->status;
}

DmsD1CandidateStatus dms_d1_validate_candidate(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *r)
{
    return validate_candidate(path, resources, r, 0, NULL);
}

DmsD1CandidateStatus dms_d1_validate_integrated_candidate(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *r)
{
    return validate_candidate(path, resources, r, 1, NULL);
}

DmsD1CandidateStatus dms_d1_validate_integrated_candidate_access(const char *path,
    const DmsD1ResourcePaths *resources, DmsD1ValidationReport *r, DmsReadAccess *access)
{
    return validate_candidate(path, resources, r, 1, access);
}

DmsD1ReviewStatus dms_d1_review_common(const char *source, const char *staged,
    int with_output, DmsD1ReviewCheck check, const void *context,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1ReviewReport *r, DmsReadAccess *access)
{
    FILE *input, *output;
    DmsD1ReviewStatus result = DMS_D1_REVIEW_INCOMPLETE;
    if (!r) return DMS_D1_REVIEW_ARGUMENT;
    memset(r, 0, sizeof(*r));
    if (!nonempty(source) || !check || !context || !intent || (count && !bytes) ||
        (with_output && (!nonempty(staged) || strcmp(source, staged) == 0)))
        return DMS_D1_REVIEW_ARGUMENT;
    if (check(source, context, 0, &r->source) !=
        DMS_D1_CANDIDATE_INCOMPLETE) return DMS_D1_REVIEW_SOURCE;
    r->plan_checked = 1;
    input = DMS_READ_OPEN(access, source);
    if (!input) {
        r->plan_status = DMS_D1_INTEGRITY_IO;
        return DMS_D1_REVIEW_PLAN;
    }
    r->plan_status = dms_d1_verify_edit_plan(input, intent, bytes, count);
    if (r->plan_status != DMS_D1_INTEGRITY_OK) result = DMS_D1_REVIEW_PLAN;
    else if (with_output) {
        r->output_checked = 1;
        output = DMS_READ_OPEN(access, staged);
        if (!output) r->output_status = DMS_D1_INTEGRITY_IO;
        else {
            r->output_status = dms_d1_verify_edit_output(input, output, intent);
            if (DMS_READ_CLOSE(access, output) != 0 && r->output_status == DMS_D1_INTEGRITY_OK)
                r->output_status = DMS_D1_INTEGRITY_IO;
        }
        if (r->output_status != DMS_D1_INTEGRITY_OK) result = DMS_D1_REVIEW_OUTPUT;
    }
    if (DMS_READ_CLOSE(access, input) != 0 && result == DMS_D1_REVIEW_INCOMPLETE) {
        r->plan_status = DMS_D1_INTEGRITY_IO;
        result = DMS_D1_REVIEW_PLAN;
    }
    if (result == DMS_D1_REVIEW_INCOMPLETE && with_output &&
        check(staged, context, 1, &r->staged) !=
        DMS_D1_CANDIDATE_INCOMPLETE) return DMS_D1_REVIEW_STAGED;
    return result;
}

static DmsD1CandidateStatus explicit_candidate(const char *path,
    const void *context, int staged, DmsD1ValidationReport *report)
{
    (void)staged;
    return dms_d1_validate_candidate(path,
        (const DmsD1ResourcePaths *)context, report);
}

DmsD1ReviewStatus dms_d1_review_plan(const char *source,
    const DmsD1ResourcePaths *resources, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count, DmsD1ReviewReport *report)
{
    return dms_d1_review_common(source, NULL, 0, explicit_candidate, resources,
        intent, bytes, count, report, NULL);
}

DmsD1ReviewStatus dms_d1_review_staged(const char *source, const char *staged,
    const DmsD1ResourcePaths *resources, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count, DmsD1ReviewReport *report)
{
    return dms_d1_review_common(source, staged, 1, explicit_candidate, resources,
        intent, bytes, count, report, NULL);
}
