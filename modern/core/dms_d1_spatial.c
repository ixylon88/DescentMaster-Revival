#include "dms_d1_spatial.h"

/* XOR the sign bit to obtain a monotonically ordered unsigned value.
   Differences can span the entire unsigned 32-bit range. */
static unsigned long ordered(const unsigned char *p)
{
    return ((unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24)) ^ 0x80000000UL;
}

static unsigned long gcd(unsigned long a, unsigned long b)
{
    while (b) {
        unsigned long remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

typedef struct Direction {
    unsigned long magnitude[3];
    unsigned int signs;
} Direction;

/* Canonical primitive direction, independent of length and reversal.
   This is an exact collinearity test without a potentially overflowing
   cross product, floating-point cancellation, or a 64-bit integer type. */
static int direction(const unsigned char *a, const unsigned char *b, Direction *d)
{
    unsigned int i, nonzero = 0U, first_negative = 0U;
    unsigned long divisor = 0UL;
    d->signs = 0U;
    for (i = 0U; i < 3U; ++i) {
        unsigned long x = ordered(a + 4U*i), y = ordered(b + 4U*i);
        unsigned int bit = 1U << i;
        d->magnitude[i] = y >= x ? y - x : x - y;
        if (!d->magnitude[i]) continue;
        if (!nonzero) first_negative = y < x;
        nonzero |= bit;
        if (y < x) d->signs |= bit;
        divisor = gcd(divisor, d->magnitude[i]);
    }
    if (!nonzero) return 0;
    if (first_negative) d->signs ^= nonzero;
    for (i = 0U; i < 3U; ++i) d->magnitude[i] /= divisor;
    return 1;
}

int dms_d1_spatial_collinear(const unsigned char a[12],
    const unsigned char b[12], const unsigned char c[12])
{
    Direction ab, ac;
    unsigned int i;
    if (!direction(a, b, &ab) || !direction(a, c, &ac)) return 1;
    if (ab.signs != ac.signs) return 0;
    for (i = 0U; i < 3U; ++i) {
        if (ab.magnitude[i] != ac.magnitude[i]) return 0;
    }
    return 1;
}
