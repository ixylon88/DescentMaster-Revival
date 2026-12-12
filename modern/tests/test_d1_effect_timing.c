#include "../core/dms_d1_effect_timing.h"
#include <stdio.h>
#include <string.h>

#define U 65536UL
static unsigned char data[0x143f];
static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}
static void expect(unsigned long now, unsigned long start, int active,
    DmsD1EffectState state, unsigned int risks, unsigned long magnitude)
{
    DmsD1EffectTiming r;
    check(dms_d1_effect_timing(now, start, active, &r) && r.state == state &&
        r.risks == risks && r.magnitude == magnitude, "effect classification");
}
static void put(unsigned int at, unsigned long bits)
{
    unsigned int i;
    for (i=0U;i<4U;++i) data[at+i]=(unsigned char)(bits>>(8U*i));
}
int main(void)
{
    DmsD1TimingReport r;
    DmsD1EffectTiming e;
    FILE *f;
    expect(10*U, 0x7fffffffUL, 0, DMS_D1_EFFECT_OFF, 0, 0);
    expect(10*U, 10*U, 1, DMS_D1_EFFECT_RUNNING, 0, 0);
    expect(40*U-1, 10*U, 1, DMS_D1_EFFECT_RUNNING, 0, 30*U-1);
    expect(40*U, 10*U, 1, DMS_D1_EFFECT_BOUNDARY, 0, 30*U);
    expect(40*U+1, 10*U, 1, DMS_D1_EFFECT_EXPIRED, 0, 30*U+1);
    expect(10*U, 1010*U, 1, DMS_D1_EFFECT_FUTURE, 0, 1000*U);
    expect(0, 0xffffffffUL, 1, DMS_D1_EFFECT_RUNNING, 0, 1);
    expect(0xffffffffUL, 0, 1, DMS_D1_EFFECT_FUTURE, 0, 1);
    expect(0x80000000UL, 0, 1, DMS_D1_EFFECT_FUTURE, DMS_D1_TIME_HUD_SUB_OVERFLOW, 0x80000000UL);
    expect(0x7fffffffUL, 0x80000000UL, 1, DMS_D1_EFFECT_EXPIRED,
        DMS_D1_TIME_EXPIRY_OVERFLOW|DMS_D1_TIME_HUD_SUB_OVERFLOW, 0xffffffffUL);
    expect(0x80000000UL, 0x7fffffffUL, 1, DMS_D1_EFFECT_FUTURE,
        DMS_D1_TIME_EXPIRY_OVERFLOW|DMS_D1_TIME_HUD_ADD_OVERFLOW, 0xffffffffUL);
    expect(0x7fffffffUL, 0x7fffffffUL, 1, DMS_D1_EFFECT_RUNNING, DMS_D1_TIME_HUD_ADD_OVERFLOW, 0);
    expect(0x7fffffffUL-30*U, 0x7fffffffUL-30*U, 1, DMS_D1_EFFECT_RUNNING, 0, 0);
    expect(0, 0x80000000UL, 1, DMS_D1_EFFECT_EXPIRED, DMS_D1_TIME_EXPIRY_OVERFLOW, 0x80000000UL);
    check(!dms_d1_effect_timing(0, 0, 2, &e), "bad active argument");
    check(!dms_d1_effect_timing(0, 0, 0, NULL), "missing result");
    memset(data, 0, sizeof(data)); memcpy(data,"DGSS\007\000\000\000",8U);
    put(0x13b9U, 40*U); put(0x13d9U, 2049); put(0x1411U, 10*U); put(0x1415U, 1040*U);
    f=tmpfile(); if (!f) return 2;
    check(fwrite(data,1U,sizeof(data),f)==sizeof(data),"fixture write");
    check(dms_d1_read_effect_timing(f,&r) && r.game_time_bits==40*U &&
        r.cloak.state==DMS_D1_EFFECT_BOUNDARY && r.invulnerable.state==DMS_D1_EFFECT_FUTURE &&
        !r.cloak.risks && !r.invulnerable.risks,"prefix fields");
    data[4]=6; rewind(f); check(fwrite(data,1U,sizeof(data),f)==sizeof(data),"wrong version fixture");
    check(!dms_d1_read_effect_timing(f,&r) && !r.game_time_bits,"wrong version rejected");
    data[4]=7; data[0x13a4U]=1; rewind(f); check(fwrite(data,1U,sizeof(data),f)==sizeof(data),"between fixture");
    check(!dms_d1_read_effect_timing(f,&r),"between rejected");
    check(fclose(f)==0,"close fixture");
    f=tmpfile(); if (!f) return 2;
    check(!dms_d1_read_effect_timing(f,&r),"short fixture");
    check(fclose(f)==0,"close short fixture");
    printf("%d timing checks, %d failures\n",checks,failures);
    return failures != 0;
}
