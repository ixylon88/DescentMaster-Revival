#include "dms_d1_structure.h"
#include "dms_d1_ai.h"
#include "dms_d1_object.h"
#include "dms_d1_normal.h"
#include "dms_d1_resources.h"
#include "dms_level.h"
#include "dms_d1_vertices.h"
#include "dms_d1_point.h"
#include "dms_d1_side.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PREFIX_END 0x143FUL
#define BETWEEN_OFFSET 0x13A4UL
#define WALL_TRIGGER_FLAGS (1U | 128U | 512U)
#define SEGMENT_TRIGGER_FLAGS (WALL_TRIGGER_FLAGS | 64U)
#define AI_BYTES (8UL + 350UL * 184UL + 2500UL * 16UL + 8UL * 16UL + 13UL * 4UL)

typedef enum RecordKind {
    OBJECT, WALL, DOOR, TRIGGER, ROBOT_CENTER, FUEL_CENTER
} RecordKind;

typedef struct PositionContext {
    const DmsD1LevelIndex *index;
    DmsD1Vertices vertices;
    DmsD1PositionReport *report;
    DmsD1LocationReport *locations;
    DmsD1AiPathProof proof;
    unsigned char ai_consumer_facts[DMS_D1_AI_OBJECTS];
} PositionContext;

typedef struct Reader {
    FILE *file;
    DmsD1StructureReport *report;
    DmsD1StructureStatus status;
    int references;
    unsigned int segments, objects, walls, required_triggers, robot_centers, difficulty;
    unsigned int wall_segment[175], wall_side[175], wall_link[175];
    unsigned char wall_type[175], wall_state[175], wall_seen[175], door_seen[175];
    unsigned int robot_segment[20], robot_station[20];
    unsigned int station_segment[50];
    unsigned char station_type[50];
    unsigned int stations;
    unsigned long player_object, player_rotvel_x, player_rotvel_z;
    unsigned int sphere_active, sphere_segment;
    unsigned char weapon_movers[(DMS_D1_OBJECT_LIMIT+7U)/8U];
    unsigned long sphere_player_signature;
    long sphere_start[3], sphere_end[3], sphere_radius;
    const DmsD1FviMetadata *fvi;
    unsigned long reactor_destroyed, reactor_seconds, game_time;
    int boss_ai, turbo, reactor_station_time_bad;
    DmsD1AiReferences ai;
    DmsD1ObjectRefs object_refs;
    const DmsD1PigMetadata *resources;
    const DmsD1ExplosionMetadata *explosion;
    const DmsD1ExplosionBitmapMetadata *explosion_bitmaps;
    const DmsD1ContainedMetadata *contained;
    const DmsD1PowerupBitmapMetadata *powerup_bitmaps;
    const DmsD1PowerupExpiryMetadata *powerup_expiry;
    const DmsD1LifeDeathMetadata *life_death;
    const DmsD1SmartChildMetadata *smart;
    const DmsD1ExplosionForceMetadata *force;
    const DmsD1ResourceSet *integrated;
    DmsD1IntegratedChecks checks;
    DmsD1ForceLimits force_limits;
    unsigned long force_bad;
    const DmsD1Geometry *geometry;
    PositionContext *positions;
} Reader;

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static int take(Reader *r, unsigned char *p, unsigned int size)
{
    size_t n = fread(p, 1U, size, r->file);
    r->report->offset += (unsigned long)n;
    if (n != size) {
        r->status = ferror(r->file) ? DMS_D1_STRUCTURE_IO : DMS_D1_STRUCTURE_TRUNCATED;
        return 0;
    }
    return 1;
}

static int consume(Reader *r, unsigned long size)
{
    unsigned char buffer[256];
    while (size) {
        unsigned int n = size > sizeof(buffer) ? (unsigned int)sizeof(buffer) : (unsigned int)size;
        if (!take(r, buffer, n)) return 0;
        size -= n;
    }
    return 1;
}

static int section(Reader *r, const char *name, unsigned long size)
{
    r->report->section = name;
    return consume(r, size);
}

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static int reference_error(Reader *r)
{
    r->status = DMS_D1_STRUCTURE_REFERENCE;
    return 0;
}

static int resource_error(Reader *r, const char *section)
{
    r->report->section = section;
    r->status = DMS_D1_STRUCTURE_RESOURCE;
    return 0;
}

static long signed32(const unsigned char *p)
{
    unsigned long n = le32(p);
    return n <= 2147483647UL ? (long)n : -1L - (long)(0xffffffffUL - n);
}

/* Each mathematical row of the column-major saved orientation is
   multiplied by at most three angle matrices (PHYSICS.C 515-548).
   Source sine/cosine values are in [-Q,Q]. A pure bank bounds its
   first two outputs by |r|+|u| and leaves f unchanged. The general
   angle matrix bounds its first two outputs by 2|r|+|u|+2|f|,
   and its third by |r|+|u|+|f|. The wide dot is shifted only once.
   Reserve the composed row budget without overflowing a 32-bit
   unsigned long; this sufficient envelope is not a norm test. */
