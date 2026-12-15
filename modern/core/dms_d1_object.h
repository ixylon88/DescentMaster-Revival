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

/* Independent snapshot diagnostics, not write authorization. The caller
   supplies the record at the source's referenced index, if saved.
   Occupied/unverified never implies that the original target survived. */
typedef enum DmsD1Identity {
    DMS_D1_ID_INACTIVE = 0,
    DMS_D1_ID_INVALID,
    DMS_D1_ID_NOT_SAVED,
    DMS_D1_ID_FREE,
    DMS_D1_ID_PENDING,
    DMS_D1_ID_OCCUPIED_UNVERIFIED,
    DMS_D1_ID_SIGNATURE_MISMATCH,
    DMS_D1_ID_TYPE_CHANGED,
    DMS_D1_ID_MATCH
} DmsD1Identity;

DmsD1Identity dms_d1_parent_identity(const unsigned char source[264],
    unsigned int count, const unsigned char target[264]);
DmsD1Identity dms_d1_explosion_identity(const unsigned char source[264],
    unsigned int count, unsigned int source_index,
    const unsigned char target[264]);

/* Start maximum at zero; ignore unused records and signed negative values.
   Pending-deletion occupied records still participate in STATE.C's scan.
   A zero return from next means signed increment is not representable. */
unsigned long dms_d1_signature_max(unsigned long maximum,
    const unsigned char record[264]);
unsigned long dms_d1_signature_next(unsigned long maximum);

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
