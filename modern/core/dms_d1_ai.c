#include "dms_d1_ai.h"

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static int marked(const unsigned char *bits, unsigned int i)
{
    return (bits[i / 8U] & (1U << (i % 8U))) != 0U;
}

static void mark(unsigned char *bits, unsigned int i)
{
    bits[i / 8U] |= (unsigned char)(1U << (i % 8U));
}

/* Packed object.ctype begins at +158; only CT_AI owns ai_static.
   A -1 hide_index or zero length means no allocated path (AIPATH.C).
   Ignore unused slots and their stale union contents. */
int dms_d1_ai_object(DmsD1AiReferences *refs, unsigned int index,
    const unsigned char record[264])
{
    const unsigned char *ai = record + 158U;
    unsigned int start, length, cursor, i;

    if (index >= DMS_D1_AI_OBJECTS) return 0;
    if (record[4] == 255U || record[10] != 1U) return 1;
    if (ai[0] < 0x80U || ai[0] > 0x85U) return 0;
    /* CURRENT_GUN indexes ten-entry local state arrays; negative bytes
       are not valid indices. CURRENT_STATE and GOAL_STATE index the
       seven-entry transition dimensions (AIS_ERR_ is not an index).
       Actual gun-count/resource compatibility remains a separate check. */
    if (ai[1] >= 10U || ai[2] >= 7U || ai[3] >= 7U) return 0;
    start = le16(ai + 14U);
    length = le16(ai + 16U);
    cursor = le16(ai + 18U);
    if (start != 65535U && length != 0U) {
        if (start >= DMS_D1_AI_POINTS || length > DMS_D1_AI_POINTS - start ||
            cursor >= length || (ai[4] != 1U && ai[4] != 255U)) return 0;
        for (i = start; i < start + length; ++i) {
            mark(refs->points, i);
            if (i != start) mark(refs->steps, i);
        }
    }
    mark(refs->objects, index);
    return 1;
}

/* Local mode and awareness are meaningful only for live CT_AI.
   Nonzero awareness indexes the four-event table at awareness-1. */
int dms_d1_ai_local(const DmsD1AiReferences *refs, unsigned int index,
    const unsigned char record[DMS_D1_AI_LOCAL_BYTES])
{
    if (index >= DMS_D1_AI_OBJECTS) return 0;
    return !marked(refs->objects, index) || (record[3] <= 7U && record[0] <= 4U);
}

/* Decode signed i16 without implementation-defined signed conversion or
   16-bit int overflow. The endpoint must be calculated in a wider type. */
static long signed16(unsigned int raw)
{
    return raw < 32768U ? (long)raw : (long)raw - 65536L;
}

unsigned int dms_d1_ai_consumer_object(const unsigned char record[264])
{
    unsigned int facts = 0U, start, length;
    long endpoint;
    if (record[4] == 255U || record[10] != 1U) return 0U;
    /* The danger slot is already bounded by dms_d1_object_record. */
    if (record[164] >= 6U) facts |= DMS_D1_AI_DOOR_SIDE;
    start = le16(record + 172U);
    length = le16(record + 174U);
    if (record[158] == 0x85U && (start == 65535U || length == 0U)) {
        facts |= DMS_D1_AI_STATION_PATHLESS;
        endpoint = signed16(start) + signed16(length) - 1L;
        if (endpoint < 0L || endpoint >= (long)DMS_D1_AI_POINTS)
            facts |= DMS_D1_AI_STATION_OUTSIDE;
    }
    return facts;
}

static void observe(DmsD1AiConsumerObservation *observation, unsigned int slot)
{
    if (!observation->count) observation->first_slot = slot;
    ++observation->count;
}

void dms_d1_ai_consumer_local(DmsD1AiConsumerReport *report,
    unsigned int slot, unsigned int facts,
    const unsigned char record[DMS_D1_AI_LOCAL_BYTES])
{
    if (!report || slot >= DMS_D1_AI_OBJECTS) return;
    if (record[3] == 7U && (facts & DMS_D1_AI_DOOR_SIDE))
        observe(&report->door_side, slot);
    if (record[3] == 2U && (facts & DMS_D1_AI_STATION_PATHLESS)) {
        observe(&report->station_pathless, slot);
        if (facts & DMS_D1_AI_STATION_OUTSIDE)
            observe(&report->station_outside, slot);
    }
}

/* Unreferenced pool entries may contain stale data. Referenced points
   have a signed i32 segment index; nonzero high bytes are invalid. */
