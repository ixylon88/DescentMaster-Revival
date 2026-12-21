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

static void intersections(void)
{
    long a[3] = {0L,0L,1L}, b[3] = {200000L,0L,-2L};
    long q[3] = {0L,0L,0L}, n[3] = {0L,0L,U};
    long verts[12] = {0L,0L,0L, U,0L,0L, U,U,0L, 0L,U,0L};
    DmsD1PlaneIntersection hit;
    unsigned int mask;
    check(dms_d1_plane_intersection(a,b,q,n,0UL,&hit) == DMS_D1_INTERSECTION_POINT &&
        hit.fraction == 21845L && equals(hit.point,66666L,0L,0L),
        "rational point avoids rounded parameter loss");
    check(dms_d1_plane_intersection(b,a,q,n,0UL,&hit) == DMS_D1_INTERSECTION_POINT &&
        hit.fraction == 43690L && equals(hit.point,66667L,0L,0L),
        "reversing line may shift one raw coordinate");
    b[2] = 1L;
    check(dms_d1_plane_intersection(a,b,q,n,0UL,&hit) == DMS_D1_INTERSECTION_NONE &&
        !hit.fraction && equals(hit.point,0L,0L,0L), "parallel");
    b[2] = 2L;
    check(dms_d1_plane_intersection(a,b,q,n,0UL,&hit) == DMS_D1_INTERSECTION_POINT &&
        hit.fraction == -U && equals(hit.point,-200000L,0L,0L), "negative fraction allowed");
    a[2] = 2L; b[2] = 1L;
    check(dms_d1_plane_intersection(a,b,q,n,0UL,&hit) == DMS_D1_INTERSECTION_NONE,
        "fraction greater than one");
    a[2] = U; b[2] = -U;
    check(dms_d1_plane_intersection(a,b,q,n,16UL,&hit) == DMS_D1_INTERSECTION_POINT &&
        hit.point[2] == 16L, "radius-offset plane");
    a[2] = 32768L; b[2] = 32769L;
    check(dms_d1_plane_intersection(a,b,q,n,0UL,&hit) == DMS_D1_INTERSECTION_NONE,
        "conservative 32768 ratio guard");
    a[0] = MIN32; b[0] = MAX32;
    check(dms_d1_plane_intersection(a,b,q,n,0UL,&hit) == DMS_D1_INTERSECTION_UNSUPPORTED &&
        !hit.fraction && equals(hit.point,0L,0L,0L), "coordinate delta overflow");
    a[0] = a[1] = U/2L; a[2] = 0L;
    check(dms_d1_projected_edges(verts,4U,n,a,&mask) && mask == 0U, "quad center");
    a[1] = -1L;
    check(dms_d1_projected_edges(verts,4U,n,a,&mask) && mask == 1U, "quad outside bottom");
    a[1] = 0L;
    check(dms_d1_projected_edges(verts,4U,n,a,&mask) && mask == 0U, "edge accepted");
    a[0] = a[1] = U;
    check(dms_d1_projected_edges(verts,4U,n,a,&mask) && mask == 0U, "vertex accepted");
    check(!dms_d1_projected_edges(verts,2U,n,a,&mask) && !mask, "unsupported face count");
    verts[3] = MAX32; a[1] = MAX32;
    check(!dms_d1_projected_edges(verts,4U,n,a,&mask) && !mask, "edge product overflow");
    n[2] = 0L;
    check(!dms_d1_projected_edges(verts,4U,n,a,&mask) && !mask, "zero normal refused");
}

