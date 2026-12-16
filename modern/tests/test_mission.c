#include "../core/dms_mission.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

static unsigned char data[0x13B9];
static int checks, failures;
static const char save[] = "dms-mission-test.sg0";
static const char msn[] = "DMSMTEST.MSN";

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static void put32(unsigned char *p, unsigned long n)
{
    unsigned int i;
    for (i = 0U; i < 4U; ++i) p[i] = (unsigned char)(n >> (i*8U));
}

static int write_file(const char *path, const void *p, size_t n)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (!f) return 0;
    ok = fwrite(p, 1U, n, f) == n;
    return fclose(f) == 0 && ok;
}

static void fixture(const char *mission, long current, long next, unsigned long between)
{
    memset(data, 0, sizeof(data));
    memcpy(data, "DGSS", 4U);
    put32(data+4U, 7UL);
    put32(data+0x13A4U, between);
    memcpy(data+0x13A8U, mission, strlen(mission));
    put32(data+0x13B1U, (unsigned long)current);
    put32(data+0x13B5U, (unsigned long)next);
    check(write_file(save, data, sizeof(data)), "write synthetic header");
}

static void expect(DmsMissionStatus expected, const char *level, const char *hog)
{
    DmsMissionTarget t;
    DmsMissionStatus s;
    memset(&t, 0xA5, sizeof(t));
    s = dms_read_d1_mission_target(save, ".", &t);
    check(s == expected, dms_mission_status_text(s));
    if (expected == DMS_MISSION_OK) {
        check(strcmp(t.level_file, level) == 0, "level filename");
        check(strcmp(t.alternate_hog, hog) == 0, "alternate HOG filename");
    } else {
        check(!t.mission[0] && !t.level_file[0] && !t.alternate_hog[0] && !t.level,
              "failed result cleared");
    }
}

static void descriptor(const char *text)
{
    check(write_file(msn, text, strlen(text)), "write synthetic descriptor");
}

static const char loose[] = "DMSRTEST.RDL";
static const char alternate[] = "DMSRTEST.HOG";
static const char base_hog[] = "DESCENT.HOG";

static int absent(const char *name)
{
    FILE *f;
    errno = 0;
    f = fopen(name, "rb");
    if (f == NULL) {
#ifdef ENOENT
        return errno == ENOENT;
#else
        return 0;
#endif
    }
    fclose(f);
    return 0;
}

static void make_asset(const char *path, const char *entry, unsigned char segments)
{
    unsigned char asset[148];
    unsigned char *r = asset;
    memset(asset, 0, sizeof(asset));
    if (entry != NULL) {
        memcpy(asset, "DHF", 3U);
        memcpy(asset + 3U, entry, strlen(entry));
        put32(asset + 16U, 128UL);
        r += 20U;
    }
    memcpy(r, "LVLP", 4U);
    put32(r + 4U, 1UL);
    put32(r + 8U, 20UL);
    put32(r + 12U, 121UL);
    put32(r + 16U, 128UL);
    r[21] = 8U;
    r[23] = segments;
    check(write_file(path, asset, entry != NULL ? 148U : 128U), "write level asset");
}

static void expect_resolution(const DmsMissionTarget *t, DmsLevelStatus expected,
    DmsLevelSource source, unsigned int segments, const char *asset)
{
    DmsResolvedLevel r;
    memset(&r, 0xA5, sizeof(r));
    check(dms_resolve_d1_level(".", t, &r) == expected, "asset status");
    check(r.source == source && r.metadata.segments == segments &&
        r.metadata.vertices == (segments ? 8U : 0U), "resolved metadata or cleared result");
    check(strcmp(r.asset_file, asset) == 0, "asset diagnostic name");
}

static void expect_installation(DmsD1ResolutionStatus expected,
    DmsLevelSource source, const char *level_path)
{
    DmsD1ResolvedResources r;
    memset(&r, 0xA5, sizeof(r));
    check(dms_resolve_d1_installation(save, ".", &r) == expected &&
        r.status == expected, "installation resolution stage");
    check(r.level.source == source, "installation level source");
    if (expected == DMS_D1_RESOLUTION_SELECTED) {
        check(r.mission_status == DMS_MISSION_OK && r.level_status == DMS_LEVEL_OK,
            "installation mission and level selected");
        check(strcmp(r.pig_path, "./DESCENT.PIG") == 0 &&
            strcmp(r.level_path, level_path) == 0, "paths bound to same directory");
    } else {
        check(!r.pig_path[0] && !r.level_path[0], "failed resolution paths cleared");
    }
}