int dms_d1_ai_point(const DmsD1AiReferences *refs, unsigned int index,
    const unsigned char record[DMS_D1_AI_POINT_BYTES], unsigned int segments)
{
    if (index >= DMS_D1_AI_POINTS || segments < 1U || segments > 900U) return 0;
    return !dms_d1_ai_point_required(refs, index) ||
           (record[2] == 0U && record[3] == 0U && le16(record) < segments);
}

int dms_d1_ai_point_required(const DmsD1AiReferences *refs, unsigned int index)
{
    return refs && index < DMS_D1_AI_POINTS && marked(refs->points, index);
}

int dms_d1_ai_step_required(const DmsD1AiReferences *refs, unsigned int index)
{
    return index > 0U && index < DMS_D1_AI_POINTS && marked(refs->steps, index);
}

#define MIN32 (-2147483647L - 1L)
#define MAX32 2147483647L

static int add32(long a, long b, long *out)
{
    if (a < MIN32 || a > MAX32 || b < MIN32 || b > MAX32 ||
        (b > 0L && a > MAX32-b) || (b < 0L && a < MIN32-b)) return 0;
    *out = a+b;
    return 1;
}

static int sub32(long a, long b, long *out)
{
    if (a < MIN32 || a > MAX32 || b < MIN32 || b > MAX32 ||
        (b > 0L && a < MIN32+b) || (b < 0L && a > MAX32+b)) return 0;
    *out = a-b;
    return 1;
}

int dms_d1_game_time_step(long now, long frame, long *out)
{
    if (!out || frame < 0L || frame > DMS_D1_AI_FRAME_MAX) return 0;
    return add32(now, frame, out);
}

int dms_d1_ai_relative_vector(const long target[3], const long origin[3],
    long out[3])
{
    long result[3];
    unsigned int j;
    if (!target || !origin || !out) return 0;
    for (j = 0U; j < 3U; ++j)
        if (!sub32(target[j], origin[j], &result[j])) return 0;
    for (j = 0U; j < 3U; ++j) out[j] = result[j];
    return 1;
}

int dms_d1_ai_center(const long points[], unsigned int count, long out[3])
{
    unsigned int i, j;
    long sum, divisor;
    if (count != 4U && count != 8U) return 0;
    divisor = (long)count;
    for (j = 0U; j < 3U; ++j) {
        sum = 0L;
        for (i = 0U; i < count; ++i)
            if (!add32(sum, points[3U*i+j], &sum)) return 0;
        /* floor, without a signed shift or negating LONG_MIN. */
        out[j] = sum < 0L ? -1L-(-(sum+1L)/divisor) : sum/divisor;
    }
    return 1;
}

int dms_d1_ai_portal_point(const long previous[3], const long center[3], long out[3])
{
    unsigned int j;
    long d, q;
    for (j = 0U; j < 3U; ++j) {
        if (!sub32(previous[j], center[j], &d)) return 0;
        /* C89 negative division is implementation-defined; use magnitude. */
        q = d < 0L ? -(long)(((unsigned long)(-(d+1L))+1UL)/16UL) : d/16L;
        if (!sub32(center[j], q, &out[j])) return 0;
    }
    return 1;
}

void dms_d1_ai_proof_owner(DmsD1AiPathProof *proof, unsigned int index,
    const unsigned char record[264])
{
    unsigned int start, length;
    if (index >= DMS_D1_AI_OBJECTS || record[4] == 255U || record[10] != 1U) return;
    start = le16(record+172U);
    length = le16(record+174U);
    if (start < DMS_D1_AI_POINTS && length && length <= DMS_D1_AI_POINTS-start) {
        proof->starts[index] = (unsigned short)start;
        proof->lengths[index] = (unsigned short)length;
    }
}

void dms_d1_ai_proof_center(DmsD1AiPathProof *proof, unsigned int index)
{
    if (index < DMS_D1_AI_POINTS) mark(proof->centers, index);
}

void dms_d1_ai_proof_portal(DmsD1AiPathProof *proof, unsigned int index, int exception)
{
    if (index >= DMS_D1_AI_POINTS) return;
    mark(proof->portals, index);
    if (exception) mark(proof->exceptions, index);
}

