#include "dms_d1_object.h"
#include <string.h>

#define NO_OBJECT 65535U
#define UNUSED_SLOT 65534U
#define OF_ATTACHED 16U

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

static unsigned long identity_le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
        ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static DmsD1Identity slot_identity(unsigned int index, unsigned int count,
    const unsigned char target[264])
{
    if (count > DMS_D1_OBJECT_LIMIT || index >= DMS_D1_OBJECT_LIMIT)
        return DMS_D1_ID_INVALID;
    if (index >= count) return DMS_D1_ID_NOT_SAVED;
    if (!target) return DMS_D1_ID_INVALID;
    if (target[4] == 255U) return DMS_D1_ID_FREE;
    if (target[13] & 2U) return DMS_D1_ID_PENDING;
    return DMS_D1_ID_OCCUPIED_UNVERIFIED;
}

DmsD1Identity dms_d1_parent_identity(const unsigned char source[264],
    unsigned int count, const unsigned char target[264])
{
    DmsD1Identity state;
    if (!source || !count || count > DMS_D1_OBJECT_LIMIT) return DMS_D1_ID_INVALID;
    if (source[10] != 9U || source[4] == 255U || (source[13] & 2U))
        return DMS_D1_ID_INACTIVE;
    state = slot_identity(le16(source + 160U), count, target);
    if (state != DMS_D1_ID_OCCUPIED_UNVERIFIED) return state;
    if (memcmp(source + 162U, target, 4U) != 0)
        return DMS_D1_ID_SIGNATURE_MISMATCH;
    /* Type is descriptive, not a required part of the original
       signature-only or index+signature collision predicates. */
    if (le16(source + 158U) != target[4]) return DMS_D1_ID_TYPE_CHANGED;
    return DMS_D1_ID_MATCH;
}

DmsD1Identity dms_d1_explosion_identity(const unsigned char source[264],
    unsigned int count, unsigned int source_index,
    const unsigned char target[264])
{
    unsigned int index;
    if (!source || count > DMS_D1_OBJECT_LIMIT || source_index >= count)
        return DMS_D1_ID_INVALID;
    if ((source[13] & 2U) || !dms_d1_explosion_actions(source))
        return DMS_D1_ID_INACTIVE;
    index = le16(source + 166U);
    /* Unlike weapon ancestry, active explosions require a saved target.
       Their union contains no historical target signature. */
    if (index >= count || index == source_index) return DMS_D1_ID_INVALID;
    return slot_identity(index, count, target);
}

static int active_weapon(const unsigned char record[264])
{
    return record && record[4] == 5U && record[10] == 9U &&
        !(record[13] & 2U);
}

unsigned int dms_d1_parent_consumer_evidence(const unsigned char source[264],
    unsigned int count, const unsigned char target[264],
    unsigned int local_index, unsigned int local_id,
    unsigned long local_signature)
{
    unsigned int mask, index, parent_type;
    unsigned long signature;
    if (!active_weapon(source) || count > DMS_D1_OBJECT_LIMIT ||
        local_index >= count || local_id > 255U ||
        local_signature > 0xffffffffUL) return 0U;
    mask = DMS_D1_PARENT_ACTIVE;
    index = le16(source + 160U);
    parent_type = le16(source + 158U);
    signature = identity_le32(source + 162U);
    if (parent_type == 4U) mask |= DMS_D1_PARENT_STORED_PLAYER;
    if (index == local_index) mask |= DMS_D1_PARENT_LOCAL_INDEX;
    if (signature == local_signature) mask |= DMS_D1_PARENT_LOCAL_SIGNATURE;

    /* Do not read an unavailable slot. The original consumers differ
       in bounds checks; absence here is unknown, not a negative test. */
    if (index >= count || !target) return mask;
    mask |= DMS_D1_PARENT_SLOT_SAVED;
    if (target[4] == 4U) mask |= DMS_D1_PARENT_CURRENT_PLAYER;
    if (target[4] == 2U) mask |= DMS_D1_PARENT_CURRENT_ROBOT;
    if (target[5] == local_id) mask |= DMS_D1_PARENT_CURRENT_ID_LOCAL;
    if (identity_le32(target) == signature)
        mask |= DMS_D1_PARENT_CURRENT_SIGNATURE;
    if (target[4] == parent_type) mask |= DMS_D1_PARENT_CURRENT_TYPE;
    if (target[4] == 255U) mask |= DMS_D1_PARENT_CURRENT_FREE;
    if (target[13] & 2U) mask |= DMS_D1_PARENT_CURRENT_PENDING;
    return mask;
}

