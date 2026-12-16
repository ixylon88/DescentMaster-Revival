/* Orchestration tests: the location entry points and installation resolver are stubbed.
   The actual spatial policy and independent byte verifier are linked. */
#include "../core/dms_d1_installation.h"
#include <stdio.h>
#include <string.h>

static const char original[] = "dms-validation-source.tmp";
static const char staged[] = "dms-validation-staged.tmp";
static const DmsD1ResourcePaths resources = { "private.pig", "private.hog", "level01.rdl" };
static unsigned char data[5184], changed[5184];
static unsigned int calls, fail_call, hold_call, integrated_calls;
static unsigned int resolutions, fail_resolution, resolution_drift;
static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static DmsD1StructureStatus locate_stub(const char *path,
    const char *pig, const char *level, const char *entry,
    DmsD1StructureReport *s, DmsD1PositionReport *p, DmsD1LocationReport *l)
{
    ++calls;
    check(strcmp(path, calls == 1U ? original : staged) == 0 &&
        !strcmp(pig, resources.pig_path) && !strcmp(level, resources.level_path) &&
        entry && !strcmp(entry, resources.level_entry), "candidate path and same resource context");
    memset(s, 0, sizeof(*s)); memset(p, 0, sizeof(*p)); memset(l, 0, sizeof(*l));
    s->offset = sizeof(data);
    if (calls == fail_call) { s->section = "objects"; return DMS_D1_STRUCTURE_REFERENCE; }
    s->section = "end of file";
    p->objects = 1U;
    if (calls == hold_call) { p->objects_outside = l->objects_unmatched = 1U; }
    return DMS_D1_STRUCTURE_OK;
}

DmsD1StructureStatus dms_locate_d1_positions(const char *path,
    const char *pig, const char *level, const char *entry,
    DmsD1StructureReport *s, DmsD1PositionReport *p, DmsD1LocationReport *l)
{
    return locate_stub(path, pig, level, entry, s, p, l);
}

DmsD1StructureStatus dms_locate_d1_integrated_positions_access(const char *path,
    const char *pig, const char *level, const char *entry,
    DmsD1StructureReport *s, DmsD1PositionReport *p, DmsD1LocationReport *l, DmsReadAccess *access)
{
    (void)access;
    ++integrated_calls;
    return locate_stub(path, pig, level, entry, s, p, l);
}

DmsD1ResolutionStatus dms_resolve_d1_installation_access(const char *path,
    const char *dir, DmsD1ResolvedResources *r, DmsReadAccess *access)
{
    (void)access;
    ++resolutions;
    check(!strcmp(path, resolutions == 1U ? original : staged) &&
        !strcmp(dir, "synthetic"), "installation path and directory");
    memset(r, 0, sizeof(*r));
    if (resolutions == fail_resolution) {
        r->status = DMS_D1_RESOLUTION_LEVEL;
        r->level_status = DMS_LEVEL_NOT_FOUND;
        return r->status;
    }
    r->status = DMS_D1_RESOLUTION_SELECTED;
    r->target.level = 1;
    strcpy(r->target.level_file, resources.level_entry);
    r->level.source = DMS_LEVEL_SOURCE_BASE_HOG;
    r->level.metadata.vertices = 8U;
    r->level.metadata.segments = 1U;
    strcpy(r->level.asset_file, resources.level_path);
    strcpy(r->pig_path, resources.pig_path);
    strcpy(r->level_path, resources.level_path);
    if (resolutions == 2U) {
        if (resolution_drift == 1U) strcpy(r->level_path, "other.hog");
        if (resolution_drift == 2U) ++r->level.metadata.segments;
        if (resolution_drift == 3U) strcpy(r->target.mission, "OTHER");
        if (resolution_drift == 4U) r->level.source = DMS_LEVEL_SOURCE_LOOSE;
        if (resolution_drift == 5U) strcpy(r->pig_path, "other.pig");
    }
    return r->status;
}

static int fixture(const char *path, const unsigned char *bytes, size_t count)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (!f) return 0;
    ok = fwrite(bytes, 1U, count, f) == count;
    return fclose(f) == 0 && ok;
}

static int unchanged(const char *path, const unsigned char *bytes)
{
    FILE *f = fopen(path, "rb");
    size_t i;
    int ok = f != NULL;
    if (!f) return 0;
    for (i = 0U; i < sizeof(data); ++i)
        if (fgetc(f) != bytes[i]) { ok = 0; break; }
    if (ok && fgetc(f) != EOF) ok = 0;
    return fclose(f) == 0 && ok;
}

