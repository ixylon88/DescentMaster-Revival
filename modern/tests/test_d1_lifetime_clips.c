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
    m.vclip_frames[65] = 10U; m.vclip_positive_play[65] = 1U;
    m.weapon_vclip[15] = 65U;
    o[4] = 5U; o[5] = 15U; o[12] = 7U;
    put32(o+188U, 0xffffffffUL);
    expect(dms_d1_resource_object(&m,o), "weapon uses definition not saved union");
    m.vclip_positive_play[65] = 0U;
    expect(!dms_d1_resource_object(&m,o), "weapon needs positive total duration even at zero lifetime");
    put32(o+90U, 0xffffffffUL);
    expect(!dms_d1_resource_object(&m,o), "negative lifetime still selects weapon draw");
    o[12] = 0U;
    expect(dms_d1_resource_object(&m,o), "inactive weapon render ignores clip duration");
    o[12] = 7U; m.vclip_positive_play[65] = 1U;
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
    m.vclip_positive_play[65] = 0U;
    expect(!dms_d1_resource_object(&m,o), "drawn fireball needs positive duration");
    put32(o+90U, 0UL);
    expect(dms_d1_resource_object(&m,o), "expired fireball not drawn");
    put32(o+90U, 0x80000000UL);
    expect(dms_d1_resource_object(&m,o), "negative fireball not drawn");
    o[5] = 64U;
    expect(!dms_d1_resource_object(&m,o), "existing fireball clip index prerequisite unchanged");
    printf("%d lifetime clip checks, %d failures\n", checks, failures);
    return failures != 0;
}
