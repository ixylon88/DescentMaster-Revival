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
    DMS_D1_ID_MATCH,
    DMS_D1_ID_NO_REFERENCE
} DmsD1Identity;

DmsD1Identity dms_d1_parent_identity(const unsigned char source[264],
    unsigned int count, const unsigned char target[264]);
DmsD1Identity dms_d1_explosion_identity(const unsigned char source[264],
    unsigned int count, unsigned int source_index,
    const unsigned char target[264]);

/* Raw evidence for different consumers, not a collision or homing
   simulation. Current-slot bits are meaningful only with SLOT_SAVED,
   including raw free/pending records. The caller supplies the record
   at parent_num, and the independent local player index/id/signature. */
#define DMS_D1_PARENT_ACTIVE          1U
#define DMS_D1_PARENT_STORED_PLAYER   2U
#define DMS_D1_PARENT_LOCAL_INDEX      4U
#define DMS_D1_PARENT_LOCAL_SIGNATURE  8U
#define DMS_D1_PARENT_SLOT_SAVED      16U
#define DMS_D1_PARENT_CURRENT_PLAYER  32U
#define DMS_D1_PARENT_CURRENT_ID_LOCAL 64U
#define DMS_D1_PARENT_CURRENT_SIGNATURE 128U
#define DMS_D1_PARENT_CURRENT_TYPE   256U
#define DMS_D1_PARENT_CURRENT_FREE   512U
#define DMS_D1_PARENT_CURRENT_PENDING 1024U
#define DMS_D1_PARENT_CURRENT_ROBOT  2048U
unsigned int dms_d1_parent_consumer_evidence(const unsigned char source[264],
    unsigned int count, const unsigned char target[264],
    unsigned int local_index, unsigned int local_id,
    unsigned long local_signature);

/* Equality evidence for two active weapon records. Neither the sibling
   path nor the later collision shortcut is a full collision decision. */
#define DMS_D1_PAIR_ACTIVE           1U
#define DMS_D1_PAIR_WEAPON_ID        2U
#define DMS_D1_PAIR_PARENT_INDEX     4U
#define DMS_D1_PAIR_PARENT_SIGNATURE 8U
unsigned int dms_d1_weapon_pair_evidence(const unsigned char first[264],
    const unsigned char second[264]);

/* Directional relation for FVI's candidate weapon first, local player
   second. The caller has already checked same segment, self and pending
   death; only OBJ_WEAPON type activates the raw union (not CT_WEAPON).
   Saved game time and signature are raw uint32 encodings; frame_time
   is a nonnegative signed raw increment (zero for a direct query).
   Check clock advancement only on the reached time-dependent branch.
   Related excludes a candidate; unrelated permits the next
   prerequisite, not a hit. */
typedef enum DmsD1PlayerWeaponRelation {
    DMS_D1_WEAPON_RELATION_UNSUPPORTED = -1,
    DMS_D1_WEAPON_UNRELATED = 0,
    DMS_D1_WEAPON_RELATED = 1
} DmsD1PlayerWeaponRelation;

DmsD1PlayerWeaponRelation dms_d1_player_weapon_relation(
    const unsigned char weapon[264], unsigned int player_slot,
    unsigned long player_signature, unsigned long game_time,
    unsigned long frame_time);

/* Ordered relation for the general object query. Distinct occupied
   slots in the physical table, with candidate first and mover second.
   Caller filters pending/self/segment; the relation itself inspects
   raw object types, not control selectors. The first matching direct
   parent branch is terminal (even for an expired proximity). */
typedef DmsD1PlayerWeaponRelation DmsD1WeaponRelation;
DmsD1WeaponRelation dms_d1_weapon_relation(
    const unsigned char candidate[264], unsigned int candidate_slot,
    const unsigned char mover[264], unsigned int mover_slot,
    unsigned long game_time, unsigned long frame_time);

/* Single-player weapon/object pair table; fake OBJ_WALL records are
   outside this object-snapshot diagnostic (actual walls are separate). */
int dms_d1_weapon_object_pair(unsigned int target_type);

/* The weapon union has no signature for either of these two indices.
   "homing" is the caller-supplied resource flag (0 or 1).
   For active references the caller passes the record at that index,
   if it is saved. Free, pending and unsaved are not proof of invalid
   gameplay; even occupied slots have unverified historical identity. */
typedef enum DmsD1WeaponReference {
    DMS_D1_REFERENCE_GOAL = 0,
    DMS_D1_REFERENCE_LAST_HIT
} DmsD1WeaponReference;

DmsD1Identity dms_d1_weapon_reference(const unsigned char source[264],
    unsigned int count, int homing, DmsD1WeaponReference which,
    const unsigned char target[264]);

/* Phase of one conditional homing-controller visit. The caller
   supplies current trackability after geometry/cloak checks, not
   a prediction of the search result. None and coop force false.
   Does not change the stored goal, calculate a direction, or call
   original collision/visibility code. Time inputs are raw signed
   32-bit representations in unsigned long; frame_count is raw bits. */