unsigned int dms_d1_ai_proof_count(DmsD1AiPathProof *proof)
{
    unsigned int owner, start, length, j, i, count = 0U;
    int valid;
    unsigned char covered[(DMS_D1_AI_POINTS+7U)/8U] = {0};
    for (owner = 0U; owner < DMS_D1_AI_OBJECTS; ++owner) {
        start = proof->starts[owner];
        length = proof->lengths[owner];
        if (!length) continue;
        if (start >= DMS_D1_AI_POINTS || length > DMS_D1_AI_POINTS-start) return 0U;
        valid = length >= 3U && (length & 1U);
        for (j = 0U; valid && j < length; ++j)
            valid = marked(j & 1U ? proof->portals : proof->centers, start+j);
        for (j = 0U; j < length; ++j) {
            i = start+j;
            mark(covered, i);
            if (!valid || !(j & 1U))
                proof->exceptions[i/8U] &= (unsigned char)~(1U << (i%8U));
        }
    }
    for (i = 0U; i < DMS_D1_AI_POINTS; ++i)
        if (marked(covered, i) && marked(proof->exceptions, i)) ++count;
    return count;
}


int dms_d1_ai_clock_step(long next_fire, long since_processed, long frame,
    unsigned int object_slot, DmsD1AiClockStep *out)
{
    DmsD1AiClockStep step;
    if (frame < 0L || frame > DMS_D1_AI_FRAME_MAX ||
        object_slot >= DMS_D1_AI_OBJECTS ||
        next_fire < MIN32 || next_fire > MAX32 ||
        since_processed < MIN32 || since_processed > MAX32) return 0;
    step.next_fire = next_fire;
    step.since_processed = since_processed;
    if (next_fire > -524288L && !sub32(next_fire, frame, &step.next_fire))
        return 0;
    if (since_processed < 16777216L &&
        !add32(since_processed, frame, &step.since_processed)) return 0;
    /* Divide nonnegative magnitude first: explicit truncation toward zero. */
    step.reset_if_reached = -((long)(object_slot & 3U) * frame / 2L);
    *out = step;
    return 1;
}

int dms_d1_ai_cloak_step(long now, long last, long *delta, long *scale)
{
    if (!sub32(now, last, delta)) return DMS_D1_AI_CLOAK_DIFF_INVALID;
    if (*delta <= 131072L) return DMS_D1_AI_CLOAK_NO_DRIFT;
    if (*delta > MAX32 / 8L) return DMS_D1_AI_CLOAK_SCALE_INVALID;
    *scale = *delta * 8L;
    return DMS_D1_AI_CLOAK_DRIFT;
}

int dms_d1_ai_agitation_fov(long agitation, long fov, long *threshold)
{
    if (agitation < 0L || agitation > MAX32 / 512L) return 0;
    return sub32(fov, agitation * 512L, threshold);
}

int dms_d1_ai_agitation_draw(long agitation, unsigned int draw, long *product)
{
    if (agitation <= 70L || agitation > MAX32 || draw > 32767U) return 0;
    if (draw && agitation - 40L > MAX32 / (long)draw) return 0;
    *product = (agitation - 40L) * (long)draw;
    return 1;
}

int dms_d1_ai_agitation_cap(long agitation, int increment, long *out)
{
    long value;
    if ((increment != 0 && increment != 1) ||
        !add32(agitation, (long)increment, &value)) return 0;
    *out = value > 100L ? 100L : value;
    return 1;
}


int dms_d1_ai_awareness_clock(unsigned int type, long time, long frame,
    DmsD1AiAwarenessStep *out)
{
    DmsD1AiAwarenessStep next;
    if (type > 4U || time < MIN32 || time > MAX32 ||
        frame < 0L || frame > DMS_D1_AI_FRAME_MAX) return 0;
    next.type = type;
    next.time = time;
    next.rest_goal = type == 0U;
    if (type) {
        if (time > 0L && !sub32(time, frame, &next.time)) return 0;
        if (next.time <= 0L) {
            --next.type;
            next.time = 131072L;
        }
    }
    *out = next;
    return 1;
}

