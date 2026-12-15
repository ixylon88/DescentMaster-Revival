#ifndef DMS_D1_OBJECT_H
#define DMS_D1_OBJECT_H

#define DMS_D1_OBJECT_LIMIT 350U
#define DMS_D1_EXPLOSION_SPAWN 1U
#define DMS_D1_EXPLOSION_DELETE 2U

typedef struct DmsD1Attachment {
    unsigned short head, parent, prev, next;
} DmsD1Attachment;

typedef struct DmsD1ObjectRefs {
    DmsD1Attachment links[DMS_D1_OBJECT_LIMIT];
} DmsD1ObjectRefs;

/* Compact snapshot of weapon ancestry: an edge, occupied terminal,
   or potentially reusable slot. Raw invalid signed links never alias
   either internal marker. Only queried Smart source chains are tested. */
typedef struct DmsD1SmartRefs {
    unsigned short edge[DMS_D1_OBJECT_LIMIT];
} DmsD1SmartRefs;

void dms_d1_smart_record(DmsD1SmartRefs *refs, unsigned int index,
    const unsigned char record[264]);
int dms_d1_smart_chain(const DmsD1SmartRefs *refs, unsigned int count,
    unsigned int source);

unsigned int dms_d1_explosion_actions(const unsigned char record[264]);

int dms_d1_object_record(DmsD1ObjectRefs *refs, unsigned int count,
    unsigned int index, const unsigned char record[264]);
/* Requires a completed successful record scan of the specified count. */
int dms_d1_object_live(const DmsD1ObjectRefs *refs, unsigned int count,
    unsigned int index);
int dms_d1_object_links(const DmsD1ObjectRefs *refs, unsigned int count);

#endif
