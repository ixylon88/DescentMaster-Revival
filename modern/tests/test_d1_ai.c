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

static void proof_tests(void)
{
    DmsD1AiPathProof proof;
    unsigned char obj[264] = {0};
    long points[24] = {0}, a[3] = {17L,-17L,31L}, c[3] = {0}, result[3];
    unsigned int j;
    points[0] = -1L; points[1] = 7L;
    check(dms_d1_ai_center(points, 4U, result) &&
        result[0] == -1L && result[1] == 1L, "center floors negative raw values");
    check(dms_d1_ai_center(points, 8U, result) &&
        result[0] == -1L && result[1] == 0L, "eight-point center");
    points[0] = 2147483647L; points[3] = 1L;
    check(!dms_d1_ai_center(points, 4U, result), "positive intermediate overflow");
    points[0] = -2147483647L-1L; points[3] = -1L;
    check(!dms_d1_ai_center(points, 4U, result), "negative intermediate overflow");
    check(!dms_d1_ai_center(points, 3U, result), "invalid center size");
    check(dms_d1_ai_portal_point(a,c,result) && result[0] == -1L &&
        result[1] == 1L && result[2] == -1L, "portal truncates toward zero");
    a[0] = -2147483647L-1L;
    check(dms_d1_ai_portal_point(a,c,result) && result[0] == 134217728L, "minimum difference");
    c[0] = 1L;
    check(!dms_d1_ai_portal_point(a,c,result), "difference overflow");
    a[0] = 0L; c[0] = 2147483647L;
    check(!dms_d1_ai_portal_point(a,c,result), "result overflow");
    obj[4] = 2U; obj[10] = 1U;
    for (j = 0U; j < 7U; ++j) {
        memset(&proof, 0, sizeof(proof));
        put16(obj+172U, 2497U); put16(obj+174U, j == 2U ? 2U : 3U);
        dms_d1_ai_proof_owner(&proof, 0U, obj);
        dms_d1_ai_proof_center(&proof, 2497U);
        if (j != 3U) dms_d1_ai_proof_center(&proof, 2499U);
        dms_d1_ai_proof_portal(&proof, 2498U, j != 4U);
        if (j == 1U) dms_d1_ai_proof_owner(&proof, 1U, obj);
        if (j == 5U) {
            put16(obj+172U, 2498U); put16(obj+174U, 1U);
            dms_d1_ai_proof_owner(&proof, 1U, obj);
        }
        if (j == 6U) dms_d1_ai_proof_portal(&proof, 100U, 1);
        check(dms_d1_ai_proof_count(&proof) == (j == 0U || j == 1U || j == 6U ? 1U : 0U),
            "all-owner proof and unique counting");
    }
}

