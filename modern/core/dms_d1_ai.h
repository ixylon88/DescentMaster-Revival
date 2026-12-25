#ifndef DMS_D1_AI_H
#define DMS_D1_AI_H

/* Internal DGSS v7 AI reference tracking. One bit per object/path point. */
#define DMS_D1_AI_OBJECTS 350U
#define DMS_D1_AI_POINTS 2500U
#define DMS_D1_AI_LOCAL_BYTES 184U
#define DMS_D1_AI_POINT_BYTES 16U

typedef struct DmsD1AiReferences {
    unsigned char objects[(DMS_D1_AI_OBJECTS + 7U) / 8U];
    unsigned char points[(DMS_D1_AI_POINTS + 7U) / 8U];
    unsigned char steps[(DMS_D1_AI_POINTS + 7U) / 8U];
} DmsD1AiReferences;

int dms_d1_ai_object(DmsD1AiReferences *refs, unsigned int index,
    const unsigned char record[264]);
int dms_d1_ai_local(const DmsD1AiReferences *refs, unsigned int index,
    const unsigned char record[DMS_D1_AI_LOCAL_BYTES]);
int dms_d1_ai_point(const DmsD1AiReferences *refs, unsigned int index,
    const unsigned char record[DMS_D1_AI_POINT_BYTES], unsigned int segments);

/* True only for a pool slot referenced by a live AI path. */
int dms_d1_ai_point_required(const DmsD1AiReferences *refs, unsigned int index);

/* True only when a referenced path spans the preceding point and index. */
int dms_d1_ai_step_required(const DmsD1AiReferences *refs, unsigned int index);

/* Read-only snapshot observations, not proof of dispatch reachability.
   Collect the object facts once, then qualify them with its saved local
   mode. The station-outside count is a subset of station_pathless. */
#define DMS_D1_AI_DOOR_SIDE        1U
#define DMS_D1_AI_STATION_PATHLESS 2U
#define DMS_D1_AI_STATION_OUTSIDE  4U

typedef struct DmsD1AiConsumerObservation {
    unsigned int count, first_slot; /* first_slot meaningful only if count > 0 */
} DmsD1AiConsumerObservation;

typedef struct DmsD1AiConsumerReport {
    int checked; /* entire in-level reference/location pass completed */
    DmsD1AiConsumerObservation door_side;
    DmsD1AiConsumerObservation station_pathless, station_outside;
} DmsD1AiConsumerReport;

/* Caller has already applied dms_d1_ai_object/local. No dereference of
   any referenced object, side or point is performed by these helpers. */
unsigned int dms_d1_ai_consumer_object(const unsigned char record[264]);
void dms_d1_ai_consumer_local(DmsD1AiConsumerReport *report,
    unsigned int slot, unsigned int facts,
    const unsigned char record[DMS_D1_AI_LOCAL_BYTES]);

/* Optional streaming constructor proof. Store only owner spans and
   bitsets, never a copy of the 40,000-byte point pool. Zero-initialize. */
typedef struct DmsD1AiPathProof {
    unsigned short starts[DMS_D1_AI_OBJECTS], lengths[DMS_D1_AI_OBJECTS];
    unsigned char centers[(DMS_D1_AI_POINTS + 7U) / 8U];
    unsigned char portals[(DMS_D1_AI_POINTS + 7U) / 8U];
    unsigned char exceptions[(DMS_D1_AI_POINTS + 7U) / 8U];
} DmsD1AiPathProof;

/* Called after the existing object reference validation. */
void dms_d1_ai_proof_owner(DmsD1AiPathProof *proof, unsigned int index,
    const unsigned char record[264]);
void dms_d1_ai_proof_center(DmsD1AiPathProof *proof, unsigned int index);
void dms_d1_ai_proof_portal(DmsD1AiPathProof *proof, unsigned int index,
    int exception);
/* Destructively remove candidates without an exact, full expanded
   span in EVERY owner, including owners that use a different parity. */
unsigned int dms_d1_ai_proof_count(DmsD1AiPathProof *proof);

/* Exact bounded signed 16.16 constructor arithmetic. Unsupported
   intermediate overflow returns zero, never a new acceptance. */
int dms_d1_ai_center(const long points[], unsigned int count, long out[3]);
int dms_d1_ai_portal_point(const long previous[3], const long center[3], long out[3]);

/* Research-only, reached-phase arithmetic. Inputs are signed i32 raw
   values (16.16 except agitation). No snapshot acceptance follows from
   these predicates. The caller supplies the actual phase and frame. */
#define DMS_D1_AI_FRAME_MAX 13107L
#define DMS_D1_AI_CLOAK_DIFF_INVALID  0
#define DMS_D1_AI_CLOAK_NO_DRIFT      1
#define DMS_D1_AI_CLOAK_DRIFT         2
#define DMS_D1_AI_CLOAK_SCALE_INVALID 3

/* Reached GameTime increment with the ordinary bounded FrameTime.
   No reset, wrap emulation or snapshot policy; output unchanged on failure. */
int dms_d1_game_time_step(long now, long frame, long *out);
/* Reached local target minus origin, before absolute values and quick norm.
   Output unchanged on failure; input/output aliasing is supported. */
int dms_d1_ai_relative_vector(const long target[3], const long origin[3],
    long out[3]);

typedef struct DmsD1AiClockStep {
    long next_fire, since_processed, reset_if_reached;
} DmsD1AiClockStep;

