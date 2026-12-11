#include "../core/dms_d1_spatial.h"
#include <stdio.h>

static int checks, failures;

static void point(unsigned char *p, unsigned long x, unsigned long y, unsigned long z)
{
    unsigned long v[3];
    unsigned int i, j;
    v[0] = x; v[1] = y; v[2] = z;
    for (i = 0U; i < 3U; ++i)
        for (j = 0U; j < 4U; ++j) p[4U*i+j] = (unsigned char)(v[i] >> (8U*j));
}

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

int main(void)
{
    unsigned char a[12], b[12], c[12];
    point(a, 0UL, 0UL, 0UL);
    point(b, 65536UL, 0UL, 0UL);
    point(c, 0UL, 65536UL, 0UL);
    check(!dms_d1_spatial_collinear(a,b,c), "right angle");
    check(!dms_d1_spatial_collinear(b,c,a), "permuted triangle");
    check(dms_d1_spatial_collinear(a,a,c), "coincident first two");
    check(dms_d1_spatial_collinear(a,b,a), "coincident first and third");
    check(dms_d1_spatial_collinear(a,b,b), "coincident last two");
    point(c, 131072UL, 0UL, 0UL);
    check(dms_d1_spatial_collinear(a,b,c), "positive scale");
    point(c, 0xffff0000UL, 0UL, 0UL);
    check(dms_d1_spatial_collinear(a,b,c), "opposite direction");
    point(b, 2UL, 0xfffffffcUL, 6UL);
    point(c, 3UL, 0xfffffffaUL, 9UL);
    check(dms_d1_spatial_collinear(a,b,c), "mixed signs and primitive ratio");
    point(c, 3UL, 6UL, 9UL);
    check(!dms_d1_spatial_collinear(a,b,c), "different axis sign");
    point(a, 0x80000000UL, 0x80000000UL, 0UL);
    point(b, 0x7fffffffUL, 0x7fffffffUL, 0UL);
    point(c, 0UL, 0UL, 0UL);
    check(dms_d1_spatial_collinear(a,b,c), "full signed range");
    point(c, 0x7ffffffeUL, 0x7ffffffdUL, 0UL);
    check(!dms_d1_spatial_collinear(a,b,c), "large nearly collinear");
    point(b, 0x7ffffffeUL, 0x7ffffffdUL, 0UL);
    point(c, 0x7ffffffdUL, 0x7ffffffcUL, 0UL);
    check(!dms_d1_spatial_collinear(a,b,c), "unit determinant despite large products");
    point(a, 0UL, 0UL, 0UL);
    point(b, 0UL, 0xffffffffUL, 0UL);
    point(c, 0UL, 1UL, 0UL);
    check(dms_d1_spatial_collinear(a,b,c), "leading zero axis and reversal");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