static void consumer_tests(void)
{
    DmsD1AiConsumerReport report;
    unsigned char obj[264] = {0}, local[DMS_D1_AI_LOCAL_BYTES] = {0};
    unsigned int side, mode, f;
    int ok = 1;
    obj[4] = 2U; obj[10] = 1U; obj[158] = 0x81U;
    for (side = 0U; side < 256U; ++side) {
        obj[164] = (unsigned char)side;
        f = dms_d1_ai_consumer_object(obj);
        for (mode = 0U; mode < 8U; ++mode) {
            memset(&report, 0, sizeof(report));
            local[3] = (unsigned char)mode;
            dms_d1_ai_consumer_local(&report, 4U, f, local);
            if (report.door_side.count != (unsigned int)(side >= 6U && mode == 7U))
                ok = 0;
        }
    }
    check(ok, "all 2048 side/mode combinations");
    obj[164] = 0U; obj[158] = 0x85U;
    put16(obj + 172U, 65535U); put16(obj + 174U, 0U);
    check(dms_d1_ai_consumer_object(obj) ==
        (DMS_D1_AI_STATION_PATHLESS | DMS_D1_AI_STATION_OUTSIDE),
        "reset station endpoint physically outside");
    put16(obj + 174U, 2U);
    check(dms_d1_ai_consumer_object(obj) == DMS_D1_AI_STATION_PATHLESS,
        "sentinel plus stale length is not owner even at physical index zero");
    put16(obj + 174U, 65535U);
    check(dms_d1_ai_consumer_object(obj) ==
        (DMS_D1_AI_STATION_PATHLESS | DMS_D1_AI_STATION_OUTSIDE),
        "signed stale length");
    put16(obj + 172U, 1U); put16(obj + 174U, 0U);
    check(dms_d1_ai_consumer_object(obj) == DMS_D1_AI_STATION_PATHLESS,
        "zero length with physically in-range endpoint");
    put16(obj + 172U, 2499U); put16(obj + 174U, 1U);
    check(dms_d1_ai_consumer_object(obj) == 0U, "single owned point");
    put16(obj + 172U, 32767U); put16(obj + 174U, 0U);
    check(dms_d1_ai_consumer_object(obj) ==
        (DMS_D1_AI_STATION_PATHLESS | DMS_D1_AI_STATION_OUTSIDE),
        "wide endpoint calculation");
    memset(&report, 0, sizeof(report));
    local[3] = 0U;
    f = dms_d1_ai_consumer_object(obj);
    dms_d1_ai_consumer_local(&report, 1U, f, local);
    check(!report.station_pathless.count && !report.station_outside.count,
        "station outside following mode not reported");
    local[3] = 2U;
    dms_d1_ai_consumer_local(&report, 2U, f, local);
    dms_d1_ai_consumer_local(&report, 349U, f, local);
    dms_d1_ai_consumer_local(&report, 350U, f, local);
    check(report.station_pathless.count == 2U && report.station_outside.count == 2U &&
        report.station_pathless.first_slot == 2U && report.station_outside.first_slot == 2U,
        "count and first physical slot; ignore out-of-range observer");
    obj[4] = 255U; obj[164] = 255U; put16(obj+186U, 350U);
    check(!dms_d1_ai_consumer_object(obj), "unused object can have arbitrary facts");
    obj[4] = 2U; obj[10] = 9U;
    check(!dms_d1_ai_consumer_object(obj), "other control union ignored");
}

static void clock_vector_boundary_tests(void)
{
    const long lo = -2147483647L-1L, hi = 2147483647L;
    long val = 77L, t[3] = {0L, 0L, 0L}, o[3] = {0L, 0L, 0L};
    long v[3] = {77L, 77L, 77L};
    check(dms_d1_game_time_step(hi-13107L, 13107L, &val) && val == hi,
        "clock reaches exact signed endpoint");
    check(!dms_d1_game_time_step(hi-13106L, 13107L, &val) && val == hi,
        "clock overflow does not write");
    check(dms_d1_game_time_step(hi, 0L, &val) && val == hi,
        "zero frame at endpoint");
    check(!dms_d1_game_time_step(hi, 1L, &val) && val == hi,
        "first positive tick over endpoint");
    check(dms_d1_game_time_step(lo, 1L, &val) && val == lo+1L,
        "negative signed time not rejected per se");
    check(!dms_d1_game_time_step(0L, -1L, &val) &&
        !dms_d1_game_time_step(0L, 13108L, &val) &&
        !dms_d1_game_time_step(0L, 0L, 0) && val == lo+1L,
        "clock call domain");
    t[0] = lo; t[1] = hi; t[2] = 9L;
    check(dms_d1_ai_relative_vector(t, o, v) &&
        v[0] == lo && v[1] == hi && v[2] == 9L,
        "subtraction endpoints, not norm proof");
    o[2] = lo;
    check(!dms_d1_ai_relative_vector(t, o, v) &&
        v[0] == lo && v[1] == hi && v[2] == 9L,
        "late component overflow leaves entire result intact");
    o[2] = 0L; o[0] = 1L;
    check(!dms_d1_ai_relative_vector(t, o, v), "negative difference overflow");
    o[0] = 0L; o[1] = -1L;
    check(!dms_d1_ai_relative_vector(t, o, v), "positive difference overflow");
    o[1] = 0L; o[2] = 9L;
    check(dms_d1_ai_relative_vector(t, o, t) &&
        t[0] == lo && t[1] == hi && t[2] == 0L,
        "relative vector allows output alias");
}

