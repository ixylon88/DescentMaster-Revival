#include "../core/dms_d1_point.h"
#include <stdio.h>

#define U 65536L
static int checks, failures;

static void check(int ok, const char *name)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", name); }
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
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
