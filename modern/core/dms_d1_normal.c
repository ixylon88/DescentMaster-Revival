#include "dms_d1_normal.h"
#include <string.h>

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

/* Bounds on three raw component magnitudes of a vector entering
   the DOS signed quad square root and signed reciprocal division.
   Three squares of MAX32 fit the unsigned two-limb accumulator. */
int dms_d1_length_bound(const unsigned long bounds[3])
{
    Wide n = {0UL, 0UL};
    unsigned int i;
    if (!bounds) return 0;
    for (i = 0U; i < 3U; ++i) {
        if (bounds[i] > (unsigned long)MAX32) return 0;
        n = add(n, multiply(bounds[i], bounds[i]));
    }
    return compare(n, multiply((unsigned long)MAX32,
                               (unsigned long)MAX32)) <= 0;
}

/* Sufficient conditioning certificate, not a required exact norm:
   the raw column Gram matrix has diagonal >= Q^2/2 and each
   absolute off-diagonal <= Q^2/8, so A^T A >= (Q^2/4) I.
   Restrict the input to +/-2Q before accumulating signed products. */
int dms_d1_basis_conditioned(const long a[9])
{
    unsigned int i, j, k;
    Wide half = {0UL, 0x80000000UL};
    Wide eighth = {0UL, 0x20000000UL};
    if (!a) return 0;
    for (i = 0U; i < 9U; ++i)
        if (a[i] < -131072L || a[i] > 131072L) return 0;
    for (i = 0U; i < 3U; ++i)
        for (j = i; j < 3U; ++j) {
            Wide n = {0UL, 0UL};
            for (k = 0U; k < 3U; ++k)
                n = add(n, product(a[3U*i+k], a[3U*j+k]));
            if (i == j) {
                if (compare(n, half) < 0) return 0;
            } else {
                if (n.hi & 0x80000000UL) n = negate(n);
                if (compare(n, eighth) > 0) return 0;
            }
        }
    return 1;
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

/* Each component is signed 32-bit. Three squares fit unsigned 64
   bits; callers establish the signed root domain before using it. */
static Wide squared_length(const long v[3])
{
    Wide n = {0UL, 0UL};
    unsigned int i;
    for (i = 0U; i < 3U; ++i) n = add(n, product(v[i], v[i]));
    return n;
}

/* Nearest integer square root by bisection. The upper endpoint is
   exclusive; the source Newton result rounds up iff n > s*(s+1),
   where s is the floor root. See the ordinary face contract. */
static unsigned long nearest_root(Wide n, unsigned long high)
{
    unsigned long low = 0UL, mid;
    while (high - low > 1UL) {
        mid = low + (high - low) / 2UL;
        if (compare(multiply(mid, mid), n) <= 0) low = mid;
        else high = mid;
    }
    return low + (compare(n, multiply(low, low + 1UL)) > 0);
}

/* Require the mathematical (unrounded) magnitude <= MAX32. This
   conservative domain also rules out the original negative quad sum
   path, unsigned division failures and signed normalization overflow. */
static int contact_length(const long v[3], unsigned long *out)
{
    Wide n = squared_length(v);
    if (compare(n, multiply((unsigned long)MAX32, (unsigned long)MAX32)) > 0)
        return 0;
    *out = nearest_root(n, (unsigned long)MAX32 + 1UL);
    return 1;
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
    mag = nearest_root(squared_length(p), 4194304UL);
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

/* Independent signed 32-bit arithmetic for intersection diagnostics.
   Long division works on the existing unsigned limbs. The denominator
   is at most 2^31; doubling the remainder fits an unsigned limb. */
static int rational(long a, long b, long den, long *out)
{
    Wide p = multiply(magnitude(a), magnitude(b));
    unsigned long d = magnitude(den), rem, q = 0UL;
    unsigned int i;
    int negative = ((a < 0L) != (b < 0L)) != (den < 0L);
    if (!d || p.hi >= d) return 0;
    rem = p.hi;
    for (i = 0U; i < 32U; ++i) {
        rem = rem * 2UL + ((p.lo >> (31U-i)) & 1UL);
        q = (q << 1) & MASK32;
        if (rem >= d) { rem -= d; ++q; }
    }
    if (q > (unsigned long)MAX32 + (unsigned long)negative) return 0;
    *out = negative && q ? -1L - (long)(q-1UL) : (long)q;
    return 1;
}

int dms_d1_add32(long a, long b, long *out)
{
    if (!out || a < MIN32 || a > MAX32 || b < MIN32 || b > MAX32)
        return 0;
    if ((b > 0L && a > MAX32-b) || (b < 0L && a < MIN32-b)) return 0;
    *out = a+b;
    return 1;
}

/* Unlike the saturating dot, SHRD fixed multiplication narrows to 32
   bits. Refuse a product whose mathematical shifted value would wrap. */
int dms_d1_mul_fixed32(long a, long b, long *out)
{
    Wide p;
    unsigned long hi, lo;
    if (!out || a < MIN32 || a > MAX32 || b < MIN32 || b > MAX32)
        return 0;
    p = product(a,b);
    hi = p.hi >> 16;
    lo = ((p.hi & 65535UL) << 16) | (p.lo >> 16);
    if (p.hi & 0x80000000UL) {
        if (hi != 65535UL || lo < 0x80000000UL) return 0;
        *out = -1L - (long)((~lo) & MASK32);
    } else {
        if (hi || lo > (unsigned long)MAX32) return 0;
        *out = (long)lo;
    }
    return 1;
}

int dms_d1_div_fixed32(long a, long b, long *out)
{
    if (!out || a < MIN32 || a > MAX32 || b < MIN32 || b > MAX32)
        return 0;
    return rational(a,(long)UNIT,b,out);
}

static int valid_normal(const long n[3])
{
    unsigned int j;
    if (!n) return 0;
    for (j=0U;j<3U;++j)
        if (n[j] < -(long)UNIT || n[j] > (long)UNIT) return 0;
    return n[0] || n[1] || n[2];
}

DmsD1Intersection dms_d1_plane_intersection(const long a[3], const long b[3],
    const long origin[3], const long normal[3], unsigned long radius,
    DmsD1PlaneIntersection *out)
{
    long d[3], zero[3] = {0L,0L,0L}, num, dot, den, k, step;
    unsigned int j;
    DmsD1PlaneIntersection result;
    if (!out) return DMS_D1_INTERSECTION_UNSUPPORTED;
    out->fraction = 0L;
    for (j=0U;j<3U;++j) out->point[j] = 0L;
    if (!a || !b || !origin || !valid_normal(normal) || radius > (unsigned long)MAX32)
        return DMS_D1_INTERSECTION_UNSUPPORTED;
    for (j=0U;j<3U;++j)
        if (!difference(b[j],a[j],&d[j])) return DMS_D1_INTERSECTION_UNSUPPORTED;
    if (!dms_d1_plane_distance(normal,origin,a,&num) ||
        !difference(num,(long)radius,&num) ||
        !dms_d1_plane_distance(normal,zero,d,&dot) || dot == MIN32 || num == MIN32)
        return DMS_D1_INTERSECTION_UNSUPPORTED;
    den = -dot;
    if (!den || (den > 0L && num > den) || (den < 0L && num < den))
        return DMS_D1_INTERSECTION_NONE;
    /* Both source guards reject |num| / 32768 >= |den| for the
       applicable sign; the second subsumes the first. */
    if (magnitude(num)/32768UL >= magnitude(den))
        return DMS_D1_INTERSECTION_NONE;
    if (!rational(num,(long)UNIT,den,&k) || k == MIN32)
        return DMS_D1_INTERSECTION_UNSUPPORTED;
    for (j=0U;j<3U;++j)
        if (d[j] == MIN32) return DMS_D1_INTERSECTION_UNSUPPORTED;
    for (j=0U;j<3U;++j) {
        /* IMUL of magnitudes; SAR EDX,15; OR DX,DX.
           On this domain the test is exactly product >= 2^47. */
        if (multiply(magnitude(d[j]),magnitude(k)).hi >= 32768UL)
            return DMS_D1_INTERSECTION_NONE;
    }
    for (j=0U;j<3U;++j) {
        if (!rational(d[j],num,den,&step) || !dms_d1_add32(a[j],step,&result.point[j]))
            return DMS_D1_INTERSECTION_UNSUPPORTED;
    }
    result.fraction = k;
    *out = result;
    return DMS_D1_INTERSECTION_POINT;
}

int dms_d1_projected_edges(const long vertices[], unsigned int count,
    const long normal[3], const long point[3], unsigned int *mask)
{
    static const unsigned int axes[3][2] = {{2U,1U},{0U,2U},{1U,0U}};
    unsigned int dominant = 0U, i,j,t,e,f,result = 0U;
    long u,v,x,y,p,q,det;
    if (!mask) return 0;
    *mask = 0U;
    if (!vertices || !point || !valid_normal(normal) || (count != 3U && count != 4U))
        return 0;
    for (t=0U;t<3U;++t) {
        if (point[t] < MIN32 || point[t] > MAX32) return 0;
        if (magnitude(normal[t]) >= magnitude(normal[dominant])) dominant = t;
    }
    for (t=0U;t<3U*count;++t)
        if (vertices[t] < MIN32 || vertices[t] > MAX32) return 0;
    i = axes[dominant][normal[dominant] < 0L];
    j = axes[dominant][normal[dominant] > 0L];
    for (e=0U;e<count;++e) {
        f = (e+1U)%count;
        if (!difference(point[i],vertices[3U*e+i],&u) ||
            !difference(point[j],vertices[3U*e+j],&v) ||
            !difference(vertices[3U*f+i],vertices[3U*e+i],&x) ||
            !difference(vertices[3U*f+j],vertices[3U*e+j],&y) ||
            !dms_d1_mul_fixed32(u,y,&p) || !dms_d1_mul_fixed32(v,x,&q) ||
            !difference(p,q,&det)) return 0;
        if (det < 0L) result |= 1U << e;
    }
    *mask = result;
    return 1;
}

DmsD1Contact dms_d1_line_face(const long a[3], const long b[3],
    const long origin[3], const long normal[3], const long vertices[],
    unsigned int count, unsigned long radius, DmsD1FaceContact *out)
{
    DmsD1PlaneIntersection plane;
    DmsD1FaceContact result;
    DmsD1Intersection hit;
    unsigned int j, e, next;
    long dir[3], closest[3], delta[3], d, step, limit;
    unsigned long length, distance;
    int endpoint;
    if (!out) return DMS_D1_CONTACT_UNSUPPORTED;
    memset(out, 0, sizeof(*out));
    if (!vertices || (count != 3U && count != 4U))
        return DMS_D1_CONTACT_UNSUPPORTED;
    hit = dms_d1_plane_intersection(a, b, origin, normal, radius, &plane);
    if (hit != DMS_D1_INTERSECTION_POINT)
        return hit == DMS_D1_INTERSECTION_NONE ? DMS_D1_CONTACT_NONE : DMS_D1_CONTACT_UNSUPPORTED;
    result.plane = plane;
    /* The shift is on the signed product n*(-r), not its magnitude.
       Keep the center and the sampled point separate. */
    for (j = 0U; j < 3U; ++j) {
        if (!dms_d1_mul_fixed32(normal[j], -(long)radius, &step) ||
            !dms_d1_add32(plane.point[j], step, &result.projected[j]))
            return DMS_D1_CONTACT_UNSUPPORTED;
    }
    if (!dms_d1_projected_edges(vertices, count, normal, result.projected, &result.edge_mask))
        return DMS_D1_CONTACT_UNSUPPORTED;
    if (!result.edge_mask) {
        *out = result;
        return DMS_D1_CONTACT_FACE;
    }
    /* Original polygon winding determines the least set edge bit.
       A different outside edge is not a fallback. */
    for (e = 0U; !(result.edge_mask & (1U << e)); ++e) {}
    next = (e+1U)%count;
    for (j = 0U; j < 3U; ++j) {
        if (!difference(vertices[3U*next+j], vertices[3U*e+j], &dir[j]) ||
            !difference(result.projected[j], vertices[3U*e+j], &delta[j]))
            return DMS_D1_CONTACT_UNSUPPORTED;
    }
    if (!contact_length(dir, &length)) return DMS_D1_CONTACT_UNSUPPORTED;
    if (length)
        for (j = 0U; j < 3U; ++j) dir[j] = normalized(dir[j], length);
    {
        const long zero[3] = {0L,0L,0L};
        if (!dms_d1_plane_distance(dir, zero, delta, &d)) return DMS_D1_CONTACT_UNSUPPORTED;
    }
    if (!dms_d1_add32(d, (long)radius, &limit)) return DMS_D1_CONTACT_UNSUPPORTED;
    if (limit < 0L) return DMS_D1_CONTACT_NONE;
    if (!difference(d, (long)radius, &limit)) return DMS_D1_CONTACT_UNSUPPORTED;
    if (limit > (long)length) return DMS_D1_CONTACT_NONE;
    endpoint = d < 0L || d > (long)length;
    for (j = 0U; j < 3U; ++j) {
        if (endpoint) closest[j] = vertices[3U*(d < 0L ? e : next)+j];
        else if (!dms_d1_mul_fixed32(dir[j], d, &step) ||
                 !dms_d1_add32(vertices[3U*e+j], step, &closest[j]))
            return DMS_D1_CONTACT_UNSUPPORTED;
        if (!difference(result.projected[j], closest[j], &delta[j]))
            return DMS_D1_CONTACT_UNSUPPORTED;
    }
    if (!contact_length(delta, &distance)) return DMS_D1_CONTACT_UNSUPPORTED;
    /* The ordinary engine path still computes the endpoint distance,
       but explicitly turns a vertex-only contact into no hit. */
    if (endpoint || distance > radius) return DMS_D1_CONTACT_NONE;
    *out = result;
    return DMS_D1_CONTACT_EDGE;
}

/* Determinant of the three raw columns. Each of the six terms has two
   fixed shifts, not one wide determinant. Preserve the source's
   accumulator order as well: + - - + + -. */
static int contact_determinant(const long w[3], const long u[3],
    const long c[3], long *out)
{
    static const unsigned int terms[6][3] = {
        {0U,1U,2U},{0U,2U,1U},{1U,0U,2U},
        {1U,2U,0U},{2U,0U,1U},{2U,1U,0U}
    };
    unsigned int i;
    long inner, term, sum = 0L;
    for (i = 0U; i < 6U; ++i) {
        if (!dms_d1_mul_fixed32(u[terms[i][1]], c[terms[i][2]], &inner) ||
            !dms_d1_mul_fixed32(w[terms[i][0]], inner, &term)) return 0;
        if (i == 1U || i == 2U || i == 5U) {
            if (!difference(sum, term, &sum)) return 0;
        } else if (!dms_d1_add32(sum, term, &sum)) return 0;
    }
    *out = sum;
    return 1;
}

/* Directions are the already rounded/normalized vectors (each component
   <= Q in magnitude). The unshifted cross components and the shifted
   cross length squared are therefore well within the limb domain.
   A zero *fixed* squared cross is not limited to exactly parallel lines. */
static DmsD1Contact closest_parameters(const long w[3], const long e[3],
    const long m[3], long parameters[2])
{
    long c[3], denom, d;
    unsigned int i, j, k;
    for (i = 0U; i < 3U; ++i) {
        j = (i+1U)%3U; k = (i+2U)%3U;
        c[i] = fixed(add(product(e[j],m[k]), negate(product(e[k],m[j]))));
    }
    denom = fixed(squared_length(c));
    if (!denom) return DMS_D1_CONTACT_INDETERMINATE;
    for (i = 0U; i < 2U; ++i) {
        if (!contact_determinant(w, i ? e : m, c, &d) || d == MIN32)
            return DMS_D1_CONTACT_UNSUPPORTED;
        /* Original oflow_check uses magnitude product >= 2^47 here,
           NOT a bound on the actual quotient. If it rejects, at least
           one parameter is unset in the historical caller. */
        if (multiply(magnitude(d), (unsigned long)denom).hi >= 32768UL)
            return DMS_D1_CONTACT_INDETERMINATE;
        if (!rational(d,(long)UNIT,denom,&parameters[i]))
            return DMS_D1_CONTACT_UNSUPPORTED;
    }
    /* Internal success marker only, not a classified contact. */
    return DMS_D1_CONTACT_EDGE;
}

static long clamp_parameter(long t, unsigned long length)
{
    if (t < 0L) return 0L;
    return (unsigned long)t > length ? (long)length : t;
}

static int contact_sample(const long origin[3], const long direction[3],
    long t, long point[3])
{
    unsigned int j;
    long step;
    for (j = 0U; j < 3U; ++j)
        if (!dms_d1_mul_fixed32(direction[j], t, &step) ||
            !dms_d1_add32(origin[j], step, &point[j])) return 0;
    return 1;
}

DmsD1Contact dms_d1_special_line_face(const long a[3], const long b[3],
    const long origin[3], const long normal[3], const long vertices[],
    unsigned int count, unsigned long radius, long out[3])
{
    DmsD1FaceContact fallback;
    DmsD1Contact status;
    const long *v0, *v1;
    long e[3], m[3], w[3], t[2] = {0L,0L}, x[3], y[3], gap[3], hit[3], limit, hit_t;
    unsigned long edge_len, move_len, dist;
    unsigned int j, mask, bit;
    if (!out) return DMS_D1_CONTACT_UNSUPPORTED;
    out[0] = out[1] = out[2] = 0L;
    if (!a || !b || !origin || !vertices || radius > (unsigned long)MAX32 ||
        (count != 3U && count != 4U)) return DMS_D1_CONTACT_UNSUPPORTED;
    for (j = 0U; j < 3U; ++j)
        if (!difference(b[j], a[j], &m[j])) return DMS_D1_CONTACT_UNSUPPORTED;
    /* Test the START center in the polygon projection, not its offset
       contact from the ordinary path. */
    if (!dms_d1_projected_edges(vertices,count,normal,a,&mask))
        return DMS_D1_CONTACT_UNSUPPORTED;
    if (!mask) {
        status = dms_d1_line_face(a,b,origin,normal,vertices,count,radius,&fallback);
        if (status > DMS_D1_CONTACT_NONE)
            for (j = 0U; j < 3U; ++j) out[j] = fallback.plane.point[j];
        return status;
    }
    for (bit = 0U; !(mask & (1U << bit)); ++bit) {}
    v0 = vertices+3U*bit; v1 = vertices+3U*((bit+1U)%count);
    for (j = 0U; j < 3U; ++j)
        if (!difference(v1[j],v0[j],&e[j]) || !difference(a[j],v0[j],&w[j]))
            return DMS_D1_CONTACT_UNSUPPORTED;
    if (!contact_length(e,&edge_len) || !contact_length(m,&move_len))
        return DMS_D1_CONTACT_UNSUPPORTED;
    for (j = 0U; j < 3U; ++j) {
        if (edge_len) e[j] = normalized(e[j],edge_len);
        if (move_len) m[j] = normalized(m[j],move_len);
    }
    status = closest_parameters(w,e,m,t);
    if (status != DMS_D1_CONTACT_EDGE) return status;
    if (t[1] < 0L) return DMS_D1_CONTACT_NONE;
    if (!dms_d1_add32((long)move_len,(long)radius,&limit))
        return DMS_D1_CONTACT_UNSUPPORTED;
    if (t[1] > limit) return DMS_D1_CONTACT_NONE;
    if (!contact_sample(v0,e,clamp_parameter(t[0],edge_len),x) ||
        !contact_sample(a,m,clamp_parameter(t[1],move_len),y))
        return DMS_D1_CONTACT_UNSUPPORTED;
    for (j = 0U; j < 3U; ++j)
        if (!difference(x[j],y[j],&gap[j])) return DMS_D1_CONTACT_UNSUPPORTED;
    if (!contact_length(gap,&dist) || radius > (unsigned long)MAX32/15UL)
        return DMS_D1_CONTACT_UNSUPPORTED;
    /* Original evaluates signed rad*15 BEFORE /20; equality is no hit. */
    if (dist >= (15UL*radius)/20UL) return DMS_D1_CONTACT_NONE;
    /* Use the UNCLAMPED move parameter, not the sampled position. A
       negative hit parameter is possible (and must not be clamped). */
    if (!difference(t[1],(long)radius,&hit_t) || !contact_sample(a,m,hit_t,hit))
        return DMS_D1_CONTACT_UNSUPPORTED;
    for (j = 0U; j < 3U; ++j) out[j] = hit[j];
    return DMS_D1_CONTACT_EDGE;
}

/* Keep the originally evaluated signed radius product, not an
   algebraically equivalent wide ratio that hides intermediate wrap. */
static int scale_radius(long size, DmsD1SphereScale scale, long *out)
{
    if (size < 0L || size > MAX32) return 0;
    switch (scale) {
        case DMS_D1_SPHERE_FULL: *out = size; return 1;
        case DMS_D1_SPHERE_HALF: *out = size/2L; return 1;
        case DMS_D1_SPHERE_THREE_QUARTERS:
            if (size > MAX32/3L) return 0;
            *out = (size*3L)/4L;
            return 1;
    }
    return 0;
}

int dms_d1_sphere_radius(long mover, DmsD1SphereScale mover_scale,
    long target, DmsD1SphereScale target_scale, long *radius)
{
    long a, b;
    if (!radius) return 0;
    *radius = 0L;
    return scale_radius(mover,mover_scale,&a) &&
           scale_radius(target,target_scale,&b) && dms_d1_add32(a,b,radius);
}

/* FVI vector sphere: separate the shifted squares from fix_sqrt.
   DOS fix_sqrt calls long_sqrt on a signed raw 16.16 input and shifts
   the nearest integer root LEFT by eight, not sqrt(n*65536). */
int dms_d1_vector_sphere(const long a[3], const long b[3],
    const long center[3], long radius, DmsD1SphereContact *out)
{
    const long zero[3] = {0L,0L,0L};
    DmsD1SphereContact result = {0L,{0L,0L,0L},0U};
    long d[3], w[3], point[3], gap[3], approach, range, rad2, dist2, diff, t;
    unsigned long length, distance, shorten;
    Wide n;
    unsigned int j;
    if (!out) return 0;
    *out = result;
    if (!a || !b || !center || radius < 0L || radius > MAX32) return 0;
    for (j = 0U; j < 3U; ++j)
        if (!difference(b[j],a[j],&d[j]) || !difference(center[j],a[j],&w[j]))
            return 0;
    if (!contact_length(d,&length)) return 0;
    if (!length) {
        if (!contact_length(w,&distance)) return 0;
        result.distance = distance < (unsigned long)radius ? (long)distance : 0L;
        for (j = 0U; j < 3U; ++j) result.point[j] = a[j];
        result.point_written = 1U;
        *out = result;
        return 1;
    }
    for (j = 0U; j < 3U; ++j) d[j] = normalized(d[j],length);
    if (!dms_d1_plane_distance(d,zero,w,&approach)) return 0;
    if (approach < 0L) return 1;
    if (!dms_d1_add32((long)length,radius,&range)) return 0;
    if (approach > range) return 1;
    if (!contact_sample(a,d,approach,point)) return 0;
    for (j = 0U; j < 3U; ++j)
        if (!difference(point[j],center[j],&gap[j])) return 0;
    if (!contact_length(gap,&distance)) return 0;
    if (distance >= (unsigned long)radius) return 1;
    if (!dms_d1_mul_fixed32((long)distance,(long)distance,&dist2) ||
        !dms_d1_mul_fixed32(radius,radius,&rad2) ||
        !difference(rad2,dist2,&diff) || diff < 0L) return 0;
    n.hi = 0UL; n.lo = (unsigned long)diff;
    shorten = nearest_root(n,46341UL)*256UL;
    if (!difference(approach,(long)shorten,&t)) return 0;
    result.point_written = 1U;
    if (t < 0L || (unsigned long)t > length) {
        result.distance = 1L;
        for (j = 0U; j < 3U; ++j) result.point[j] = a[j];
    } else {
        result.distance = t;
        if (!contact_sample(a,d,t,result.point)) return 0;
    }
    *out = result;
    return 1;
}
