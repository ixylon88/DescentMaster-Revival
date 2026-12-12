#include "dms_d1_normal.h"

#define MASK32 0xffffffffUL
#define MIN32 (-2147483647L - 1L)
#define MAX32 2147483647L
#define UNIT 65536UL

/* Two explicit 32-bit limbs, including on LP64 hosts. Unsigned operations
   are masked so the result is independent of native long width. */
typedef struct Wide {
    unsigned long hi, lo;
} Wide;

static Wide add(Wide a, Wide b)
{
    Wide r;
    r.lo = (a.lo + b.lo) & MASK32;
    r.hi = (a.hi + b.hi + (r.lo < a.lo)) & MASK32;
    return r;
}

static Wide negate(Wide a)
{
    Wide r;
    r.lo = (0UL - a.lo) & MASK32;
    r.hi = (~a.hi + (r.lo == 0UL)) & MASK32;
    return r;
}

static unsigned long magnitude(long a)
{
    return a < 0L ? (unsigned long)(-(a + 1L)) + 1UL : (unsigned long)a;
}

/* Schoolbook 16-bit partial products. Each temporary fits 32 bits. */
static Wide multiply(unsigned long a, unsigned long b)
{
    unsigned long a0 = a & 65535UL, a1 = a >> 16;
    unsigned long b0 = b & 65535UL, b1 = b >> 16;
    unsigned long low = a0 * b0;
    unsigned long middle = a1 * b0 + (low >> 16);
    unsigned long carry = middle >> 16;
    Wide r;
    middle = a0 * b1 + (middle & 65535UL);
    r.lo = ((middle & 65535UL) << 16) | (low & 65535UL);
    r.hi = a1 * b1 + carry + (middle >> 16);
    return r;
}

static Wide product(long a, long b)
{
    Wide r = multiply(magnitude(a), magnitude(b));
    return (a < 0L) != (b < 0L) ? negate(r) : r;
}

static int compare(Wide a, Wide b)
{
    if (a.hi != b.hi) return a.hi < b.hi ? -1 : 1;
    return a.lo == b.lo ? 0 : a.lo < b.lo ? -1 : 1;
}

/* Arithmetic right shift by 16, with the original dot saturation rule.
   Cross-product inputs below are bounded, so saturation cannot occur. */
static long fixed(Wide a)
{
    unsigned long hi = a.hi >> 16;
    unsigned long lo = ((a.hi & 65535UL) << 16) | (a.lo >> 16);
    if (a.hi & 0x80000000UL) {
        if (hi != 65535UL || lo < 0x80000000UL) return -MAX32;
        return -1L - (long)((~lo) & MASK32);
    }
    if (hi || lo > (unsigned long)MAX32) return MAX32;
    return (long)lo;
}

static int difference(long a, long b, long *out)
{
    if (a < MIN32 || a > MAX32 || b < MIN32 || b > MAX32 ||
        (b > 0L && a < MIN32 + b) || (b < 0L && a > MAX32 + b)) return 0;
    *out = a - b;
    return 1;
}

static int edge(const long a[3], const long b[3], long out[3])
{
    unsigned long bits = 0UL;
    unsigned int i, shift = 0U;
    for (i = 0U; i < 3U; ++i) {
        if (!difference(b[i], a[i], &out[i]) || out[i] == MIN32) return 0;
        bits |= magnitude(out[i]);
    }
    if (!bits) return 1;
    if (bits >= 0x40000UL) {
        while (bits & 0xf00000UL) { bits >>= 4; shift += 4U; }
        while (bits >= 0x40000UL) { bits >>= 2; shift += 2U; }
        /* Explicit floor division, since C89 negative division/shift is
           implementation-defined. The shift is at most 16 here. */
        for (i = 0U; i < 3U; ++i) {
            unsigned long m = magnitude(out[i]), d = 1UL << shift;
            out[i] = out[i] < 0L ? -(long)(m / d + (m % d != 0UL)) : (long)(m / d);
        }
    } else {
        while (bits < 0x1000UL) { bits <<= 4; shift += 4U; }
        while (bits < 0x8000UL) { bits <<= 2; shift += 2U; }
        for (i = 0U; i < 3U; ++i) out[i] *= (long)(1UL << shift);
    }
    return 1;
}

/* Scaled cross components have magnitude < 2^21; their vector length
   is < 2^22. Binary search for the nearest integer square root. The
   Python model cross-checks the original Newton termination on this
   domain; no claim about arbitrary 64-bit square roots is made here. */
static unsigned long length(const long v[3])
{
    Wide n = {0UL, 0UL};
    unsigned long low = 0UL, high = 4194304UL, mid;
    unsigned int i;
    for (i = 0U; i < 3U; ++i) n = add(n, product(v[i], v[i]));
    while (high - low > 1UL) {
        mid = low + (high - low) / 2UL;
        if (compare(multiply(mid, mid), n) <= 0) low = mid;
        else high = mid;
    }
    return low + (compare(n, multiply(low, low + 1UL)) > 0);
}

/* Generate the fractional quotient one bit at a time. Remainder is
   always below the bounded magnitude, so doubling cannot overflow. */
static long normalized(long component, unsigned long mag)
{
    unsigned long m = magnitude(component), r = m % mag, q = m / mag;
    unsigned int i;
    for (i = 0U; i < 16U; ++i) {
        r *= 2UL;
        q *= 2UL;
        if (r >= mag) { r -= mag; ++q; }
    }
    return component < 0L ? -(long)q : (long)q;
}

int dms_d1_normal(const long a[3], const long b[3], const long c[3], long out[3])
{
    long u[3], v[3], p[3];
    unsigned long mag;
    unsigned int i, j, k;
    if (!out) return 0;
    /* Delay output writes until all input coordinates have been consumed. */
    if (!a || !b || !c || !edge(a, b, u) || !edge(b, c, v)) {
        out[0] = out[1] = out[2] = 0L;
        return 0;
    }
    for (i = 0U; i < 3U; ++i) {
        j = (i + 1U) % 3U;
        k = (i + 2U) % 3U;
        p[i] = fixed(add(product(u[j], v[k]), negate(product(u[k], v[j]))));
    }
    mag = length(p);
    for (i = 0U; i < 3U; ++i) out[i] = mag ? normalized(p[i], mag) : p[i];
    return 1;
}

int dms_d1_plane_distance(const long normal[3], const long origin[3],
    const long point[3], long *out)
{
    Wide sum = {0UL, 0UL};
    unsigned int i;
    long d;
    if (!out) return 0;
    if (normal && origin && point) {
        for (i = 0U; i < 3U; ++i) {
            if (normal[i] < -(long)UNIT || normal[i] > (long)UNIT ||
                !difference(point[i], origin[i], &d)) break;
            sum = add(sum, product(normal[i], d));
        }
        if (i == 3U) { *out = fixed(sum); return 1; }
    }
    *out = 0L;
    return 0;
}