static void ordinary_contacts(void)
{
    long a[3] = {U/2,U/2,U}, b[3] = {U/2,U/2,-U};
    long q[3] = {0L,0L,0L}, n[3] = {0L,0L,U};
    long v[12] = {0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    unsigned long r = (unsigned long)U/4UL;
    DmsD1FaceContact c;
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_FACE &&
        equals(c.plane.point,U/2,U/2,U/4) && equals(c.projected,U/2,U/2,0L) &&
        !c.edge_mask, "finite radius center and projected face contact");
    a[1] = b[1] = -U/4;
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_EDGE &&
        c.edge_mask == 1U && c.projected[1] == -U/4, "inclusive edge radius");
    --a[1]; --b[1];
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_NONE &&
        !c.edge_mask && equals(c.plane.point,0L,0L,0L), "one raw unit beyond edge");
    a[0] = b[0] = -1L; a[1] = b[1] = -1L;
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_NONE,
        "vertex-only contact deliberately ignored");
    a[0] = b[0] = 0L; a[1] = b[1] = -U/4;
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_EDGE,
        "exact edge endpoint projection counts as edge");
    a[0] = b[0] = U/2; a[1] = b[1] = U/2;
    n[0] = 1L; n[2] = U-1L;
    check(dms_d1_line_face(a,b,q,n,v,4U,1UL,&c) == DMS_D1_CONTACT_FACE &&
        c.projected[0] == c.plane.point[0]-1L, "offset projection uses signed floor");
    n[0] = 0L; n[2] = U;
    b[2] = a[2];
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_NONE &&
        !c.plane.fraction && !c.edge_mask, "parallel plane is ordinary no hit");
    b[2] = -U; a[0] = b[0] = q[0] = MIN32; n[0] = 1L;
    check(dms_d1_line_face(a,b,q,n,v,4U,1UL,&c) == DMS_D1_CONTACT_UNSUPPORTED &&
        equals(c.projected,0L,0L,0L) && !c.edge_mask, "signed projection overflow");
    a[0] = b[0] = U/2; q[0] = n[0] = 0L; a[1] = b[1] = -100L*U;
    v[3] = 500L*U;
    check(dms_d1_line_face(a,b,q,n,v,4U,r,&c) == DMS_D1_CONTACT_UNSUPPORTED,
        "large projected edge product must not wrap");
    check(dms_d1_line_face(a,b,q,n,v,2U,r,&c) == DMS_D1_CONTACT_UNSUPPORTED &&
        dms_d1_line_face(a,b,q,n,v,4U,r,NULL) == DMS_D1_CONTACT_UNSUPPORTED,
        "invalid contact arguments");
}

static void special_contacts(void)
{
    long a[3] = {U/2,-U/4,24575L}, b[3] = {U/2,U/4,24575L};
    long q[3] = {0L,0L,0L}, n[3] = {0L,0L,U};
    long v[12] = {0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L}, hit[3];
    long tiny[9] = {0L,0L,0L,1L,1L,0L,0L,2L,0L};
    check(dms_d1_special_line_face(a,b,q,n,v,4U,U/2UL,hit) == DMS_D1_CONTACT_EDGE &&
        equals(hit,U/2,-U/2,24575L), "strict radius threshold minus one; backward contact");
    ++a[2]; ++b[2];
    check(dms_d1_special_line_face(a,b,q,n,v,4U,U/2UL,hit) == DMS_D1_CONTACT_NONE &&
        equals(hit,0L,0L,0L), "exact special tolerance is not a hit");
    ++a[2]; ++b[2];
    check(dms_d1_special_line_face(a,b,q,n,v,4U,U/2UL,hit) == DMS_D1_CONTACT_NONE,
        "special tolerance plus one");
    b[0] = a[0]+U; b[1] = a[1];
    check(dms_d1_special_line_face(a,b,q,n,v,4U,U/2UL,hit) == DMS_D1_CONTACT_INDETERMINATE &&
        equals(hit,0L,0L,0L), "parallel lines leave parameters unset");
    ++b[1];
    check(dms_d1_special_line_face(a,b,q,n,v,4U,U/2UL,hit) == DMS_D1_CONTACT_INDETERMINATE,
        "nonzero cross rounds to zero squared cross");
    a[2] = b[2] = 1L; b[0] = a[0]; b[1] = U/4;
    check(dms_d1_special_line_face(a,b,q,n,v,4U,MAX32/15UL,hit) == DMS_D1_CONTACT_EDGE,
        "signed tolerance product endpoint");
    check(dms_d1_special_line_face(a,b,q,n,v,4U,MAX32/15UL+1UL,hit) == DMS_D1_CONTACT_UNSUPPORTED &&
        equals(hit,0L,0L,0L), "signed tolerance product overflow");
    b[1] = -U/2;
    check(dms_d1_special_line_face(a,b,q,n,v,4U,MAX32,hit) == DMS_D1_CONTACT_NONE,
        "negative approach short circuits range and radius product");
    a[1] = -U/2; b[1] = -U/4; a[2] = b[2] = 0L;
    check(dms_d1_special_line_face(a,b,q,n,v,4U,3UL*U/8UL,hit) == DMS_D1_CONTACT_EDGE &&
        equals(hit,U/2,-3L*U/8L,0L), "clamped sample but unclamped hit parameter");
    a[1] = b[1] = U/2; a[2] = U; b[2] = -U;
    check(dms_d1_special_line_face(a,b,q,n,v,4U,U/2UL,hit) == DMS_D1_CONTACT_FACE &&
        equals(hit,U/2,U/2,U/2), "inside start uses ordinary fallback");
    a[0] = 0L; a[1] = -500000000L; a[2] = b[2] = 1L; b[0] = 1L; b[1] = a[1]-1L;
    check(dms_d1_special_line_face(a,b,q,n,tiny,3U,0UL,hit) == DMS_D1_CONTACT_INDETERMINATE,
        "first historical determinant guard");
    a[0] = 400000000L; a[1] = -400000000L; b[0] = a[0]+1L; b[1] = a[1]-1L;
    check(dms_d1_special_line_face(a,b,q,n,tiny,3U,0UL,hit) == DMS_D1_CONTACT_INDETERMINATE,
        "second historical determinant guard");
}