static void clock_tests(void)
{
    DmsD1AiClockStep t;
    long d = 0L, scale = 17L, value = 0L;
    const long lo = -2147483647L - 1L, hi = 2147483647L;
    check(dms_d1_ai_clock_step(lo, hi, 13107L, 3U, &t) &&
        t.next_fire == lo && t.since_processed == hi &&
        t.reset_if_reached == -19660L, "guard retains extreme clocks");
    check(dms_d1_ai_clock_step(-524287L, 16777215L, 13107L, 1U, &t) &&
        t.next_fire == -537394L && t.since_processed == 16790322L &&
        t.reset_if_reached == -6553L, "guard overshoot, not saturation");
    check(dms_d1_ai_clock_step(-524288L, 16777216L, 13107L, 2U, &t) &&
        t.next_fire == -524288L && t.since_processed == 16777216L &&
        t.reset_if_reached == -13107L, "strict guards");
    check(dms_d1_ai_clock_step(hi, lo, 1L, 0U, &t) &&
        t.next_fire == hi-1L && t.since_processed == lo+1L &&
        t.reset_if_reached == 0L, "extreme clocks in safe directions");
    check(!dms_d1_ai_clock_step(0L, 0L, -1L, 0U, &t) &&
        !dms_d1_ai_clock_step(0L, 0L, 13108L, 0U, &t) &&
        !dms_d1_ai_clock_step(0L, 0L, 0L, 350U, &t), "outside profile");
    check(dms_d1_ai_cloak_step(lo, 1L, &d, &scale) == DMS_D1_AI_CLOAK_DIFF_INVALID &&
        dms_d1_ai_cloak_step(hi, -1L, &d, &scale) == DMS_D1_AI_CLOAK_DIFF_INVALID,
        "signed clock difference overflow in both directions");
    check(dms_d1_ai_cloak_step(0L, 1L, &d, &scale) == DMS_D1_AI_CLOAK_NO_DRIFT &&
        d == -1L && scale == 17L, "future timestamp, no drift");
    check(dms_d1_ai_cloak_step(131072L, 0L, &d, &scale) == DMS_D1_AI_CLOAK_NO_DRIFT &&
        scale == 17L, "strict two-second boundary");
    check(dms_d1_ai_cloak_step(131073L, 0L, &d, &scale) == DMS_D1_AI_CLOAK_DRIFT &&
        scale == 1048584L, "first drift value");
    check(dms_d1_ai_cloak_step(268435455L, 0L, &d, &scale) == DMS_D1_AI_CLOAK_DRIFT &&
        scale == 2147483640L, "last representable scale");
    check(dms_d1_ai_cloak_step(268435456L, 0L, &d, &scale) == DMS_D1_AI_CLOAK_SCALE_INVALID &&
        d == 268435456L && scale == 2147483640L, "difference valid, scale invalid");
    check(dms_d1_ai_agitation_fov(100L, 0L, &value) && value == -51200L,
        "ordinary agitation changes threshold");
    check(!dms_d1_ai_agitation_fov(-1L, 0L, &value) &&
        !dms_d1_ai_agitation_fov(4194304L, 0L, &value), "signed shift domain");
    check(dms_d1_ai_agitation_fov(4194303L, 0L, &value) &&
        value == -2147483136L &&
        !dms_d1_ai_agitation_fov(4194303L, -513L, &value), "shift versus subtraction");
    check(!dms_d1_ai_agitation_draw(70L, 0U, &value) &&
        !dms_d1_ai_agitation_draw(71L, 32768U, &value), "product phase and draw bounds");
    check(dms_d1_ai_agitation_draw(65578L, 32767U, &value) &&
        value == 2147483646L &&
        !dms_d1_ai_agitation_draw(65579L, 32767U, &value), "product universal boundary");
    check(dms_d1_ai_agitation_draw(hi, 0U, &value) && value == 0L,
        "a concrete zero draw is safe beyond universal boundary");
    check(dms_d1_ai_agitation_cap(hi, 0, &value) && value == 100L &&
        !dms_d1_ai_agitation_cap(hi, 1, &value), "increment precedes cap");
    check(dms_d1_ai_agitation_cap(-1L, 0, &value) && value == -1L,
        "cap is upper-only");
}

