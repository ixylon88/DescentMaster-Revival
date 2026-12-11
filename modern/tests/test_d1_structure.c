#include "../core/dms_d1_structure.h"
#include <stdio.h>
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

static void expect_reference(DmsD1StructureStatus expected, const char *section)
{
    DmsD1StructureReport report;
    FILE *f = fopen(path, "wb");
    int ok = f != NULL;
    if (ok) {
        ok = fwrite(data, 1U, 111311U, f) == 111311U;
        if (fclose(f) != 0) ok = 0;
    }
    check(ok, "reference fixture written");
    if (!ok) return;
    check(dms_check_d1_references(path, 3U, &report) == expected, "reference status");
    check(report.section != NULL && strcmp(report.section, section) == 0,
          "reference diagnostic section");
}

static void test_references(void)
{
    /* Same shape as the structural fixture, now with meaningful records. */
    put32(5028UL, 0UL);
    data[5191UL] = 4U;
    put32(5467UL, 0xffffffffUL); /* linked wall sentinel */
    data[5474UL] = 255U; /* no trigger */
    put32(5483UL, 1UL); /* one active door part */
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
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
    put32(5467UL, 1UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    put32(5467UL, 0xffffffffUL);
    data[5471UL] = 6U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    data[5471UL] = 0U;
    data[5473UL] = 4U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "walls");
    data[5473UL] = 0U;
    data[5474UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5474UL] = 0U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    put32(5483UL, 3UL);
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "doors");
    put32(5483UL, 1UL);
    data[5491UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "doors");
    data[5491UL] = 0U;
    data[5489UL] = 255U; /* unused second part */
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    data[5515UL] = 11U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5515UL] = 1U;
    data[5504UL] = 1U; /* door trigger */
    data[5517UL] = 3U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5517UL] = 2U;
    data[5537UL] = 6U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "triggers");
    data[5504UL] = 64U; /* matcen does not use side */
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
    data[5557UL] = 1U;
    expect_reference(DMS_D1_STRUCTURE_REFERENCE, "segment sides");
    data[5557UL] = data[5558UL] = 255U;
    expect_reference(DMS_D1_STRUCTURE_OK, "end of file");
}

int main(void)
{
    /* Independent fixture offsets: all six counted sections have one record. */
    static const unsigned long counts[] = {5183UL, 5451UL, 5479UL, 5499UL, 5673UL, 5735UL};
    static const unsigned long limits[] = {350UL, 175UL, 50UL, 100UL, 20UL, 50UL};
    static const char *names[] = {"objects", "walls", "doors", "triggers", "robot centers", "fuel centers"};
    static const unsigned long cut[] = {7UL, 20UL, 5029UL, 5182UL, 5186UL, 5450UL, 5478UL, 5498UL, 5556UL, 5664UL, 5672UL, 5692UL, 5734UL, 5778UL, 5798UL, 110386UL, 111286UL, 111310UL};
    static const char *cuts[] = {"header", "description and thumbnail", "between-level flag", "mission, player and settings", "objects", "objects", "walls", "doors", "triggers", "segment sides", "reactor timer", "robot centers", "reactor triggers", "fuel centers", "reactor state", "AI state", "automap", "v7 footer"};
    unsigned int i;
    DmsD1StructureReport report;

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
    expect(5206UL, 3U, DMS_D1_STRUCTURE_TRUNCATED, "v7 footer");
    expect(5208UL, 3U, DMS_D1_STRUCTURE_TRAILING, "end of file");
    check(dms_check_d1_structure(path, 0U, &report) == DMS_D1_STRUCTURE_ARGUMENT,
          "missing level context rejected");
    check(dms_check_d1_structure(path, 901U, &report) == DMS_D1_STRUCTURE_ARGUMENT,
          "excessive segment count rejected");
    test_references();
    check(remove(path) == 0, "remove fixture");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