int dms_d1_ai_visibility_clock(const DmsD1AiVisibilityClock *before,
    long now, int visibility, int cloaked, int exploded,
    int cloak_close_ready, unsigned int difficulty, unsigned int draw,
    DmsD1AiVisibilityClock *out)
{
    DmsD1AiVisibilityClock next = *before;
    long limit, delay;
    if (now < MIN32 || now > MAX32 ||
        next.seen < MIN32 || next.seen > MAX32 ||
        next.attacked < MIN32 || next.attacked > MAX32 ||
        next.misc < MIN32 || next.misc > MAX32 ||
        next.previous_visibility < -128 || next.previous_visibility > 127 ||
        visibility < 0 || visibility > 2 || difficulty > 4U || draw > 32767U ||
        (cloaked != 0 && cloaked != 1) || (exploded != 0 && exploded != 1) ||
        (cloak_close_ready != 0 && cloak_close_ready != 1)) return 0;
    next.sounds = 0U;
    next.draws = 0U;
    /* This product is nonnegative and at most 98303*7. */
    delay = (65536L + (long)draw) * (7L - (long)difficulty);
    if (cloaked) {
        if (next.misc < now && cloak_close_ready) {
            if (!add32(now, delay, &next.misc)) return 0;
            next.sounds = DMS_D1_AI_SOUND_CLOAK;
            next.draws = 1U;
        }
    } else {
        if (!exploded && next.previous_visibility != 2 && visibility == 2) {
            if (next.previous_visibility == 0) {
                if (!add32(next.seen, 32768L, &limit)) return 0;
                if (limit < now) {
                    if (!add32(now, 65536L, &next.misc) ||
                        !add32(next.misc, 4L*(long)draw, &next.misc)) return 0;
                    next.attacked = now;
                    next.sounds |= DMS_D1_AI_SOUND_SEE;
                    next.draws = 1U;
                }
            } else {
                if (!add32(next.attacked, 16384L, &limit)) return 0;
                if (limit < now) {
                    next.attacked = now;
                    next.sounds |= DMS_D1_AI_SOUND_TRANSITION;
                }
            }
        }
        /* Read the deadline after the transition branch's possible write. */
        if (visibility == 2 && next.misc < now) {
            if (!add32(now, delay/2L, &next.misc)) return 0;
            next.sounds |= DMS_D1_AI_SOUND_PERIODIC;
            next.draws = 1U;
        }
        next.previous_visibility = visibility;
    }
    if (visibility) next.seen = now;
    *out = next;
    return 1;
}

int dms_d1_ai_chase_clock(long now, long seen, int *expired)
{
    long age;
    if (!sub32(now, seen, &age)) return 0;
    *expired = age > 524288L;
    return 1;
}

int dms_d1_ai_fire_reset(int counter, int limit, long wait,
    int *next_counter, long *next_fire)
{
    if (counter < -128 || counter > 126 || limit < 0 || limit > 127 ||
        wait < 0L || wait > MAX32) return 0;
    ++counter;
    if (counter < limit) {
        *next_counter = counter;
        *next_fire = wait/2L < 8192L ? wait/2L : 8192L;
    } else {
        *next_counter = 0;
        *next_fire = wait;
    }
    return 1;
}


static int i32(long x)
{
    return x >= MIN32 && x <= MAX32;
}

/* Raw x86 signed division with positive divisor >=2. Do not negate
   MIN32 or use implementation-dependent negative C89 rounding. */
static long trunc_div(long x, unsigned long divisor)
{
    if (x >= 0L) return (long)((unsigned long)x / divisor);
    return -(long)(((unsigned long)(-(x+1L)) + 1UL) / divisor);
}

int dms_d1_boss_common(const DmsD1BossClocks *before, long now,
    int dying, int permit_teleport, int permit_cloak, DmsD1BossClocks *out)
{
    DmsD1BossClocks next = *before;
    long age, remaining;
    int middle = 0;
    if (!i32(now) || !i32(next.cloak_start) || !i32(next.cloak_end) ||
        !i32(next.last_teleport) || !i32(next.teleport_interval) ||
        !i32(next.cloak_interval) || !i32(next.cloak_duration) ||
        !i32(next.last_gate) || !i32(next.gate_interval) || !i32(next.hit) ||
        next.cloaked < -128 || next.cloaked > 127 ||
        (dying != 0 && dying != 1) ||
        (permit_teleport != 0 && permit_teleport != 1) ||
        (permit_cloak != 0 && permit_cloak != 1)) return 0;
    next.events = 0U;
    if (next.last_teleport > now) {
        next.last_teleport = now;
        next.events |= DMS_D1_BOSS_CLAMP_TELEPORT;
    }
    if (next.last_gate > now) {
        next.last_gate = now;
        next.events |= DMS_D1_BOSS_CLAMP_GATE;
    }
    if (dying) next.events |= DMS_D1_BOSS_DYING;
    else if (next.cloaked == 1) {
        /* Respect the original short-circuit order. In particular a
           false first/second condition never reaches the later subtraction. */
        if (!sub32(now, next.cloak_start, &age)) return 0;
        if (age > 152917L) {
            if (!sub32(next.cloak_end, now, &remaining)) return 0;
            if (remaining > 152917L) {
                if (!sub32(now, next.last_teleport, &age)) return 0;
                middle = age > next.teleport_interval;
            }
        }
        if (middle) {
            next.events |= DMS_D1_BOSS_TELEPORT_TIME;
            if (permit_teleport) {
                next.last_teleport = now;
                next.events |= DMS_D1_BOSS_TELEPORT;
            }
        } else if (next.hit) {
            if (!sub32(next.last_teleport, trunc_div(next.teleport_interval,4UL),
                       &next.last_teleport)) return 0;
            next.hit = 0L;
            next.events |= DMS_D1_BOSS_HIT_ADVANCE;
        }
        if (now > next.cloak_end) {
            next.cloaked = 0;
            next.events |= DMS_D1_BOSS_CLOAK_END;
        }
    } else {
        /* Left operand of || is evaluated even with a set hit latch. */
        if (!sub32(now, next.cloak_end, &age)) return 0;
        if ((age > next.cloak_interval || next.hit) && permit_cloak) {
            if (!add32(now, next.cloak_duration, &next.cloak_end)) return 0;
            next.hit = 0L;
            next.cloak_start = now;
            next.cloaked = 1;
            next.events |= DMS_D1_BOSS_CLOAK_BEGIN;
        }
    }
    *out = next;
    return 1;
}