static void orientation_bounds(void)
{
    unsigned long b[3] = {2147483647UL,0UL,0UL};
    long a[9] = {U,0L,0L,0L,U,0L,0L,0L,U};
    check(dms_d1_length_bound(b), "exact signed root endpoint");
    b[1] = 1UL;
    check(!dms_d1_length_bound(b), "one square beyond signed root envelope");
    b[0]--;
    check(dms_d1_length_bound(b), "one below endpoint with second component");
    b[1] = b[2] = 2147483647UL;
    check(!dms_d1_length_bound(b), "three large squares without limb wrap");
    b[0] = 2147483648UL; b[1] = b[2] = 0UL;
    check(!dms_d1_length_bound(b) && !dms_d1_length_bound(NULL), "component and null bounds");
    b[0] = 0UL;
    check(dms_d1_length_bound(b), "zero magnitude is arithmetic not direction");
    check(dms_d1_basis_conditioned(a), "identity conditioned");
    a[3] = U/8L;
    check(dms_d1_basis_conditioned(a), "positive exact Gram off-diagonal");
    ++a[3];
    check(!dms_d1_basis_conditioned(a), "positive adjacent Gram off-diagonal");
    a[3] = -U/8L;
    check(dms_d1_basis_conditioned(a), "negative exact Gram off-diagonal");
    --a[3];
    check(!dms_d1_basis_conditioned(a), "negative adjacent Gram off-diagonal");
    a[0] = a[1] = U/2L; a[3] = -U/2L; a[4] = U/2L;
    check(dms_d1_basis_conditioned(a), "exact diagonal lower bound");
    --a[0];
    check(!dms_d1_basis_conditioned(a), "diagonal below lower bound");
    a[0] = 2L*U; a[1] = a[3] = 0L; a[4] = U;
    check(dms_d1_basis_conditioned(a), "component certificate boundary");
    ++a[0];
    check(!dms_d1_basis_conditioned(a) && !dms_d1_basis_conditioned(NULL), "component and null certificate");
}

int main(void)
{
    long a[3] = {0L,0L,0L}, b[3] = {U,0L,0L}, c[3] = {0L,U,0L};
    long n[3], d;
    check(dms_d1_add32(MAX32-1L,1L,&d) && d == MAX32, "add signed upper endpoint");
    check(dms_d1_add32(MIN32+1L,-1L,&d) && d == MIN32, "add signed lower endpoint");
    check(!dms_d1_add32(MAX32,1L,&d) && d == MIN32, "add positive overflow preserves output");
    check(!dms_d1_add32(MIN32,-1L,&d), "add negative overflow");
    check(dms_d1_mul_fixed32(-1L,1L,&d) && d == -1L, "fixed negative floor");
    check(dms_d1_mul_fixed32(1L,1L,&d) && d == 0L, "fixed positive floor");
    check(dms_d1_mul_fixed32(MIN32,U,&d) && d == MIN32, "fixed negative endpoint");
    check(dms_d1_mul_fixed32(MAX32,U,&d) && d == MAX32, "fixed positive endpoint");
    check(!dms_d1_mul_fixed32(MIN32,-U,&d) && d == MAX32, "fixed overflow preserves output");
    check(!dms_d1_mul_fixed32(MAX32,U+1L,&d), "fixed positive overflow");
    check(!dms_d1_add32(0L,0L,NULL) && !dms_d1_mul_fixed32(0L,0L,NULL), "null arithmetic output");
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
    intersections();
    ordinary_contacts();
    special_contacts();
    orientation_bounds();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
