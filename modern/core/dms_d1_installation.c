#include "dms_d1_installation.h"
#include "dms_d1_review_internal.h"
#include <string.h>

static int same_context(const DmsD1ResolvedResources *a,
    const DmsD1ResolvedResources *b)
{
    return a->status == DMS_D1_RESOLUTION_SELECTED &&
        b->status == DMS_D1_RESOLUTION_SELECTED &&
        a->target.level == b->target.level &&
        a->target.between_levels == b->target.between_levels &&
        !strcmp(a->target.mission, b->target.mission) &&
        !strcmp(a->target.level_file, b->target.level_file) &&
        !strcmp(a->target.alternate_hog, b->target.alternate_hog) &&
        a->level.source == b->level.source &&
        a->level.metadata.vertices == b->level.metadata.vertices &&
        a->level.metadata.segments == b->level.metadata.segments &&
        !strcmp(a->level.asset_file, b->level.asset_file) &&
        !strcmp(a->pig_path, b->pig_path) && !strcmp(a->level_path, b->level_path);
}

static DmsD1CandidateStatus resolve_candidate(const char *save_path,
    const char *game_dir, DmsD1ResolvedResources *resources,
    int *checked, DmsD1ValidationReport *candidate,
    const DmsD1ResolvedResources *required, DmsD1ReviewContextMatch *match, DmsReadAccess *access)
{
    DmsD1ResourcePaths paths;
    memset(candidate, 0, sizeof(*candidate));
    candidate->pending = DMS_D1_PENDING_ALL;
    candidate->status = DMS_D1_CANDIDATE_FAILED;
    candidate->structure_status = DMS_D1_STRUCTURE_ARGUMENT;
    *checked = 0;
    if (dms_resolve_d1_installation_access(save_path, game_dir, resources, access) !=
        DMS_D1_RESOLUTION_SELECTED) return candidate->status;

    if (required) {
        if (!same_context(required, resources)) {
            *match = DMS_D1_REVIEW_CONTEXT_MISMATCH;
            return candidate->status;
        }
        *match = DMS_D1_REVIEW_CONTEXT_MATCH;
    }
    paths.pig_path = resources->pig_path;
    paths.level_path = resources->level_path;
    paths.level_entry = resources->level.source == DMS_LEVEL_SOURCE_LOOSE ?
        NULL : resources->target.level_file;
    *checked = 1;
    return dms_d1_validate_integrated_candidate_access(save_path, &paths, candidate, access);
}

DmsD1CandidateStatus dms_d1_validate_installation_candidate(const char *save_path,
    const char *game_dir, DmsD1InstallationReport *out)
{
    if (!out) return DMS_D1_CANDIDATE_FAILED;
    memset(out, 0, sizeof(*out));
    return resolve_candidate(save_path, game_dir, &out->resources,
        &out->candidate_checked, &out->candidate, NULL, NULL, NULL);
}

DmsD1PairStatus dms_d1_validate_installation_pair_access(const char *original,
    const char *staged, const char *game_dir, DmsD1PairOperation operation,
    DmsD1InstallationPairReport *out, DmsReadAccess *access)
{
    DmsD1CandidateStatus a, b;
    if (!out) return DMS_D1_PAIR_ARGUMENT;
    memset(out, 0, sizeof(*out));
    if (!original || !*original || !staged || !*staged || !strcmp(original, staged) ||
        !game_dir || !*game_dir || !access || !access->open || !access->close ||
        (operation != DMS_D1_PAIR_SAVE && operation != DMS_D1_PAIR_RESTORE))
        return DMS_D1_PAIR_ARGUMENT;

    a = resolve_candidate(original, game_dir, &out->original.resources,
        &out->original.candidate_checked, &out->original.candidate, NULL, NULL, access);
    b = resolve_candidate(staged, game_dir, &out->staged.resources,
        &out->staged.candidate_checked, &out->staged.candidate, NULL, NULL, access);

    if (out->original.resources.status == DMS_D1_RESOLUTION_SELECTED &&
        out->staged.resources.status == DMS_D1_RESOLUTION_SELECTED)
        out->context_match = same_context(&out->original.resources, &out->staged.resources)
            ? DMS_D1_REVIEW_CONTEXT_MATCH : DMS_D1_REVIEW_CONTEXT_MISMATCH;

    if (a != DMS_D1_CANDIDATE_INCOMPLETE || b != DMS_D1_CANDIDATE_INCOMPLETE)
        return DMS_D1_PAIR_CANDIDATE_HELD;
    if (operation == DMS_D1_PAIR_SAVE && out->context_match != DMS_D1_REVIEW_CONTEXT_MATCH)
        return DMS_D1_PAIR_CONTEXT_HELD;
    return DMS_D1_PAIR_INCOMPLETE;
}

typedef struct InstallationContext {
    const char *game_dir;
    DmsD1InstallationReviewReport *out;
    DmsReadAccess *access;
} InstallationContext;

static DmsD1CandidateStatus installation_candidate(const char *path,
    const void *context, int staged, DmsD1ValidationReport *candidate)
{
    const InstallationContext *ctx = (const InstallationContext *)context;
    DmsD1InstallationReviewReport *out = ctx->out;
    return resolve_candidate(path, ctx->game_dir,
        staged ? &out->staged_resources : &out->source_resources,
        staged ? &out->staged_candidate_checked : &out->source_candidate_checked,
        candidate, staged ? &out->source_resources : NULL, &out->context_match, ctx->access);
}

static DmsD1ReviewStatus review_installation(const char *source,
    const char *staged, int with_output, const char *game_dir,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1InstallationReviewReport *out, DmsReadAccess *access)
{
    InstallationContext context;
    if (!out) return DMS_D1_REVIEW_ARGUMENT;
    memset(out, 0, sizeof(*out));
    if (!game_dir || !*game_dir || (access && (!access->open || !access->close)))
        return DMS_D1_REVIEW_ARGUMENT;
    context.game_dir = game_dir;
    context.out = out;
    context.access = access;
    return dms_d1_review_common(source, staged, with_output,
        installation_candidate, &context, intent, bytes, count, &out->review, access);
}

DmsD1ReviewStatus dms_d1_review_installation_plan(const char *source,
    const char *game_dir, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count,
    DmsD1InstallationReviewReport *out)
{
    return review_installation(source, NULL, 0, game_dir, intent, bytes, count, out, NULL);
}

DmsD1ReviewStatus dms_d1_review_installation_staged(const char *source,
    const char *staged, const char *game_dir, const DmsD1EditIntent *intent,
    const DmsBytePatch *bytes, unsigned int count,
    DmsD1InstallationReviewReport *out)
{
    return review_installation(source, staged, 1, game_dir, intent, bytes, count, out, NULL);
}

DmsD1ReviewStatus dms_d1_review_installation_access(const char *source,
    const char *staged, int with_output, const char *game_dir,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes,
    unsigned int count, DmsD1InstallationReviewReport *out, DmsReadAccess *access)
{
    return review_installation(source, staged, with_output, game_dir, intent, bytes, count, out, access);
}
