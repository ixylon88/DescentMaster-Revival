#include "../core/dms_d1_point.h"
#include <stdio.h>

#define U 65536L
static int checks, failures;

static void check(int ok, const char *name)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", name); }
}

/* A bounded deterministic query stub, independent of geometric arithmetic. */
typedef struct LookupFixture {
    unsigned int calls, order[900], accepted, failed, invalid_mask;
} LookupFixture;

static int lookup_query(void *context, unsigned int segment,
    const long point[3], unsigned int *mask)
{
    LookupFixture *f = (LookupFixture *)context;
    if (!point || f->calls >= 900U) return 0;
    f->order[f->calls++] = segment;
    if (segment == f->failed) return 0;
    *mask = segment == f->invalid_mask ? 64U : segment == f->accepted ? 0U : 8U;
    return 1;
}

static void test_lookup(void)
{
    static LookupFixture f;
    unsigned short children[6] = {65535U, 3U, 3U, 65534U, 1U, 65535U};
    long point[3] = {0L, 0L, 0L};
    unsigned int mask, found, i;
    f.failed = f.invalid_mask = DMS_D1_POINT_NO_SEGMENT;
    f.calls = 0U; f.accepted = 2U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_DECLARED && !mask && found == 2U &&
        f.calls == 1U, "declared fast path");
    f.calls = 0U; f.accepted = 3U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_ALTERNATIVE && mask == 8U &&
        found == 3U && f.calls == 2U, "direct neighbor first");
    f.calls = 0U; f.accepted = 0U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_ALTERNATIVE && found == 0U &&
        f.calls == 4U && f.order[0] == 2U && f.order[1] == 3U &&
        f.order[2] == 1U && f.order[3] == 0U, "skip duplicate neighbors");
    f.calls = 0U; f.accepted = DMS_D1_POINT_NO_SEGMENT;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_NOT_FOUND && mask == 8U &&
        found == DMS_D1_POINT_NO_SEGMENT && f.calls == 5U && f.order[4] == 4U,
        "no candidate only after complete scan");
    f.calls = 0U; f.failed = 3U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !mask &&
        found == DMS_D1_POINT_NO_SEGMENT && f.calls == 2U, "neighbor failure is not no match");
    f.calls = 0U; f.failed = 4U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !mask &&
        found == DMS_D1_POINT_NO_SEGMENT && f.calls == 5U, "late failure clears result");
    f.calls = 0U; f.failed = DMS_D1_POINT_NO_SEGMENT; f.invalid_mask = 2U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !mask &&
        found == DMS_D1_POINT_NO_SEGMENT, "invalid query mask");
    f.invalid_mask = DMS_D1_POINT_NO_SEGMENT;
    children[1] = 5U;
    f.calls = 0U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !f.calls, "invalid child");
    children[1] = 2U;
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !f.calls, "self child");
    check(dms_d1_locate_point(901U, 2U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !f.calls, "segment limit");
    check(dms_d1_locate_point(5U, 5U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_FAILED && !f.calls, "invalid declared segment");
    check(dms_d1_locate_point(5U, 2U, children, point, lookup_query, &f,
        &mask, &mask) == DMS_D1_POINT_FAILED && !f.calls, "aliased outputs");
    for (i = 0U; i < 6U; ++i) children[i] = 65535U;
    f.calls = 0U; f.accepted = 899U;
    check(dms_d1_locate_point(900U, 0U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_ALTERNATIVE && found == 899U &&
        f.calls == 900U, "maximum bounded scan");
    f.calls = 0U; f.accepted = DMS_D1_POINT_NO_SEGMENT;
    check(dms_d1_locate_point(900U, 0U, children, point, lookup_query, &f,
        &mask, &found) == DMS_D1_POINT_NOT_FOUND && f.calls == 900U &&
        found == DMS_D1_POINT_NO_SEGMENT, "maximum no-match scan");
}

static void test_visibility_masks(void)
{
    unsigned int ids[8] = {0U,1U,2U,3U,4U,5U,6U,7U};
    long cube[24] = {0L,0L,U,U,0L,U,U,U,U,0L,U,U,
                     0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long face[12] = {0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long q[3] = {U/2,U/2,U/2};
    DmsD1PointMasks m;
    check(dms_d1_point_masks(ids,cube,0U,q,16UL,&m) &&
        !m.face && !m.side && !m.center, "radius 16 cube center");
    q[0] = U+234L;
    check(dms_d1_point_masks(ids,cube,0U,q,16UL,&m) &&
        !m.face && !m.side && !m.center, "strict radius boundary -234");
    q[0] = U+235L;
    check(dms_d1_point_masks(ids,cube,0U,q,16UL,&m) &&
        m.face == 64U && m.side == 8U && !m.center, "-235 sphere only");
    q[0] = U+250L;
    check(dms_d1_point_masks(ids,cube,0U,q,16UL,&m) &&
        m.face == 64U && m.side == 8U && !m.center, "-250 center accepted");
    q[0] = U+251L; q[1] = -235L;
    check(dms_d1_point_masks(ids,cube,0U,q,16UL,&m) &&
        m.face == 80U && m.side == 12U && m.center == 8U,
        "face bits per side, sphere vs center");
    check(dms_d1_point_masks(ids,cube,0U,q,0UL,&m) &&
        m.face == 64U && m.side == m.center && m.center == 8U, "radius zero");
    face[11] = U/2; q[0] = U/4; q[1] = 3L*U/4; q[2] = U/8;
    check(dms_d1_side_masks(ids,face,1,q,16UL,&m) &&
        (m.face == 1U || m.face == 2U) && m.side == 1U && m.center == 1U,
        "fold either: one face enough");
    face[11] = -U/2; q[2] = -U/8;
    check(dms_d1_side_masks(ids,face,1,q,16UL,&m) &&
        (m.face == 1U || m.face == 2U) && !m.side && !m.center,
        "fold both: face bit set while center and side pass");
    q[2] = -U;
    check(dms_d1_side_masks(ids,face,1,q,16UL,&m) &&
        m.face == 3U && m.side == 1U && m.center == 1U, "both faces fail");
    check(!dms_d1_point_masks(ids,cube,0U,q,0x80000000UL,&m) &&
        !m.face && !m.side && !m.center,"signed radius limit");
    q[0] = U/2; q[1] = U/2; q[2] = -U;
    face[11] = 0L;
    check(!dms_d1_side_masks(ids,face,1,q,2147483647UL,&m) &&
        !m.face && !m.side && !m.center, "radius subtraction underflow");
    check(!dms_d1_point_masks(ids,cube,0U,q,16UL,NULL),"null mask");
    check(!dms_d1_point_masks(ids,cube,64U,q,16UL,&m) &&
        !m.face && !m.side && !m.center,"invalid topology mask");
}

int main(void)
{
    unsigned int ids[8] = {0U,1U,2U,3U,4U,5U,6U,7U};
    long cube[24] = {0L,0L,U,U,0L,U,U,U,U,0L,U,U,
                     0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long face[12] = {0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long q[3] = {U/2,U/2,U/2};
    unsigned int mask;
    check(dms_d1_point_mask(ids,cube,0U,q,&mask) && mask == 0U, "cube center");
    q[0] = U+250L;
    check(dms_d1_point_mask(ids,cube,63U,q,&mask) && mask == 0U, "boundary -250 accepted");
    q[0] = U+251L;
    check(dms_d1_point_mask(ids,cube,0U,q,&mask) && mask == 8U, "boundary -251 outside");
    q[1] = -251L;
    check(dms_d1_point_mask(ids,cube,0U,q,&mask) && mask == 12U, "two outside sides");
    q[0] = 0L; q[1] = 0L; q[2] = 0L;
    check(dms_d1_point_mask(ids,cube,0U,q,&mask) && mask == 0U, "cube corner");
    face[11] = U/2; q[0] = U/4; q[1] = 3L*U/4; q[2] = U/8;
    check(dms_d1_side_point(ids,face,1,q,&mask) && mask == 1U, "positive fold: one failed plane rejects");
    face[11] = -U/2; q[2] = -U/8;
    check(dms_d1_side_point(ids,face,1,q,&mask) && mask == 0U, "negative fold: one failed plane accepted");
    q[2] = -U;
    check(dms_d1_side_point(ids,face,1,q,&mask) && mask == 1U, "negative fold: both failed reject");
    q[2] = U;
    check(dms_d1_side_point(ids,face,1,q,&mask) && mask == 0U, "both planes accepted");
    check(!dms_d1_point_mask(ids,cube,64U,q,&mask) && mask == 0U, "invalid internal mask");
    check(!dms_d1_point_mask(NULL,cube,0U,q,&mask), "null IDs");
    check(!dms_d1_point_mask(ids,NULL,0U,q,&mask), "null coordinates");
    check(!dms_d1_point_mask(ids,cube,0U,NULL,&mask), "null point");
    check(!dms_d1_point_mask(ids,cube,0U,q,NULL), "null output");
    ids[7] = ids[0];
    check(!dms_d1_point_mask(ids,cube,0U,q,&mask), "duplicate opposite IDs");
    ids[7] = 3600U;
    check(!dms_d1_point_mask(ids,cube,0U,q,&mask), "invalid ID");
    ids[7] = 7U;
    q[0] = -2147483647L-1L;
    check(!dms_d1_point_mask(ids,cube,0U,q,&mask) && mask == 0U, "unrepresentable distance");
    test_visibility_masks();
    test_lookup();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