static void test_resolution(void)
{
    DmsMissionTarget t;
    if (!absent(loose) || !absent(alternate) || !absent(base_hog)) {
        check(0, "refuse to overwrite existing game assets; use clean test directory");
        return;
    }
    fixture("DMSMTEST", 1L, 0L, 0UL);
    descriptor("name = Test ; name\ntype = normal ; type\nnum_levels = 1 ; count\nDMSRTEST.RDL\t; level\nhog = DMSRTEST.HOG\n");
    check(dms_read_d1_mission_target(save, ".", &t) == DMS_MISSION_OK, "map save with commented MSN");
    make_asset(base_hog, loose, 1U);
    make_asset(alternate, loose, 2U);
    make_asset(loose, NULL, 3U);
    expect_resolution(&t, DMS_LEVEL_OK, DMS_LEVEL_SOURCE_LOOSE, 3U, loose);
    expect_installation(DMS_D1_RESOLUTION_SELECTED, DMS_LEVEL_SOURCE_LOOSE, "./DMSRTEST.RDL");
    check(write_file(loose, "bad", 3U), "malform loose file");
    expect_resolution(&t, DMS_LEVEL_MALFORMED, DMS_LEVEL_SOURCE_NONE, 0U, loose);
    expect_installation(DMS_D1_RESOLUTION_LEVEL, DMS_LEVEL_SOURCE_NONE, NULL);
    check(remove(loose) == 0, "remove loose fixture");
    expect_resolution(&t, DMS_LEVEL_OK, DMS_LEVEL_SOURCE_MISSION_HOG, 2U, alternate);
    expect_installation(DMS_D1_RESOLUTION_SELECTED, DMS_LEVEL_SOURCE_MISSION_HOG, "./DMSRTEST.HOG");
    check(write_file(alternate, "bad", 3U), "malform alternate HOG");
    expect_resolution(&t, DMS_LEVEL_UNSUPPORTED, DMS_LEVEL_SOURCE_NONE, 0U, alternate);
    make_asset(alternate, "OTHER.RDL", 2U);
    expect_resolution(&t, DMS_LEVEL_OK, DMS_LEVEL_SOURCE_BASE_HOG, 1U, base_hog);
    expect_installation(DMS_D1_RESOLUTION_SELECTED, DMS_LEVEL_SOURCE_BASE_HOG, "./DESCENT.HOG");
    check(remove(alternate) == 0, "remove alternate fixture");
    expect_resolution(&t, DMS_LEVEL_OK, DMS_LEVEL_SOURCE_BASE_HOG, 1U, base_hog);
    check(remove(base_hog) == 0, "remove base fixture");
    expect_resolution(&t, DMS_LEVEL_FILE_MISSING, DMS_LEVEL_SOURCE_NONE, 0U, base_hog);
    expect_installation(DMS_D1_RESOLUTION_LEVEL, DMS_LEVEL_SOURCE_NONE, NULL);
    fixture("DMSMTEST", 1L, 1L, 1UL);
    expect_installation(DMS_D1_RESOLUTION_BETWEEN_LEVELS, DMS_LEVEL_SOURCE_NONE, NULL);
    fixture("MISSING", 1L, 0L, 0UL);
    expect_installation(DMS_D1_RESOLUTION_MISSION, DMS_LEVEL_SOURCE_NONE, NULL);
    check(dms_resolve_d1_installation(save, ".", NULL) == DMS_D1_RESOLUTION_ARGUMENT, "missing resolution report");
    strcpy(t.level_file, "NUL.RDL");
    expect_resolution(&t, DMS_LEVEL_INVALID_ARGUMENT, DMS_LEVEL_SOURCE_NONE, 0U, "");
    memset(t.level_file, 'A', sizeof(t.level_file));
    expect_resolution(&t, DMS_LEVEL_INVALID_ARGUMENT, DMS_LEVEL_SOURCE_NONE, 0U, "");
}