unsigned int dms_d1_weapon_pair_evidence(const unsigned char first[264],
    const unsigned char second[264])
{
    unsigned int mask = DMS_D1_PAIR_ACTIVE;
    if (!active_weapon(first) || !active_weapon(second)) return 0U;
    if (first[5] == second[5]) mask |= DMS_D1_PAIR_WEAPON_ID;
    if (le16(first + 160U) == le16(second + 160U))
        mask |= DMS_D1_PAIR_PARENT_INDEX;
    if (memcmp(first + 162U, second + 162U, 4U) == 0)
        mask |= DMS_D1_PAIR_PARENT_SIGNATURE;
    return mask;
}

/* No saved-parent dereference, only raw identity comparison. */
static int weapon_parent_matches(const unsigned char weapon[264],
    unsigned int slot, unsigned long signature)
{
    return weapon[4] == 5U && le16(weapon + 160U) == slot &&
        identity_le32(weapon + 162U) == signature;
}

static DmsD1WeaponRelation forward_parent_relation(
    const unsigned char weapon[264], unsigned long game_time,
    unsigned long frame_time)
{
    unsigned long creation, now;
    if (weapon[5] != 16U) return DMS_D1_WEAPON_RELATED;
    /* Proximity deadline: signed creation + 2Q >= signed GameTime.
       Bias preserves order; do not model signed overflow as a hit. */
    creation = identity_le32(weapon + 166U) ^ 0x80000000UL;
    now = game_time ^ 0x80000000UL;
    if (creation > 0xffffffffUL - 131072UL ||
        now > 0xffffffffUL - frame_time)
        return DMS_D1_WEAPON_RELATION_UNSUPPORTED;
    return creation + 131072UL >= now + frame_time ?
        DMS_D1_WEAPON_RELATED : DMS_D1_WEAPON_UNRELATED;
}

DmsD1PlayerWeaponRelation dms_d1_player_weapon_relation(
    const unsigned char weapon[264], unsigned int player_slot,
    unsigned long player_signature, unsigned long game_time,
    unsigned long frame_time)
{
    if (!weapon || weapon[4] != 5U || player_slot >= DMS_D1_OBJECT_LIMIT ||
        player_signature > 0xffffffffUL || game_time > 0xffffffffUL ||
        frame_time > 0x7fffffffUL)
        return DMS_D1_WEAPON_RELATION_UNSUPPORTED;
    if (!weapon_parent_matches(weapon,player_slot,player_signature))
        return DMS_D1_WEAPON_UNRELATED;
    return forward_parent_relation(weapon,game_time,frame_time);
}

DmsD1WeaponRelation dms_d1_weapon_relation(
    const unsigned char candidate[264], unsigned int candidate_slot,
    const unsigned char mover[264], unsigned int mover_slot,
    unsigned long game_time, unsigned long frame_time)
{
    if (!candidate || !mover || candidate[4] > 14U || mover[4] > 14U ||
        candidate_slot >= DMS_D1_OBJECT_LIMIT || mover_slot >= DMS_D1_OBJECT_LIMIT ||
        candidate_slot == mover_slot || game_time > 0xffffffffUL ||
        frame_time > 0x7fffffffUL)
        return DMS_D1_WEAPON_RELATION_UNSUPPORTED;
    if (weapon_parent_matches(candidate,mover_slot,identity_le32(mover)))
        return forward_parent_relation(candidate,game_time,frame_time);
    /* Reverse parent match is deliberately time-independent. */
    if (weapon_parent_matches(mover,candidate_slot,identity_le32(candidate)))
        return DMS_D1_WEAPON_RELATED;
    /* Siblings require equal parent signatures, not equal slots or IDs;
       either proximity ID prevents that particular exclusion. */
    return candidate[4] == 5U && mover[4] == 5U &&
        candidate[5] != 16U && mover[5] != 16U &&
        identity_le32(candidate+162U) == identity_le32(mover+162U) ?
        DMS_D1_WEAPON_RELATED : DMS_D1_WEAPON_UNRELATED;
}

int dms_d1_weapon_object_pair(unsigned int target_type)
{
    switch (target_type) {
        case 2U: case 3U: case 4U: case 5U:
        case 8U: case 9U: case 11U: return 1;
        default: return 0;
    }
}