static int player_orientation(Reader *r, const unsigned char *p)
{
    unsigned int row, col, weight[3], nonzero = 0U, stationary = 1U;
    unsigned long budget, mag, bounds[3];
    long v, a[9];
    if (p[154] || p[155]) {
        /* Remove an old bank; a bank may also be reapplied. */
        weight[0] = 6U; weight[1] = 6U; weight[2] = 4U;
    } else if (p[156] & 1U) {
        /* Zero old bank, but PF_TURNROLL may introduce a new one. */
        weight[0] = 4U; weight[1] = 2U; weight[2] = 4U;
    } else {
        weight[0] = 2U; weight[1] = 1U; weight[2] = 2U;
    }
    for (row = 0U; row < 3U; ++row) {
        budget = 2147483647UL;
        for (col = 0U; col < 3U; ++col) {
            v = signed32(p+30U+12U*col+4U*row);
            a[3U*col+row] = v;
            if (v) nonzero = 1U;
            mag = v < 0L ? (unsigned long)(-(v+1L))+1UL : (unsigned long)v;
            if (mag > budget/weight[col]) {
                r->report->section = "player orientation multiplication profile";
                r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
                return 0;
            }
            budget -= mag*weight[col];
        }
        bounds[row] = 2147483647UL-budget;
    }
    /* Every output column fits this row-wise bound, including the
       forward/up inputs of check_and_fix_matrix. The square sum
       must also fit a positive signed root (a different constraint
       from individual matrix entries). */
    if (!dms_d1_length_bound(bounds)) {
        r->report->section = "player orientation normalization range";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    /* Pure bank changes only right/up, never forward. If all angular
       increments are zero, forward is exactly the saved column.
       Nonnegative components 0..5 stay in that range under the
       ordinary contraction, absent applied thrust; 5*13107<Q. */
    for (col = 0U; col < 3U; ++col) {
        v = signed32(p+130U+4U*col);
        if (v < 0L || v > 5L) stationary = 0U;
        if (le32(p+122U) && (p[156] & 0x40U) &&
            le32(p+142U+4U*col)) stationary = 0U;
    }
    if (!nonzero || (stationary && !a[6] && !a[7] && !a[8])) {
        r->report->section = "player orientation zero forward";
        return reference_error(r);
    }
    /* Otherwise all ordinary angles need a nonzero-forward proof.
       The conditioned basis has minimum scale >=1/2. Every original
       sine/cosine pair has max magnitude >=Q/2, hence the general
       rotation's forward column has norm >=Q/4, and an optional
       prior bank contracts by at most another factor 1/2. Fixed
       rounding changes each output component by <4 raw units.
       Proof and exact source evidence are in the format contract. */
    if (!stationary && !dms_d1_basis_conditioned(a)) {
        r->report->section = "player orientation forward profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    return 1;
}

/* Shared ordinary thrust arithmetic. All raw words are signed 32-bit
   even when the host long is wider. The reciprocal is only consumed
   on an active, nonzero-drag PF_USES_THRUST branch. */
static int physics_reciprocal(Reader *r, const unsigned char *p,
    const char *invalid, const char *profile, long *out)
{
    long mass = signed32(p+118U);
    unsigned long m;
    if (mass >= -1L && mass <= 2L) {
        r->report->section = invalid;
        return reference_error(r);
    }
    if (mass < 0L) {
        r->report->section = profile;
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    m = (unsigned long)mass;
    /* Exact floor(Q^2/m) with 32-bit unsigned long. */
    *out = (long)(0xffffffffUL/m + (0xffffffffUL%m == m-1UL));
    return 1;
}

typedef struct {
    long low, high, end;
} PhysicsAxisRange;

static void include_axis(PhysicsAxisRange *range, long v)
{
    if (!range) return;
    if (v < range->low) range->low = v;
    if (v > range->high) range->high = v;
}

/* FT=1024, ordinary FrameTime<=13107: 12 full steps, then
   k<=52416. Every shorter residual sum lies between its prefix
   value and its checked full (or last maximal partial) sum.
   Damping contracts toward zero, so the optional interval,
   initialized to include zero, covers every possible output.
   end is the exact output for F=13107, not a velocity extremum. */
static int physics_thrust_axis(long v, long a, long damping,
    PhysicsAxisRange *range)
{
    unsigned int step;
    long partial, factor;
    if (range) {
        range->low = range->high = 0L;
        include_axis(range, v);
    }
    for (step = 0U; step < 12U; ++step) {
        if (!dms_d1_add32(v, a, &v)) return 0;
        include_axis(range, v);
        if (!dms_d1_mul_fixed32(v, 65536L-damping, &v)) return 0;
    }
    if (!dms_d1_mul_fixed32(a, 52416L, &partial) ||
        !dms_d1_add32(v, partial, &v)) return 0;
    include_axis(range, v);
    if (!dms_d1_mul_fixed32(52416L, damping, &factor) ||
        !dms_d1_mul_fixed32(v, 65536L-factor, &v)) return 0;
    if (range) range->end = v;
    return 1;
}

/* Passive drag accumulates a factor, not repeatedly rounded velocity. */
static int physics_drag_factor(long drag, long *factor)
{
    unsigned int step;
    long partial;
    *factor=65536L;
    for (step=0U;step<12U;++step)
        if (!dms_d1_mul_fixed32(*factor,65536L-drag,factor)) return 0;
    return dms_d1_mul_fixed32(52416L,drag,&partial) &&
        dms_d1_mul_fixed32(*factor,65536L-partial,factor);
}

/* Conditional ordinary local-player rotation pass, PHYSICS.C.
   Control processing and collisions can change the input; this is a
   bounded snapshot diagnostic, not simulation of the next actual frame.
   Nonstandard damping/mass with representable source intermediates are
   outside the supported contraction profile, not proven corrupt. */
static int player_rotation(Reader *r, const unsigned char *p)
{
    unsigned int j, nonzero = 0U;
    long drag, damping, accel, reciprocal;
    if (p[4] != 4U || p[11] != 1U || (p[13] & 2U)) return 1;
    for (j = 0U; j < 6U; ++j)
        if (le32(p+130U+4U*j)) nonzero = 1U;
    drag = signed32(p+122U);
    if (!nonzero) return 1;
    if (!drag) return player_orientation(r, p);
    /* The original computes signed (5*drag)/2 before damping. */
    if (drag < -429496729L || drag > 429496729L) {
        r->report->section = "player rotation drag arithmetic";
        return reference_error(r);
    }
    damping = (drag*5L)/2L;
    if (drag < 0L || damping > 65536L) {
        r->report->section = "player rotation damping profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    if (!(p[156] & 0x40U)) return player_orientation(r, p);
    if (!physics_reciprocal(r, p, "player rotation mass reciprocal",
                          "player rotation mass profile", &reciprocal)) return 0;
    for (j = 0U; j < 3U; ++j) {
        if (!dms_d1_mul_fixed32(signed32(p+142U+4U*j), reciprocal, &accel)) {
            r->report->section = "player rotation acceleration arithmetic";
            return reference_error(r);
        }
        if (!physics_thrust_axis(signed32(p+130U+4U*j), accel, damping, 0)) {
            r->report->section = "player rotation integration arithmetic";
            return reference_error(r);
        }
    }
    return player_orientation(r, p);
}

/* Release-path linear consumer, before the first FVI query (PHYSICS.C
   590-749). No rotational 5/2 multiplier, no movement simulation or
   collision retries. Zero drag skips thrust regardless of the flag. */
typedef struct PlayerSweep {
    long low[3], high[3], end[3];
    unsigned int possible, at_max;
} PlayerSweep;

static int player_linear(Reader *r, const unsigned char *p, PlayerSweep *sweep)
{
    unsigned int j, nonzero = 0U, uses_thrust, uncertain = 0U;
    long drag, reciprocal = 0L, accel, v, pos, factor = 65536L, tmp;
    PhysicsAxisRange range;
    sweep->possible = sweep->at_max = 0U;
    if (p[4] != 4U || p[11] != 1U || (p[13] & 2U)) return 1;
    for (j = 0U; j < 6U; ++j)
        if (le32(p+94U+4U*j)) nonzero = 1U;
    if (!nonzero) return 1;
    drag = signed32(p+122U);
    if (drag < -2147418111L) {
        r->report->section = "player linear drag arithmetic";
        return reference_error(r);
    }
    if (drag < 0L || drag > 65536L) {
        r->report->section = "player linear damping profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    uses_thrust = drag && (p[156] & 0x40U);
    if (uses_thrust) {
        if (!physics_reciprocal(r, p, "player linear mass reciprocal",
                              "player linear mass profile", &reciprocal)) return 0;
    } else if (drag) {
        /* Source combines the damping factors before scaling v once.
           Compute the exact F_max witness; all shorter factors lie
           in [0,Q]. The checked multiplications cannot fail here. */
        if (!physics_drag_factor(drag,&factor)) {
            r->report->section = "player linear integration arithmetic";
            return reference_error(r);
        }
    }
    for (j = 0U; j < 3U; ++j) {
        v = signed32(p+94U+4U*j);
        if (uses_thrust) {
            if (!dms_d1_mul_fixed32(signed32(p+106U+4U*j), reciprocal, &accel)) {
                r->report->section = "player linear acceleration arithmetic";
                return reference_error(r);
            }
            if (!physics_thrust_axis(v, accel, drag, &range)) {
                r->report->section = "player linear integration arithmetic";
                return reference_error(r);
            }
        } else {
            range.low = v < 0L ? v : 0L;
            range.high = v > 0L ? v : 0L;
            if (!dms_d1_mul_fixed32(v, factor, &range.end)) {
                r->report->section = "player linear integration arithmetic";
                return reference_error(r);
            }
        }
        pos = signed32(p+18U+4U*j);
        /* F<=13107<Q: displacement always fits. Check the actual
           endpoint separately so a definite wrap is not confused
           with failure of the conservative all-frame envelope. */
        if (!dms_d1_mul_fixed32(range.end, 13107L, &tmp) ||
            !dms_d1_add32(pos, tmp, &tmp)) {
            r->report->section = "player linear destination arithmetic";
            return reference_error(r);
        }
        sweep->end[j] = tmp;
        if (tmp != pos) sweep->at_max = 1U;
        if (!dms_d1_mul_fixed32(range.low, 13107L, &tmp) ||
            !dms_d1_add32(pos, tmp, &sweep->low[j]) ||
            !dms_d1_mul_fixed32(range.high, 13107L, &tmp) ||
            !dms_d1_add32(pos, tmp, &sweep->high[j])) uncertain = 1U;
        else if (sweep->low[j] != pos || sweep->high[j] != pos)
            sweep->possible = 1U;
    }
    if (uncertain) {
        r->report->section = "player linear destination profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    return 1;
}

/* Reconstruct a single segment on demand from the retained index/cache. */
static int position_vertices(Reader *r, unsigned int segment,
    unsigned int ids[8], long points[24])
{
    PositionContext *ctx = r->positions;
    unsigned int i, j;
    unsigned char b[12];
    for (i = 0U; i < 8U; ++i) {
        ids[i] = ctx->index->segments[segment].vertices[i];
        if (!dms_d1_vertices_read(&ctx->vertices, ids[i], b)) return 0;
        for (j = 0U; j < 3U; ++j) points[3U*i+j] = signed32(b+4U*j);
    }
    return 1;
}

/* Initial finite-radius wall masks, only when the independent center
   test accepted the declared segment and motion is possible. These
   are conditional first-segment prerequisites, not FVI traversal.
   PHYSICS.C supplies saved size; COLLIDE.C enables player/wall pairs. */
static int player_fvi_masks(Reader *r, const unsigned char *p,
    const PlayerSweep *sweep, unsigned int center_mask)
{
    unsigned int ids[8], i, segment, internal, start_mask = 0U;
    long points[24], start[3], radius;
    DmsD1PointMasks masks = {0U,0U,0U};
    DmsD1FaceBounds bounds;
    DmsD1OrdinaryContacts contacts;
    DmsD1ContactProfile special;
    if (!r->positions || center_mask || !sweep->possible) return 1;
    radius = signed32(p+66U);
    if (radius < 0L) {
        r->report->section = "player FVI radius profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    segment = le16(p+14U);
    if (!position_vertices(r, segment, ids, points)) {
        r->report->section = "player FVI geometry read";
        r->status = DMS_D1_STRUCTURE_POSITION;
        return 0;
    }
    internal = 63U & ~(r->geometry->boundary[segment] | r->geometry->external[segment]);
    for (i = 0U; i < 3U; ++i) start[i] = signed32(p+18U+4U*i);
    if (sweep->at_max) {
        if (!dms_d1_point_masks(ids, points, internal, start,
                                (unsigned long)radius, &masks)) {
            r->report->section = "player FVI start mask arithmetic";
            return reference_error(r);
        }
        start_mask = masks.face;
        if (!dms_d1_point_masks(ids, points, internal, sweep->end,
                                (unsigned long)radius, &masks)) {
            r->report->section = "player FVI destination mask arithmetic";
            return reference_error(r);
        }
    }
    /* The box includes the start, so it covers both finite-radius
       mask calls even when the exact maximum frame makes no motion.
       A failed envelope is not a witnessed arithmetic overflow. */
    if (!dms_d1_box_faces(ids, points, internal, sweep->low, sweep->high,
                          (unsigned long)radius, &bounds)) {
        r->report->section = "player FVI mask profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    /* Independent exact maximum-frame diagnostics after the all-frame
       mask gate, with ordinary precedence retained. They do not model
       earlier recursive calls or certify any shorter frame. */
    if (sweep->at_max && !dms_d1_first_ordinary_contacts(ids, points, internal,
        r->geometry->external[segment], start, sweep->end, (unsigned long)radius,
        start_mask, masks.face, &contacts)) {
        r->report->section = "player FVI ordinary contact profile";
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return 0;
    }
    if (sweep->at_max) {
        special = dms_d1_first_special_contacts(ids, points, internal,
            r->geometry->external[segment], start, sweep->end, (unsigned long)radius,
            start_mask, masks.face, &contacts);
        if (special != DMS_D1_CONTACT_PROFILE_CHECKED) {
            r->report->section = special == DMS_D1_CONTACT_PROFILE_INDETERMINATE ?
                "player FVI special undefined parameters" : "player FVI special contact profile";
            r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
            return 0;
        }
    }
    return 1;
}

static int position_mask(void *context, unsigned int segment,
    const long point[3], unsigned int *mask)
{
    Reader *r = (Reader *)context;
    unsigned int ids[8], internal;
    long points[24];
    if (!position_vertices(r, segment, ids, points)) return 0;
    internal = 63U & ~(r->geometry->boundary[segment] | r->geometry->external[segment]);
    return dms_d1_point_mask(ids, points, internal, point, mask);
}

/* Called only after the record's active segment index is checked. */
static int position(Reader *r, unsigned int segment, const unsigned char *raw,
    unsigned long offset, int ai, unsigned int *observed_mask)
{
    PositionContext *ctx = r->positions;
    DmsD1PositionReport *p;
    DmsD1LocationReport *l;
    DmsD1PointLocation location;
    unsigned int i, mask, found;
    long point[3];
    if (!ctx) return 1;
    p = ctx->report;
    l = ctx->locations;
    for (i = 0U; i < 3U; ++i) point[i] = signed32(raw+4U*i);
    if (l) {
        location = dms_d1_locate_point(r->segments, segment,
            r->geometry->children[segment], point, position_mask, r, &mask, &found);
        if (location == DMS_D1_POINT_FAILED) goto failed;
        if (location == DMS_D1_POINT_ALTERNATIVE) {
            if (ai) {
                if (!l->ai_alternative) {
                    l->first_ai_alternative_offset = offset;
                    l->first_ai_alternative_segment = found;
                }
                ++l->ai_alternative;
            } else {
                if (!l->objects_alternative) {
                    l->first_object_alternative_offset = offset;
                    l->first_object_alternative_segment = found;
                }
                ++l->objects_alternative;
            }
        } else if (location == DMS_D1_POINT_NOT_FOUND) {
            if (ai) ++l->ai_unmatched;
            else ++l->objects_unmatched;
        }
    } else if (!position_mask(r, segment, point, &mask)) goto failed;
    if (observed_mask) *observed_mask = mask;
    if (ai) {
        ++p->ai_points;
        if (mask) {
            if (!p->ai_outside) {
                p->first_ai_offset = offset;
                p->first_ai_mask = mask;
            }
            ++p->ai_outside;
        }
    } else {
        ++p->objects;
        if (mask) {
            if (!p->objects_outside) {
                p->first_object_offset = offset;
                p->first_object_mask = mask;
            }
            ++p->objects_outside;
        }
    }
    return 1;
failed:
    r->report->section = ai ? "AI position calculation" : "object position calculation";
    r->status = DMS_D1_STRUCTURE_POSITION;
    return 0;
}

/* Select potentially reachable post-control motion, after the checked
   center. The precise CT_WEAPON speed gate and linear arithmetic run
   on the reread mover, after the earlier object/pair prerequisites. */
static int weapon_motion_candidate(Reader *r, const unsigned char *p,
                                  unsigned int center_mask)
{
    if (!r->positions || !r->fvi || center_mask || p[4]!=5U ||
        p[11]!=1U || (p[13] & 2U) || signed32(p+90U)<13107L) return 0;
    if (p[10]==0U) return 1;
    return p[10]==9U && p[5]<r->resources->weapons && p[5]<30U &&
        p[5]!=14U && !r->resources->homing[p[5]];
}

/* Conditional exact maximum-frame input to the first sphere query:
   control speed cap precedes independent saved thrust/drag. A zero
   result skips this query; a negative result holds the snapshot.
   No target tracking, low-speed deletion phase, rotation or earlier
   object visit is simulated. */
static int weapon_motion(Reader *r, const unsigned char *p, long v[3])
{
    unsigned long mag[3], n, speed;
    unsigned int j, active=0U, uses_thrust;
    long limit, scale, drag, reciprocal=0L, accel, factor=65536L;
    PhysicsAxisRange range;
    for (j=0U;j<3U;++j) {
        n=le32(p+94U+4U*j);
        v[j]=signed32(p+94U+4U*j);
        mag[j]=n>=0x80000000UL ? 0xffffffffUL-n+1UL : n;
    }
    if (p[10]==9U) {
        /* Same conservative survival gate as #251. No assumption
           about the unsaved FrameCount deletion phase. */
        if (!dms_d1_force_quick(mag[0],mag[1],mag[2],&speed) || speed<131072UL)
            return 0;
        if (r->fvi->weapon_thrust_nonzero[p[5]]) {
            limit=signed32(r->fvi->weapon_speed[p[5]][r->difficulty]);
            if (limit<0L) {
                r->report->section="weapon controller speed cap profile";
                goto held;
            }
            if (speed>(unsigned long)limit) {
                if (!dms_d1_div_fixed32(limit,(long)speed,&scale)) {
                    r->report->section="weapon controller speed cap profile";
                    goto held;
                }
                for (j=0U;j<3U;++j)
                    if (!dms_d1_mul_fixed32(v[j],scale,&v[j])) {
                        r->report->section="weapon controller speed cap profile";
                        goto held;
                    }
            }
        }
    }
    for (j=0U;j<3U;++j)
        if (v[j] || le32(p+106U+4U*j)) active=1U;
    if (!active) return 0; /* early exit before reading drag or mass */
    drag=signed32(p+122U);
    if (!drag) return 1;
    if (drag<0L || drag>65536L) {
        r->report->section="weapon linear damping profile";
        goto held;
    }
    uses_thrust=(p[156]&0x40U)!=0U;
    if (uses_thrust) {
        if (!physics_reciprocal(r,p,"weapon linear mass reciprocal",
                                "weapon linear mass profile",&reciprocal)) goto held;
    } else if (!physics_drag_factor(drag,&factor)) {
        r->report->section="weapon linear integration profile";
        goto held;
    }
    for (j=0U;j<3U;++j) {
        if (uses_thrust) {
            if (!dms_d1_mul_fixed32(signed32(p+106U+4U*j),reciprocal,&accel)) {
                r->report->section="weapon linear acceleration profile";
                goto held;
            }
            if (!physics_thrust_axis(v[j],accel,drag,&range)) {
                r->report->section="weapon linear integration profile";
                goto held;
            }
            v[j]=range.end;
        } else if (!dms_d1_mul_fixed32(v[j],factor,&v[j])) {
            r->report->section="weapon linear integration profile";
            goto held;
        }
    }
    return 1;
held:
    r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
    return -1;
}

/* Only live records are checked. The loader rebuilds object next/prev links;
   spare union members and unused slots can retain stale bytes. */
static int check_record(Reader *r, RecordKind kind, const unsigned char *p,
    unsigned long index)
{
    unsigned int i, n, flags, side, front, back, center_mask = 0U;
    PlayerSweep sweep = {{0L,0L,0L},{0L,0L,0L},{0L,0L,0L},0U,0U};
    unsigned long link, timer;
    const char *error;
    switch (kind) {
        case OBJECT:
            if (index == r->player_object) {
                if (p[4] != 4U && p[4] != 12U) return reference_error(r);
                /* Normal single-player restore uses Player_num == 0. */
                if (p[5] != 0U) {
                    r->report->section = "player object id";
                    return reference_error(r);
                }
                /* The normal single-player save hotkey is disabled
                   during Player_is_dead. OBJ_GHOST is a transient local
                   death state; its global sequencer is not serialized.
                   Preserve structural preview, but reject this state
                   with resources. Pending OF_SHOULD_BE_DEAD alone can
                   precede the sequence and is not rejected here. */
                if (r->resources && p[4] == 12U) {
                    r->report->section = "local player death state";
                    r->status = DMS_D1_STRUCTURE_RESOURCE;
                    return 0;
                }
                /* FUELCEN.C accesses these raw movement-union words
                   unconditionally when the station countdown is active.
                   Bias signed encodings for later headroom comparisons. */
                r->player_rotvel_x = le32(p + 130U) ^ 0x80000000UL;
                r->player_rotvel_z = le32(p + 138U) ^ 0x80000000UL;
            }
            if (!dms_d1_object_record(&r->object_refs, r->objects, (unsigned int)index, p))
                return reference_error(r);
            if (p[4] == 255U) return 1;
            if (p[4] > 14U || le16(p + 14U) >= r->segments ||
                (p[11] != 0U && p[11] != 1U && p[11] != 3U) || p[12] > 7U)
                return reference_error(r);
            if (!dms_d1_ai_object(&r->ai, (unsigned int)index, p))
                return reference_error(r);
            if (index == r->player_object &&
                (!player_rotation(r, p) || !player_linear(r, p, &sweep))) return 0;
            if (r->positions && r->positions->locations) {
                dms_d1_ai_proof_owner(&r->positions->proof, (unsigned int)index, p);
                r->positions->ai_consumer_facts[(unsigned int)index] =
                    (unsigned char)dms_d1_ai_consumer_object(p);
            }
            if (r->resources && !dms_d1_resource_object(r->resources, p)) {
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->explosion_bitmaps && !dms_d1_resource_secondary_preload(
                r->explosion, r->explosion_bitmaps, p)) {
                r->report->section = "secondary explosion preload";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->integrated) {
                if (!dms_d1_resource_saved_sprite_paging(r->explosion_bitmaps, p))
                    return resource_error(r, p[12] == 4U ? "saved hostage preload" : "saved powerup preload");
                if (!dms_d1_resource_saved_sprite(r->resources, r->powerup_bitmaps,
                        &r->integrated->actors, p))
                    return resource_error(r, "saved sprite bitmap");
                if (!dms_d1_resource_saved_pickup_sound(r->resources, &r->integrated->actors, p))
                    return resource_error(r, "saved pickup sound");
                if (p[4] == 2U) {
                    /* dms_d1_resource_object already bounded this ID. */
                    error = dms_d1_resource_robot_set(r->integrated, &r->checks, 1UL << p[5], 0);
                    if (error) return resource_error(r, error);
                }
            } else if (r->explosion_bitmaps && !dms_d1_resource_saved_powerup_preload(
                r->explosion_bitmaps, p)) {
                return resource_error(r, "saved powerup preload");
            }
            if (r->powerup_expiry && !dms_d1_resource_saved_powerup_expiry(
                r->resources, r->explosion_bitmaps, r->powerup_expiry, p)) {
                r->report->section = "saved powerup expiry";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->life_death && !dms_d1_resource_life_death(r->resources,
                r->explosion_bitmaps, r->life_death, p, r->difficulty)) {
                r->report->section = "object life death payload";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->life_death && !dms_d1_resource_smart_child(r->resources,
                r->explosion_bitmaps, r->life_death, p, r->difficulty)) {
                r->report->section = "smart child resource";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->smart) {
                error = dms_d1_resource_smart_creation(r->resources,
                    r->explosion_bitmaps, r->life_death, r->smart, p, r->difficulty);
                if (error) {
                    r->report->section = error;
                    r->status = DMS_D1_STRUCTURE_RESOURCE;
                    return 0;
                }
            }
            /* Resource validation above bounds the CT_AI robot index.
               The AI switch selects normal boss (1) or super boss (2). */
            if (r->resources && p[10] == 1U) {
                unsigned int boss = r->resources->boss_flags[p[5]];
                if (boss > 2U) {
                    r->report->section = "AI boss resource flag";
                    r->status = DMS_D1_STRUCTURE_RESOURCE;
                    return 0;
                }
                if (boss) r->boss_ai = 1;
            }
            if (!position(r, le16(p + 14U), p + 18U,
                r->report->offset - 264UL + 18UL, 0, &center_mask)) return 0;
            if (weapon_motion_candidate(r,p,center_mask))
                r->weapon_movers[index/8UL] |= (unsigned char)(1U << (index%8UL));
            if (index == r->player_object) {
                if (!player_fvi_masks(r, p, &sweep, center_mask)) return 0;
                if (r->positions && r->fvi && !center_mask && sweep.at_max) {
                    r->sphere_active = 1U;
                    r->sphere_segment = le16(p+14U);
                    r->sphere_player_signature = le32(p);
                    r->sphere_radius = signed32(p+66U);
                    for (i = 0U; i < 3U; ++i) {
                        r->sphere_start[i] = signed32(p+18U+4U*i);
                        r->sphere_end[i] = sweep.end[i];
                    }
                }
            }
            break;
        case WALL:
            if (r->resources && !dms_d1_resource_wall(r->resources, p)) {
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            link = le32(p + 4U);
            if (le32(p) >= r->segments || (link > 5UL && link != 0xffffffffUL))
                return reference_error(r);
            r->wall_segment[index] = (unsigned int)le32(p);
            r->wall_side[index] = link == 0xffffffffUL ? 65535U : (unsigned int)link;
            r->wall_type[index] = p[16];
            r->wall_state[index] = p[18];
            link = le32(p + 12U);
            if ((link != 0xffffffffUL && link >= r->walls) || p[16] > 5U || p[18] > 3U)
                return reference_error(r);
            r->wall_link[index] = link == 0xffffffffUL ? 65535U : (unsigned int)link;
            if (r->integrated) {
                if (!dms_d1_resource_wall_paging(&r->integrated->walls, p))
                    return resource_error(r, "wall preload");
                if (p[16] == 2U) {
                    error = dms_d1_resource_wall_action(r->resources, &r->integrated->walls,
                        r->explosion_bitmaps, p, DMS_D1_WALL_OPEN);
                    if (!error) error = dms_d1_resource_wall_action(r->resources,
                        &r->integrated->walls, r->explosion_bitmaps, p, DMS_D1_WALL_CLOSE);
                    if (error) return resource_error(r, error);
                } else if (p[16] == 1U) {
                    error = dms_d1_resource_wall_action(r->resources, &r->integrated->walls,
                        r->explosion_bitmaps, p, DMS_D1_WALL_BLAST);
                    if (error) return resource_error(r, error);
                }
            }
            if (p[19] != 255U && (unsigned int)p[19] + 1U > r->required_triggers)
                r->required_triggers = (unsigned int)p[19] + 1U;
            break;
        case DOOR:
            link = le32(p);
            if (link < 1UL || link > 2UL) return reference_error(r);
            for (i = 0U; i < (unsigned int)link; ++i) {
                front = le16(p + 4U + 2U*i);
                back = le16(p + 8U + 2U*i);
                if (front >= r->walls || back >= r->walls || front == back ||
                    r->wall_type[front] != 2U || r->wall_type[back] != 2U ||
                    r->door_seen[front] || r->door_seen[back])
                    return reference_error(r);
                /* The engine locates the opposite wall through the
                   connected segment and its reciprocal side. Check the
                   actual pair when that level topology is available. */
                if (r->geometry && r->wall_state[le16(p + 4U)] != 0U &&
                    (r->wall_side[front] >= 6U || r->wall_side[back] >= 6U ||
                     r->geometry->children[r->wall_segment[front]][r->wall_side[front]] !=
                        r->wall_segment[back] ||
                     r->geometry->children[r->wall_segment[back]][r->wall_side[back]] !=
                        r->wall_segment[front])) {
                    r->report->section = "door face pair";
                    return reference_error(r);
                }
                r->door_seen[front] = r->door_seen[back] = 1U;
            }
            /* First front wall selects the active door clock consumer. */
            if (!dms_d1_door_time(le32(p + 12U), (unsigned int)link,
                r->wall_state[le16(p + 4U)])) {
                r->report->section = "door timer";
                return reference_error(r);
            }
            break;
        case TRIGGER:
            n = le16(p + 12U);
            flags = le16(p + 1U);
            if (n > 10U) return reference_error(r);
            for (i = 0U; i < n; ++i) {
                side = le16(p + 34U + 2U*i);
                /* Matcen links use a segment only. Door/illusion links use both. */
                if ((flags & SEGMENT_TRIGGER_FLAGS) && le16(p + 14U + 2U*i) >= r->segments)
                    return reference_error(r);
                if ((flags & WALL_TRIGGER_FLAGS) && side > 5U) return reference_error(r);
            }
            break;
        case ROBOT_CENTER:
            if (le16(p + 12U) >= r->segments || le16(p + 14U) >= 50U)
                return reference_error(r);
            if (r->geometry && (le16(p + 12U) != r->geometry->robot_original_segment[index] ||
                le16(p + 14U) != r->geometry->robot_station[index]))
                return reference_error(r);
            r->robot_segment[index] = le16(p + 12U);
            r->robot_station[index] = le16(p + 14U);
            if (r->integrated) {
                /* A saved factory row nominates possible IDs via a
                   32-bit unsigned bitset; clip paging is unconditional. */
                error = dms_d1_resource_robot_set(r->integrated, &r->checks, le32(p), 1);
                if (error) return resource_error(r, error);
            }
            break;
        case FUEL_CENTER:
            link = le32(p);
            if (link < 1UL || link > 4UL || le32(p + 4U) >= r->segments)
                return reference_error(r);
            if (r->geometry && (link != r->geometry->station_type[index] ||
                le32(p + 4U) != r->geometry->station_segment[index]))
                return reference_error(r);
            r->station_type[index] = (unsigned char)link;
            r->station_segment[index] = (unsigned int)le32(p + 4U);
            for (i = 0U; i < index; ++i) {
                if (r->station_segment[i] == r->station_segment[index])
                    return reference_error(r);
            }
            /* FUELCEN.C ticks every destroyed type-3 station, even
               on boss levels without a visible reactor object.
               Bound the saved signed Timer for nonnegative elapsed
               time, including the overwritten size expression and
               post-threshold flash multiplication. Future elapsed
               time still needs independent headroom. */
            if (link == 3UL && r->reactor_destroyed) {
                timer = le32(p + 20U);
                if ((timer >= 0x80000000UL && timer < 0xfe4c0000UL) ||
                    (timer < 0x80000000UL &&
                     timer > (50UL - 5UL*r->difficulty)*65536UL + 0x07ffffffUL))
                    r->reactor_station_time_bad = 1;
            }
            break;
        default: break;
    }
    return 1;
}

#define EXPLOSION_SET_BYTES ((DMS_D1_OBJECT_LIMIT + 7U) / 8U)

static void mark_explosion_target(unsigned char spawn[EXPLOSION_SET_BYTES],
    unsigned char deletion[EXPLOSION_SET_BYTES], const unsigned char record[264])
{
    unsigned int actions, target;
    unsigned char mask;
    if (record[13] & 2U) return; /* deleted before object movement */
    actions = dms_d1_explosion_actions(record);
    if (!actions) return;
    /* The preceding structural object check bounded this target. */
    target = le16(record + 166U);
    mask = (unsigned char)(1U << (target % 8U));
    if (actions & DMS_D1_EXPLOSION_SPAWN) spawn[target / 8U] |= mask;
    if (actions & DMS_D1_EXPLOSION_DELETE) deletion[target / 8U] |= mask;
}

/* Targets may precede or follow their explosion records. Revisit only
   selected slots, at most once each, after the ordinary object pass. */
static int explosion_targets(Reader *r, unsigned long start,
    const unsigned char spawn[EXPLOSION_SET_BYTES],
    const unsigned char deletion[EXPLOSION_SET_BYTES])
{
    unsigned char record[264], mask;
    unsigned int i;
    unsigned long end = r->report->offset, offset;
    int moved = 0;
    for (i = 0U; i < r->objects; ++i) {
        mask = (unsigned char)(1U << (i % 8U));
        if (!((spawn[i / 8U] | deletion[i / 8U]) & mask)) continue;
        r->report->section = "explosion target model";
        offset = start + 264UL * i;
        if (fseek(r->file, (long)offset, SEEK_SET) != 0) goto io;
        moved = 1;
        r->report->offset = offset;
        if (!take(r, record, sizeof(record))) return 0;
        if (!dms_d1_resource_explosion_spawn_index(record, spawn[i / 8U] & mask)) {
            r->report->section = "explosion spawn robot index";
            r->status = DMS_D1_STRUCTURE_RESOURCE;
            return 0;
        }
        if (!dms_d1_resource_explosion_spawn_sound(r->explosion, record, spawn[i / 8U] & mask)) {
            r->report->section = "explosion spawn sound";
            r->status = DMS_D1_STRUCTURE_RESOURCE;
            return 0;
        }
        if (!dms_d1_resource_explosion_spawn_vclip(r->resources, r->explosion, record, spawn[i / 8U] & mask)) {
            r->report->section = "explosion spawn vclip";
            r->status = DMS_D1_STRUCTURE_RESOURCE;
            return 0;
        }
        if (!dms_d1_resource_explosion_spawn_bitmaps(r->resources, r->explosion,
                r->explosion_bitmaps, record, spawn[i / 8U] & mask)) {
            r->report->section = "explosion spawn bitmap";
            r->status = DMS_D1_STRUCTURE_RESOURCE;
            return 0;
        }
        if (r->integrated) {
            const char *error = dms_d1_resource_integrated_contents(r->integrated,
                &r->checks, record, spawn[i / 8U] & mask, r->force_bad);
            if (error) return resource_error(r, error);
        } else {
            if (!dms_d1_resource_explosion_contents(r->resources, r->contained,
                    record, spawn[i / 8U] & mask)) {
                r->report->section = "explosion spawn contents";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (!dms_d1_resource_explosion_content_bitmaps(r->resources, r->contained,
                    r->powerup_bitmaps, record, spawn[i / 8U] & mask)) {
                r->report->section = "explosion spawn powerup bitmap";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->powerup_expiry && !dms_d1_resource_explosion_content_expiry(
                    r->resources, r->contained, r->explosion_bitmaps, r->powerup_expiry,
                    record, spawn[i / 8U] & mask)) {
                r->report->section = "explosion spawn powerup expiry";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->life_death && !dms_d1_resource_explosion_content_death(
                    r->resources, r->contained, r->explosion_bitmaps, r->life_death,
                    record, spawn[i / 8U] & mask, r->difficulty)) {
                r->report->section = "explosion spawn powerup death";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
            if (r->force && !dms_d1_resource_explosion_content_force(
                    r->resources, r->contained, record, spawn[i / 8U] & mask, r->force_bad)) {
                r->report->section = "explosion spawn powerup force";
                r->status = DMS_D1_STRUCTURE_RESOURCE;
                return 0;
            }
        }
        if (!dms_d1_resource_explosion_target(r->resources, record,
                spawn[i / 8U] & mask, deletion[i / 8U] & mask)) {
            r->status = DMS_D1_STRUCTURE_RESOURCE;
            return 0;
        }
    }
    if (moved && fseek(r->file, (long)end, SEEK_SET) != 0) goto io;
    r->report->offset = end;
    r->report->section = "objects";
    return 1;
io:
    r->status = DMS_D1_STRUCTURE_IO;
    return 0;
}

/* Initial local-player candidates in the recorded segment.
   Single-player first query has an empty ignore list. The weapon
   relation is directional (candidate first); no other mover modeled.
   STATE.C rebuilds next/prev links from segment IDs. Process already
   validated records, retaining earlier diagnostic precedence rather
   than claiming runtime hit order or positions after other updates. */
static int player_sphere_candidates(Reader *r, unsigned long start)
{
    unsigned char p[264];
    long center[3], radius;
    unsigned int i, j;
    DmsD1SphereScale mover, target;
    DmsD1SphereContact result;
    DmsD1PlayerWeaponRelation relation;
    unsigned long end = r->report->offset;
    if (!r->sphere_active) return 1;
    if (fseek(r->file,(long)start,SEEK_SET) != 0) goto io;
    r->report->offset = start;
    for (i = 0U; i < r->objects; ++i) {
        if (!take(r,p,sizeof(p))) return 0;
        if (i == r->player_object || (p[13] & 2U) ||
            le16(p+14U) != r->sphere_segment) continue;
        mover = target = DMS_D1_SPHERE_FULL;
        switch (p[4]) {
            case 2U: /* Robot_info attack_type is a truth test. */
                if (p[5] >= r->resources->robots || p[5] >= 30U)
                    return reference_error(r);
                if (r->fvi->attack_type[p[5]])
                    target = DMS_D1_SPHERE_THREE_QUARTERS;
                break;
            case 4U: mover = target = DMS_D1_SPHERE_HALF; break;
            case 5U:
                relation = dms_d1_player_weapon_relation(p,
                    (unsigned int)r->player_object,r->sphere_player_signature,r->game_time,13107UL);
                if (relation == DMS_D1_WEAPON_RELATION_UNSUPPORTED) {
                    r->report->section = "player FVI weapon relation profile";
                    r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
                    return 0;
                }
                if (relation == DMS_D1_WEAPON_RELATED) continue;
                break; /* single-player: both radii full */
            case 3U: case 7U: case 9U: case 11U: break;
            default: continue; /* disabled pairs skipped */
        }
        if (!dms_d1_sphere_radius(r->sphere_radius,mover,signed32(p+66U),
                                  target,&radius)) {
            r->report->section = "player FVI object radius profile";
            r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
            return 0;
        }
        for (j = 0U; j < 3U; ++j) center[j] = signed32(p+18U+4U*j);
        if (!dms_d1_vector_sphere(r->sphere_start,r->sphere_end,center,radius,&result)) {
            r->report->section = "player FVI object sphere profile";
            r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
            return 0;
        }
    }
    if (r->report->offset != end) goto io;
    r->report->section = "objects";
    return 1;
io:
    r->report->section = "player FVI object scan";
    r->status = DMS_D1_STRUCTURE_IO;
    return 0;
}

/* The bounded marked weapon movers are visited after all resource and
   player checks. Retain one mover and one target record, not another
   whole object table. This is intentionally a frozen snapshot, not
   runtime object ordering, wall transparency or collision response. */
static int weapon_sphere_candidates(Reader *r, unsigned long start)
{
    unsigned char mover[264], target[264];
    unsigned long end=r->report->offset;
    unsigned int m,t,j,seg,moving,visited=0U;
    long a[3], b[3], c[3], v[3], step, radius;
    int motion;
    DmsD1SphereScale scale;
    DmsD1SphereContact result;
    DmsD1WeaponRelation relation;
    for (m=0U; m<r->objects; ++m) {
        if (!(r->weapon_movers[m/8U] & (1U << (m%8U)))) continue;
        visited=1U;
        r->report->offset=start+264UL*m;
        if (fseek(r->file,(long)r->report->offset,SEEK_SET)!=0) goto io;
        if (!take(r,mover,sizeof(mover))) return 0;
        /* Earlier marked records were fully validated; also recheck
           bounds before indexing resource rows on this reread. */
        if (!weapon_motion_candidate(r,mover,0U) || r->difficulty>=5U) {
            r->report->section="weapon FVI object scan";
            r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
            return 0;
        }
        motion=weapon_motion(r,mover,v);
        if (motion<0) return 0;
        if (!motion) continue;
        seg=le16(mover+14U);
        moving=0U;
        for (j=0U;j<3U;++j) {
            a[j]=signed32(mover+18U+4U*j);
            if (!dms_d1_mul_fixed32(v[j],13107L,&step) ||
                !dms_d1_add32(a[j],step,&b[j])) {
                r->report->section="weapon FVI destination profile";
                r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
                return 0;
            }
            if (step) moving=1U;
        }
        if (!moving) continue;
        if (fseek(r->file,(long)start,SEEK_SET)!=0) goto io;
        r->report->offset=start;
        for (t=0U;t<r->objects;++t) {
            if (!take(r,target,sizeof(target))) return 0;
            if (t==m || target[4]==255U || (target[13] & 2U) ||
                le16(target+14U)!=seg) continue;
            relation=dms_d1_weapon_relation(target,t,mover,m,r->game_time,13107UL);
            if (relation==DMS_D1_WEAPON_RELATION_UNSUPPORTED) {
                r->report->section="weapon FVI object relation profile";
                r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
                return 0;
            }
            if (relation==DMS_D1_WEAPON_RELATED ||
                !dms_d1_weapon_object_pair(target[4])) continue;
            scale=DMS_D1_SPHERE_FULL;
            if (target[4]==2U) {
                if (target[5]>=r->resources->robots || target[5]>=30U) {
                    r->report->section="weapon FVI object radius profile";
                    r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
                    return 0;
                }
                if (r->fvi->attack_type[target[5]])
                    scale=DMS_D1_SPHERE_THREE_QUARTERS;
            }
            if (!dms_d1_sphere_radius(signed32(mover+66U),DMS_D1_SPHERE_FULL,
                                      signed32(target+66U),scale,&radius)) {
                r->report->section="weapon FVI object radius profile";
                r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
                return 0;
            }
            for (j=0U;j<3U;++j) c[j]=signed32(target+18U+4U*j);
            if (!dms_d1_vector_sphere(a,b,c,radius,&result)) {
                r->report->section="weapon FVI object sphere profile";
                r->status=DMS_D1_STRUCTURE_UNSUPPORTED;
                return 0;
            }
        }
        if (r->report->offset!=end) goto io;
    }
    if (visited) {
        if (fseek(r->file,(long)end,SEEK_SET)!=0) goto io;
        r->report->offset=end;
        r->report->section="objects";
    }
    return 1;
io:
    r->report->section="weapon FVI object scan";
    r->status=DMS_D1_STRUCTURE_IO;
    return 0;
}

static int counted(Reader *r, const char *name, unsigned long min,
    unsigned long max, unsigned long width, RecordKind kind)
{
    unsigned char raw[4], record[264];
    unsigned long count, i, start, force_sources = 0UL;
    const char *force_error;
    unsigned char spawn[EXPLOSION_SET_BYTES], deletion[EXPLOSION_SET_BYTES];
    unsigned char smart[EXPLOSION_SET_BYTES];
    DmsD1SmartRefs ancestry;
    r->report->section = name;
    if (!take(r, raw, sizeof(raw))) return 0;
    count = le32(raw);
    if (count < min || count > max) {
        r->status = DMS_D1_STRUCTURE_COUNT;
        return 0;
    }
    /* Every caller bounds count before multiplication; widths are fixed. */
    if (!r->references) return consume(r, count * width);
    /* WALL.C uses ActiveDoors[Num_open_doors] as a spare slot. */
    if (kind == DOOR && count == 50UL) {
        r->report->section = "door list capacity";
        return reference_error(r);
    }
    if ((kind == OBJECT && r->player_object >= count) ||
        (kind == TRIGGER && r->required_triggers > count)) return reference_error(r);
    if (kind == OBJECT) r->objects = (unsigned int)count;
    if (kind == WALL) r->walls = (unsigned int)count;
    if (r->geometry && ((kind == ROBOT_CENTER && count != r->geometry->robot_centers) ||
        (kind == FUEL_CENTER && count != r->geometry->stations))) return reference_error(r);
    if (kind == ROBOT_CENTER) r->robot_centers = (unsigned int)count;
    if (kind == FUEL_CENTER) r->stations = (unsigned int)count;
    start = r->report->offset;
    if (kind == OBJECT && r->resources) {
        memset(spawn, 0, sizeof(spawn));
        memset(deletion, 0, sizeof(deletion));
        memset(smart, 0, sizeof(smart));
        if (r->force) dms_d1_force_limits_init(&r->force_limits);
    }
    for (i = 0UL; i < count; ++i) {
        if (!take(r, record, (unsigned int)width) || !check_record(r, kind, record, i)) return 0;
        if (kind == OBJECT && r->resources) {
            mark_explosion_target(spawn, deletion, record);
            if (r->force) {
                dms_d1_force_limits_record(&r->force_limits, record);
                force_sources |= dms_d1_force_sources(r->resources, r->life_death, record);
            }
            if (r->life_death) {
                dms_d1_smart_record(&ancestry, (unsigned int)i, record);
                /* Only a weapon source enters Laser_create_new's parent walk. */
                if (record[4] == 5U && dms_d1_resource_smart_child_id(
                        r->resources, r->life_death, record))
                    smart[i / 8U] |= (unsigned char)(1U << (i % 8U));
            }
        }
    }
    if (kind == OBJECT) {
        if (!dms_d1_object_links(&r->object_refs, r->objects)) return reference_error(r);
        if (r->life_death) {
            for (i = 0UL; i < count; ++i) {
                if ((smart[i / 8U] & (1U << (i % 8U))) &&
                    !dms_d1_smart_chain(&ancestry, r->objects, (unsigned int)i)) {
                    r->report->section = "smart child parent chain";
                    r->report->offset = start + 264UL * (i + 1UL);
                    r->status = DMS_D1_STRUCTURE_RESOURCE;
                    return 0;
                }
            }
        }
        if (r->force) {
            r->force_bad=0UL;
            for (i=0UL; i<30UL; ++i) {
                force_error=dms_d1_force_row(r->force, &r->force_limits, (unsigned int)i, r->difficulty);
                if (force_error) {
                    r->force_bad|=1UL<<i;
                    if (force_sources & (1UL<<i)) {
                        r->report->section=force_error;
                        r->report->offset=0UL; /* global snapshot envelope */
                        r->status=DMS_D1_STRUCTURE_RESOURCE;
                        return 0;
                    }
                }
            }
        }
        if (r->resources && !explosion_targets(r, start, spawn, deletion)) return 0;
        if (!player_sphere_candidates(r,start) || !weapon_sphere_candidates(r,start)) return 0;
    }
    if (kind == WALL) {
        for (i = 0UL; i < count; ++i) {
            unsigned int link = r->wall_link[i];
            if (link != 65535U && (link == i || r->wall_link[link] != i))
                return reference_error(r);
            /* WALL.C can turn the linked wall into a second door part.
               A reciprocal face of the same passage is not another part. */
            if (link != 65535U && r->wall_type[i] == 2U) {
                if (r->wall_type[link] != 2U) {
                    r->report->section = "linked door type";
                    return reference_error(r);
                }
                if (r->geometry) {
                    unsigned int a = r->wall_segment[i], b = r->wall_segment[link];
                    unsigned int s = r->wall_side[i], t = r->wall_side[link];
                    if (s >= 6U || t >= 6U ||
                        r->geometry->children[a][s] >= r->segments ||
                        r->geometry->children[b][t] >= r->segments ||
                        (r->geometry->children[a][s] == b &&
                         r->geometry->children[b][t] == a)) {
                        r->report->section = "linked door faces";
                        return reference_error(r);
                    }
                }
            }
        }
    }
    if (kind == DOOR) {
        /* Reopening a closing wall searches every active door part.
           Opening nonautomatic walls can legitimately leave the list
           without changing their state. Do not require their membership. */
        for (i = 0UL; i < r->walls; ++i) {
            if (r->wall_type[i] == 2U && r->wall_state[i] == 3U && !r->door_seen[i]) {
                r->report->section = "door reversal membership";
                return reference_error(r);
            }
        }
    }
    if (kind == FUEL_CENTER) {
        for (i = 0UL; i < r->robot_centers; ++i) {
            unsigned int station = r->robot_station[i];
            unsigned long j;
            if (station >= r->stations || r->station_type[station] != 4U ||
                (!r->geometry && r->station_segment[station] != r->robot_segment[i]))
                return reference_error(r);
            for (j = 0UL; j < i; ++j) {
                if (r->robot_station[j] == station) return reference_error(r);
            }
        }
        for (i = 0UL; i < count; ++i) {
            unsigned int j;
            if (r->station_type[i] != 4U) continue;
            for (j = 0U; j < r->robot_centers; ++j) {
                if (r->robot_station[j] == i) break;
            }
            if (j == r->robot_centers) return reference_error(r);
        }
    }
    return 1;
}

static int segment_sides(Reader *r)
{
    unsigned long i;
    unsigned char side[6];
    unsigned int wall;
    if (!r->references) return section(r, "segment sides", (unsigned long)r->segments * 36UL);
    r->report->section = "segment sides";
    for (i = 0UL; i < (unsigned long)r->segments * 6UL; ++i) {
        if (!take(r, side, sizeof(side))) return 0;
        wall = le16(side);
        if (wall != 65535U) {
            if (wall >= r->walls || r->wall_seen[wall] ||
                r->wall_segment[wall] != i / 6UL ||
                (r->wall_side[wall] != 65535U && r->wall_side[wall] != i % 6UL))
                return reference_error(r);
            r->wall_seen[wall] = 1U;
            /* Retain the actual owned side even for a saved sentinel. */
            r->wall_side[wall] = (unsigned int)(i % 6UL);
        }
        if (r->geometry && !dms_d1_geometry_texture(r->geometry,
            (unsigned int)(i / 6UL), (unsigned int)(i % 6UL),
            wall == 65535U ? 255U : r->wall_type[wall],
            r->resources->textures, le16(side + 2U), le16(side + 4U))) {
            r->report->section = "segment textures";
            r->status = DMS_D1_STRUCTURE_RESOURCE;
            return 0;
        }
    }
    for (i = 0UL; i < r->walls; ++i) {
        if (r->wall_side[i] != 65535U && !r->wall_seen[i]) return reference_error(r);
    }
    if (r->geometry) {
        for (i = 0UL; i < r->walls; ++i) {
            unsigned int a, b, s, j;
            if (r->wall_type[i] != 2U || r->wall_link[i] == 65535U) continue;
            /* The linked-face check has already established an internal
               child. Require its actual reciprocal side to own a door. */
            a = r->wall_segment[i];
            s = r->wall_side[i];
            b = r->geometry->children[a][s];
            for (j = 0U; j < r->walls; ++j) {
                if (r->wall_seen[j] && r->wall_type[j] == 2U &&
                    r->wall_segment[j] == b &&
                    r->geometry->children[b][r->wall_side[j]] == a) break;
            }
            if (j == r->walls) {
                r->report->section = "linked door opposite";
                return reference_error(r);
            }
        }
    }
    return 1;
}

static int reactor_triggers(Reader *r)
{
    unsigned char record[42];
    unsigned int i, count;
    r->report->section = "reactor triggers";
    if (!take(r, record, sizeof(record))) return 0;
    if (!r->references) return 1;
    count = le16(record);
    if (count > 10U) return reference_error(r);
    for (i = 0U; i < count; ++i) {
        if (le16(record + 2U + 2U*i) >= r->segments ||
            le16(record + 22U + 2U*i) > 5U) return reference_error(r);
    }
    return 1;
}

static int reactor_timer(Reader *r)
{
    unsigned char raw[8];
    r->report->section = "reactor timer";
    if (!take(r, raw, sizeof(raw))) return 0;
    if (r->references) {
        r->reactor_destroyed = le32(raw);
        r->reactor_seconds = le32(raw+4U);
    }
    return 1;
}

/* Conditional snapshot envelope for an uninterrupted rumble pass.
   The first station uses the saved seconds; any subsequent station
   in the same still-active countdown follows T' with flash <= 64,
   hence seconds >= -4. The death/level transition is not simulated.
   fixmul uses signed IMUL and SHRD 16: the endpoints are asymmetric.
   Caller has already checked the first seconds/range and station timers. */
static int reactor_rotation(Reader *r, unsigned int active)
{
    unsigned long deficit, amplitude, down, up;
    if (!active) return 1;
    if (r->reactor_seconds >= 0x80000000UL)
        deficit = 16UL + (0xffffffffUL - r->reactor_seconds + 1UL);
    else
        deficit = r->reactor_seconds < 16UL ? 16UL - r->reactor_seconds : 0UL;
    amplitude = 12288UL + 2048UL*deficit;
    down = amplitude/4UL + (active-1UL)*13312UL;
    up = amplitude/4UL - (amplitude+65535UL)/65536UL +
        (active-1UL)*13311UL;
    if (r->player_rotvel_x < down || r->player_rotvel_z < down ||
        r->player_rotvel_x > 0xffffffffUL-up ||
        r->player_rotvel_z > 0xffffffffUL-up) {
        r->report->section = "reactor rotation arithmetic";
        return reference_error(r);
    }
    return 1;
}

static int reactor_state(Reader *r)
{
    unsigned char record[20];
    unsigned long object;
    unsigned int i, active = 0U;
    r->report->section = "reactor state";
    if (!take(r, record, sizeof(record))) return 0;
    if (!r->references) return 1;
    object = le32(record + 16U);
    if (object != 0xffffffffUL && object >= r->objects) return reference_error(r);
    /* CNTRLCEN.C consumes this reference when present and seconds > 0,
       even without the destroyed flag. Do not require a dead-model type:
       an index can outlive the original object, but an unused slot is
       not a safe attachment target. */
    if (object != 0xffffffffUL && le32(record+12U) &&
        r->reactor_seconds && r->reactor_seconds < 0x80000000UL &&
        !dms_d1_object_live(&r->object_refs, r->objects, (unsigned int)object)) {
        r->report->section = "active dead reactor object";
        return reference_error(r);
    }
    /* FUELCEN.C clamps fc above 16 and evaluates 65536*(16-fc)
       before dividing by 32. Negative fc below -32751 exceeds signed
       32-bit range. Only an active type-3 station executes this path. */
    if (r->reactor_destroyed)
        for (i = 0U; i < r->stations; ++i)
            if (r->station_type[i] == 3U) ++active;
    if (active && r->reactor_seconds >= 0x80000000UL &&
        r->reactor_seconds < 0xffff8011UL) {
        r->report->section = "reactor countdown arithmetic";
        return reference_error(r);
    }
    if (r->reactor_station_time_bad) {
        r->report->section = "reactor station timer arithmetic";
        return reference_error(r);
    }
    return reactor_rotation(r, active);
}

/* AI.C executes these expressions for a boss in its death sequence.
   Use biased unsigned encodings to compare signed 32-bit values.
   This checks only elapsed subtraction and the six-second deadline;
   other boss arithmetic and actual executable overflow behavior remain open. */
static int boss_state(Reader *r)
{
    unsigned char raw[52];
    unsigned long now, start;
    if (!section(r, "AI cloak and boss state", 8UL * 16UL) ||
        !take(r, raw, sizeof(raw))) return 0;
    if (!r->boss_ai || !le32(raw+36U)) return 1;
    now = r->game_time ^ 0x80000000UL;
    start = le32(raw+32U) ^ 0x80000000UL;
    if (start > 0xffffffffUL - 6UL * 65536UL ||
        (now >= start ? now-start > 0x7fffffffUL :
                        start-now > 0x80000000UL)) {
        r->report->section = "boss death arithmetic";
        return reference_error(r);
    }
    return 1;
}

/* One streamed triple (previous center, inserted portal, next center).
   Separate an algebraic match from a narrowly eligible geometric exception. */
typedef struct AiPathPoint {
    unsigned int segment, mask;
    long point[3];
} AiPathPoint;

static int same_point(const long a[3], const long b[3])
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

static int ai_proof_center(Reader *r, unsigned int i, const AiPathPoint *p)
{
    unsigned int ids[8];
    long vertices[24], center[3];
    if (!position_vertices(r, p->segment, ids, vertices)) return 0;
    if (dms_d1_ai_center(vertices, 8U, center) && same_point(center, p->point))
        dms_d1_ai_proof_center(&r->positions->proof, i);
    return 1;
}

static int unique_side(const unsigned short children[6], unsigned int destination,
    unsigned int *side)
{
    unsigned int i, count = 0U;
    for (i = 0U; i < 6U; ++i) if (children[i] == destination) {
        *side = i;
        ++count;
    }
    return count == 1U;
}

static int ai_proof_portal(Reader *r, unsigned int i, const AiPathPoint *a,
    const AiPathPoint *b, const AiPathPoint *c)
{
    static const unsigned int face[6][4] = {
        {7U,6U,2U,3U}, {0U,4U,7U,3U}, {0U,1U,5U,4U},
        {2U,6U,5U,1U}, {4U,5U,6U,7U}, {3U,2U,1U,0U}
    };
    unsigned int from, back, j, k, ids[8], dest_ids[4], mask, local_ids[4];
    const DmsD1SegmentVertices *index = r->positions->index->segments;
    long vertices[24], portal[12], center[3], expected[3];
    DmsD1Side side;
    int exception = 0;

    if (a->segment == b->segment || b->segment != c->segment ||
        !unique_side(r->geometry->children[a->segment], b->segment, &from) ||
        !unique_side(r->geometry->children[b->segment], a->segment, &back))
        return 1;
    for (j = 0U; j < 4U; ++j) {
        local_ids[j] = index[a->segment].vertices[face[from][j]];
        dest_ids[j] = index[b->segment].vertices[face[back][j]];
    }
    for (j = 0U; j < 4U; ++j) {
        for (k = 0U; k < 4U && local_ids[j] != dest_ids[k]; ++k) {}
        if (k == 4U) return 1;
    }
    if (!position_vertices(r, a->segment, ids, vertices)) return 0;
    for (j = 0U; j < 4U; ++j)
        for (k = 0U; k < 3U; ++k) portal[3U*j+k] = vertices[3U*face[from][j]+k];
    if (!dms_d1_ai_center(portal, 4U, center) ||
        !dms_d1_ai_portal_point(a->point, center, expected) ||
        !same_point(expected, b->point)) return 1;
    if (b->mask == (1U << back)) {
        /* Only the original observed class: a triangulated entry face,
           its average already outside B, and predecessor accepts R. */
        if (!position_vertices(r, b->segment, ids, vertices)) return 0;
        for (j = 0U; j < 4U; ++j)
            for (k = 0U; k < 3U; ++k) portal[3U*j+k] = vertices[3U*face[back][j]+k];
        if (!dms_d1_side(dest_ids, portal, 1, &side)) return 0;
        if (side.type != DMS_D1_SIDE_QUAD) {
            if (!position_mask(r, b->segment, center, &mask)) return 0;
            if (mask == (1U << back)) {
                if (!position_mask(r, a->segment, b->point, &mask)) return 0;
                exception = !mask;
            }
        }
    }
    dms_d1_ai_proof_portal(&r->positions->proof, i, exception);
    return 1;
}

/* Stream the same AI block while interpreting only live references.
   Unused capacity is still consumed, but never treated as active data. */
static int ai_state(Reader *r)
{
    unsigned char record[DMS_D1_AI_LOCAL_BYTES];
    unsigned int i, j, previous = 0U, current, mask = 0U;
    AiPathPoint ring[3], *p;
    int proof = r->positions && r->positions->locations;
    if (!r->references) return section(r, "AI state", AI_BYTES);
    if (!section(r, "AI state", 8UL)) return 0;
    r->report->section = "AI local state";
    for (i = 0U; i < DMS_D1_AI_OBJECTS; ++i) {
        if (!take(r, record, DMS_D1_AI_LOCAL_BYTES)) return 0;
        if (!dms_d1_ai_local(&r->ai, i, record)) return reference_error(r);
        if (proof) dms_d1_ai_consumer_local(&r->positions->locations->ai_consumers,
            i, r->positions->ai_consumer_facts[i], record);
    }
    r->report->section = "AI path points";
    for (i = 0U; i < DMS_D1_AI_POINTS; ++i) {
        if (!take(r, record, DMS_D1_AI_POINT_BYTES)) return 0;
        if (!dms_d1_ai_point(&r->ai, i, record, r->segments))
            return reference_error(r);
        current = le16(record);
        /* An edge is marked only inside at least one active path. Its
           preceding point has therefore already passed the index check. */
        if (r->geometry && dms_d1_ai_step_required(&r->ai, i) &&
            !dms_d1_geometry_path_step(r->geometry, previous, current)) {
            r->report->section = "AI path adjacency";
            return reference_error(r);
        }
        if (r->positions && dms_d1_ai_point_required(&r->ai, i)) {
            if (!position(r, current, record + 4U, r->report->offset - 12UL, 1, &mask)) return 0;
            if (proof) {
                p = &ring[i%3U];
                p->segment = current;
                p->mask = mask;
                for (j = 0U; j < 3U; ++j) p->point[j] = signed32(record+4U+4U*j);
                if (!ai_proof_center(r, i, p) ||
                    (i >= 2U && dms_d1_ai_step_required(&r->ai, i-1U) &&
                     dms_d1_ai_step_required(&r->ai, i) &&
                     !ai_proof_portal(r, i-1U, &ring[(i-2U)%3U], &ring[(i-1U)%3U], p))) {
                    r->report->section = "AI path constructor calculation";
                    r->status = DMS_D1_STRUCTURE_POSITION;
                    return 0;
                }
            }
        }
        previous = current;
    }
    if (proof) r->positions->locations->ai_portal_witness =
        dms_d1_ai_proof_count(&r->positions->proof);
    return boss_state(r);
}

/* The original restore selects these slots directly and difficulty
   indexes five-entry robot/weapon tables. Laser level and ownership
   are distinct fields. Cheat/turbo truth values need separate review. */
static int settings(Reader *r, const unsigned char *p)
{
    if (p[137] >= 5U) r->report->section = "selected primary weapon";
    else if (p[138] >= 5U) r->report->section = "selected secondary weapon";
    else if (le32(p + 139U) >= 5UL) r->report->section = "difficulty";
    else return 1;
    r->status = DMS_D1_STRUCTURE_SETTINGS;
    return 0;
}

/* The packed player level is a signed byte, while current_level
   is a DOS 32-bit int. Compare the full sign-extended encoding;
   mission-specific level bounds remain an independent prerequisite. */
static int player_level(Reader *r, const unsigned char *p)
{
    unsigned long level = (unsigned long)p[62];
    if (level & 128UL) level |= 0xffffff00UL;
    if (le32(p + 9U) == level) return 1;
    r->report->section = "player level";
    return reference_error(r);
}

/* Scope exclusions, not a diagnosis that the file is corrupt.
   STATE.C stores a session ID, not a resource checksum. MULTI.C
   generates a nonzero multiplayer ID, but a previously restored
   value can survive another save; zero is not proof of single-player.
   COLLIDE.C can install a new texture override on a robot hit
   when the *full* paint magic matches. Current saved-object draw
   checks do not establish the safety of all such future overrides.
   STATE.C calls do_lunacy_on for any nonzero saved Lunacy value.
   AI.C can change difficulty and two robot parameter rows; the
   current resource checks cover the stored difficulty, not that
   runtime-dependent transition. FVI.C/PHYSICS.C change traversable
   portals in Ghosty mode; LASER.C replaces the scheduling interval
   in rapid-fire mode. FUELCEN.C uses pre-clamp RealFrameTime for the
   destroyed reactor countdown, which GAME.C doubles in turbo mode. */
static void footer_profile(Reader *r, const unsigned char *footer)
{
    unsigned int i;
    if (le32(footer) != 0UL)
        r->report->section = "nonzero session ID";
    else if (le32(footer + 8U) == 0x00bada55UL)
        r->report->section = "active robot painting";
    else if (le32(footer + 20U) != 0UL)
        r->report->section = "active Lunacy";
    else if (le32(footer + 16U) == 0x00bada55UL)
        r->report->section = "active Ghosty mode";
    else if (le32(footer + 4U) == 0x00bada55UL)
        r->report->section = "active rapid fire";
    else if (r->turbo && r->reactor_destroyed) {
        /* No countdown consumer without a control-center station. */
        for (i = 0U; i < r->stations; ++i)
            if (r->station_type[i] == 3U) break;
        if (i == r->stations) return;
        r->report->section = "turbo reactor countdown";
    }
    else return;
    r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
}

static void parse(Reader *r)
{
    unsigned char raw[8], prefix[PREFIX_END - BETWEEN_OFFSET - 4UL];
    unsigned long between;
    int extra;
    r->report->section = "header";
    if (!take(r, raw, sizeof(raw))) return;
    if (memcmp(raw, "DGSS", 4U) != 0 || le32(raw + 4U) != 7UL) {
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return;
    }
    if (!section(r, "description and thumbnail", BETWEEN_OFFSET - 8UL)) return;
    r->report->section = "between-level flag";
    if (!take(r, raw, 4U)) return;
    between = le32(raw);
    if (between > 1UL) {
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return;
    }
    r->report->between_levels = (int)between;
    if (between && r->resources) {
        r->status = DMS_D1_STRUCTURE_UNSUPPORTED;
        return;
    }
    r->report->section = "mission, player and settings";
    if (!take(r, prefix, sizeof(prefix))) return;
    /* Player.objnum: player-relative +16, after the 21-byte mission/level/time prefix. */
    r->player_object = le32(prefix + 37U);
    r->game_time = le32(prefix + 17U);
    if (!between && r->references &&
        (!settings(r, prefix) || !player_level(r, prefix))) return;
    r->difficulty = (unsigned int)le32(prefix + 139U);
    r->turbo = le32(prefix + 147U) != 0UL;
    if (r->integrated) {
        const char *error;
        dms_d1_integrated_checks_init(r->integrated, r->difficulty, &r->checks);
        error = dms_d1_resource_integrated_player(r->integrated, prefix + 21U, r->difficulty);
        if (error) { resource_error(r, error); return; }
    }
    if (!between) {
        if (!counted(r, "objects", 1UL, 350UL, 264UL, OBJECT) ||
            !counted(r, "walls", 0UL, 175UL, 24UL, WALL) ||
            !counted(r, "doors", 0UL, 50UL, 16UL, DOOR) ||
            !counted(r, "triggers", 0UL, 100UL, 54UL, TRIGGER) ||
            !segment_sides(r) ||
            !reactor_timer(r) ||
            !counted(r, "robot centers", 0UL, 20UL, 16UL, ROBOT_CENTER) ||
            !reactor_triggers(r) ||
            !counted(r, "fuel centers", 0UL, 50UL, 40UL, FUEL_CENTER) ||
            !reactor_state(r) ||
            !ai_state(r) ||
            !section(r, "automap", 900UL)) return;
    }
    /* Reuse the already consumed prefix buffer for the fixed footer.
       Preserve truncation/trailing-error precedence and shape-only
       behavior. Only in-level reference checks apply the profile. */
    r->report->section = "v7 footer";
    if (!take(r, prefix, 24U)) return;
    r->report->section = "end of file";
    extra = fgetc(r->file);
    if (extra != EOF) r->status = DMS_D1_STRUCTURE_TRAILING;
    else if (ferror(r->file)) r->status = DMS_D1_STRUCTURE_IO;
    else if (!between && r->references) footer_profile(r, prefix);
}

static DmsD1StructureStatus check(const char *path,
    unsigned int segments, DmsD1StructureReport *report, int references,
    const DmsD1ResourceSet *set, int integrated, const DmsD1Geometry *geometry,
    PositionContext *positions, DmsReadAccess *access)
{
    Reader r;
    if (report == NULL) return DMS_D1_STRUCTURE_ARGUMENT;
    memset(report, 0, sizeof(*report));
    if (path == NULL || !*path || segments < 1U || segments > 900U)
        return DMS_D1_STRUCTURE_ARGUMENT;
    r.file = DMS_READ_OPEN(access, path);
    if (r.file == NULL) return DMS_D1_STRUCTURE_IO;
    r.references = references;
    r.resources = set ? &set->basic : NULL;
    r.explosion = set ? &set->explosion : NULL;
    r.explosion_bitmaps = set ? &set->bitmaps : NULL;
    r.contained = set ? &set->contained : NULL;
    r.powerup_bitmaps = set ? &set->powerups : NULL;
    r.powerup_expiry = set ? &set->expiry : NULL;
    r.life_death = set ? &set->death : NULL;
    r.smart = set ? &set->smart : NULL;
    r.force = set ? &set->force : NULL;
    r.integrated = integrated ? set : NULL;
    r.fvi = set ? &set->fvi : NULL;
    r.sphere_active = 0U;
    memset(r.weapon_movers,0,sizeof(r.weapon_movers));
    r.geometry = geometry;
    r.positions = positions;
    memset(&r.ai, 0, sizeof(r.ai));
    memset(r.wall_seen, 0, sizeof(r.wall_seen));
    memset(r.door_seen, 0, sizeof(r.door_seen));
    r.segments = segments;
    r.walls = r.required_triggers = 0U;
    r.boss_ai = r.reactor_station_time_bad = 0;
    r.player_rotvel_x = r.player_rotvel_z = 0UL;
    r.report = report;
    r.status = DMS_D1_STRUCTURE_OK;
    parse(&r);
    /* STATE.C pages after restoring objects and other saved state.
       Keep earlier per-record diagnostics before global PIG checks. */
    if (r.status == DMS_D1_STRUCTURE_OK && set) {
        if (!set->powerups.declared_pages_ok) {
            report->section = "powerup table preload";
            r.status = DMS_D1_STRUCTURE_RESOURCE;
        } else if (!set->bitmaps.vclip_pages_ok[62]) {
            report->section = "powerup disappearance preload";
            r.status = DMS_D1_STRUCTURE_RESOURCE;
        }
        if (r.status == DMS_D1_STRUCTURE_OK &&
            !dms_d1_resource_death_preload(&set->basic, &set->bitmaps, &set->death)) {
            report->section = "weapon damage impact preload";
            r.status = DMS_D1_STRUCTURE_RESOURCE;
        }
        if (r.status == DMS_D1_STRUCTURE_OK && !dms_d1_resource_smart_preload(&set->smart)) {
            report->section = "smart child preload";
            r.status = DMS_D1_STRUCTURE_RESOURCE;
        }
        if (r.status == DMS_D1_STRUCTURE_OK && integrated &&
            !dms_d1_resource_projectile_rows_preload(&set->basic, &set->projectiles)) {
            report->section = "weapon projectile preload";
            r.status = DMS_D1_STRUCTURE_RESOURCE;
        }
        if (r.status != DMS_D1_STRUCTURE_OK) report->offset = 0UL;
    }
    if (DMS_READ_CLOSE(access, r.file) != 0 && r.status == DMS_D1_STRUCTURE_OK)
        r.status = DMS_D1_STRUCTURE_IO;
    return r.status;
}

DmsD1StructureStatus dms_check_d1_structure(const char *path,
    unsigned int segments, DmsD1StructureReport *report)
{
    return check(path, segments, report, 0, NULL, 0, NULL, NULL, NULL);
}

DmsD1StructureStatus dms_check_d1_references(const char *path,
    unsigned int segments, DmsD1StructureReport *report)
{
    return check(path, segments, report, 1, NULL, 0, NULL, NULL, NULL);
}

static int load_resources(const char *path, DmsD1ResourceSet *set, int integrated, DmsReadAccess *access)
{
    if (integrated) return dms_d1_pig_resource_set_access(path, set, access);
    return dms_d1_pig_snapshot_set(path,set);
}

static DmsD1StructureStatus check_resources(const char *path, unsigned int segments,
    const char *pig_path, DmsD1StructureReport *report, int integrated, DmsReadAccess *access)
{
    DmsD1ResourceSet *set;
    DmsD1StructureStatus status;
    if (!report) return DMS_D1_STRUCTURE_ARGUMENT;
    memset(report, 0, sizeof(*report));
    if (!path || !*path || segments < 1U || segments > 900U ||
        !pig_path || !*pig_path) return DMS_D1_STRUCTURE_ARGUMENT;
    set = (DmsD1ResourceSet *)malloc(sizeof(*set));
    if (!set) {
        report->section = "PIG metadata allocation";
        return DMS_D1_STRUCTURE_MEMORY;
    }
    if (!load_resources(pig_path, set, integrated, access)) {
        report->section = "PIG metadata";
        status = DMS_D1_STRUCTURE_RESOURCE;
    } else status = check(path, segments, report, 1, set, integrated, NULL, NULL, access);
    free(set);
    return status;
}

DmsD1StructureStatus dms_check_d1_resources(const char *path,
    unsigned int segments, const char *pig_path, DmsD1StructureReport *report)
{
    return check_resources(path, segments, pig_path, report, 0, NULL);
}

DmsD1StructureStatus dms_check_d1_integrated_resources(const char *path,
    unsigned int segments, const char *pig_path, DmsD1StructureReport *report)
{
    return check_resources(path, segments, pig_path, report, 1, NULL);
}

static DmsD1StructureStatus check_geometry(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations, int integrated, DmsReadAccess *access)
{
    DmsD1ResourceSet *set = NULL;
    DmsLevelMetadata metadata;
    DmsD1Geometry *geometry;
    DmsD1LevelIndex *index = NULL;
    FILE *stream = NULL;
    PositionContext *ctx = NULL;
    DmsLevelStatus level_status;
    DmsD1StructureStatus status;
    if (positions) memset(positions, 0, sizeof(*positions));
    if (locations) memset(locations, 0, sizeof(*locations));
    if (!report) return DMS_D1_STRUCTURE_ARGUMENT;
    memset(report, 0, sizeof(*report));
    if (!path || !*path || !pig_path || !*pig_path ||
        !level_path || !*level_path) return DMS_D1_STRUCTURE_ARGUMENT;
    geometry = (DmsD1Geometry *)malloc(sizeof(*geometry));
    if (!geometry) {
        report->section = "RDL geometry allocation";
        return DMS_D1_STRUCTURE_MEMORY;
    }
    if (positions) {
        index = (DmsD1LevelIndex *)malloc(sizeof(*index));
        ctx = (PositionContext *)malloc(sizeof(*ctx));
        if (!index || !ctx) {
            free(index);
            free(ctx);
            free(geometry);
            report->section = "RDL position index allocation";
            return DMS_D1_STRUCTURE_MEMORY;
        }
        level_status = dms_open_d1_level_index_access(level_path, level_entry,
            &metadata, geometry, index, &stream, access);
    } else level_status = dms_read_d1_level_geometry(level_path, level_entry, &metadata, geometry);
    if (level_status != DMS_LEVEL_OK) {
        report->section = "RDL geometry";
        status = DMS_D1_STRUCTURE_GEOMETRY;
    } else if (!(set = (DmsD1ResourceSet *)malloc(sizeof(*set)))) {
        report->section = "PIG metadata allocation";
        status = DMS_D1_STRUCTURE_MEMORY;
    } else if (!load_resources(pig_path, set, integrated, access)) {
        report->section = "PIG metadata";
        status = DMS_D1_STRUCTURE_RESOURCE;
    } else if (positions && !dms_d1_vertices_init(&ctx->vertices, stream,
        index->vertex_start, index->vertex_end, metadata.vertices)) {
        report->section = "RDL coordinate table";
        status = DMS_D1_STRUCTURE_POSITION;
    } else {
        if (ctx) {
            ctx->index = index;
            ctx->report = positions;
            ctx->locations = locations;
            memset(&ctx->proof, 0, sizeof(ctx->proof));
            memset(ctx->ai_consumer_facts, 0, sizeof(ctx->ai_consumer_facts));
        }
        status = check(path, metadata.segments, report, 1, set, integrated, geometry, ctx, access);
    }
    if (stream && DMS_READ_CLOSE(access, stream) != 0 && status == DMS_D1_STRUCTURE_OK) {
        report->section = "RDL close";
        status = DMS_D1_STRUCTURE_IO;
    }
    free(set);
    free(ctx);
    free(index);
    free(geometry);
    if (status != DMS_D1_STRUCTURE_OK) {
        if (positions) memset(positions, 0, sizeof(*positions));
        if (locations) memset(locations, 0, sizeof(*locations));
    } else if (locations) locations->ai_consumers.checked = 1;
    return status;
}

DmsD1StructureStatus dms_check_d1_geometry(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report)
{
    return check_geometry(path, pig_path, level_path, level_entry, report, NULL, NULL, 0, NULL);
}

DmsD1StructureStatus dms_check_d1_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions)
{
    if (!positions) {
        if (report) memset(report, 0, sizeof(*report));
        return DMS_D1_STRUCTURE_ARGUMENT;
    }
    return check_geometry(path, pig_path, level_path, level_entry, report, positions, NULL, 0, NULL);
}

static DmsD1StructureStatus locate_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations, int integrated, DmsReadAccess *access)
{
    if (!positions || !locations) {
        if (report) memset(report, 0, sizeof(*report));
        if (positions) memset(positions, 0, sizeof(*positions));
        if (locations) memset(locations, 0, sizeof(*locations));
        return DMS_D1_STRUCTURE_ARGUMENT;
    }
    return check_geometry(path, pig_path, level_path, level_entry, report,
        positions, locations, integrated, access);
}

DmsD1StructureStatus dms_locate_d1_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations)
{
    return locate_positions(path, pig_path, level_path, level_entry, report,
        positions, locations, 0, NULL);
}

DmsD1StructureStatus dms_locate_d1_integrated_positions(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations)
{
    return locate_positions(path, pig_path, level_path, level_entry, report,
        positions, locations, 1, NULL);
}

DmsD1StructureStatus dms_locate_d1_integrated_positions_access(const char *path,
    const char *pig_path, const char *level_path, const char *level_entry,
    DmsD1StructureReport *report, DmsD1PositionReport *positions,
    DmsD1LocationReport *locations, DmsReadAccess *access)
{
    return locate_positions(path, pig_path, level_path, level_entry, report,
        positions, locations, 1, access);
}
