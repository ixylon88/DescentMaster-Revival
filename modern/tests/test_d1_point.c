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

static void test_first_ordinary_contacts(void)
{
    unsigned int ids[8] = {0U,1U,2U,3U,4U,5U,6U,7U};
    long cube[24] = {0L,0L,U,U,0L,U,U,U,U,0L,U,U,
                     0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long a[3] = {U/2,U/2,U/2}, b[3] = {2L*U,U/2,U/2};
    DmsD1OrdinaryContacts r;
    DmsD1PointMasks start, end;
    check(dms_d1_point_masks(ids,cube,0U,a,U/4UL,&start) &&
        dms_d1_point_masks(ids,cube,0U,b,U/4UL,&end) && !start.face && end.face == 64U,
        "one ordinary destination face candidate");
    check(dms_d1_first_ordinary_contacts(ids,cube,0U,0U,a,b,U/4UL,
        start.face,end.face,&r) && r.tested == 64U && r.face == 64U && !r.edge,
        "initial ordinary face contact");
    check(dms_d1_first_ordinary_contacts(ids,cube,0U,8U,a,b,U/4UL,
        start.face,end.face,&r) && !r.tested && !r.face && !r.edge,
        "external child -2 matches initial entry sentinel");
    check(dms_d1_first_ordinary_contacts(ids,cube,8U,0U,a,b,U/4UL,
        start.face,end.face,&r) && r.face == 64U, "real child remains geometric candidate");
    check(dms_d1_first_ordinary_contacts(ids,cube,0U,0U,a,b,U/4UL,
        64U,64U,&r) && !r.tested, "start face bit belongs to special branch");
    check(!dms_d1_first_ordinary_contacts(ids,cube,0U,0U,a,b,U/4UL,
        0U,128U,&r) && !r.tested && !r.face && !r.edge, "invalid odd quad candidate");
    check(!dms_d1_first_ordinary_contacts(ids,cube,8U,8U,a,b,U/4UL,
        0U,64U,&r) && !r.tested, "incompatible child masks");
}

static void test_first_special_contacts(void)
{
    unsigned int ids[8] = {0U,1U,2U,3U,4U,5U,6U,7U};
    long cube[24] = {0L,0L,U,U,0L,U,U,U,U,0L,U,U,
                     0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long a[3] = {U/2,-1L,U/8}, b[3] = {U/2+U/5,-1L,U/8};
    DmsD1OrdinaryContacts r;
    check(dms_d1_first_special_contacts(ids,cube,0U,0U,a,b,U/4UL,
        256U,256U,&r) == DMS_D1_CONTACT_PROFILE_INDETERMINATE && !r.tested && !r.face && !r.edge,
        "overlap candidate parallel to selected bottom edge");
    check(dms_d1_first_special_contacts(ids,cube,0U,16U,a,b,U/4UL,
        256U,256U,&r) == DMS_D1_CONTACT_PROFILE_CHECKED && !r.tested,
        "special initial external side skipped");
    check(dms_d1_first_special_contacts(ids,cube,0U,0U,a,b,U/4UL,
        0U,256U,&r) == DMS_D1_CONTACT_PROFILE_CHECKED && !r.tested,
        "special requires both face bits");
    b[1] += U/5;
    check(dms_d1_first_special_contacts(ids,cube,0U,0U,a,b,U/4UL,
        256U,256U,&r) == DMS_D1_CONTACT_PROFILE_CHECKED && r.tested == 256U && r.edge == 256U && !r.face,
        "resolved special edge candidate");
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

static void test_box_faces(void)
{
    unsigned int ids[8] = {0U,1U,2U,3U,4U,5U,6U,7U};
    long cube[24] = {0L,0L,U,U,0L,U,U,U,U,0L,U,U,
                     0L,0L,0L,U,0L,0L,U,U,0L,0L,U,0L};
    long lo[3] = {U/2,U/2,U/2}, hi[3] = {U+234L,U/2,U/2};
    DmsD1FaceBounds b;
    check(dms_d1_box_faces(ids,cube,0U,lo,hi,16UL,&b) &&
        !b.possible && !b.certain, "box misses strict radius boundary");
    hi[0]++;
    check(dms_d1_box_faces(ids,cube,0U,lo,hi,16UL,&b) &&
        b.possible == 64U && !b.certain, "possible face but not certain");
    lo[0] = hi[0]; hi[0] += 20L;
    check(dms_d1_box_faces(ids,cube,0U,lo,hi,16UL,&b) &&
        b.possible == 64U && b.certain == 64U, "certain face only");
    check(dms_d1_box_faces(ids,cube,0U,lo,lo,16UL,&b) &&
        b.possible == 64U && b.certain == 64U, "singleton exact");
    lo[0] = U/2; hi[0] = U+1L;
    check(dms_d1_box_faces(ids,cube,0U,lo,hi,2147483647UL,&b) &&
        b.possible == 1365U && b.certain == 1365U, "dist-radius exactly MIN32");
    hi[0]++;
    check(!dms_d1_box_faces(ids,cube,0U,lo,hi,2147483647UL,&b) &&
        !b.possible && !b.certain, "one raw unit beyond radius subtraction");
    hi[0] = U/2-1L;
    check(!dms_d1_box_faces(ids,cube,0U,lo,hi,16UL,&b) &&
        !b.possible && !b.certain, "inverted box clears output");
    hi[0] = U/2;
    check(!dms_d1_box_faces(ids,cube,0U,lo,hi,0x80000000UL,&b) &&
        !b.possible && !b.certain, "invalid signed radius");
    check(!dms_d1_box_faces(ids,cube,0U,NULL,hi,1UL,&b) &&
        !b.possible && !b.certain, "null box corner");
    check(!dms_d1_box_faces(ids,cube,0U,lo,hi,1UL,NULL), "null box result");
    lo[0] = -2147483647L-1L;
    check(!dms_d1_box_faces(ids,cube,0U,lo,hi,0UL,&b) &&
        !b.possible && !b.certain, "box coordinate subtraction overflow");
}

/* Immutable abstract contacts, never game geometry. */
static DmsD1PortalNode portals[101];
static void portal_reset(unsigned int count)
{
    unsigned int i,j;
    for (i=0U;i<count;++i) {
        DmsD1PortalNode *n = &portals[i];
        n->face_mask = n->pass_mask = n->wall_mask = n->unknown_mask = 0U;
        n->center_mask = 1U;
        for (j=0U;j<6U;++j) n->children[j] = 65535U;
        for (j=0U;j<12U;++j) n->distance[j] = 0UL;
    }
}

static void portal_pass(unsigned int s, unsigned int f, unsigned int c)
{
    portals[s].children[f/2U] = (unsigned short)c;
    portals[s].face_mask |= 1U<<f;
    portals[s].pass_mask |= 1U<<f;
}

static void portal_wall(unsigned int s, unsigned int f, unsigned long distance)
{
    portals[s].face_mask |= 1U<<f;
    portals[s].wall_mask |= 1U<<f;
    portals[s].distance[f] = distance;
}

static void test_portal_audit(void)
{
    DmsD1PortalReport r;
    unsigned int i;
    portal_reset(3U);
    portals[0].center_mask = 0U;
    check(dms_d1_portal_audit(portals,3U,0U,&r)==DMS_D1_PORTAL_ENDPOINT &&
        r.endpoint==0U && r.entered==1U, "portal same segment");
    portals[0].center_mask = 1U;
    check(dms_d1_portal_audit(portals,3U,0U,&r)==DMS_D1_PORTAL_UNRESOLVED &&
        r.endpoint==65535U, "no wall not proof of endpoint");
    portal_pass(0U,0U,1U); portal_pass(1U,0U,0U);
    portal_pass(1U,2U,2U); portal_pass(2U,0U,0U);
    portals[2].center_mask = 0U;
    check(dms_d1_portal_audit(portals,3U,0U,&r)==DMS_D1_PORTAL_ENDPOINT &&
        r.endpoint==2U && r.entered==3U && r.entry_skips==1U &&
        r.visited_skips==1U, "portal cycle and back edge");
    portal_pass(0U,1U,1U);
    check(dms_d1_portal_audit(portals,3U,0U,&r)==DMS_D1_PORTAL_ENDPOINT &&
        r.visited_skips==2U, "second triangle same child already visited");
    portal_wall(2U,2U,10UL); portal_wall(0U,2U,10UL);
    check(dms_d1_portal_audit(portals,3U,0U,&r)==DMS_D1_PORTAL_WALL &&
        r.wall_segment==2U && r.nearest==10UL, "strict equal distance keeps earlier DFS wall");
    portal_wall(0U,2U,9UL);
    check(dms_d1_portal_audit(portals,3U,0U,&r)==DMS_D1_PORTAL_WALL &&
        r.wall_segment==0U && r.wall_face==2U && r.nearest==9UL, "global nearest distance");
    portal_reset(2U);
    portals[0].children[0] = 65534U;
    portal_wall(0U,0U,1UL);
    portal_pass(0U,2U,1U);
    portals[1].children[0] = 65534U;
    portal_wall(1U,0U,2UL);
    check(dms_d1_portal_audit(portals,2U,0U,&r)==DMS_D1_PORTAL_WALL &&
        r.wall_segment==1U && r.entry_skips==1U, "root external sentinel skipped, child external not skipped");
    portal_reset(1U);
    portal_wall(0U,0U,2147483647UL);
    check(dms_d1_portal_audit(portals,1U,0U,&r)==DMS_D1_PORTAL_UNRESOLVED &&
        r.wall_segment==65535U, "maximum distance does not beat initial best");
    portals[0].face_mask |= 2U; portals[0].unknown_mask = 2U;
    check(dms_d1_portal_audit(portals,1U,0U,&r)==DMS_D1_PORTAL_UNKNOWN &&
        r.stop_segment==0U && r.stop_face==1U, "unknown contact not clear");
    portal_reset(101U);
    for (i=0U;i<100U;++i) portal_pass(i,0U,i+1U);
    portal_pass(0U,2U,100U);
    check(dms_d1_portal_audit(portals,101U,0U,&r)==DMS_D1_PORTAL_LIMIT &&
        r.discovered==100U && r.entered==99U && r.stop_segment==98U,
        "global stop before 100th segment entry");
    portal_reset(99U);
    for (i=0U;i<98U;++i) portal_pass(i,0U,i+1U);
    portals[98].center_mask=0U;
    check(dms_d1_portal_audit(portals,99U,0U,&r)==DMS_D1_PORTAL_ENDPOINT &&
        r.endpoint==98U && r.entered==99U, "99 complete segment entries");
    portal_reset(2U);
    portal_pass(0U,0U,1U); portals[1].face_mask=4096U;
    check(dms_d1_portal_audit(portals,2U,0U,&r)==DMS_D1_PORTAL_INVALID &&
        !r.entered && r.wall_segment==65535U, "invalid reached node clears report");
    portal_reset(1U);
    portal_pass(0U,0U,65535U);
    check(dms_d1_portal_audit(portals,1U,0U,&r)==DMS_D1_PORTAL_INVALID,
        "cannot pass boundary sentinel");
    check(dms_d1_portal_audit(NULL,1U,0U,&r)==DMS_D1_PORTAL_INVALID,
        "null node table");
    check(dms_d1_portal_audit(portals,1U,0U,NULL)==DMS_D1_PORTAL_INVALID,
        "null audit report");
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
    test_first_ordinary_contacts();
    test_first_special_contacts();
    test_visibility_masks();
    test_box_faces();
    test_lookup();
    test_portal_audit();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