typedef enum DmsD1Trackability {
    DMS_D1_TRACK_UNKNOWN = 0,
    DMS_D1_TRACK_FALSE,
    DMS_D1_TRACK_TRUE
} DmsD1Trackability;

typedef enum DmsD1TrackingPhase {
    DMS_D1_TRACK_INVALID = 0,
    DMS_D1_TRACK_INACTIVE,
    DMS_D1_TRACK_TIME_OVERFLOW,
    DMS_D1_TRACK_STRAIGHT,
    DMS_D1_TRACK_UNRESOLVED,
    DMS_D1_TRACK_RETAIN,
    DMS_D1_TRACK_COAST,
    DMS_D1_TRACK_SEARCH
} DmsD1TrackingPhase;

/* Raw minimum dot for RETAIN in ordinary D1 frame-time range.
   This is strictly an angular prerequisite, not trackability or
   acquisition. Failure leaves the output unchanged. */
int dms_d1_homing_retention_dot_limit(unsigned long frame_time,
    unsigned long *minimum_dot);

DmsD1TrackingPhase dms_d1_tracking_phase(const unsigned char source[264],
    unsigned int source_index, unsigned int count, int homing,
    unsigned long game_time, unsigned long frame_count, int cooperative,
    DmsD1Trackability trackable);

/* Equality at the persistent-hit guard of the robot/player contact
   handlers, conditional on arrival at that guard. The actual target
   type/index are supplied by the caller. A new-slot result means the
   guard would record it before further checks, not that damage occurs. */
typedef enum DmsD1PersistentContact {
    DMS_D1_CONTACT_INVALID = 0,
    DMS_D1_CONTACT_INACTIVE,
    DMS_D1_CONTACT_REPEAT,
    DMS_D1_CONTACT_NEW_SLOT
} DmsD1PersistentContact;

DmsD1PersistentContact dms_d1_persistent_contact(
    const unsigned char source[264], unsigned int count,
    unsigned int contact_index, unsigned int contact_type);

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

/* One ordinary object-move visit, with the secondary allocation outcome
   supplied by the caller. Events are control-flow intentions, not
   resource validation, actual allocations or target dereferences. */
typedef enum DmsD1ExplosionScheduleStatus {
    DMS_D1_SCHEDULE_INVALID = 0,
    DMS_D1_SCHEDULE_INACTIVE,
    DMS_D1_SCHEDULE_UNDERFLOW,
    DMS_D1_SCHEDULE_UNRESOLVED,
    DMS_D1_SCHEDULE_COMPLETE
} DmsD1ExplosionScheduleStatus;

typedef enum DmsD1ExplosionAllocation {
    DMS_D1_ALLOCATION_UNKNOWN = 0,
    DMS_D1_ALLOCATION_SUCCESS,
    DMS_D1_ALLOCATION_FAILURE
} DmsD1ExplosionAllocation;

typedef enum DmsD1ExplosionEvent {
    DMS_D1_EVENT_EXPIRE = 1,
    DMS_D1_EVENT_SPAWN_RANGE_RETURN,
    DMS_D1_EVENT_SPAWN_ALIAS_UNKNOWN,
    DMS_D1_EVENT_SPAWN_ATTEMPT,
    DMS_D1_EVENT_SECONDARY_TIMER,
    DMS_D1_EVENT_IMMEDIATE_TARGET,
    DMS_D1_EVENT_DELETE_ATTEMPT
} DmsD1ExplosionEvent;

typedef struct DmsD1ExplosionSchedule {
    unsigned long remaining; /* nonnegative raw 16.16 after clamp */
    unsigned int due, target, event_count;
    unsigned char events[4];
} DmsD1ExplosionSchedule;

/* count is the current high-water index plus one, not occupancy.
   Frame time is nonnegative signed-32-bit raw units. On invalid,
   inactive or arithmetic underflow the report is zeroed. For a
   complete post-spawn trace, the supplied outcome assumes ordinary
   return from resource callbacks without changing the source timers
   or target index, apart from the normal spawn-time reset.
   The delete attempt has no original index guard; never dereference. */
DmsD1ExplosionScheduleStatus dms_d1_explosion_schedule(
    const unsigned char record[264], unsigned long frame_time,
    unsigned int count, unsigned int source_index,
    DmsD1ExplosionAllocation allocation, DmsD1ExplosionSchedule *out);

int dms_d1_object_record(DmsD1ObjectRefs *refs, unsigned int count,
    unsigned int index, const unsigned char record[264]);
/* Requires a completed successful record scan of the specified count. */
int dms_d1_object_live(const DmsD1ObjectRefs *refs, unsigned int count,
    unsigned int index);
int dms_d1_object_links(const DmsD1ObjectRefs *refs, unsigned int count);

#endif
