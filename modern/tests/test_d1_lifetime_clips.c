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
    unsigned char o[264];
    memset(&m, 0, sizeof(m)); memset(o, 0, sizeof(o));
    m.weapons = 30U;
    m.vclip_frames[65] = 10U; put32(m.vclip_play_time[65], 1UL);
    m.weapon_vclip[15] = 65U;
    o[4] = 5U; o[5] = 15U; o[12] = 7U;
    put32(o+188U, 0xffffffffUL);
    expect(dms_d1_resource_object(&m,o), "weapon uses definition not saved union");
    put32(m.vclip_play_time[65], 0UL);
    expect(!dms_d1_resource_object(&m,o), "weapon needs positive total duration even at zero lifetime");
    put32(o+90U, 0xffffffffUL);
    expect(!dms_d1_resource_object(&m,o), "negative lifetime still selects weapon draw");
    o[12] = 0U;
    expect(dms_d1_resource_object(&m,o), "inactive weapon render ignores clip duration");
    o[12] = 7U; put32(m.vclip_play_time[65], 1UL);
    m.weapon_vclip[15] = 64U;
    expect(!dms_d1_resource_object(&m,o), "undefined weapon clip");
    m.weapon_vclip[15] = 70U;
    expect(!dms_d1_resource_object(&m,o), "weapon clip outside physical table");
    m.weapon_vclip[15] = 255U;
    expect(!dms_d1_resource_object(&m,o), "negative weapon clip");
    m.weapon_vclip[15] = 65U; o[5] = 30U;
    expect(!dms_d1_resource_object(&m,o), "weapon ID checked before lookup");
    o[4] = 255U;
    expect(dms_d1_resource_object(&m,o), "unused weapon slot ignored");
    o[4] = 1U; o[5] = 65U; o[12] = 2U;
    put32(o+90U, 1UL);
    expect(dms_d1_resource_object(&m,o), "positive fireball lifetime with positive play time");
    put32(m.vclip_play_time[65], 0UL);
    expect(!dms_d1_resource_object(&m,o), "drawn fireball needs positive duration");
    put32(o+90U, 0UL);
    expect(dms_d1_resource_object(&m,o), "expired fireball not drawn");
    put32(o+90U, 0x80000000UL);
    expect(dms_d1_resource_object(&m,o), "negative fireball not drawn");
    o[5] = 64U;
    expect(!dms_d1_resource_object(&m,o), "existing fireball clip index prerequisite unchanged");
    o[5] = 65U; m.vclip_frames[65] = 2U;
    put32(m.vclip_play_time[65], 1UL);
    put32(o+90U, 32767UL);
    expect(dms_d1_resource_object(&m,o), "positive quotient below limit");
    put32(o+90U, 32768UL);
    expect(!dms_d1_resource_object(&m,o), "positive quotient overflow");
    m.vclip_frames[65] = 3U; put32(m.vclip_play_time[65], 0x7fffffffUL);
    put32(o+90U, 0x40000000UL);
    expect(!dms_d1_resource_object(&m,o), "fireball product overflow");
    m.vclip_frames[65] = 1U;
    expect(dms_d1_resource_object(&m,o), "single frame product zero");
    o[4] = 5U; o[5] = 15U; o[12] = 7U;
    m.vclip_frames[65] = 2U; put32(m.vclip_play_time[65], 1UL);
    put32(o+90U, 0x7fffffffUL);
    expect(dms_d1_resource_object(&m,o), "weapon positive wrap before multiplication");
    put32(o+90U, 0xffff8000UL);
    expect(dms_d1_resource_object(&m,o), "negative quotient exactly INT32_MIN");
    put32(o+90U, 0xffff7fffUL);
    expect(!dms_d1_resource_object(&m,o), "negative quotient below INT32_MIN");
    put32(m.vclip_play_time[65], 32769UL);
    put32(o+90U, 0xbfff8000UL);
    expect(dms_d1_resource_object(&m,o), "negative quotient limit with larger divisor");
    put32(o+90U, 0xbfff7fffUL);
    expect(!dms_d1_resource_object(&m,o), "negative quotient fractional overflow");
    m.vclip_frames[65] = 3U; put32(m.vclip_play_time[65], 0x7fffffffUL);
    put32(o+90U, 0x7fffffffUL);
    expect(!dms_d1_resource_object(&m,o), "exact multiple remains play, product overflow");
    put32(o+90U, 0xbfffffffUL);
    expect(!dms_d1_resource_object(&m,o), "negative product overflow");
    put32(o+90U, 0xc0000000UL);
    expect(dms_d1_resource_object(&m,o), "negative product exactly INT32_MIN");
    printf("%d lifetime clip checks, %d failures\n", checks, failures);
    return failures != 0;
}