int dms_d1_boss_fire_adjust(long last, long interval, long *out)
{
    if (!i32(interval)) return 0;
    return sub32(last, trunc_div(interval,2UL), out);
}

int dms_d1_boss_gate_clock(long now, long last, long interval,
    int permit, unsigned int *events)
{
    long age;
    unsigned int flags;
    if (!i32(interval) || (permit != 0 && permit != 1) ||
        !sub32(now, last, &age)) return 0;
    flags = age > trunc_div(interval,2UL) ?
        DMS_D1_BOSS_GATE_RESTART : DMS_D1_BOSS_GATE_STOP;
    if (age > interval && permit) flags |= DMS_D1_BOSS_GATE_REQUEST;
    *events = flags;
    return 1;
}

int dms_d1_boss_gate_failure(long now, long interval, long *out)
{
    /* ceil(INT32_MIN/3) .. floor(INT32_MAX/3) */
    if (interval < -715827882L || interval > 715827882L) return 0;
    return sub32(now, trunc_div(3L*interval,4UL), out);
}

int dms_d1_boss_death_clock(long now, long start, DmsD1BossDeathClock *out)
{
    DmsD1BossDeathClock next;
    long deadline, sound;
    unsigned long mag, low, high;
    if (!sub32(now, start, &next.elapsed) ||
        !add32(start,393216L,&deadline) ||
        !sub32(deadline,175636L,&sound)) return 0;
    next.roll = trunc_div(next.elapsed,6UL);
    /* Historical IMUL/SHRD keeps low 32 bits of floor(roll^2/Q).
       Sincos uses AX only. Split the magnitude to get the same low
       16 bits without a 64-bit type, oversized signed product or wrap. */
    mag = (unsigned long)(next.roll < 0L ? -next.roll : next.roll);
    low = mag & 65535UL;
    high = mag >> 16;
    next.angles[0] = (unsigned int)(((low*low >> 16) +
                         2UL*high*low) & 65535UL);
    next.angles[1] = (unsigned int)((unsigned long)next.roll & 65535UL);
    next.angles[2] = (unsigned int)((unsigned long)(next.roll-8192L) & 65535UL);
    next.roll_square_i32 = mag <= 11863283UL;
    next.rotvel[0] = trunc_div(next.elapsed,9UL);
    next.rotvel[1] = trunc_div(next.elapsed,5UL);
    next.rotvel[2] = trunc_div(next.elapsed,7UL);
    next.late = now > sound;
    next.terminal = now > deadline;
    *out = next;
    return 1;
}

int dms_d1_ai_cloak_pulse(const DmsD1CloakPulse *before, long frame,
    int robot, DmsD1CloakPulse *out)
{
    DmsD1CloakPulse next = *before;
    long period;
    if (next.timer < 0L || next.timer > 10921L ||
        next.delta < 0 || next.delta > 4 ||
        (next.dir != -1 && next.dir != 1) ||
        (next.delta == 0 && next.dir != 1) ||
        (next.delta == 4 && next.dir != -1) ||
        frame < 0L || frame > DMS_D1_AI_FRAME_MAX ||
        (robot != 0 && robot != 1)) return 0;
    period = robot ? 5461L : 10922L;
    next.advances = 0U;
    next.timer -= frame;
    while (next.timer < 0L) {
        next.timer += period;
        next.delta += next.dir;
        if (next.delta == 0 || next.delta == 4) next.dir = -next.dir;
        ++next.advances;
    }
    *out = next;
    return 1;
}
