#include "../core/dms_d1_ai.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", label);
    }
}

static void put16(unsigned char *p, unsigned int n)
{
    p[0] = (unsigned char)(n & 255U);
    p[1] = (unsigned char)(n >> 8);
}

int main(void)
{
    DmsD1AiReferences refs;
    unsigned char obj[264], local[DMS_D1_AI_LOCAL_BYTES], point[DMS_D1_AI_POINT_BYTES];
    memset(&refs, 0, sizeof(refs));
    memset(obj, 0, sizeof(obj));
    memset(local, 255, sizeof(local));
    memset(point, 255, sizeof(point));
    obj[4] = 255U; obj[10] = 1U;
    check(dms_d1_ai_object(&refs, 0U, obj), "unused object ignored");
    check(dms_d1_ai_local(&refs, 0U, local), "unused local state ignored");
    obj[4] = 2U; obj[10] = 9U;
    check(dms_d1_ai_object(&refs, 1U, obj), "non-AI union ignored");
    obj[10] = 1U; obj[158] = 0x80U;
    put16(obj + 172U, 65535U); put16(obj + 174U, 65535U);
    check(dms_d1_ai_object(&refs, 2U, obj), "no-path sentinel ignores stale length");
    local[0] = 0U;
    local[3] = 8U;
    check(!dms_d1_ai_local(&refs, 2U, local), "invalid active mode");
    local[3] = 7U;
    check(dms_d1_ai_local(&refs, 2U, local), "maximum active mode");
    local[0] = 4U;
    check(dms_d1_ai_local(&refs, 2U, local), "maximum awareness");
    local[0] = 5U;
    check(!dms_d1_ai_local(&refs, 2U, local), "awareness event out of range");
    local[0] = 255U;
    check(!dms_d1_ai_local(&refs, 2U, local), "negative awareness");
    check(dms_d1_ai_local(&refs, 0U, local), "unused local awareness ignored");
    local[0] = 0U;
    obj[159] = 9U; obj[160] = 6U; obj[161] = 6U;
    check(dms_d1_ai_object(&refs, 2U, obj), "physical gun and transition index boundaries");
    obj[159] = 10U;
    check(!dms_d1_ai_object(&refs, 2U, obj), "gun outside local arrays");
    obj[159] = 255U;
    check(!dms_d1_ai_object(&refs, 2U, obj), "negative gun");
    obj[159] = 0U; obj[160] = 7U;
    check(!dms_d1_ai_object(&refs, 2U, obj), "AIS_ERR_ current index");
    obj[160] = 255U;
    check(!dms_d1_ai_object(&refs, 2U, obj), "negative current state");
    obj[160] = 0U; obj[161] = 7U;
    check(!dms_d1_ai_object(&refs, 2U, obj), "AIS_ERR_ goal index");
    obj[161] = 255U;
    check(!dms_d1_ai_object(&refs, 2U, obj), "negative goal state");
    obj[4] = 255U; obj[159] = obj[160] = 255U;
    check(dms_d1_ai_object(&refs, 0U, obj), "unused AI indices ignored");
    obj[4] = 2U; obj[10] = 9U;
    check(dms_d1_ai_object(&refs, 1U, obj), "non-AI indices ignored");
    obj[10] = 1U; obj[159] = obj[160] = obj[161] = 0U;
    check(dms_d1_ai_point(&refs, 2499U, point, 3U), "unreferenced pool point ignored");
    obj[158] = 0x86U;
    check(!dms_d1_ai_object(&refs, 3U, obj), "invalid behavior");
    obj[158] = 0x85U; obj[162] = 1U;
    put16(obj + 172U, 2498U); put16(obj + 174U, 2U); put16(obj + 176U, 1U);
    check(dms_d1_ai_object(&refs, 349U, obj), "path ending at exact pool boundary");
    check(!dms_d1_ai_point(&refs, 2498U, point, 3U), "negative referenced segment");
    memset(point, 0, sizeof(point)); put16(point, 2U);
    check(dms_d1_ai_point(&refs, 2498U, point, 3U), "valid referenced segment");
    put16(point, 3U);
    check(!dms_d1_ai_point(&refs, 2499U, point, 3U), "segment one past end");
    put16(point, 0U); point[2] = 1U;
    check(!dms_d1_ai_point(&refs, 2499U, point, 3U), "high segment bits rejected");
    check(dms_d1_ai_point(&refs, 2497U, point, 3U), "neighbor outside path ignored");
    put16(obj + 174U, 3U);
    check(!dms_d1_ai_object(&refs, 4U, obj), "path extends beyond pool");
    put16(obj + 172U, 2500U); put16(obj + 174U, 1U);
    check(!dms_d1_ai_object(&refs, 4U, obj), "path start one past pool");
    put16(obj + 172U, 65534U);
    check(!dms_d1_ai_object(&refs, 4U, obj), "negative non-sentinel start");
    put16(obj + 172U, 0U); put16(obj + 174U, 2U); put16(obj + 176U, 2U);
    check(!dms_d1_ai_object(&refs, 4U, obj), "path cursor one past end");
    put16(obj + 176U, 0U); obj[162] = 0U;
    check(!dms_d1_ai_object(&refs, 4U, obj), "invalid path direction");
    obj[162] = 255U;
    check(dms_d1_ai_object(&refs, 4U, obj), "reverse path accepted");
    put16(obj + 174U, 0U); obj[162] = 0U;
    check(dms_d1_ai_object(&refs, 5U, obj), "zero-length path ignored");
    check(!dms_d1_ai_object(&refs, 350U, obj), "object index outside table");
    check(!dms_d1_ai_local(&refs, 350U, local), "local index outside table");
    check(!dms_d1_ai_point(&refs, 2500U, point, 3U), "point index outside table");
    check(!dms_d1_ai_point(&refs, 0U, point, 0U), "missing level context");
    check(!dms_d1_ai_step_required(&refs, 0U), "first point has no predecessor");
    check(dms_d1_ai_step_required(&refs, 1U), "reverse path requires step");
    check(!dms_d1_ai_step_required(&refs, 2498U), "path start has no predecessor");
    check(dms_d1_ai_step_required(&refs, 2499U), "final pool step");
    check(!dms_d1_ai_step_required(&refs, 2500U), "step outside pool");
    obj[162] = 1U;
    put16(obj + 172U, 2U); put16(obj + 174U, 2U);
    check(dms_d1_ai_object(&refs, 6U, obj), "adjacent independent path");
    check(!dms_d1_ai_step_required(&refs, 2U), "no edge between separate paths");
    check(dms_d1_ai_step_required(&refs, 3U), "second path step");
    put16(obj + 172U, 1U);
    check(dms_d1_ai_object(&refs, 7U, obj), "overlapping range");
    check(dms_d1_ai_step_required(&refs, 2U), "edge required by overlapping path");
    put16(obj + 172U, 20U); put16(obj + 174U, 1U);
    check(dms_d1_ai_object(&refs, 8U, obj), "single point path");
    check(!dms_d1_ai_step_required(&refs, 20U), "single point has no edge");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