static void timestamp_tests(void)
{
    const long lo = -2147483647L-1L, hi = 2147483647L;
    DmsD1AiAwarenessStep a;
    DmsD1AiVisibilityClock b, v;
    int expired = -1, counter;
    long fire;
    check(dms_d1_ai_awareness_clock(0U, lo, 13107L, &a) &&
        a.type == 0U && a.time == lo && a.rest_goal, "zero awareness ignores stale time");
    check(dms_d1_ai_awareness_clock(1U, 1L, 13107L, &a) &&
        a.type == 0U && a.time == 131072L && !a.rest_goal,
        "decay to zero does not set rest in same phase");
    check(dms_d1_ai_awareness_clock(0U, a.time, 13107L, &a) &&
        a.type == 0U && a.time == 131072L && a.rest_goal, "next zero-type phase");
    check(dms_d1_ai_awareness_clock(4U, 13108L, 13107L, &a) &&
        a.type == 4U && a.time == 1L && !a.rest_goal, "positive countdown");
    check(dms_d1_ai_awareness_clock(4U, 13107L, 13107L, &a) &&
        a.type == 3U && a.time == 131072L, "exact zero resets full interval");
    check(dms_d1_ai_awareness_clock(3U, lo, 0L, &a) &&
        a.type == 2U && a.time == 131072L, "nonpositive time decrements type without subtraction");
    check(!dms_d1_ai_awareness_clock(5U, 0L, 0L, &a) &&
        !dms_d1_ai_awareness_clock(1U, 0L, -1L, &a), "awareness phase domain");
    b.seen = 0L; b.attacked = 0L; b.misc = 0L;
    b.previous_visibility = 0; b.sounds = b.draws = 0U;
    check(dms_d1_ai_visibility_clock(&b, 32768L, 2, 0, 0, 0, 4U, 0U, &v) &&
        v.sounds == DMS_D1_AI_SOUND_PERIODIC && v.draws == 1U && v.attacked == 0L,
        "exact half-second boundary: only overdue periodic");
    check(dms_d1_ai_visibility_clock(&b, 32769L, 2, 0, 0, 0, 4U, 0U, &v) &&
        v.sounds == DMS_D1_AI_SOUND_SEE && v.draws == 1U &&
        v.seen == 32769L && v.attacked == 32769L && v.misc == 98305L,
        "reacquisition overwrites deadline before periodic check");
    b.previous_visibility = 1;
    check(dms_d1_ai_visibility_clock(&b, 16385L, 2, 0, 0, 0, 4U, 0U, &v) &&
        v.sounds == (DMS_D1_AI_SOUND_TRANSITION | DMS_D1_AI_SOUND_PERIODIC) &&
        v.draws == 1U && v.attacked == 16385L, "two distinct attack attempts");
    check(dms_d1_ai_visibility_clock(&b, 16385L, 2, 0, 1, 0, 4U, 0U, &v) &&
        v.sounds == DMS_D1_AI_SOUND_PERIODIC && v.attacked == 0L,
        "exploded guard belongs only to transition branch");
    check(dms_d1_ai_visibility_clock(&b, 1L, 2, 1, 1, 1, 0U, 32767U, &v) &&
        v.previous_visibility == 1 && v.seen == 1L && v.attacked == 0L &&
        v.misc == 688122L && v.sounds == DMS_D1_AI_SOUND_CLOAK,
        "cloaked query preserves previous visibility, refreshes seen");
    check(dms_d1_ai_visibility_clock(&b, 0L, 2, 1, 0, 1, 0U, 32767U, &v) &&
        v.sounds == 0U && v.draws == 0U, "strict deadline equality");
    b.previous_visibility = 0; b.seen = hi;
    check(!dms_d1_ai_visibility_clock(&b, 1L, 2, 0, 0, 0, 4U, 0U, &v) &&
        v.sounds == 0U, "reached seen addition invalid; no output");
    check(dms_d1_ai_visibility_clock(&b, 1L, 0, 0, 0, 0, 4U, 0U, &v) &&
        v.seen == hi && v.sounds == 0U, "unreached addition irrelevant");
    b.misc = lo; b.previous_visibility = 2;
    check(dms_d1_ai_visibility_clock(&b, hi-98304L, 2, 0, 0, 0, 4U, 0U, &v) &&
        v.misc == hi, "periodic exact upper deadline");
    check(!dms_d1_ai_visibility_clock(&b, hi-98303L, 2, 0, 0, 0, 4U, 0U, &v) &&
        v.misc == hi, "periodic one past upper deadline");
    check(dms_d1_ai_chase_clock(524288L, 0L, &expired) && !expired &&
        dms_d1_ai_chase_clock(524289L, 0L, &expired) && expired, "strict chase age");
    check(!dms_d1_ai_chase_clock(hi, -1L, &expired) &&
        !dms_d1_ai_chase_clock(lo, 1L, &expired), "chase difference both directions");
    check(dms_d1_ai_chase_clock(0L, 1L, &expired) && !expired, "future seen value");
    check(dms_d1_ai_fire_reset(-128, 0, hi, &counter, &fire) &&
        counter == -127 && fire == 8192L, "negative byte reached portable increment");
    check(dms_d1_ai_fire_reset(126, 127, hi, &counter, &fire) &&
        counter == 0 && fire == hi, "last portable increment before reset");
    check(!dms_d1_ai_fire_reset(127, 127, 0L, &counter, &fire),
        "unqualified signed-byte narrowing before compare");
    check(dms_d1_ai_fire_reset(0, 2, 16383L, &counter, &fire) &&
        counter == 1 && fire == 8191L, "odd wait truncated before short reset");
}

