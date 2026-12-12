#include "../core/dms_d1_side.h"
#include <stdio.h>

#define U 65536L
static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static int kind(DmsD1Side *s, unsigned int type, unsigned int candidate)
{
    return s->type == type && s->candidate == candidate;
}

int main(void)
{
    unsigned int ids[4] = {0U,1U,2U,3U};
    long p[12] = {0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long warped[12] = {-196L,-145L,20L,65404L,-65L,172L,65523L,65727L,6L,-13L,65359L,104L};
    long profile[12] = {28L,175L,-42L,65587L,133L,-185L,65367L,65430L,23L,-10L,65715L,418L};
    DmsD1Side s;
    check(dms_d1_side(ids,p,1,&s) && kind(&s,1U,1U) &&
        s.normals[0][2] == U && s.normals[1][2] == U, "planar quad");
    p[11] = 250L;
    check(dms_d1_side(ids,p,1,&s) && kind(&s,1U,1U), "initial tolerance");
    p[11] = 10000L;
    check(dms_d1_side(ids,p,1,&s) && kind(&s,2U,2U), "internal 02");
    check(dms_d1_side(ids,p,0,&s) && kind(&s,2U,2U), "exterior 02");
    ids[0] = 1U; ids[1] = 0U;
    check(dms_d1_side(ids,p,1,&s) && s.candidate == 3U, "internal 13");
    p[11] = -10000L;
    check(dms_d1_side(ids,p,0,&s) && s.candidate == 3U, "exterior 13");
    ids[0] = 0U; ids[1] = 9U; ids[2] = 8U; ids[3] = 3U;
    check(dms_d1_side(ids,warped,1,&s) && kind(&s,1U,2U), "reversion");
    ids[0] = 2U; ids[1] = 3U; ids[2] = 0U; ids[3] = 9U;
    check(dms_d1_side(ids,profile,1,&s) && kind(&s,1U,2U), "stored profile");
    check(!dms_d1_side(ids,p,2,&s) && !s.type && !s.candidate, "invalid internal flag");
    check(!dms_d1_side(NULL,p,1,&s), "null ids");
    check(!dms_d1_side(ids,NULL,1,&s), "null points");
    check(!dms_d1_side(ids,p,1,NULL), "null output");
    ids[0] = ids[1];
    check(!dms_d1_side(ids,p,1,&s), "duplicate ids");
    ids[0] = 3600U;
    check(!dms_d1_side(ids,p,1,&s), "out of range id");
    ids[0] = 2U;
    p[0] = -2147483647L-1L; p[3] = 2147483647L;
    check(!dms_d1_side(ids,p,1,&s) && !s.normals[0][2], "overflow clears output");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
