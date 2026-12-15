#include "dms_d1_object.h"
#include <string.h>

#define NO_OBJECT 65535U
#define UNUSED_SLOT 65534U
#define OF_ATTACHED 16U

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

/* No weapon ancestry is read at an occupied nonweapon terminal.
   Free/pending slots could be reused by the new child before traversal. */
void dms_d1_smart_record(DmsD1SmartRefs *refs, unsigned int index,
    const unsigned char record[264])
{
    unsigned int edge;
    if (record[4] == 255U || (record[13] & 2U)) edge = UNUSED_SLOT;
    else if (record[4] != 5U) edge = NO_OBJECT;
    else {
        edge = le16(record + 160U);
        if (edge >= DMS_D1_OBJECT_LIMIT) edge = DMS_D1_OBJECT_LIMIT;
    }
    refs->edge[index] = (unsigned short)edge;
}

int dms_d1_smart_chain(const DmsD1SmartRefs *refs, unsigned int count,
    unsigned int source)
{
    unsigned int steps, edge;
    if (!refs || count > DMS_D1_OBJECT_LIMIT) return 0;
    /* A simple path through count slots must terminate within count
       inspections. An otherwise valid longer path contains a cycle. */
    for (steps = 0U; steps < count; ++steps) {
        if (source >= count) return 0;
        edge = refs->edge[source];
        if (edge == NO_OBJECT) return 1;
        if (edge == UNUSED_SLOT) return 0;
        source = edge;
    }
    return 0;
}

static int optional_index(unsigned int value, unsigned int limit)
{
    return value == NO_OBJECT || value < limit;
}

static int known_control(unsigned int control)
{
    switch (control) {
        case 0: case 1: case 2: case 4: case 5: case 6: case 9:
        case 10: case 11: case 12: case 13: case 14: case 15: case 16:
            return 1;
        default: return 0;
    }
}

/* FIREBALL.C clamps lifeleft to zero, so only nonnegative stage
   thresholds can trigger. The structural check also bounds flagged
   records; the resource scan separately excludes already dead sources. */
unsigned int dms_d1_explosion_actions(const unsigned char record[264])
{
    if (record[4] == 255U || record[10] != 2U) return 0U;
    return (record[161] & 128U ? 0U : DMS_D1_EXPLOSION_SPAWN) |
        (record[165] & 128U ? 0U : DMS_D1_EXPLOSION_DELETE);
}

int dms_d1_object_record(DmsD1ObjectRefs *refs, unsigned int count,
    unsigned int index, const unsigned char record[264])
{
    DmsD1Attachment *link;
    const unsigned char *control = record + 158U;
    if (count > DMS_D1_OBJECT_LIMIT || index >= count) return 0;
    link = &refs->links[index];
    link->parent = link->prev = link->next = NO_OBJECT;
    link->head = UNUSED_SLOT;
    if (record[4] == 255U) return 1;
    if (!known_control(record[10])) return 0;
    /* STATE.C finishes RT_MORPH objects before writing the object table.
       The transient morph work records are not restored with this save.
       Do not accept either morph selector in an occupied saved slot. */
    if (record[10] == 11U || record[12] == 6U) return 0;
    link->head = (unsigned short)le16(record + 16U);
    if (!optional_index(link->head, count) || link->head == index) return 0;

    /* These references can outlive the original object; the game checks
       type/signature or reuses the slot. Bound them by array capacity. */
    if (record[10] == 1U && !optional_index(le16(control + 28U), DMS_D1_OBJECT_LIMIT))
        return 0;
    if (record[10] == 9U && le16(control + 2U) >= DMS_D1_OBJECT_LIMIT)
        return 0;

    /* Explosion timers below zero cannot trigger after lifeleft is clamped
       to zero. Unscheduled delete indices and inactive union fields are stale. */
    if (dms_d1_explosion_actions(record)) {
        unsigned int target = le16(control + 8U);
        if (target >= count || target == index) return 0;
    }
    if (record[13] & OF_ATTACHED) {
        if (record[4] != 1U || record[10] != 2U) return 0;
        link->parent = (unsigned short)le16(control + 10U);
        link->prev = (unsigned short)le16(control + 12U);
        link->next = (unsigned short)le16(control + 14U);
        if (link->parent >= count || link->parent == index ||
            !optional_index(link->prev, count) || !optional_index(link->next, count) ||
            link->prev == index || link->next == index) return 0;
    }
    return 1;
}

/* The same unused-slot marker already maintained by the object scan. */
int dms_d1_object_live(const DmsD1ObjectRefs *refs, unsigned int count,
    unsigned int index)
{
    return refs && count <= DMS_D1_OBJECT_LIMIT && index < count &&
        refs->links[index].head != UNUSED_SLOT;
}

/* Traverse each active attachment list once. Reject orphaned children,
   inconsistent backlinks, references to unused slots and list cycles. */
int dms_d1_object_links(const DmsD1ObjectRefs *refs, unsigned int count)
{
    unsigned char seen[(DMS_D1_OBJECT_LIMIT + 7U) / 8U];
    unsigned int i, child, prev;
    if (count > DMS_D1_OBJECT_LIMIT) return 0;
    memset(seen, 0, sizeof(seen));
    for (i = 0U; i < count; ++i) {
        if (refs->links[i].head == UNUSED_SLOT) continue;
        prev = NO_OBJECT;
        child = refs->links[i].head;
        while (child != NO_OBJECT) {
            const DmsD1Attachment *link;
            unsigned char mask;
            if (child >= count) return 0;
            link = &refs->links[child];
            mask = (unsigned char)(1U << (child % 8U));
            if ((seen[child / 8U] & mask) || link->head == UNUSED_SLOT ||
                link->parent != i || link->prev != prev) return 0;
            seen[child / 8U] |= mask;
            prev = child;
            child = link->next;
        }
    }
    for (i = 0U; i < count; ++i) {
        if (refs->links[i].parent != NO_OBJECT &&
            !(seen[i / 8U] & (1U << (i % 8U)))) return 0;
    }
    return 1;
}
