#include "../core/dms_d1_normal.h"
#include <limits.h>
#include <stdio.h>

#define U 65536L
#define MAX32 2147483647L
#define MIN32 (-2147483647L - 1L)

static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static int equals(const long v[3], long x, long y, long z)
{
    return v[0] == x && v[1] == y && v[2] == z;
}

int main(void)
{
    long a[3] = {0L,0L,0L}, b[3] = {U,0L,0L}, c[3] = {0L,U,0L};
    long n[3], d;
    check(dms_d1_normal(a,b,c,n) && equals(n,0L,0L,U), "axis normal");
    check(dms_d1_normal(a,c,b,n) && equals(n,0L,0L,-U), "reverse winding");
    check(dms_d1_normal(a,b,b,n) && equals(n,0L,0L,0L), "zero edge");
    c[0] = 2L*U; c[1] = 0L;
    check(dms_d1_normal(a,b,c,n) && equals(n,0L,0L,0L), "collinear");
    b[0] = 16777216L; c[0] = 33554432L; c[1] = 1L;
    check(dms_d1_normal(a,b,c,n) && equals(n,0L,0L,0L), "positive perpendicular lost");
    c[1] = -1L;
    check(dms_d1_normal(a,b,c,n) && equals(n,0L,0L,-U), "negative perpendicular survives");
    b[0] = 1L; c[0] = 0L; c[1] = 1L;
    check(dms_d1_normal(a,b,c,n) && equals(n,0L,0L,U), "tiny edge upscaling");
    b[0] = MIN32;
    check(!dms_d1_normal(a,b,c,n) && equals(n,0L,0L,0L), "unsupported INT32_MIN edge");
    a[0] = MIN32; b[0] = MAX32;
    check(!dms_d1_normal(a,b,c,n) && equals(n,0L,0L,0L), "difference overflow");
    a[0] = 0L; b[0] = U; c[1] = U;
    check(dms_d1_normal(a,b,c,b) && equals(b,0L,0L,U), "aliased output");
    check(!dms_d1_normal(NULL,b,c,n) && equals(n,0L,0L,0L), "null input");
    check(!dms_d1_normal(a,b,c,NULL), "null output");
    n[0] = 1L; n[1] = n[2] = 0L; c[0] = -1L;
    check(dms_d1_plane_distance(n,a,c,&d) && d == -1L, "negative floor shift");
    c[0] = 1L;
    check(dms_d1_plane_distance(n,a,c,&d) && d == 0L, "positive floor shift");
    n[0] = n[1] = n[2] = U; c[0] = c[1] = c[2] = MAX32;
    check(dms_d1_plane_distance(n,a,c,&d) && d == MAX32, "positive saturation");
    c[0] = c[1] = c[2] = MIN32;
    check(dms_d1_plane_distance(n,a,c,&d) && d == -MAX32, "negative saturation");
    n[1] = n[2] = 0L;
    check(dms_d1_plane_distance(n,a,c,&d) && d == MIN32, "exact negative limit");
    n[0] = U+1L;
    check(!dms_d1_plane_distance(n,a,c,&d) && d == 0L, "normal component outside domain");
    n[0] = U; a[0] = MAX32;
    check(!dms_d1_plane_distance(n,a,c,&d) && d == 0L, "plane delta overflow");
    check(!dms_d1_plane_distance(n,a,c,NULL), "null plane output");
#if LONG_MAX > 2147483647L
    a[0] = 2147483648L;
    check(!dms_d1_normal(a,b,c,n), "reject wider host coordinate");
#endif
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
