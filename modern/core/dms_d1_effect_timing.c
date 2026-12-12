#include "dms_d1_effect_timing.h"
#include <string.h>

#define BIAS 0x80000000UL
#define MAX32 0xffffffffUL
#define DURATION (30UL * 65536UL)

/* Biased signed values retain signed order in an unsigned 32-bit domain. */
static int subtraction_overflows(unsigned long a, unsigned long b)
{
    return a >= b ? a-b > 0x7fffffffUL : b-a > BIAS;
}

int dms_d1_effect_timing(unsigned long now, unsigned long start, int active,
    DmsD1EffectTiming *out)
{
    unsigned long a, b;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (now > MAX32 || start > MAX32 || (active != 0 && active != 1)) return 0;
    if (!active) return 1;
    a = now ^ BIAS;
    b = start ^ BIAS;
    out->magnitude = a >= b ? a-b : b-a;
    if (a < b) out->state = DMS_D1_EFFECT_FUTURE;
    else if (out->magnitude < DURATION) out->state = DMS_D1_EFFECT_RUNNING;
    else if (out->magnitude == DURATION) out->state = DMS_D1_EFFECT_BOUNDARY;
    else out->state = DMS_D1_EFFECT_EXPIRED;
    if (subtraction_overflows(a, b)) out->risks |= DMS_D1_TIME_EXPIRY_OVERFLOW;
    if (b > MAX32-DURATION) out->risks |= DMS_D1_TIME_HUD_ADD_OVERFLOW;
    else if (subtraction_overflows(b+DURATION, a)) out->risks |= DMS_D1_TIME_HUD_SUB_OVERFLOW;
    return 1;
}

static unsigned long le32(const unsigned char *b)
{
    return (unsigned long)b[0] | ((unsigned long)b[1] << 8) |
        ((unsigned long)b[2] << 16) | ((unsigned long)b[3] << 24);
}

int dms_d1_read_effect_timing(FILE *source, DmsD1TimingReport *out)
{
    unsigned char header[8], between[4], raw[96];
    unsigned long flags;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!source || fseek(source, 0L, SEEK_SET) ||
        fread(header, 1U, sizeof(header), source) != sizeof(header) ||
        memcmp(header, "DGSS\007\000\000\000", 8U) ||
        fseek(source, 0x13a4L, SEEK_SET) ||
        fread(between, 1U, sizeof(between), source) != sizeof(between) || le32(between) ||
        fseek(source, 0x13b9L, SEEK_SET) ||
        fread(raw, 1U, sizeof(raw), source) != sizeof(raw) || ferror(source)) return 0;
    out->game_time_bits = le32(raw);
    flags = le32(raw+32U);
    dms_d1_effect_timing(out->game_time_bits, le32(raw+88U), (flags & 2048UL) != 0UL, &out->cloak);
    dms_d1_effect_timing(out->game_time_bits, le32(raw+92U), (flags & 1UL) != 0UL, &out->invulnerable);
    return 1;
}
