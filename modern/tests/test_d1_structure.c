#include "../core/dms_d1_structure.h"
#include "../core/dms_d1_position_policy.h"
#include "../core/dms_d1_validation.h"
#include "../core/dms_d1_installation.h"
#include "test_d1_intent_args.h"
#ifdef DMS_NATIVE_READ_SCOPE
#include "../platform/dms_read_scope.h"
int dms_test_read_scope(void);
#endif
#include <stdio.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static unsigned char data[112000]; /* host test fixture, not editor memory */
static const char path[] = "dms-d1-structure-test.tmp";
static int checks, failures;

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void put32(unsigned long offset, unsigned long value)
{
    unsigned int i;
    for (i = 0U; i < 4U; ++i)
        data[offset + i] = (unsigned char)((value >> (8U * i)) & 255UL);
}

static void expect(unsigned long length, unsigned int segments,
    DmsD1StructureStatus expected, const char *section)
{
    DmsD1StructureReport report;
    DmsD1StructureStatus got;
    FILE *f = fopen(path, "wb");
    int ok = f != NULL;
    if (ok) {
        ok = fwrite(data, 1U, (size_t)length, f) == (size_t)length;
        if (fclose(f) != 0) ok = 0;
    }
    check(ok, "fixture written");
    if (!ok) return;
    got = dms_check_d1_structure(path, segments, &report);
    check(got == expected, "structural status");
    check(report.section != NULL && strcmp(report.section, section) == 0,
          "diagnostic section");
    if (expected == DMS_D1_STRUCTURE_OK)
        check(report.offset == length, "consumed exact file length");
}

static void expect_reference_size(unsigned long length, DmsD1StructureStatus expected,
    const char *section)
{
    DmsD1StructureReport report;
    FILE *f = fopen(path, "wb");
    int ok = f != NULL;
    if (ok) {
        ok = fwrite(data, 1U, (size_t)length, f) == (size_t)length;
        if (fclose(f) != 0) ok = 0;
    }
    check(ok, "reference fixture written");
    if (!ok) return;
    check(dms_check_d1_references(path, 3U, &report) == expected, "reference status");
    check(report.section != NULL && strcmp(report.section, section) == 0,
          "reference diagnostic section");
}

static void expect_reference(DmsD1StructureStatus expected, const char *section)
{
    expect_reference_size(111335UL, expected, section);
}

