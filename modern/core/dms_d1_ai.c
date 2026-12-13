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
