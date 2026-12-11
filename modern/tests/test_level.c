#include "../core/dms_level.h"

#include <stdio.h>
#include <string.h>

static unsigned char data[512];
static int checks, failures;
static const char path[] = "dms_level_test.tmp";

static void check(int condition, const char *message)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", message);
    }
}

static void put32(unsigned char *p, unsigned long n)
{
    unsigned int i;
    for (i = 0U; i < 4U; ++i) {
        p[i] = (unsigned char)((n >> (8U * i)) & 255UL);
    }
}

static int write_data(unsigned int length)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (f == NULL) {
        return 0;
    }
    ok = fwrite(data, 1U, length, f) == length;
    return fclose(f) == 0 && ok;
}

static void rdl(unsigned char *p)
{
    memset(p, 0, 128U);
    memcpy(p, "LVLP", 4U);
    put32(p + 4U, 1UL);
    put32(p + 8U, 20UL);
    put32(p + 12U, 121UL);
    put32(p + 16U, 128UL);
    p[21] = 8U;
    p[23] = 1U;
}

static void hog(void)
{
    memset(data, 0, sizeof(data));
    memcpy(data, "DHF", 3U);
    memcpy(data + 3U, "OTHER.TXT", 9U);
    put32(data + 16U, 7UL);
    memcpy(data + 27U, "LEVEL02.RDL", 11U);
    put32(data + 40U, 128UL);
    rdl(data + 44U);
}

static void expect(unsigned int size, const char *entry, DmsLevelStatus wanted,
                   const char *message)
{
    DmsLevelMetadata m;
    DmsLevelStatus got;
    unsigned char after[512];
    FILE *f;
    int same = 0;

    check(write_data(size), "fixture written");
    m.vertices = m.segments = 999U;
    got = dms_read_d1_level_metadata(path, entry, &m);
    check(got == wanted, message);
    check(wanted == DMS_LEVEL_OK ? (m.vertices == 8U && m.segments == 1U) :
          (m.vertices == 0U && m.segments == 0U), "metadata or cleared result");
    f = fopen(path, "rb");
    if (f != NULL) {
        same = fread(after, 1U, size, f) == size && fgetc(f) == EOF &&
               memcmp(data, after, size) == 0;
        fclose(f);
    }
    check(same, "read leaves fixture byte-identical");
}

static unsigned int geometry_rdl(unsigned char *p, int robot)
{
    unsigned int i, game = robot ? 277U : 273U;
    unsigned int end = game + 119U + (robot ? 16U : 0U);
    memset(p, 0, end);
    memcpy(p, "LVLP", 4U);
    put32(p + 4U, 1UL);
    put32(p + 8U, 20UL);
    put32(p + 12U, game);
    put32(p + 16U, end);
    p[21] = 8U;
    p[23] = 1U;
    p[121] = robot ? 65U : 1U; /* side zero has an external child */
    p[122] = 254U; p[123] = 255U;
    for (i = 0U; i < 8U; ++i) p[124U + 2U*i] = (unsigned char)i;
    if (robot) p[140] = 4U;
    p[game] = 5U; p[game + 1U] = 103U; p[game + 2U] = 25U;
    put32(p + game + 4U, 119UL);
    put32(p + game + 107U, game + 119U);
    put32(p + game + 111U, robot ? 1UL : 0UL);
    put32(p + game + 115U, 16UL);
    return end;
}

static void test_geometry(void)
{
    DmsLevelMetadata m;
    DmsD1Geometry g;
    unsigned int n = geometry_rdl(data, 0);
    check(write_data(n), "geometry loose fixture");
    check(dms_read_d1_level_geometry(path, NULL, &m, &g) == DMS_LEVEL_OK &&
        m.vertices == 8U && g.segments == 1U &&
        g.boundary[0] == 62U && g.external[0] == 1U && !g.stations, "loose geometry");
    put32(data + 12U, 272UL);
    check(write_data(n), "short mine fixture");
    check(dms_read_d1_level_geometry(path, NULL, &m, &g) == DMS_LEVEL_MALFORMED &&
        !m.segments && !g.segments, "mine boundary enforced");
    memset(data, 0, sizeof(data));
    memcpy(data, "DHF", 3U);
    memcpy(data + 3U, "LEVEL01.RDL", 11U);
    n = geometry_rdl(data + 20U, 1);
    put32(data + 16U, n);
    check(write_data(n + 20U), "geometry HOG fixture");
    check(dms_read_d1_level_geometry(path, "level01.rdl", &m, &g) == DMS_LEVEL_OK &&
        g.segments == 1U && g.boundary[0] == 62U && g.robot_centers == 1U &&
        g.robot_original_segment[0] == 0U && g.robot_station[0] == 0U,
        "HOG geometry and matcen relative offsets");
    check(dms_read_d1_level_geometry(path, "missing.rdl", &m, &g) ==
        DMS_LEVEL_NOT_FOUND && !m.segments && !g.segments, "missing geometry clears output");
    n = geometry_rdl(data, 1);
    put32(data + 277U + 111U, 0UL);
    check(write_data(n) && dms_read_d1_level_geometry(path, NULL, &m, &g) ==
        DMS_LEVEL_MALFORMED && !g.segments, "matcen count mismatch");
    n = geometry_rdl(data, 1);
    put32(data + 277U + 107U, n - 15U);
    check(write_data(n) && dms_read_d1_level_geometry(path, NULL, &m, &g) ==
        DMS_LEVEL_MALFORMED && !g.segments, "matcen record crosses game-data boundary");
    n = geometry_rdl(data, 1);
    data[408] = 1U;
    check(write_data(n) && dms_read_d1_level_geometry(path, NULL, &m, &g) ==
        DMS_LEVEL_MALFORMED && !g.segments, "original matcen segment out of range");
    n = geometry_rdl(data, 1);
    data[279] = 24U;
    check(write_data(n) && dms_read_d1_level_geometry(path, NULL, &m, &g) ==
        DMS_LEVEL_UNSUPPORTED && !g.segments, "unverified game header version");
}

