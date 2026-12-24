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

#endif
