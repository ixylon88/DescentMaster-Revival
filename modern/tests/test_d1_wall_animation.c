#include "../core/dms_d1_resources.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;
static void expect(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}
static void put32(unsigned char *p, unsigned long v)
{
    unsigned int i;
    for (i = 0U; i < 4U; ++i) p[i] = (unsigned char)(v >> (8U*i));
}
int main(void)
{
    DmsD1PigMetadata m;
    unsigned char w[24];
    memset(&m, 0, sizeof(m)); memset(w, 0, sizeof(w));
    m.wall_frames[29] = 20U; w[16] = 2U; w[20] = 29U;
    expect(!dms_d1_resource_wall(&m,w), "zero total duration");
    put32(m.wall_play_time[29], 1UL);
    expect(!dms_d1_resource_wall(&m,w), "positive duration can divide to zero");
    put32(m.wall_play_time[29], 19UL);
    expect(!dms_d1_resource_wall(&m,w), "one below minimum duration");
    put32(m.wall_play_time[29], 20UL);
    expect(dms_d1_resource_wall(&m,w), "exact minimum duration");
    put32(m.wall_play_time[29], 21UL);
    expect(dms_d1_resource_wall(&m,w), "nondivisible positive duration");
    put32(m.wall_play_time[29], 0x7fffffffUL);
    expect(dms_d1_resource_wall(&m,w), "signed maximum");
    put32(m.wall_play_time[29], 0x80000000UL);
    expect(!dms_d1_resource_wall(&m,w), "signed minimum");
    put32(m.wall_play_time[29], 0xffffffffUL);
    expect(!dms_d1_resource_wall(&m,w), "negative duration");
    w[18] = 2U;
    expect(!dms_d1_resource_wall(&m,w), "waiting door can later close");
    w[16] = 1U;
    expect(dms_d1_resource_wall(&m,w), "blastable wall not subject to door divisor");
    w[20] = 28U;
    expect(!dms_d1_resource_wall(&m,w), "undefined blastable clip still rejected");
    w[16] = 2U;
    expect(!dms_d1_resource_wall(&m,w), "undefined door clip");
    w[20] = 30U;
    expect(!dms_d1_resource_wall(&m,w), "door clip outside table");
    w[16] = 4U;
    expect(dms_d1_resource_wall(&m,w), "nonanimated wall ignores clip");
    w[16] = 2U; w[20] = 29U; m.wall_frames[29] = 1U;
    put32(m.wall_play_time[29], 1UL);
    expect(dms_d1_resource_wall(&m,w), "one-frame minimum duration");
    printf("%d wall animation checks, %d failures\n", checks, failures);
    return failures != 0;
}