int main(int argc, char **argv)
{
    DmsLevelMetadata m;
    int i;

    /* Optional private reference checks; never copy game data into git. */
    if (argc > 1) {
        for (i = 2; i < argc; ++i) {
            DmsLevelStatus s = dms_read_d1_level_metadata(argv[1], argv[i], &m);
            if (s != DMS_LEVEL_OK) {
                fprintf(stderr, "%s: %s\n", argv[i], dms_level_status_text(s));
                return 1;
            }
            printf("%s: %u vertices, %u segments\n", argv[i], m.vertices, m.segments);
        }
        return argc > 2 ? 0 : 1;
    }
    remove(path);
    m.vertices = m.segments = 999U;
    check(dms_read_d1_level_metadata(path, NULL, &m) == DMS_LEVEL_FILE_MISSING &&
          m.vertices == 0U && m.segments == 0U, "missing data rejected");
    check(dms_read_d1_level_metadata(NULL, NULL, &m) == DMS_LEVEL_INVALID_ARGUMENT,
          "null path rejected");
    check(dms_read_d1_level_metadata(path, NULL, NULL) == DMS_LEVEL_INVALID_ARGUMENT,
          "null output rejected");
    check(dms_read_d1_level_metadata(path, "../bad.rdl", &m) == DMS_LEVEL_INVALID_ARGUMENT,
          "path is not an entry name");
    rdl(data);
    expect(128U, NULL, DMS_LEVEL_OK, "loose level");
    expect(24U, NULL, DMS_LEVEL_MALFORMED, "short level");
    data[0] = 'X';
    expect(128U, NULL, DMS_LEVEL_UNSUPPORTED, "level signature");
    rdl(data);
    put32(data + 4U, 2UL);
    expect(128U, NULL, DMS_LEVEL_UNSUPPORTED, "level version");
    rdl(data);
    put32(data + 8U, 0xffffffffUL);
    expect(128U, NULL, DMS_LEVEL_MALFORMED, "overflowing mine offset");
    rdl(data);
    put32(data + 12U, 24UL);
    expect(128U, NULL, DMS_LEVEL_MALFORMED, "mine header crosses game data");
    rdl(data);
    data[20] = 1U;
    expect(128U, NULL, DMS_LEVEL_UNSUPPORTED, "compiled version");
    rdl(data);
    data[23] = 0U;
    expect(128U, NULL, DMS_LEVEL_MALFORMED, "zero segments");
    rdl(data);
    data[24] = 4U;
    expect(128U, NULL, DMS_LEVEL_MALFORMED, "too many segments");
    rdl(data);
    data[21] = 9U;
    expect(128U, NULL, DMS_LEVEL_MALFORMED, "vertex array crosses game data");
    hog();
    expect(172U, "level02.rdl", DMS_LEVEL_OK, "HOG skips unrelated payload");
    expect(172U, "LEVEL99.RDL", DMS_LEVEL_NOT_FOUND, "missing entry");
    expect(171U, "LEVEL02.RDL", DMS_LEVEL_MALFORMED, "entry extends past EOF");
    expect(173U, "LEVEL02.RDL", DMS_LEVEL_MALFORMED, "trailing partial directory");
    memcpy(data + 172U, data + 27U, 145U);
    expect(317U, "level02.rdl", DMS_LEVEL_AMBIGUOUS, "duplicate entry");
    hog();
    put32(data + 40U, 0xffffffffUL);
    expect(172U, "level02.rdl", DMS_LEVEL_MALFORMED, "oversized HOG length");
    hog();
    put32(data + 44U + 12U, 129UL);
    expect(172U, "level02.rdl", DMS_LEVEL_MALFORMED, "offset outside entry");
    hog();
    memset(data + 27U, 'A', 13U);
    expect(172U, "level02.rdl", DMS_LEVEL_MALFORMED, "unterminated entry name");
    test_geometry();
    check(remove(path) == 0, "remove fixture");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
