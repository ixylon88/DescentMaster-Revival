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

#endif