/* The original contact handlers read the raw physics-union flag.
   Movement/record consistency is a separate structural prerequisite. */
static int persistent_weapon(const unsigned char record[264])
{
    return (record[156] & 32U) != 0U;
}

DmsD1Identity dms_d1_weapon_reference(const unsigned char source[264],
    unsigned int count, int homing, DmsD1WeaponReference which,
    const unsigned char target[264])
{
    unsigned int index;
    if (!source || !count || count > DMS_D1_OBJECT_LIMIT ||
        (homing != 0 && homing != 1) ||
        (which != DMS_D1_REFERENCE_GOAL &&
         which != DMS_D1_REFERENCE_LAST_HIT)) return DMS_D1_ID_INVALID;
    if (!active_weapon(source)) return DMS_D1_ID_INACTIVE;
    if (which == DMS_D1_REFERENCE_GOAL) {
        if (!homing) return DMS_D1_ID_INACTIVE;
        index = le16(source + 172U);
    } else {
        if (!persistent_weapon(source)) return DMS_D1_ID_INACTIVE;
        index = le16(source + 170U);
    }
    if (index == NO_OBJECT) return DMS_D1_ID_NO_REFERENCE;
    return slot_identity(index, count, target);
}

int dms_d1_homing_retention_dot_limit(unsigned long frame_time,
    unsigned long *minimum_dot)
{
    if (!minimum_dot || frame_time < 436UL || frame_time > 13107UL)
        return 0;
    /* In raw 16.16, the middle branch simplifies exactly to Q-F.
       The cap applies at and below F=Q/16. */
    *minimum_dot = 65536UL - (frame_time < 4096UL ? 4096UL : frame_time);
    return 1;
}

DmsD1TrackingPhase dms_d1_tracking_phase(const unsigned char source[264],
    unsigned int source_index, unsigned int count, int homing,
    unsigned long game_time, unsigned long frame_count, int cooperative,
    DmsD1Trackability trackable)
{
    unsigned long creation;
    unsigned int goal;
    if (!source || count > DMS_D1_OBJECT_LIMIT || source_index >= count ||
        (homing != 0 && homing != 1) ||
        (cooperative != 0 && cooperative != 1) ||
        game_time > 0xffffffffUL || frame_count > 0xffffffffUL ||
        (trackable != DMS_D1_TRACK_UNKNOWN && trackable != DMS_D1_TRACK_FALSE &&
         trackable != DMS_D1_TRACK_TRUE)) return DMS_D1_TRACK_INVALID;
    if (!active_weapon(source) || !homing) return DMS_D1_TRACK_INACTIVE;
    /* Bias signed time into unsigned ordering before adding 1/8 s.
       Do not assign wraparound semantics to signed overflow. */
    creation = identity_le32(source + 166U) ^ 0x80000000UL;
    if (creation > 0xffffffffUL - 8192UL) return DMS_D1_TRACK_TIME_OVERFLOW;
    if (creation + 8192UL >= (game_time ^ 0x80000000UL))
        return DMS_D1_TRACK_STRAIGHT;
    goal = le16(source + 172U);
    if (goal != NO_OBJECT && goal >= DMS_D1_OBJECT_LIMIT)
        return DMS_D1_TRACK_INVALID;
    if (goal == NO_OBJECT || cooperative) trackable = DMS_D1_TRACK_FALSE;
    if (trackable == DMS_D1_TRACK_UNKNOWN) return DMS_D1_TRACK_UNRESOLVED;
    if (trackable == DMS_D1_TRACK_TRUE) return DMS_D1_TRACK_RETAIN;
    return ((frame_count ^ source_index) & 3UL) == 0UL ?
        DMS_D1_TRACK_SEARCH : DMS_D1_TRACK_COAST;
}

DmsD1PersistentContact dms_d1_persistent_contact(
    const unsigned char source[264], unsigned int count,
    unsigned int contact_index, unsigned int contact_type)
{
    if (!source || count > DMS_D1_OBJECT_LIMIT || contact_index >= count ||
        contact_type > 255U) return DMS_D1_CONTACT_INVALID;
    if (!active_weapon(source) || !persistent_weapon(source) ||
        (contact_type != 2U && contact_type != 4U))
        return DMS_D1_CONTACT_INACTIVE;
    return le16(source + 170U) == contact_index ?
        DMS_D1_CONTACT_REPEAT : DMS_D1_CONTACT_NEW_SLOT;
}