static void reset_review(void)
{
    calls = integrated_calls = resolutions = fail_call = hold_call = 0U;
    fail_resolution = resolution_drift = 0U;
}

static void installation_review(const DmsD1EditIntent *intent,
    const DmsBytePatch *patch)
{
    DmsD1InstallationReviewReport r;
    unsigned int i;
    reset_review();
    check(dms_d1_review_installation_plan(original, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_INCOMPLETE && resolutions == 1U && integrated_calls == 1U &&
        r.source_candidate_checked && !r.staged_candidate_checked && r.review.plan_checked &&
        !r.review.output_checked && r.context_match == DMS_D1_REVIEW_CONTEXT_UNCHECKED &&
        r.review.source.pending == DMS_D1_PENDING_ALL, "installation plan only");
    reset_review();
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_INCOMPLETE && resolutions == 2U && integrated_calls == 2U &&
        r.context_match == DMS_D1_REVIEW_CONTEXT_MATCH && r.source_candidate_checked &&
        r.staged_candidate_checked && r.review.plan_status == DMS_D1_INTEGRITY_OK &&
        r.review.output_status == DMS_D1_INTEGRITY_OK &&
        r.review.source.pending == DMS_D1_PENDING_ALL && r.review.staged.pending == DMS_D1_PENDING_ALL,
        "installation sequence remains incomplete");
    reset_review(); fail_resolution = 1U;
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_SOURCE && resolutions == 1U && !calls && !r.review.plan_checked &&
        !r.source_candidate_checked && r.source_resources.level_status == DMS_LEVEL_NOT_FOUND,
        "source resolution holds before plan");
    reset_review(); fail_call = 1U;
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_SOURCE && resolutions == 1U && integrated_calls == 1U && !r.review.plan_checked,
        "source integrated failure holds before plan");
    reset_review();
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, NULL, 0U, &r) ==
        DMS_D1_REVIEW_PLAN && resolutions == 1U && integrated_calls == 1U &&
        !r.review.output_checked && !r.staged_candidate_checked, "installation bad plan short circuit");
    changed[sizeof(changed)-1U] = 1U;
    check(fixture(staged, changed, sizeof(changed)), "corrupt installation output fixture");
    reset_review();
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_OUTPUT && resolutions == 1U && integrated_calls == 1U &&
        r.review.output_status == DMS_D1_INTEGRITY_OUTPUT && !r.staged_candidate_checked,
        "installation bad output short circuit");
    changed[sizeof(changed)-1U] = 0U;
    check(fixture(staged, changed, sizeof(changed)), "restore installation output fixture");
    for (i = 1U; i <= 5U; ++i) {
        reset_review(); resolution_drift = i;
        check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
            DMS_D1_REVIEW_STAGED && resolutions == 2U && integrated_calls == 1U &&
            r.review.output_status == DMS_D1_INTEGRITY_OK && r.review.staged.pending == DMS_D1_PENDING_ALL &&
            r.context_match == DMS_D1_REVIEW_CONTEXT_MISMATCH && !r.staged_candidate_checked,
            "changed selected context held before staged resource walk");
    }
    reset_review(); fail_resolution = 2U;
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_STAGED && resolutions == 2U && integrated_calls == 1U &&
        r.context_match == DMS_D1_REVIEW_CONTEXT_UNCHECKED &&
        !r.staged_candidate_checked, "staged resolution failure held");
    reset_review(); fail_call = 2U;
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_STAGED && resolutions == 2U && integrated_calls == 2U &&
        r.context_match == DMS_D1_REVIEW_CONTEXT_MATCH && r.staged_candidate_checked &&
        r.review.staged.structure_status == DMS_D1_STRUCTURE_REFERENCE, "staged integrated failure held");
    reset_review(); hold_call = 2U;
    check(dms_d1_review_installation_staged(original, staged, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_STAGED && resolutions == 2U && integrated_calls == 2U &&
        r.review.staged.status == DMS_D1_CANDIDATE_SPATIAL_HOLD, "staged spatial hold");
    reset_review();
    check(dms_d1_review_installation_staged(original, original, "synthetic", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_ARGUMENT && !resolutions && !calls, "reject same path");
    check(dms_d1_review_installation_staged(original, staged, "", intent, patch, 1U, &r) ==
        DMS_D1_REVIEW_ARGUMENT && !resolutions && !calls, "reject empty directory");
    check(dms_d1_review_installation_plan(original, "synthetic", NULL, patch, 1U, &r) ==
        DMS_D1_REVIEW_ARGUMENT && !resolutions && !calls, "reject missing intent");
    check(dms_d1_review_installation_plan(original, "synthetic", intent, patch, 1U, NULL) ==
        DMS_D1_REVIEW_ARGUMENT && !resolutions && !calls, "reject missing report");
}

int main(void)
{
    DmsD1ValidationReport v;
    DmsD1ReviewReport r;
    DmsD1EditIntent intent;
    DmsBytePatch patch;
    DmsD1ReviewStatus status;
    memset(data, 0, sizeof(data));
    memcpy(data, "DGSS\007\000\000\000", 8U);
    memcpy(changed, data, sizeof(data));
    changed[0x13e5U] = 3U;
    memset(&intent, 0, sizeof(intent)); intent.lives = 3U;
    patch.file_offset = 0x13e5L; patch.original_value = 0U; patch.new_value = 3U;
    if (!fixture(original, data, sizeof(data)) || !fixture(staged, changed, sizeof(changed))) return 2;
    check(dms_d1_validate_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_INCOMPLETE &&
        v.pending == DMS_D1_PENDING_ALL && v.spatial == DMS_D1_POSITION_ACCEPTED, "candidate explicitly incomplete");
    calls = 0U;
    check(dms_d1_review_plan(original, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_INCOMPLETE &&
        calls == 1U && r.plan_checked && !r.output_checked && r.staged.status == DMS_D1_CANDIDATE_UNCHECKED, "plan only");
    calls = 0U;
    status = dms_d1_review_staged(original, staged, &resources, &intent, &patch, 1U, &r);
    check(status == DMS_D1_REVIEW_INCOMPLETE && calls == 2U && r.plan_checked && r.output_checked &&
        r.plan_status == DMS_D1_INTEGRITY_OK && r.output_status == DMS_D1_INTEGRITY_OK &&
        r.staged.status == DMS_D1_CANDIDATE_INCOMPLETE && r.staged.pending == DMS_D1_PENDING_ALL, "complete sequence still incomplete");
    calls = 0U; fail_call = 1U;
    check(dms_d1_review_staged(original, staged, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_SOURCE &&
        calls == 1U && !r.plan_checked && !r.output_checked && r.source.structure_status == DMS_D1_STRUCTURE_REFERENCE, "source failure short circuit");
    calls = fail_call = 0U; hold_call = 1U;
    check(dms_d1_review_plan(original, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_SOURCE &&
        r.source.status == DMS_D1_CANDIDATE_SPATIAL_HOLD && !r.plan_checked, "source spatial hold");
    calls = hold_call = 0U;
    check(dms_d1_review_staged(original, staged, &resources, &intent, NULL, 0U, &r) == DMS_D1_REVIEW_PLAN &&
        calls == 1U && r.plan_checked && !r.output_checked && r.plan_status == DMS_D1_INTEGRITY_PLAN, "omitted patch short circuit");
    changed[sizeof(changed)-1U] = 1U;
    check(fixture(staged, changed, sizeof(changed)), "bad staged fixture");
    calls = 0U;
    check(dms_d1_review_staged(original, staged, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_OUTPUT &&
        calls == 1U && r.output_checked && r.output_status == DMS_D1_INTEGRITY_OUTPUT &&
        r.staged.status == DMS_D1_CANDIDATE_UNCHECKED, "unexpected output byte short circuit");
    changed[sizeof(changed)-1U] = 0U;
    check(fixture(staged, changed, sizeof(changed)), "restore synthetic staged fixture");
    calls = 0U; fail_call = 2U;
    check(dms_d1_review_staged(original, staged, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_STAGED &&
        calls == 2U && r.output_status == DMS_D1_INTEGRITY_OK && r.staged.status == DMS_D1_CANDIDATE_FAILED, "staged candidate independently checked");
    calls = fail_call = 0U; hold_call = 2U;
    check(dms_d1_review_staged(original, staged, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_STAGED &&
        calls == 2U && r.staged.status == DMS_D1_CANDIDATE_SPATIAL_HOLD, "staged hold");
    calls = hold_call = 0U;
    check(dms_d1_review_staged(original, original, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_ARGUMENT && !calls && !r.plan_checked, "same path rejected");
    check(dms_d1_review_plan(original, &resources, NULL, &patch, 1U, &r) == DMS_D1_REVIEW_ARGUMENT && !calls, "missing intent");
    check(dms_d1_validate_candidate(original, NULL, &v) == DMS_D1_CANDIDATE_FAILED && !calls && v.pending == DMS_D1_PENDING_ALL, "missing resources");
    check(dms_d1_validate_candidate(original, &resources, NULL) == DMS_D1_CANDIDATE_FAILED && !calls, "missing report");
    /* Real timing check: valid future invulnerability stays incomplete,
       while an overflowing HUD deadline is held before plan verification. */
    data[0x13d9U] = 1U;
    data[0x1417U] = 232U; data[0x1418U] = 3U; /* start=1000 seconds */
    check(fixture(original, data, sizeof(data)), "future effect fixture");
    calls = 0U;
    check(dms_d1_validate_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_INCOMPLETE &&
        v.timing_checked && v.timing.invulnerable.state == DMS_D1_EFFECT_FUTURE &&
        !v.timing.invulnerable.risks, "future effect permitted");
    data[0x1415U] = data[0x1416U] = data[0x1417U] = 255U;
    data[0x1418U] = 127U;
    check(fixture(original, data, sizeof(data)), "overflow fixture");
    calls = 0U;
    check(dms_d1_review_plan(original, &resources, &intent, &patch, 1U, &r) == DMS_D1_REVIEW_SOURCE &&
        r.source.status == DMS_D1_CANDIDATE_TIMING_HOLD && r.source.timing_checked &&
        r.source.timing.invulnerable.risks && !r.plan_checked, "timing hold before plan");
    check(!integrated_calls, "legacy candidate and review use only legacy geometry");
    calls = 0U;
    check(dms_d1_validate_integrated_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_TIMING_HOLD &&
        calls == 1U && integrated_calls == 1U && v.pending == DMS_D1_PENDING_ALL &&
        v.timing_checked && v.timing.invulnerable.risks, "integrated candidate applies same timing hold");
    data[0x13d9U] = 0U;
    check(fixture(original, data, sizeof(data)), "inactive timestamp fixture");
    calls = 0U;
    check(dms_d1_validate_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_INCOMPLETE &&
        v.timing_checked && v.timing.invulnerable.state == DMS_D1_EFFECT_OFF &&
        !v.timing.invulnerable.risks, "inactive timestamp ignored");
    memset(data+0x1415U, 0, 4U);
    check(fixture(original, data, sizeof(data)), "restore fixture");
    calls = integrated_calls = 0U;
    check(dms_d1_validate_integrated_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_INCOMPLETE &&
        calls == 1U && integrated_calls == 1U && v.pending == DMS_D1_PENDING_ALL &&
        v.spatial == DMS_D1_POSITION_ACCEPTED && v.timing_checked, "integrated candidate explicitly incomplete");
    calls = integrated_calls = 0U; fail_call = 1U;
    check(dms_d1_validate_integrated_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_FAILED &&
        calls == 1U && integrated_calls == 1U && v.pending == DMS_D1_PENDING_ALL &&
        v.structure_status == DMS_D1_STRUCTURE_REFERENCE && !v.timing_checked, "integrated structure failure");
    calls = integrated_calls = fail_call = 0U; hold_call = 1U;
    check(dms_d1_validate_integrated_candidate(original, &resources, &v) == DMS_D1_CANDIDATE_SPATIAL_HOLD &&
        calls == 1U && integrated_calls == 1U && v.pending == DMS_D1_PENDING_ALL &&
        !v.timing_checked, "integrated spatial hold");
    calls = integrated_calls = hold_call = 0U;
    check(dms_d1_validate_integrated_candidate(original, NULL, &v) == DMS_D1_CANDIDATE_FAILED &&
        !calls && !integrated_calls && v.pending == DMS_D1_PENDING_ALL, "integrated missing resources");
    check(dms_d1_validate_integrated_candidate(original, &resources, NULL) == DMS_D1_CANDIDATE_FAILED &&
        !calls && !integrated_calls, "integrated missing report");
    installation_review(&intent, &patch);
    check(unchanged(original, data) && unchanged(staged, changed), "original and staged unchanged");
    check(remove(original) == 0 && remove(staged) == 0, "remove fixtures");
    printf("%d orchestration checks, %d failures (location and installation resolver stubbed)\n", checks, failures);
    return failures != 0;
}