static void boss_clock_tests(void)
{
    const long lo = -2147483647L-1L, hi = 2147483647L;
    DmsD1BossClocks b, v;
    DmsD1BossDeathClock d;
    DmsD1CloakPulse pulse, next;
    unsigned int flags;
    long x;
    memset(&b, 0, sizeof(b));
    b.last_teleport = b.last_gate = 1L; b.hit = 1L; b.cloaked = 1;
    check(dms_d1_boss_common(&b,0L,1,1,1,&v) &&
        v.last_teleport == 0L && v.last_gate == 0L && v.hit == 1L &&
        v.events == (DMS_D1_BOSS_CLAMP_TELEPORT|DMS_D1_BOSS_CLAMP_GATE|DMS_D1_BOSS_DYING),
        "future clamps even during death");
    b.last_teleport = lo; b.last_gate = -1L;
    b.cloak_start = -1L; b.cloak_end = hi; b.hit = 0L;
    check(dms_d1_boss_common(&b,-1L,0,1,1,&v) && v.events == 0U,
        "first false guard skips overflowing remaining time");
    b.cloak_start = hi-152918L; b.cloak_end = hi;
    check(dms_d1_boss_common(&b,hi,0,1,1,&v) && v.events == 0U,
        "second false guard skips overflowing teleport age");
    b.cloak_start = -152918L; b.cloak_end = 152918L;
    check(!dms_d1_boss_common(&b,0L,0,1,1,&v),
        "reached teleport subtraction cannot use future clamps as proof");
    b.last_teleport = -524289L; b.teleport_interval = 524288L; b.hit = 1L;
    check(dms_d1_boss_common(&b,0L,0,0,1,&v) &&
        v.events == DMS_D1_BOSS_TELEPORT_TIME && v.hit == 1L &&
        v.last_teleport == b.last_teleport, "ownership denial not hit fallback");
    check(dms_d1_boss_common(&b,0L,0,1,1,&v) &&
        v.events == (DMS_D1_BOSS_TELEPORT_TIME|DMS_D1_BOSS_TELEPORT) &&
        v.last_teleport == 0L && v.hit == 1L, "teleport leaves hit latch");
    b.last_teleport = -524288L;
    check(dms_d1_boss_common(&b,0L,0,1,1,&v) &&
        v.events == DMS_D1_BOSS_HIT_ADVANCE && v.hit == 0L &&
        v.last_teleport == -655360L, "strict teleport age and hit quarter advance");
    b.last_teleport = lo; b.cloak_start = 0L;
    check(!dms_d1_boss_common(&b,0L,0,1,1,&v), "reached hit adjustment underflow");
    b.hit = 0L; b.cloaked = 1; b.cloak_end = 0L;
    check(dms_d1_boss_common(&b,0L,0,1,1,&v) && v.cloaked == 1 &&
        dms_d1_boss_common(&b,1L,0,1,1,&v) && v.cloaked == 0 &&
        v.events == DMS_D1_BOSS_CLOAK_END, "strict uncloak comparison");
    b.cloaked = 2; b.hit = 1L; b.cloak_end = lo;
    check(!dms_d1_boss_common(&b,0L,0,1,0,&v), "left operand evaluated before hit OR");
    b.cloak_end = 0L; b.cloak_duration = 1L; b.cloak_interval = hi;
    check(dms_d1_boss_common(&b,hi-1L,0,1,1,&v) &&
        v.cloak_end == hi && v.cloaked == 1 && v.hit == 0L &&
        v.events == DMS_D1_BOSS_CLOAK_BEGIN, "non-one cloak byte enters start path");
    check(!dms_d1_boss_common(&b,hi,0,1,1,&v) &&
        dms_d1_boss_common(&b,hi,0,1,0,&v) && v.hit == 1L &&
        v.cloak_end == 0L, "authority gates overflowing deadline");
    check(dms_d1_boss_fire_adjust(0L,-3L,&x) && x == 1L &&
        !dms_d1_boss_fire_adjust(lo,2L,&x), "half interval truncation and underflow");
    check(dms_d1_boss_gate_clock(3L,0L,6L,1,&flags) && flags == DMS_D1_BOSS_GATE_STOP &&
        dms_d1_boss_gate_clock(6L,0L,6L,1,&flags) && flags == DMS_D1_BOSS_GATE_RESTART &&
        dms_d1_boss_gate_clock(7L,0L,6L,1,&flags) &&
        flags == (DMS_D1_BOSS_GATE_RESTART|DMS_D1_BOSS_GATE_REQUEST), "gate strict half/full boundaries");
    check(!dms_d1_boss_gate_clock(0L,lo,0L,1,&flags), "gate subtraction overflow");
    check(dms_d1_boss_gate_failure(0L,715827882L,&x) && x == -536870911L &&
        !dms_d1_boss_gate_failure(0L,715827883L,&x) &&
        dms_d1_boss_gate_failure(0L,-715827882L,&x) && x == 536870911L &&
        !dms_d1_boss_gate_failure(0L,-715827883L,&x), "tripling before division");
    check(!dms_d1_boss_gate_failure(lo,2L,&x) &&
        !dms_d1_boss_gate_failure(hi,-2L,&x), "failure timestamp subtraction");
    check(dms_d1_boss_gate_failure(0L,5L,&x) && x == -3L &&
        dms_d1_boss_gate_clock(2L,x,5L,1,&flags) && flags == DMS_D1_BOSS_GATE_RESTART &&
        dms_d1_boss_gate_clock(3L,x,5L,1,&flags) && flags == 6U,
        "first retry one raw tick after ceil(interval/4)");
    check(dms_d1_boss_death_clock(217580L,0L,&d) && !d.late && !d.terminal &&
        dms_d1_boss_death_clock(217581L,0L,&d) && d.late && !d.terminal,
        "sound timing strict raw deadline");
    check(dms_d1_boss_death_clock(393216L,0L,&d) && !d.terminal &&
        dms_d1_boss_death_clock(393217L,0L,&d) && d.terminal,
        "terminal timing strict raw deadline");
    check(dms_d1_boss_death_clock(-1L,0L,&d) && d.roll == 0L &&
        d.rotvel[0] == 0L && d.rotvel[1] == 0L && d.rotvel[2] == 0L,
        "signed division truncates toward zero");
    check(dms_d1_boss_death_clock(71179703L,0L,&d) && d.roll_square_i32 &&
        dms_d1_boss_death_clock(71179704L,0L,&d) && !d.roll_square_i32,
        "strict mathematical roll square crossing is not an x86 trap");
    check(dms_d1_boss_death_clock(lo,0L,&d) && d.roll == -357913941L &&
        !d.roll_square_i32 && d.rotvel[1] == -429496729L,
        "existing guard permits extreme negative age; angles are low bits");
    check(!dms_d1_boss_death_clock(hi,-1L,&d) &&
        !dms_d1_boss_death_clock(0L,hi-393215L,&d),
        "same two signed boundaries as existing reader");
    pulse.timer = 0L; pulse.delta = 0; pulse.dir = 1; pulse.advances = 0U;
    check(dms_d1_ai_cloak_pulse(&pulse,13107L,1,&next) &&
        next.timer == 3276L && next.delta == 3 && next.advances == 3U,
        "robot pulse can advance three steps in one draw");
    check(dms_d1_ai_cloak_pulse(&pulse,1L,0,&next) &&
        next.timer == 10921L && next.delta == 1 &&
        dms_d1_ai_cloak_pulse(&next,5461L,1,&next) &&
        next.timer == 5460L && next.delta == 1 && next.advances == 0U,
        "player and robot share residual");
    check(!dms_d1_ai_cloak_pulse(&pulse,13108L,1,&next), "outside frame profile");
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
    proof_tests();
    consumer_tests();
    clock_tests();
    clock_vector_boundary_tests();
    timestamp_tests();
    boss_clock_tests();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