unsigned long dms_d1_signature_max(unsigned long maximum,
    const unsigned char record[264])
{
    unsigned long signature;
    if (record[4] == 255U) return maximum;
    signature = identity_le32(record);
    return signature <= 0x7fffffffUL && signature > maximum ?
        signature : maximum;
}

unsigned long dms_d1_signature_next(unsigned long maximum)
{
    return maximum < 0x7fffffffUL ? maximum + 1UL : 0UL;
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

DmsD1ExplosionScheduleStatus dms_d1_explosion_schedule(
    const unsigned char record[264], unsigned long frame_time,
    unsigned int count, unsigned int source_index,
    DmsD1ExplosionAllocation allocation, DmsD1ExplosionSchedule *out)
{
    unsigned long life, biased;
    unsigned int scheduled;
    if (!out) return DMS_D1_SCHEDULE_INVALID;
    memset(out, 0, sizeof(*out));
    if (!record || count > DMS_D1_OBJECT_LIMIT || source_index >= count ||
        frame_time > 0x7fffffffUL ||
        (allocation != DMS_D1_ALLOCATION_UNKNOWN &&
         allocation != DMS_D1_ALLOCATION_SUCCESS &&
         allocation != DMS_D1_ALLOCATION_FAILURE))
        return DMS_D1_SCHEDULE_INVALID;
    if (record[4] == 255U || record[10] != 2U || (record[13] & 2U))
        return DMS_D1_SCHEDULE_INACTIVE;

    life = identity_le32(record + 90U);
    /* Bias maps the signed 32-bit domain onto unsigned ordering.
       The original IMMORTAL_TIME sentinel skips subtraction. */
    if (life != 0x3fffffffUL) {
        biased = life ^ 0x80000000UL;
        if (frame_time > biased) return DMS_D1_SCHEDULE_UNDERFLOW;
        life = (biased - frame_time) ^ 0x80000000UL;
    }
    if (life == 0UL || (life & 0x80000000UL)) {
        life = 0UL;
        out->events[out->event_count++] = DMS_D1_EVENT_EXPIRE;
    }
    out->remaining = life;
    scheduled = dms_d1_explosion_actions(record);
    if ((scheduled & DMS_D1_EXPLOSION_SPAWN) &&
        life <= identity_le32(record + 158U))
        out->due |= DMS_D1_EXPLOSION_SPAWN;
    if ((scheduled & DMS_D1_EXPLOSION_DELETE) &&
        life <= identity_le32(record + 162U))
        out->due |= DMS_D1_EXPLOSION_DELETE;
    if (!out->due) return DMS_D1_SCHEDULE_COMPLETE;
    out->target = le16(record + 166U);

    if (out->due & DMS_D1_EXPLOSION_SPAWN) {
        /* The original spawn path returns before the delete test on
           a signed index outside the current high-water prefix. */
        if (out->target >= count) {
            out->events[out->event_count++] = DMS_D1_EVENT_SPAWN_RANGE_RETURN;
            return DMS_D1_SCHEDULE_COMPLETE;
        }
        /* A self-target is not a normal explosion target. The original
           range guard alone would not exclude it. Stop the diagnostic. */
        if (out->target == source_index) {
            out->events[out->event_count++] = DMS_D1_EVENT_SPAWN_ALIAS_UNKNOWN;
            return DMS_D1_SCHEDULE_UNRESOLVED;
        }
        out->events[out->event_count++] = DMS_D1_EVENT_SPAWN_ATTEMPT;
        if (allocation == DMS_D1_ALLOCATION_UNKNOWN)
            return DMS_D1_SCHEDULE_UNRESOLVED;
        out->events[out->event_count++] = allocation == DMS_D1_ALLOCATION_SUCCESS ?
            DMS_D1_EVENT_SECONDARY_TIMER : DMS_D1_EVENT_IMMEDIATE_TARGET;
    }
    /* Even a failed secondary allocation does not return from the
       current invocation. The old delete-time test follows. */
    if (out->due & DMS_D1_EXPLOSION_DELETE)
        out->events[out->event_count++] = DMS_D1_EVENT_DELETE_ATTEMPT;
    return DMS_D1_SCHEDULE_COMPLETE;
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