int dms_d1_ai_clock_step(long next_fire, long since_processed, long frame,
    unsigned int object_slot, DmsD1AiClockStep *out);
/* delta is written only if subtraction is valid; scale only on DRIFT.
   Does not qualify later vector arithmetic or firing. */
int dms_d1_ai_cloak_step(long now, long last, long *delta, long *scale);
/* FOV: only after successful geometric visibility; no dot-product proof. */
int dms_d1_ai_agitation_fov(long agitation, long fov, long *threshold);
/* Random product: only after the >70 and first-draw/other guards. */
int dms_d1_ai_agitation_draw(long agitation, unsigned int draw, long *product);
/* Successful awareness-event phase; increment is the second-draw result. */
int dms_d1_ai_agitation_cap(long agitation, int increment, long *out);

/* Reached awareness decay only. rest_goal means that the type was
   already zero on entry, not that it became zero during this phase. */
typedef struct DmsD1AiAwarenessStep {
    long time;
    unsigned int type;
    int rest_goal;
} DmsD1AiAwarenessStep;
int dms_d1_ai_awareness_clock(unsigned int type, long time, long frame,
    DmsD1AiAwarenessStep *out);

/* One fresh (not memoized) visibility query, after geometry is supplied.
   Bit flags identify attempted sound calls, not successful playback. */
#define DMS_D1_AI_SOUND_CLOAK       1U
#define DMS_D1_AI_SOUND_SEE         2U
#define DMS_D1_AI_SOUND_TRANSITION  4U
#define DMS_D1_AI_SOUND_PERIODIC    8U
typedef struct DmsD1AiVisibilityClock {
    long seen, attacked, misc;
    int previous_visibility;
    unsigned int sounds, draws;
} DmsD1AiVisibilityClock;
/* cloak_close_ready supplies (next_fire < Q && distance < 20Q).
   The draw is a supplied 15-bit value, consumed at most once.
   On unqualified arithmetic out remains unchanged. */
int dms_d1_ai_visibility_clock(const DmsD1AiVisibilityClock *before,
    long now, int visibility, int cloaked, int exploded,
    int cloak_close_ready, unsigned int difficulty, unsigned int draw,
    DmsD1AiVisibilityClock *out);
/* Reached chase test, after any visibility/path timestamp refresh. */
int dms_d1_ai_chase_clock(long now, long seen, int *expired);

/* Reached burst reset, with selected nonnegative resource wait/limit.
   Counter is signed byte; 127+1 cannot be represented in that byte.
   Other producers (bomb/teleport) do not invoke this recurrence. */
int dms_d1_ai_fire_reset(int counter, int limit, long wait,
    int *next_counter, long *next_fire);

/* Boss reached-phase arithmetic. Time fields and hit are raw signed
   i32. Dying/permission arguments are already evaluated Boolean gates.
   Teleport event models the call reaching its timer assignment, not
   destination validity, relocation or successful audio. */
#define DMS_D1_BOSS_CLAMP_TELEPORT  1U
#define DMS_D1_BOSS_CLAMP_GATE      2U
#define DMS_D1_BOSS_TELEPORT_TIME   4U
#define DMS_D1_BOSS_TELEPORT        8U
#define DMS_D1_BOSS_HIT_ADVANCE    16U
#define DMS_D1_BOSS_CLOAK_BEGIN    32U
#define DMS_D1_BOSS_CLOAK_END      64U
#define DMS_D1_BOSS_DYING         128U
typedef struct DmsD1BossClocks {
    long cloak_start, cloak_end, last_teleport, teleport_interval;
    long cloak_interval, cloak_duration, last_gate, gate_interval, hit;
    int cloaked; /* signed byte; logic tests exactly 1 */
    unsigned int events;
} DmsD1BossClocks;
int dms_d1_boss_common(const DmsD1BossClocks *before, long now,
    int dying, int permit_teleport, int permit_cloak, DmsD1BossClocks *out);
int dms_d1_boss_fire_adjust(long last, long interval, long *out);

/* Reached super-boss gate consumer AFTER common boss routine, master
   and distance/visibility gates; no additional dying predicate. */
#define DMS_D1_BOSS_GATE_STOP     1U
#define DMS_D1_BOSS_GATE_RESTART  2U
#define DMS_D1_BOSS_GATE_REQUEST  4U
int dms_d1_boss_gate_clock(long now, long last, long interval,
    int permit, unsigned int *events);
/* Reached creation failure: 3*interval must fit BEFORE division. */
int dms_d1_boss_gate_failure(long now, long interval, long *out);

typedef struct DmsD1BossDeathClock {
    long elapsed, roll, rotvel[3];
    unsigned int angles[3]; /* low 16-bit phase inputs of overwritten trig calls */
    int roll_square_i32; /* strict mathematical range, not x86 failure */
    int late, terminal; /* strict deadline comparisons, not callback success */
} DmsD1BossDeathClock;
int dms_d1_boss_death_clock(long now, long start, DmsD1BossDeathClock *out);

/* Research-only, shared render pulse, reached middle cloak phase.
   Previous state starts at (timer=0,delta=0,dir=1). Draws for player
   and robot share the static state but use different periods. */
typedef struct DmsD1CloakPulse {
    long timer;
    int delta, dir;
    unsigned int advances;
} DmsD1CloakPulse;
int dms_d1_ai_cloak_pulse(const DmsD1CloakPulse *before, long frame,
    int robot, DmsD1CloakPulse *out);

#endif