static void test_references(void)
{
    /* Same shape as the structural fixture, now with meaningful records. */
    unsigned int i;
    /* Insert a second wall, then establish valid reciprocal references. */
    memmove(data + 5503UL, data + 5479UL, 111311UL - 5479UL);
    memset(data + 5479UL, 0, 24U);
    put32(5451UL, 2UL);
    put32(5483UL, 1UL);
    put32(5491UL, 0xffffffffUL);
    data[5495UL] = 2U;
    data[5498UL] = 255U;
    data[5471UL] = 2U;
    data[5515UL] = 1U; /* back wall */
    for (i = 0U; i < 18U; ++i) {
        data[5581UL + 6UL*i] = 255U;
        data[5582UL + 6UL*i] = 255U;
    }
    data[5581UL] = data[5582UL] = 0U;
    data[5587UL] = 1U; data[5588UL] = 0U;
    put32(5763UL, 4UL); /* robot-maker station, segment 0 */
    put32(5819UL, 0xffffffffUL); /* no dead reactor object */
    put32(5028UL, 0UL);
    data[5191UL] = 4U;
    data[5203UL] = data[5204UL] = 255U; /* no attached fireball */
    put32(5467UL, 0xffffffffUL); /* linked wall sentinel */
    data[5474UL] = 255U; /* no trigger */
    put32(5507UL, 1UL); /* one active door part */
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    /* Absolute independent fixture offsets: player ends at 0x1431.
       Check all five slots/difficulties without requiring possession. */
    for (i = 0U; i < 5U; ++i) {
        data[0x1431UL] = data[0x1432UL] = (unsigned char)i;
        put32(0x1433UL, (unsigned long)i);
        expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    }
    data[0x1431UL] = 5U;
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "selected primary weapon");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    data[0x1431UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "selected primary weapon");
    data[0x1431UL] = 0U;
    data[0x1432UL] = 5U;
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "selected secondary weapon");
    data[0x1432UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "selected secondary weapon");
    data[0x1432UL] = 0U;
    put32(0x1433UL, 5UL);
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "difficulty");
    put32(0x1433UL, 0x10000UL);
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "difficulty");
    put32(0x1433UL, 0xffffffffUL);
    expect_reference(DMS_D1_STRUCTURE_SETTINGS, "difficulty");
    put32(0x1433UL, 0UL);
    /* Deliberately not a new rule for noncanonical truth values. */
    put32(0x1437UL, 2UL);
    put32(0x143bUL, 0xffffffffUL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(0x1437UL, 0UL);
    put32(0x143bUL, 0UL);
    /* Footer starts at the exact independently constructed end - 24.
       The shape reader still accepts these byte strings. Only the
       reference profile holds ambiguous session IDs/active cheats. */
    put32(111311UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "nonzero session ID");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    put32(111311UL, 0x80000000UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "nonzero session ID");
    put32(111311UL, 0xffffffffUL);
    put32(111319UL, 0x00bada55UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "nonzero session ID");
    put32(111311UL, 0UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active robot painting");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    put32(111323UL, 0xffffffffUL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active robot painting");
    expect_reference_size(111334UL, DMS_D1_STRUCTURE_TRUNCATED, "v7 footer");
    expect_reference_size(111336UL, DMS_D1_STRUCTURE_TRAILING, "end of file");
    /* The exact magic enables the original path; no general boolean
       normalization or rejection of dormant texture bytes. */
    put32(111319UL, 0x80bada55UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111319UL, 0x0000da55UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111319UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111319UL, 0UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111323UL, 0UL);
    /* Ghosty and rapid fire use the exact full-width magic, not truth.
       Preserve earlier holds, shape diagnostics and inactive values. */
    put32(111315UL, 0x00bada55UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active rapid fire");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    expect_reference_size(111334UL, DMS_D1_STRUCTURE_TRUNCATED, "v7 footer");
    expect_reference_size(111336UL, DMS_D1_STRUCTURE_TRAILING, "end of file");
    put32(111327UL, 0x00bada55UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Ghosty mode");
    put32(111331UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Lunacy");
    put32(111331UL, 0UL);
    put32(111315UL, 0x80bada55UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Ghosty mode");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    put32(111327UL, 0x80bada55UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111315UL, 0x0000da55UL);
    put32(111327UL, 0x0000da55UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111315UL, 1UL);
    put32(111327UL, 0xffffffffUL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(111315UL, 0UL);
    put32(111327UL, 0UL);
    /* Truth-valued turbo alone does not activate the countdown hold.
       This fixture has a robot-maker, not a control-center station. */
    put32(0x143bUL, 0x80000000UL);
    put32(5689UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(5689UL, 0UL);
    put32(0x143bUL, 0UL);
    /* Any nonzero 32-bit value takes STATE.C's Lunacy restore branch.
       Even a saved difficulty of 4 is not a qualified active profile. */
    put32(111331UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Lunacy");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    expect_reference_size(111334UL, DMS_D1_STRUCTURE_TRUNCATED, "v7 footer");
    expect_reference_size(111336UL, DMS_D1_STRUCTURE_TRAILING, "end of file");
    put32(111331UL, 2UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Lunacy");
    put32(111331UL, 0x80000000UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Lunacy");
    put32(111331UL, 0xffffffffUL);
    put32(0x1433UL, 4UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active Lunacy");
    put32(111319UL, 0x00bada55UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "active robot painting");
    put32(111311UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_UNSUPPORTED, "nonzero session ID");
    put32(111311UL, 0UL);
    put32(111319UL, 0UL);
    put32(111331UL, 0UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(0x1433UL, 0UL);
    /* The level in the packed player and the 32-bit current level
       agree even for secret levels, without truncating high bits. */
    put32(0x13b1UL, 27UL);
    data[0x13e6UL] = 27U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(0x13b1UL, 0xffffffffUL);
    data[0x13e6UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(0x13b1UL, 255UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "player level");
    put32(0x13b1UL, 0x100ffUL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "player level");
    put32(0x13b1UL, 0UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "player level");
    expect(111335UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    data[0x13e6UL] = 0U;
    data[5192UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "player object id");
    data[5192UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "player object id");
    data[5192UL] = 0U;
    /* Do not interpret the stored network connection byte as a
       single-player proof, or change existing ghost type handling. */
    data[0x13ccUL] = 3U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    data[0x13ccUL] = 0U;
    data[5191UL] = 12U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    data[5191UL] = 4U;
    put32(0x13BDUL + 16UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "objects");
    put32(0x13BDUL + 16UL, 0UL);
    data[5191UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[5191UL] = 4U;
    data[5201UL] = 3U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[5201UL] = 0U;
    data[5198UL] = 2U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[5198UL] = 0U;
    data[5199UL] = 8U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[5199UL] = 0U;
    put32(5455UL, 3UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    put32(5455UL, 0UL);
    put32(5459UL, 6UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    put32(5459UL, 0xffffffffUL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(5459UL, 0UL);
    put32(5467UL, 2UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    put32(5467UL, 0xffffffffUL);
    data[5471UL] = 6U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    data[5471UL] = 2U;
    data[5473UL] = 4U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    data[5473UL] = 0U;
    data[5474UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5474UL] = 0U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(5507UL, 3UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "doors");
    put32(5507UL, 1UL);
    data[5515UL] = 2U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "doors");
    data[5515UL] = 1U;
    data[5513UL] = 255U; /* unused second part */
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    data[5539UL] = 11U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5539UL] = 1U;
    data[5528UL] = 1U; /* door trigger */
    data[5541UL] = 3U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5541UL] = 2U;
    data[5561UL] = 6U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5528UL] = 64U; /* matcen does not use side */
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    data[5581UL] = 2U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "segment sides");
    data[5581UL] = 0U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(5467UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    put32(5491UL, 0UL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(5467UL, 0xffffffffUL); put32(5491UL, 0xffffffffUL);
    data[5515UL] = 0U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "doors");
    data[5515UL] = 1U;
    data[5495UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "doors");
    data[5495UL] = 2U;
    data[5587UL] = 0U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "segment sides");
    data[5587UL] = 1U;
    data[5581UL] = data[5582UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "segment sides");
    data[5581UL] = data[5582UL] = 0U;
    data[5713UL] = 3U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "robot centers");
    data[5713UL] = 0U;
    data[5715UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "fuel centers");
    data[5715UL] = 0U;
    put32(5763UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "fuel centers");
    put32(5763UL, 4UL);
    put32(5767UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "fuel centers");
    put32(5767UL, 0UL);
    data[5717UL] = 11U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "reactor triggers");
    data[5717UL] = 1U; data[5719UL] = 3U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "reactor triggers");
    data[5719UL] = 0U; data[5739UL] = 6U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "reactor triggers");
    data[5739UL] = 0U;
    put32(5819UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "reactor state");
    put32(5819UL, 0xffffffffUL);
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
}

static void test_ai_integration(void)
{
    const unsigned long robot = 5451UL;
    const unsigned long local = 6087UL + 8UL + 184UL;
    const unsigned long points = 6087UL + 8UL + 350UL * 184UL;
    const unsigned long point = points + 2498UL * 16UL;

    /* Add a second, AI-controlled object to the reference fixture. */
    memmove(data + robot + 264UL, data + robot, 111335UL - robot);
    memset(data + robot, 0, 264U);
    put32(5183UL, 2UL);
    data[robot + 4UL] = 2U;
    data[robot + 10UL] = 1U;
    data[robot + 16UL] = data[robot + 17UL] = 255U;
    data[robot + 158UL] = 0x81U;
    data[robot + 162UL] = 1U;
    data[robot + 172UL] = 194U; /* 2498, little endian */
    data[robot + 173UL] = 9U;
    data[robot + 174UL] = 2U;
    data[robot + 176UL] = 1U;
    data[local + 3UL] = 2U;
    put32(point, 2UL);
    put32(point + 16UL, 1UL);
    put32(points, 0xffffffffUL); /* unreferenced capacity */
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_OK, "end of file");
    data[robot + 10UL] = 3U;
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[robot + 10UL] = 1U;
    data[robot + 16UL] = 0U; data[robot + 17UL] = 0U;
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[robot + 16UL] = data[robot + 17UL] = 255U;
    data[robot + 174UL] = 3U;
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_REFERENCE, "objects");
    data[robot + 174UL] = 2U;
    data[local + 3UL] = 8U;
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_REFERENCE, "AI local state");
    data[local + 3UL] = 2U;
    put32(point, 3UL);
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_REFERENCE, "AI path points");
    put32(point, 2UL);
    expect_reference_size(111599UL, DMS_D1_STRUCTURE_OK, "end of file");
}

/* Test-only single-byte intent and plan, independent of the writer.
   No file is created or activated by these diagnostic commands. */
static int review_lives_cli(int argc, char **argv)
{
    DmsD1ResourcePaths resources;
    DmsD1EditIntent intent;
    DmsBytePatch patch;
    DmsD1ReviewReport r;
    DmsD1ReviewStatus result;
    unsigned long lives;
    unsigned int count;
    char *end;
    FILE *f;
    int old;
    lives = strtoul(argv[6], &end, 10);
    if (end == argv[6] || *end || lives > 255UL) return 2;
    resources.pig_path = argv[4];
    resources.level_path = argv[5];
    resources.level_entry = argc == 8 ? argv[7] : NULL;
    memset(&intent, 0, sizeof(intent));
    intent.lives = (unsigned int)lives;
    f = fopen(argv[2], "rb");
    if (!f) return 2;
    old = fseek(f, 0x13e5L, SEEK_SET) == 0 ? fgetc(f) : EOF;
    if (fclose(f) != 0 || old == EOF) return 2;
    patch.file_offset = 0x13e5L;
    patch.original_value = (unsigned char)old;
    patch.new_value = (unsigned char)lives;
    count = old == (int)lives ? 0U : 1U;
    result = dms_d1_review_staged(argv[2], argv[3], &resources,
        &intent, &patch, count, &r);
    printf("review=%u source=%u staged=%u source_pending=%u staged_pending=%u plan=%d/%u output=%d/%u source_structure=%u staged_structure=%u source_spatial=%u staged_spatial=%u\n",
        (unsigned int)result, (unsigned int)r.source.status, (unsigned int)r.staged.status,
        r.source.pending, r.staged.pending, r.plan_checked, (unsigned int)r.plan_status,
        r.output_checked, (unsigned int)r.output_status,
        (unsigned int)r.source.structure_status, (unsigned int)r.staged.structure_status,
        (unsigned int)r.source.spatial, (unsigned int)r.staged.spatial);
    /* INCOMPLETE is deliberately not a successful authorization exit. */
    return result == DMS_D1_REVIEW_INCOMPLETE ? 3 : 1;
}

/* Explicit test-only intent and patch triples. The independent byte
   verifier reconstructs its own expected output, not from these triples. */
static int review_installation_cli(int argc, char **argv, int with_output)
{
    DmsD1EditIntent intent;
    DmsBytePatch bytes[64];
    DmsD1InstallationReviewReport r;
    DmsD1ReviewStatus result;
    unsigned int count;
    int start = with_output ? 5 : 4;
    if (argc < start+16 || !intent_args(argv + start, &intent) ||
        !patch_args(argc-start-16, argv+start+16, bytes, 64U, &count)) return 2;
#ifdef DMS_NATIVE_READ_SCOPE
    if (!strcmp(argv[1], "--prepare-guarded-stage")) {
        DmsD1PrepareReport prepared;
        DmsD1PrepareStatus status = dms_d1_prepare_guarded_stage(argv[2], argv[3],
            argv[4], &intent, bytes, count, &prepared);
        printf("prepare=%u scope=%u opened=%u missing=%u reused=%u created=%d retained=%d plan_review=%u staged_review=%u source_pending=%u staged_pending=%u\n",
            (unsigned int)status, (unsigned int)prepared.scope.status,
            prepared.scope.opened, prepared.scope.missing, prepared.scope.reused,
            prepared.stage_created, prepared.stage_retained, (unsigned int)prepared.plan_status,
            (unsigned int)prepared.staged_status, prepared.plan.review.source.pending,
            prepared.staged.review.staged.pending);
        return status == DMS_D1_PREPARE_INCOMPLETE ? 3 : 1;
    }
    if (!strncmp(argv[1], "--guarded-", 10U)) {
        DmsD1GuardedReviewReport guarded;
        DmsReadScopeStatus scope = dms_d1_guarded_review(argv[2], with_output ? argv[3] : NULL,
            with_output, argv[with_output ? 4 : 3], &intent, bytes, count, &guarded);
        r = guarded.review;
        result = guarded.review_status;
        printf("scope=%u opened=%u missing=%u reused=%u\n", (unsigned int)scope,
            guarded.scope.opened, guarded.scope.missing, guarded.scope.reused);
        if (scope != DMS_SCOPE_STABLE_OBSERVED) result = DMS_D1_REVIEW_UNCHECKED;
    } else
#endif
    if (with_output)
        result = dms_d1_review_installation_staged(argv[2], argv[3], argv[4], &intent, bytes, count, &r);
    else
        result = dms_d1_review_installation_plan(argv[2], argv[3], &intent, bytes, count, &r);
    printf("review=%u source=%u staged=%u source_pending=%u staged_pending=%u plan=%d/%u output=%d/%u resolutions=%u/%u checked=%d/%d context=%u structure=%u/%u spatial=%u/%u\n",
        (unsigned int)result, (unsigned int)r.review.source.status, (unsigned int)r.review.staged.status,
        r.review.source.pending, r.review.staged.pending,
        r.review.plan_checked, (unsigned int)r.review.plan_status,
        r.review.output_checked, (unsigned int)r.review.output_status,
        (unsigned int)r.source_resources.status, (unsigned int)r.staged_resources.status,
        r.source_candidate_checked, r.staged_candidate_checked, (unsigned int)r.context_match,
        (unsigned int)r.review.source.structure_status, (unsigned int)r.review.staged.structure_status,
        (unsigned int)r.review.source.spatial, (unsigned int)r.review.staged.spatial);
    printf("source_section=%s\nstaged_section=%s\n",
        r.review.source.structure.section ? r.review.source.structure.section : "not checked",
        r.review.staged.structure.section ? r.review.staged.structure.section : "not checked");
    return result == DMS_D1_REVIEW_INCOMPLETE ? 3 : 1;
}

#ifdef DMS_NATIVE_READ_SCOPE
static int recovery_pair_cli(char **argv)
{
    DmsD1PairOperation operation;
    DmsD1GuardedPairReport r;
    DmsD1InstallationReport *a = &r.pair.original, *b = &r.pair.staged;
    if (!strcmp(argv[2], "save")) operation = DMS_D1_PAIR_SAVE;
    else if (!strcmp(argv[2], "restore")) operation = DMS_D1_PAIR_RESTORE;
    else return 2;
    (void)dms_d1_guarded_recovery_pair(argv[3], argv[4], argv[5], operation, &r);
    printf("pair=%u scope=%u opened=%u missing=%u reused=%u context=%u\n",
        (unsigned int)r.pair_status, (unsigned int)r.scope.status,
        r.scope.opened, r.scope.missing, r.scope.reused, (unsigned int)r.pair.context_match);
    printf("original=%u staged=%u pending=%u/%u resolutions=%u/%u checked=%d/%d structure=%u/%u spatial=%u/%u\n",
        (unsigned int)a->candidate.status, (unsigned int)b->candidate.status,
        a->candidate.pending, b->candidate.pending,
        (unsigned int)a->resources.status, (unsigned int)b->resources.status,
        a->candidate_checked, b->candidate_checked,
        (unsigned int)a->candidate.structure_status, (unsigned int)b->candidate.structure_status,
        (unsigned int)a->candidate.spatial, (unsigned int)b->candidate.spatial);
    printf("original_section=%s\nstaged_section=%s\n",
        a->candidate.structure.section ? a->candidate.structure.section : "not checked",
        b->candidate.structure.section ? b->candidate.structure.section : "not checked");
    return r.pair_status == DMS_D1_PAIR_INCOMPLETE ? 3 : 1;
}
#endif

int main(int argc, char **argv)
{
    /* Independent fixture offsets: all six counted sections have one record. */
    static const unsigned long counts[] = {5183UL, 5451UL, 5479UL, 5499UL, 5673UL, 5735UL};
    static const unsigned long limits[] = {350UL, 175UL, 50UL, 100UL, 20UL, 50UL};
    static const char *names[] = {"objects", "walls", "doors", "triggers", "robot centers", "fuel centers"};
    static const unsigned long cut[] = {7UL, 20UL, 5029UL, 5182UL, 5186UL, 5450UL, 5478UL, 5498UL, 5556UL, 5664UL, 5672UL, 5692UL, 5734UL, 5778UL, 5798UL, 110386UL, 111286UL, 111310UL};
    static const char *cuts[] = {"header", "description and thumbnail", "between-level flag", "mission, player and settings", "objects", "objects", "walls", "doors", "triggers", "segment sides", "reactor timer", "robot centers", "reactor triggers", "fuel centers", "reactor state", "AI state", "automap", "v7 footer"};
    unsigned int i;
    DmsD1StructureReport report;

    /* Private reference files are never written; no fixture creation here. */
    if (argc != 1) {
        unsigned long segments;
        char *end;
        DmsD1StructureStatus status;
#ifdef DMS_NATIVE_READ_SCOPE
        if (argc == 6 && strcmp(argv[1], "--guarded-recovery-pair") == 0)
            return recovery_pair_cli(argv);
        if (strcmp(argv[1], "--scope-self-test") == 0)
            return dms_test_read_scope();
        if (strcmp(argv[1], "--prepare-guarded-stage") == 0)
            return review_installation_cli(argc, argv, 1);
        if (strcmp(argv[1], "--guarded-review-installation") == 0)
            return review_installation_cli(argc, argv, 1);
        if (strcmp(argv[1], "--guarded-review-installation-plan") == 0)
            return review_installation_cli(argc, argv, 0);
#endif
        if (strcmp(argv[1], "--review-installation") == 0)
            return review_installation_cli(argc, argv, 1);
        if (strcmp(argv[1], "--review-installation-plan") == 0)
            return review_installation_cli(argc, argv, 0);
        if (argc == 4 && strcmp(argv[1], "--validate-installation") == 0) {
            DmsD1InstallationReport v;
            DmsD1CandidateStatus result = dms_d1_validate_installation_candidate(argv[2], argv[3], &v);
            printf("resolution=%u mission=%u level=%u source=%u checked=%d candidate=%u pending=%u structure=%u spatial=%u section=%s\n",
                (unsigned int)v.resources.status, (unsigned int)v.resources.mission_status,
                (unsigned int)v.resources.level_status, (unsigned int)v.resources.level.source,
                v.candidate_checked, (unsigned int)result, v.candidate.pending,
                (unsigned int)v.candidate.structure_status, (unsigned int)v.candidate.spatial,
                v.candidate.structure.section ? v.candidate.structure.section : "not checked");
            return result == DMS_D1_CANDIDATE_INCOMPLETE ? 3 : 1;
        }
        if ((argc == 7 || argc == 8) && strcmp(argv[1], "--review-lives") == 0)
            return review_lives_cli(argc, argv);
        if ((argc == 5 || argc == 6) && (strcmp(argv[1], "--validate-candidate") == 0 ||
            strcmp(argv[1], "--validate-integrated-candidate") == 0 ||
            strcmp(argv[1], "--inspect-ai-consumers") == 0)) {
            DmsD1ResourcePaths resources;
            DmsD1ValidationReport v;
            DmsD1CandidateStatus result;
            resources.pig_path = argv[3];
            resources.level_path = argv[4];
            resources.level_entry = argc == 6 ? argv[5] : NULL;
            if (strcmp(argv[1], "--validate-candidate") != 0)
                result = dms_d1_validate_integrated_candidate(argv[2], &resources, &v);
            else result = dms_d1_validate_candidate(argv[2], &resources, &v);
            printf("candidate=%u pending=%u structure=%u spatial=%u\n",
                (unsigned int)result, v.pending, (unsigned int)v.structure_status,
                (unsigned int)v.spatial);
            if (strcmp(argv[1], "--inspect-ai-consumers") == 0) {
                const DmsD1AiConsumerReport *a = &v.locations.ai_consumers;
                printf("checked=%d door=%u:%u station_pathless=%u:%u station_outside=%u:%u\n",
                    a->checked,
                    a->door_side.count, a->door_side.first_slot,
                    a->station_pathless.count, a->station_pathless.first_slot,
                    a->station_outside.count, a->station_outside.first_slot);
            }
            return result == DMS_D1_CANDIDATE_INCOMPLETE ? 3 : 1;
        }
        if ((argc == 5 || argc == 6) && (strcmp(argv[1], "--check-positions") == 0 ||
            strcmp(argv[1], "--locate-positions") == 0 ||
            strcmp(argv[1], "--locate-integrated-positions") == 0 ||
            strcmp(argv[1], "--assess-positions") == 0)) {
            DmsD1PositionReport p;
            DmsD1LocationReport locations;
            int assess = strcmp(argv[1], "--assess-positions") == 0;
            int integrated = strcmp(argv[1], "--locate-integrated-positions") == 0;
            int locate = assess || integrated || strcmp(argv[1], "--locate-positions") == 0;
            if (integrated)
                status = dms_locate_d1_integrated_positions(argv[2], argv[3], argv[4],
                    argc == 6 ? argv[5] : NULL, &report, &p, &locations);
            else if (locate)
                status = dms_locate_d1_positions(argv[2], argv[3], argv[4],
                    argc == 6 ? argv[5] : NULL, &report, &p, &locations);
            else
                status = dms_check_d1_positions(argv[2], argv[3], argv[4],
                    argc == 6 ? argv[5] : NULL, &report, &p);
            printf("%d: %s at %lu\n", (int)status,
                   report.section ? report.section : "input", report.offset);
            printf("objects=%u outside=%u ai=%u outside=%u object_offset=%lu object_mask=%u ai_offset=%lu ai_mask=%u\n",
                p.objects, p.objects_outside, p.ai_points, p.ai_outside,
                p.first_object_offset, p.first_object_mask, p.first_ai_offset, p.first_ai_mask);
            if (locate)
                printf("object_alternative=%u object_unmatched=%u ai_alternative=%u ai_unmatched=%u object_alternative_offset=%lu object_alternative_segment=%u ai_alternative_offset=%lu ai_alternative_segment=%u ai_portal_witness=%u\n",
                    locations.objects_alternative, locations.objects_unmatched,
                    locations.ai_alternative, locations.ai_unmatched,
                    locations.first_object_alternative_offset, locations.first_object_alternative_segment,
                    locations.first_ai_alternative_offset, locations.first_ai_alternative_segment,
                    locations.ai_portal_witness);
            if (assess) {
                DmsD1PositionDecision decision = dms_d1_position_decision(status, &report, &p, &locations);
                printf("position_decision=%u\n", (unsigned int)decision);
                if (decision == DMS_D1_POSITION_ACCEPTED) return 0;
                return decision == DMS_D1_POSITION_UNAVAILABLE ? 1 : 3;
            }
            return status == DMS_D1_STRUCTURE_OK ? 0 : 1;
        }
        if ((argc == 5 || argc == 6) && strcmp(argv[1], "--check-geometry") == 0) {
            status = dms_check_d1_geometry(argv[2], argv[3], argv[4],
                argc == 6 ? argv[5] : NULL, &report);
            printf("%d: %s at %lu\n", (int)status,
                   report.section ? report.section : "input", report.offset);
            return status == DMS_D1_STRUCTURE_OK ? 0 : 1;
        }
        if (!((argc == 4 && strcmp(argv[1], "--check") == 0) ||
              (argc == 5 && (strcmp(argv[1], "--check-resources") == 0 ||
                  strcmp(argv[1], "--check-integrated-resources") == 0)))) {
            fprintf(stderr, "usage: %s --check SAVE SEGMENTS or --check-resources or --check-integrated-resources SAVE SEGMENTS PIG\n", argv[0]);
            return 2;
        }
        segments = strtoul(argv[3], &end, 10);
        if (end == argv[3] || *end || segments < 1UL || segments > 900UL) return 2;
        if (argc == 5 && strcmp(argv[1], "--check-integrated-resources") == 0)
            status = dms_check_d1_integrated_resources(argv[2], (unsigned int)segments, argv[4], &report);
        else if (argc == 5)
            status = dms_check_d1_resources(argv[2], (unsigned int)segments, argv[4], &report);
        else
            status = dms_check_d1_references(argv[2], (unsigned int)segments, &report);
        printf("%d: %s at %lu\n", (int)status,
               report.section ? report.section : "input", report.offset);
        return status == DMS_D1_STRUCTURE_OK ? 0 : 1;
    }

    memset(data, 0, sizeof(data));
    memcpy(data, "DGSS", 4U);
    put32(4UL, 7UL);
    for (i = 0U; i < 6U; ++i) put32(counts[i], 1UL);
    expect(111311UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    expect(111312UL, 3U, DMS_D1_STRUCTURE_TRAILING, "end of file");
    for (i = 0U; i < sizeof(cut)/sizeof(cut[0]); ++i)
        expect(cut[i], 3U, DMS_D1_STRUCTURE_TRUNCATED, cuts[i]);
    for (i = 0U; i < 6U; ++i) {
        put32(counts[i], limits[i] + 1UL);
        expect(111311UL, 3U, DMS_D1_STRUCTURE_COUNT, names[i]);
        put32(counts[i], 0xffffffffUL);
        expect(111311UL, 3U, DMS_D1_STRUCTURE_COUNT, names[i]);
        put32(counts[i], 1UL);
    }
    put32(counts[0], 0UL);
    expect(111311UL, 3U, DMS_D1_STRUCTURE_COUNT, "objects");
    put32(counts[0], 1UL);
    put32(4UL, 22UL);
    expect(111311UL, 3U, DMS_D1_STRUCTURE_UNSUPPORTED, "header");
    put32(4UL, 7UL);
    put32(5028UL, 2UL);
    expect(111311UL, 3U, DMS_D1_STRUCTURE_UNSUPPORTED, "between-level flag");
    put32(5028UL, 1UL);
    expect(5207UL, 3U, DMS_D1_STRUCTURE_OK, "end of file");
    /* The between-level diagnostic remains shape-only. Its footer
       overlaps the in-level object data in this synthetic buffer. */
    put32(5183UL, 1UL);
    put32(5187UL, 0x00bada55UL);
    put32(5191UL, 0x00bada55UL);
    put32(5199UL, 0x00bada55UL);
    put32(5203UL, 0x80000000UL);
    expect_reference_size(5207UL, DMS_D1_STRUCTURE_OK, "end of file");
    put32(5191UL, 0UL);
    put32(5187UL, 0UL);
    put32(5199UL, 0UL);
    put32(5203UL, 0UL);
    expect(5206UL, 3U, DMS_D1_STRUCTURE_TRUNCATED, "v7 footer");
    expect(5208UL, 3U, DMS_D1_STRUCTURE_TRAILING, "end of file");
    check(dms_check_d1_structure(path, 0U, &report) == DMS_D1_STRUCTURE_ARGUMENT,
          "missing level context rejected");
    check(dms_check_d1_structure(path, 901U, &report) == DMS_D1_STRUCTURE_ARGUMENT,
          "excessive segment count rejected");
    check(dms_check_d1_resources(path, 3U, NULL, &report) == DMS_D1_STRUCTURE_ARGUMENT,
          "missing PIG context rejected");
    check(dms_check_d1_resources(path, 3U, path, &report) == DMS_D1_STRUCTURE_RESOURCE &&
          report.section && strcmp(report.section, "PIG metadata") == 0,
          "invalid PIG context rejected");
    check(dms_check_d1_geometry(path, path, NULL, NULL, &report) == DMS_D1_STRUCTURE_ARGUMENT,
          "missing geometry context rejected");
    check(dms_check_d1_geometry(path, path, path, NULL, &report) == DMS_D1_STRUCTURE_GEOMETRY &&
          report.section && strcmp(report.section, "RDL geometry") == 0,
          "invalid geometry context rejected");
    test_references();
    test_ai_integration();
    check(remove(path) == 0, "remove fixture");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