int main(int argc, char **argv)
{
    int i;
    DmsMissionTarget t;
    DmsResolvedLevel r;
    if (argc > 2) {
        for (i = 2; i < argc; ++i) {
            DmsMissionStatus s = dms_read_d1_mission_target(argv[i], argv[1], &t);
            printf("%s: %s", argv[i], dms_mission_status_text(s));
            if (s == DMS_MISSION_OK) {
                DmsLevelStatus ls = dms_resolve_d1_level(argv[1], &t, &r);
                printf(" (%s, %s): %s", t.level_file, r.asset_file, dms_level_status_text(ls));
                if (ls == DMS_LEVEL_OK) printf(" [%u vertices, %u segments; source %d]", r.metadata.vertices, r.metadata.segments, (int)r.source);
            }
            puts("");
        }
        return 0;
    }
    remove(msn);
    fixture("", 2L, 9L, 0UL); expect(DMS_MISSION_OK, "LEVEL02.RDL", "");
    fixture("", 27L, 0L, 0UL); expect(DMS_MISSION_OK, "LEVEL27.RDL", "");
    fixture("", -3L, 0L, 0UL); expect(DMS_MISSION_OK, "LEVELS3.RDL", "");
    fixture("", 2L, 3L, 1UL); expect(DMS_MISSION_OK, "LEVEL03.RDL", "");
    check(dms_read_d1_mission_target(save, ".", &t) == DMS_MISSION_OK && t.between_levels == 1 && t.level == 3, "between-level target");
    fixture("", 28L, 0L, 0UL); expect(DMS_MISSION_LEVEL_NOT_FOUND, NULL, NULL);
    fixture("", -4L, 0L, 0UL); expect(DMS_MISSION_LEVEL_NOT_FOUND, NULL, NULL);
    fixture("", 0L, 0L, 0UL); expect(DMS_MISSION_LEVEL_NOT_FOUND, NULL, NULL);
    fixture("", 1L, 0L, 2UL); expect(DMS_MISSION_UNSUPPORTED, NULL, NULL);
    fixture("../BAD", 1L, 0L, 0UL); expect(DMS_MISSION_UNSUPPORTED, NULL, NULL);
    fixture("NUL", 1L, 0L, 0UL); expect(DMS_MISSION_UNSUPPORTED, NULL, NULL);
    fixture("123456789", 1L, 0L, 0UL); expect(DMS_MISSION_UNSUPPORTED, NULL, NULL);
    fixture("DMSMTEST", 2L, 0L, 0UL); expect(DMS_MISSION_DESCRIPTOR_MISSING, NULL, NULL);
    descriptor("name = Test\r\ntype = normal\r\nnum_levels = 2\r\nfirst.rdl\r\nsecond.rdl\r\nnum_secrets = 1\r\nsecret.rdl, 2\r\n");
    expect(DMS_MISSION_OK, "second.rdl", "DMSMTEST.HOG");
    fixture("DMSMTEST", -1L, 0L, 0UL); expect(DMS_MISSION_OK, "secret.rdl", "DMSMTEST.HOG");
    fixture("DMSMTEST", 3L, 0L, 0UL); expect(DMS_MISSION_LEVEL_NOT_FOUND, NULL, NULL);
    fixture("DMSMTEST", 1L, 0L, 0UL);
    descriptor("name = Test\ntype = normal\nhog = OTHER.HOG\nnum_levels = 1\nfirst.rdl\n");
    expect(DMS_MISSION_OK, "first.rdl", "OTHER.HOG");
    descriptor("name = Test\ntype = anarchy\nnum_levels = 1\nfirst.rdl\n"); expect(DMS_MISSION_UNSUPPORTED, NULL, NULL);
    descriptor("name = Test\ntype = normal\nnum_levels = 31\n"); expect(DMS_MISSION_DESCRIPTOR_INVALID, NULL, NULL);
    descriptor("name = Test\ntype = normal\nnum_levels = 2\nfirst.rdl\n"); expect(DMS_MISSION_DESCRIPTOR_INVALID, NULL, NULL);
    descriptor("name = Test\ntype = normal\nnum_levels = 1\n../bad.rdl\n"); expect(DMS_MISSION_DESCRIPTOR_INVALID, NULL, NULL);
    descriptor("name = Test\ntype = normal\nnum_levels = 1\nfirst.rdl\nnum_secrets = 1\nsecret.rdl, 2\n"); expect(DMS_MISSION_DESCRIPTOR_INVALID, NULL, NULL);
    descriptor("name = Test\ntype = normal\nnum_levels = 1\nfirst.rdl\nnum_levels = 1\nother.rdl\n"); expect(DMS_MISSION_DESCRIPTOR_INVALID, NULL, NULL);
    descriptor("name = Test\ntype = normal\nhog = ../OTHER.HOG\nnum_levels = 1\nfirst.rdl\n"); expect(DMS_MISSION_DESCRIPTOR_INVALID, NULL, NULL);
    put32(data+4U, 22UL); check(write_file(save,data,sizeof(data)), "write wrong version"); expect(DMS_MISSION_UNSUPPORTED,NULL,NULL);
    check(write_file(save,data,8U), "write short header"); expect(DMS_MISSION_SAVE_ERROR,NULL,NULL);
    test_resolution();
    check(remove(msn) == 0, "remove descriptor");
    check(remove(save) == 0, "remove save");
    printf("%d checks, %d failures\n",checks,failures);
    return failures != 0;
}
