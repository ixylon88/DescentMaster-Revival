#include "../core/dms_mission.h"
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

int main(int argc, char **argv)
{
    int i;
    DmsMissionTarget t;
    if (argc > 2) {
        for (i = 2; i < argc; ++i) {
            DmsMissionStatus s = dms_read_d1_mission_target(argv[i], argv[1], &t);
            printf("%s: %s", argv[i], dms_mission_status_text(s));
            if (s == DMS_MISSION_OK) printf(" (%s, %s)", t.level_file, t.alternate_hog);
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
    check(remove(msn) == 0, "remove descriptor");
    check(remove(save) == 0, "remove save");
    printf("%d checks, %d failures\n",checks,failures);
    return failures != 0;
}
