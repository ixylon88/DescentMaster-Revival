#include "../core/dms_d1_object.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;
static unsigned char records[4][264];
static DmsD1ObjectRefs refs;

static void put16(unsigned char *p, unsigned int v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

static void reset(void)
{
    unsigned int i;
    memset(records, 0, sizeof(records));
    for (i = 0U; i < 4U; ++i) {
        records[i][4] = 4U;
        put16(records[i] + 16U, 65535U);
    }
    records[3][4] = 255U;
}

static void child(unsigned int i, unsigned int parent, unsigned int prev, unsigned int next)
{
    records[i][4] = 1U;
    records[i][10] = 2U;
    records[i][13] = 16U;
    memset(records[i] + 158U, 255, 10U);
    put16(records[i] + 168U, parent);
    put16(records[i] + 170U, prev);
    put16(records[i] + 172U, next);
}

static int valid(void)
{
    unsigned int i;
    for (i = 0U; i < 4U; ++i)
        if (!dms_d1_object_record(&refs, 4U, i, records[i])) return 0;
    return dms_d1_object_links(&refs, 4U);
}

static void expect(int wanted, const char *label)
{
    ++checks;
    if (valid() != wanted) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", label);
    }
}

/* Diagnostic for private DGSS v7 samples; only the object table is checked. */
static int check_file(const char *path)
{
    unsigned char header[8], raw[4], record[264];
    unsigned long count;
    unsigned int i;
    FILE *f = fopen(path, "rb");
    int ok = 0;
    if (f == NULL) return 0;
    if (fread(header, 1U, 8U, f) != 8U ||
        memcmp(header, "DGSS\007\000\000\000", 8U) != 0 ||
        fseek(f, 5028L, SEEK_SET) != 0 ||
        fread(raw, 1U, 4U, f) != 4U ||
        raw[0] || raw[1] || raw[2] || raw[3] ||
        fseek(f, 5183L, SEEK_SET) != 0 ||
        fread(raw, 1U, 4U, f) != 4U) goto done;
    count = (unsigned long)raw[0] | ((unsigned long)raw[1] << 8) |
            ((unsigned long)raw[2] << 16) | ((unsigned long)raw[3] << 24);
    if (count < 1UL || count > DMS_D1_OBJECT_LIMIT) goto done;
    for (i = 0U; i < (unsigned int)count; ++i) {
        if (fread(record, 1U, sizeof(record), f) != sizeof(record) ||
            !dms_d1_object_record(&refs, (unsigned int)count, i, record)) goto done;
    }
    ok = dms_d1_object_links(&refs, (unsigned int)count);
done:
    if (fclose(f) != 0) ok = 0;
    return ok;
}

static void smart_expect(DmsD1SmartRefs *g, unsigned int count,
    unsigned int source, int wanted, const char *label)
{
    ++checks;
    if (dms_d1_smart_chain(g, count, source) != wanted) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", label);
    }
}

static void smart_chains(void)
{
    DmsD1SmartRefs g;
    unsigned char r[264];
    unsigned int i;
    memset(r, 0, sizeof(r));
    r[4] = 5U;
    for (i = 0U; i < 349U; ++i) {
        put16(r + 160U, i + 1U);
        dms_d1_smart_record(&g, i, r);
    }
    r[4] = 4U; put16(r + 160U, 65535U);
    dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 1, "full 350-slot path");
    smart_expect(&g, 349U, 0U, 0, "terminal beyond restored count");
    smart_expect(&g, 350U, 350U, 0, "source beyond capacity");
    smart_expect(&g, 351U, 0U, 0, "count beyond capacity");
    r[4] = 5U; put16(r + 160U, 0U);
    dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 0, "full cycle");
    put16(r + 160U, 349U); dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 0, "self cycle");
    put16(r + 160U, 65535U); dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 0, "raw negative not terminal");
    put16(r + 160U, 350U); dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 0, "raw out of range");
    r[4] = 255U; dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 0, "vacant terminal may alias child");
    r[4] = 2U; r[13] = 2U; dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 0, "pending terminal may be reclaimed");
    r[13] = 0U; dms_d1_smart_record(&g, 349U, r);
    smart_expect(&g, 350U, 0U, 1, "occupied nonweapon ignores raw parent");
    smart_expect(&g, 350U, 349U, 1, "nonweapon path terminates immediately");
}

static void identity_expect(int condition, const char *label)
{
    ++checks;
    if (!condition) {
        ++failures;
        fprintf(stderr, "FAIL: %s\n", label);
    }
}

static void put32(unsigned char *p, unsigned long value)
{
    put16(p, (unsigned int)(value & 65535UL));
    put16(p + 2U, (unsigned int)(value >> 16));
}

static void identity_checks(void)
{
    unsigned char *source, *target;
    unsigned long maximum;
    reset();
    source = records[1]; target = records[0];
    source[4] = 5U; source[10] = 9U;
    put16(source + 158U, 4U);
    put16(source + 160U, 0U);
    put32(source + 162U, 42UL); put32(target, 42UL);
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_MATCH, "same parent identity");
    identity_expect(dms_d1_parent_identity(NULL, 4U, target) == DMS_D1_ID_INVALID, "null source");
    identity_expect(dms_d1_parent_identity(source, 0U, NULL) == DMS_D1_ID_INVALID, "empty table");
    identity_expect(dms_d1_parent_identity(source, 351U, target) == DMS_D1_ID_INVALID, "overlong table");
    target[4] = 12U;
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_TYPE_CHANGED, "same signature, changed type");
    target[4] = 4U; put32(target, 43UL);
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_SIGNATURE_MISMATCH, "reused slot");
    target[4] = 255U;
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_FREE, "free parent slot");
    target[4] = 4U; target[13] = 2U;
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_PENDING, "parent pending deletion");
    target[13] = 0U;
    put16(source + 160U, 349U);
    identity_expect(dms_d1_parent_identity(source, 4U, NULL) == DMS_D1_ID_NOT_SAVED, "stale parent beyond prefix");
    put16(source + 160U, 350U);
    identity_expect(dms_d1_parent_identity(source, 4U, NULL) == DMS_D1_ID_INVALID, "capacity boundary");
    put16(source + 160U, 65535U);
    identity_expect(dms_d1_parent_identity(source, 4U, NULL) == DMS_D1_ID_INVALID, "negative signed parent");
    put16(source + 160U, 0U);
    identity_expect(dms_d1_parent_identity(source, 4U, NULL) == DMS_D1_ID_INVALID, "missing target record");
    source[13] = 2U;
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_INACTIVE, "pending source");
    source[13] = 0U; source[10] = 0U;
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_INACTIVE, "inactive parent union");

    source[4] = 1U; source[10] = 2U;
    memset(source + 158U, 255, 10U);
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, target) == DMS_D1_ID_INACTIVE, "inactive explosion");
    put32(source + 158U, 0UL); put16(source + 166U, 0U);
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, target) == DMS_D1_ID_OCCUPIED_UNVERIFIED, "occupied target lacks historical signature");
    identity_expect(dms_d1_explosion_identity(source, 4U, 4U, target) == DMS_D1_ID_INVALID, "source outside prefix");
    put32(target, 99UL);
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, target) == DMS_D1_ID_OCCUPIED_UNVERIFIED, "replacement indistinguishable");
    target[13] = 2U;
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, target) == DMS_D1_ID_PENDING, "pending target");
    target[4] = 255U;
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, target) == DMS_D1_ID_FREE, "free target");
    put16(source + 166U, 1U);
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, source) == DMS_D1_ID_INVALID, "self target");
    put16(source + 166U, 4U);
    identity_expect(dms_d1_explosion_identity(source, 4U, 1U, NULL) == DMS_D1_ID_INVALID, "target beyond prefix");

    target[4] = 4U; put32(target, 41UL);
    maximum = dms_d1_signature_max(0UL, target);
    identity_expect(maximum == 41UL, "occupied even if pending");
    put32(target, 0xffffffffUL);
    identity_expect(dms_d1_signature_max(maximum, target) == maximum, "signed negative ignored");
    target[4] = 255U; put32(target, 100UL);
    identity_expect(dms_d1_signature_max(maximum, target) == maximum, "unused signature ignored");
    identity_expect(dms_d1_signature_next(maximum) == 42UL, "counter reconstructed from live maximum");
    identity_expect(dms_d1_signature_next(0UL) == 1UL, "zero start");
    identity_expect(dms_d1_signature_next(0x7ffffffeUL) == 0x7fffffffUL, "largest representable next");
    identity_expect(dms_d1_signature_next(0x7fffffffUL) == 0UL, "no signed overflow");

    /* A stale historical parent could coincide with the next signature
       after restore if the originally referenced slot is reused. */
    source[4] = 5U; source[10] = 9U; source[13] = 0U;
    put16(source + 158U, 4U); put16(source + 160U, 0U);
    put32(source + 162U, 42UL);
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_FREE, "restore witness before allocation");
    target[4] = 4U; target[13] = 0U;
    put32(target, dms_d1_signature_next(maximum));
    identity_expect(dms_d1_parent_identity(source, 4U, target) == DMS_D1_ID_MATCH, "same pair can recur after restore");
}

static void schedule_check(const unsigned char *record, unsigned long frame,
    unsigned int count, unsigned int index, DmsD1ExplosionAllocation allocation,
    DmsD1ExplosionScheduleStatus status, unsigned long remaining,
    unsigned int due, unsigned int target, const char *events,
    const char *label)
{
    DmsD1ExplosionSchedule report;
    unsigned char before[264];
    size_t length = strlen(events);
    memcpy(before, record, sizeof(before));
    memset(&report, 255, sizeof(report));
    identity_expect(dms_d1_explosion_schedule(record, frame, count, index,
        allocation, &report) == status &&
        report.remaining == remaining && report.due == due &&
        report.target == target && report.event_count == length &&
        memcmp(report.events, events, length) == 0 &&
        memcmp(record, before, sizeof(before)) == 0, label);
}

static void consumer_checks(void)
{
    unsigned char w[264], t[264], other[264];
    unsigned int base, mask;
    memset(w, 0, sizeof(w));
    memset(t, 0, sizeof(t));
    w[4] = 5U; w[5] = 7U; w[10] = 9U;
    put16(w + 158U, 4U); put16(w + 160U, 1U);
    put32(w + 162U, 42UL);
    t[4] = 4U; put32(t, 42UL);
    base = DMS_D1_PARENT_ACTIVE | DMS_D1_PARENT_STORED_PLAYER |
        DMS_D1_PARENT_LOCAL_INDEX | DMS_D1_PARENT_LOCAL_SIGNATURE;
    mask = base | DMS_D1_PARENT_SLOT_SAVED | DMS_D1_PARENT_CURRENT_PLAYER |
        DMS_D1_PARENT_CURRENT_ID_LOCAL | DMS_D1_PARENT_CURRENT_TYPE |
        DMS_D1_PARENT_CURRENT_SIGNATURE;
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == mask, "all ownership evidence agrees");
    put32(t, 43UL);
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == (mask & ~DMS_D1_PARENT_CURRENT_SIGNATURE), "same slot/type reused");
    t[4] = 2U;
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == (base | DMS_D1_PARENT_SLOT_SAVED | DMS_D1_PARENT_CURRENT_ROBOT |
        DMS_D1_PARENT_CURRENT_ID_LOCAL), "robot id alone matches local");
    put32(t, 42UL); t[4] = 12U;
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == (base | DMS_D1_PARENT_SLOT_SAVED | DMS_D1_PARENT_CURRENT_ID_LOCAL |
        DMS_D1_PARENT_CURRENT_SIGNATURE), "same signature ghost type change");
    t[4] = 255U; put32(t, 0xffffffffUL); t[13] = 2U;
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == (base | DMS_D1_PARENT_SLOT_SAVED | DMS_D1_PARENT_CURRENT_ID_LOCAL |
        DMS_D1_PARENT_CURRENT_FREE | DMS_D1_PARENT_CURRENT_PENDING),
        "raw free/pending field evidence");
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, NULL, 1U, 0U, 42UL)
        == base, "no current slot evidence");
    put16(w + 160U, 349U);
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == (base & ~DMS_D1_PARENT_LOCAL_INDEX), "unsaved tail slot not read");
    put16(w + 160U, 65535U);
    identity_expect(dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL)
        == (base & ~DMS_D1_PARENT_LOCAL_INDEX), "negative index not read");
    identity_expect(!dms_d1_parent_consumer_evidence(w, 351U, t, 1U, 0U, 42UL),
        "invalid table size");
    identity_expect(!dms_d1_parent_consumer_evidence(w, 4U, t, 4U, 0U, 42UL),
        "invalid local slot");
    identity_expect(!dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 256U, 42UL),
        "invalid local id");
    w[13] = 2U;
    identity_expect(!dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL),
        "pending source inactive");
    w[13] = 0U; w[4] = 2U;
    identity_expect(!dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL),
        "not a weapon source");
    w[4] = 5U; w[10] = 2U;
    identity_expect(!dms_d1_parent_consumer_evidence(w, 4U, t, 1U, 0U, 42UL),
        "not a weapon control");
    w[10] = 9U; put16(w + 160U, 1U);
    memcpy(other, w, sizeof(other));
    identity_expect(dms_d1_weapon_pair_evidence(w, other) == 15U,
        "all pair fields agree");
    put32(other + 162U, 43UL);
    identity_expect(dms_d1_weapon_pair_evidence(w, other) == 7U,
        "same weapon and slot, different parent signature");
    put16(other + 160U, 2U); put32(other + 162U, 42UL);
    identity_expect(dms_d1_weapon_pair_evidence(w, other) == 11U,
        "same signature different slot");
    other[5] = 8U;
    identity_expect(dms_d1_weapon_pair_evidence(w, other) == 9U,
        "only parent signature agrees");
    other[13] = 2U;
    identity_expect(!dms_d1_weapon_pair_evidence(w, other), "pending pair");
    identity_expect(!dms_d1_weapon_pair_evidence(NULL, other), "null pair");
}

static void weapon_relation_checks(void)
{
    unsigned char w[264], before[264];
    memset(w, 0, sizeof(w));
    w[4] = 5U;
    put16(w + 160U, 7U);
    put32(w + 162U, 0x80000000UL);
    put32(w + 166U, 0x7fffffffUL);
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0UL,13107UL)
        == DMS_D1_WEAPON_RELATED, "ordinary weapon ignores creation time and control");
    w[5] = 16U;
    identity_expect(dms_d1_player_weapon_relation(w,6U,0x80000000UL,0UL,13107UL)
        == DMS_D1_WEAPON_UNRELATED, "different slot skips overflow");
    identity_expect(dms_d1_player_weapon_relation(w,7U,1UL,0UL,13107UL)
        == DMS_D1_WEAPON_UNRELATED, "reused slot skips overflow");
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0UL,13107UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "reached deadline overflow");
    put32(w + 166U, 0UL);
    memcpy(before,w,sizeof(w));
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,131072UL-13107UL-1UL,13107UL)
        == DMS_D1_WEAPON_RELATED, "before two seconds");
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,131072UL-13107UL,13107UL)
        == DMS_D1_WEAPON_RELATED, "deadline equality excluded");
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,131072UL-13107UL+1UL,13107UL)
        == DMS_D1_WEAPON_UNRELATED, "one raw unit after deadline");
    identity_expect(!memcmp(w,before,sizeof(w)), "relation leaves record unchanged");
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0x7fffffffUL,1UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "reached advanced clock overflow");
    identity_expect(dms_d1_player_weapon_relation(w,6U,0x80000000UL,0x7fffffffUL,1UL)
        == DMS_D1_WEAPON_UNRELATED, "unrelated ignores clock overflow");
    put32(w + 166U, 0xfffe0000UL);
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0xffffffffUL,1UL)
        == DMS_D1_WEAPON_RELATED, "signed negative clock reaches zero deadline");
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0UL,1UL)
        == DMS_D1_WEAPON_UNRELATED, "signed deadline passed");
    put32(w + 166U, 0x7ffdffffUL);
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0x7fffffffUL,0UL)
        == DMS_D1_WEAPON_RELATED, "maximum representable deadline");
    put32(w + 166U, 0x7ffe0000UL);
    identity_expect(dms_d1_player_weapon_relation(w,7U,0x80000000UL,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "deadline plus one raw unit overflow");
    identity_expect(dms_d1_player_weapon_relation(w,350U,0UL,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "invalid player slot");
    identity_expect(dms_d1_player_weapon_relation(NULL,7U,0UL,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "null weapon");
    identity_expect(dms_d1_player_weapon_relation(w,7U,0UL,0UL,0x80000000UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "invalid frame increment");
    w[4]=2U;
    identity_expect(dms_d1_player_weapon_relation(w,7U,0UL,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED, "invalid candidate type");
}

static void weapon_pair_relation_checks(void)
{
    unsigned char a[264], b[264];
    unsigned int i;
    memset(a,0,sizeof(a)); memset(b,0,sizeof(b));
    a[4]=5U; b[4]=4U; a[5]=16U;
    put32(a,100UL); put32(b,200UL);
    put16(a+160U,7U); put32(a+162U,200UL);
    identity_expect(dms_d1_weapon_relation(a,3U,b,7U,131073UL,0UL)
        == DMS_D1_WEAPON_UNRELATED,"expired candidate proximity");
    identity_expect(dms_d1_weapon_relation(b,7U,a,3U,131073UL,0UL)
        == DMS_D1_WEAPON_RELATED,"reverse mine still excluded");
    put32(a+166U,0x7fffffffUL);
    identity_expect(dms_d1_weapon_relation(a,3U,b,7U,0UL,13107UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED,"forward time checked");
    identity_expect(dms_d1_weapon_relation(b,7U,a,3U,0x7fffffffUL,13107UL)
        == DMS_D1_WEAPON_RELATED,"reverse clock not reached");
    b[4]=5U; b[5]=7U;
    put16(b+160U,3U); put32(b+162U,100UL);
    put32(a+166U,0UL);
    identity_expect(dms_d1_weapon_relation(a,3U,b,7U,131073UL,0UL)
        == DMS_D1_WEAPON_UNRELATED,"expired first branch terminal despite mutual parents");
    identity_expect(dms_d1_weapon_relation(b,7U,a,3U,131073UL,0UL)
        == DMS_D1_WEAPON_RELATED,"mutual reverse ordinary parent");
    put16(a+160U,42U); put16(b+160U,11U);
    put32(a+162U,0xffffffffUL); put32(b+162U,0xffffffffUL);
    a[5]=0U;
    identity_expect(dms_d1_weapon_relation(a,3U,b,7U,0UL,0UL)
        == DMS_D1_WEAPON_RELATED,"siblings equal signature despite differing slots and IDs");
    b[5]=16U;
    identity_expect(dms_d1_weapon_relation(a,3U,b,7U,0UL,0UL)
        == DMS_D1_WEAPON_UNRELATED,"either proximity disables sibling exclusion");
    b[5]=7U; put32(b+162U,0UL);
    identity_expect(dms_d1_weapon_relation(a,3U,b,7U,0UL,0UL)
        == DMS_D1_WEAPON_UNRELATED,"different sibling signatures");
    identity_expect(dms_d1_weapon_relation(a,3U,b,3U,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED,"self outside relation API");
    identity_expect(dms_d1_weapon_relation(a,350U,b,3U,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED,"slot outside table");
    identity_expect(dms_d1_weapon_relation(NULL,3U,b,7U,0UL,0UL)
        == DMS_D1_WEAPON_RELATION_UNSUPPORTED,"null candidate");
    for(i=0U;i<15U;++i)
        identity_expect(dms_d1_weapon_object_pair(i)==
            (i==2U || i==3U || i==4U || i==5U || i==8U || i==9U || i==11U),
            "weapon pair table");
}

static void target_checks(void)
{
    unsigned char w[264], t[264], before[264];
    unsigned int i;
    memset(w, 0, sizeof(w)); memset(t, 0, sizeof(t));
    w[4] = 5U; w[10] = 9U; w[11] = 1U;
    w[156] = 32U;
    put16(w + 170U, 65535U); put16(w + 172U, 65535U);
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_GOAL,
        NULL) == DMS_D1_ID_NO_REFERENCE, "no homing goal");
    identity_expect(dms_d1_weapon_reference(w, 4U, 0, DMS_D1_REFERENCE_LAST_HIT,
        NULL) == DMS_D1_ID_NO_REFERENCE, "no previous contact");
    put16(w + 172U, 1U); put16(w + 170U, 1U);
    t[4] = 2U;
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_GOAL,
        t) == DMS_D1_ID_OCCUPIED_UNVERIFIED, "goal identity absent");
    identity_expect(dms_d1_weapon_reference(w, 4U, 0, DMS_D1_REFERENCE_GOAL,
        t) == DMS_D1_ID_INACTIVE, "nonhoming ignores stale goal");
    identity_expect(dms_d1_weapon_reference(w, 4U, 0, DMS_D1_REFERENCE_LAST_HIT,
        t) == DMS_D1_ID_OCCUPIED_UNVERIFIED, "last-hit identity absent");
    t[4] = 255U;
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_GOAL,
        t) == DMS_D1_ID_FREE, "goal free");
    t[4] = 4U; t[13] = 2U;
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_LAST_HIT,
        t) == DMS_D1_ID_PENDING, "last hit pending");
    put16(w + 170U, 349U);
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_LAST_HIT,
        NULL) == DMS_D1_ID_NOT_SAVED, "past saved prefix");
    put16(w + 172U, 350U);
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_GOAL,
        NULL) == DMS_D1_ID_INVALID, "out of capacity goal");
    put16(w + 170U, 0xfffeU);
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_LAST_HIT,
        NULL) == DMS_D1_ID_INVALID, "invalid raw last hit not dereferenced");
    w[156] = 0U;
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_LAST_HIT,
        NULL) == DMS_D1_ID_INACTIVE, "inactive raw last hit");
    w[156] = 32U; w[13] = 2U;
    identity_expect(dms_d1_weapon_reference(w, 4U, 1, DMS_D1_REFERENCE_GOAL,
        NULL) == DMS_D1_ID_INACTIVE, "pending source");
    w[13] = 0U; put16(w + 172U, 1U);
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8191UL, 2UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_STRAIGHT, "before one eighth second");
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8192UL, 2UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_STRAIGHT, "strict time boundary");
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, 3UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_RETAIN, "retain even off search frame");
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, 2UL, 0,
        DMS_D1_TRACK_UNKNOWN) == DMS_D1_TRACK_UNRESOLVED, "trackability unknown");
    memcpy(before, w, sizeof(w));
    for (i = 0U; i < 8U; ++i)
        identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, i, 0,
            DMS_D1_TRACK_FALSE) ==
            (i % 4U == 2U ? DMS_D1_TRACK_SEARCH : DMS_D1_TRACK_COAST),
            "per-slot search phase");
    identity_expect(!memcmp(w, before, sizeof(w)), "stored goal unchanged by diagnosis");
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, 2UL, 1,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_SEARCH, "coop forces not trackable");
    put16(w + 172U, 65535U);
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, 3UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_COAST, "missing goal forces coast");
    put16(w + 172U, 350U);
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, 2UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_INVALID, "invalid goal diagnostic");
    put32(w + 166U, 0x7fffffffUL);
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 8193UL, 2UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_TIME_OVERFLOW, "signed time overflow");
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 0, 8193UL, 2UL, 0,
        DMS_D1_TRACK_TRUE) == DMS_D1_TRACK_INACTIVE, "nonhoming ignores clock");
    put32(w + 166U, 0xfffff000UL); put16(w + 172U, 1U);
    identity_expect(dms_d1_tracking_phase(w, 2U, 4U, 1, 4097UL, 2UL, 0,
        DMS_D1_TRACK_FALSE) == DMS_D1_TRACK_SEARCH, "signed clock crosses zero");
    put16(w + 170U, 1U);
    identity_expect(dms_d1_persistent_contact(w, 4U, 1U, 2U) ==
        DMS_D1_CONTACT_REPEAT, "same robot slot suppresses");
    identity_expect(dms_d1_persistent_contact(w, 4U, 1U, 4U) ==
        DMS_D1_CONTACT_REPEAT, "same reused slot player also suppresses");
    identity_expect(dms_d1_persistent_contact(w, 4U, 2U, 2U) ==
        DMS_D1_CONTACT_NEW_SLOT, "different robot slot records");
    put16(w + 170U, 2U);
    identity_expect(dms_d1_persistent_contact(w, 4U, 1U, 2U) ==
        DMS_D1_CONTACT_NEW_SLOT, "A B A permits A again");
    identity_expect(dms_d1_persistent_contact(w, 4U, 1U, 9U) ==
        DMS_D1_CONTACT_INACTIVE, "not robot or player consumer");
    identity_expect(dms_d1_persistent_contact(w, 4U, 4U, 2U) ==
        DMS_D1_CONTACT_INVALID, "contact outside prefix");
    w[156] = 0U;
    identity_expect(dms_d1_persistent_contact(w, 4U, 1U, 2U) ==
        DMS_D1_CONTACT_INACTIVE, "nonpersistent weapon");
}

static void schedule_checks(void)
{
    unsigned char r[264];
    memset(r, 0, sizeof(r));
    r[4] = 1U; r[10] = 2U;
    put32(r + 90U, 10UL); put32(r + 158U, 4UL); put32(r + 162U, 2UL);
    put16(r + 166U, 0U);
    schedule_check(r, 5UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_COMPLETE, 5UL, 0U, 0U, "", "before thresholds");
    schedule_check(r, 6UL, 2U, 1U, DMS_D1_ALLOCATION_SUCCESS,
        DMS_D1_SCHEDULE_COMPLETE, 4UL, 1U, 0U, "\004\005", "spawn equality");
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_SUCCESS,
        DMS_D1_SCHEDULE_COMPLETE, 2UL, 3U, 0U, "\004\005\007", "both due spawn first");
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_FAILURE,
        DMS_D1_SCHEDULE_COMPLETE, 2UL, 3U, 0U, "\004\006\007", "failed secondary still tests old deletion");
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_UNRESOLVED, 2UL, 3U, 0U, "\004", "unknown allocation stops trace");
    schedule_check(r, 10UL, 2U, 1U, DMS_D1_ALLOCATION_SUCCESS,
        DMS_D1_SCHEDULE_COMPLETE, 0UL, 3U, 0U, "\001\004\005\007", "expiry still executes both");
    schedule_check(r, 11UL, 2U, 1U, DMS_D1_ALLOCATION_FAILURE,
        DMS_D1_SCHEDULE_COMPLETE, 0UL, 3U, 0U, "\001\004\006\007", "overshoot clamps before both");
    put32(r + 158U, 2UL); put32(r + 162U, 4UL);
    schedule_check(r, 6UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_COMPLETE, 4UL, 2U, 0U, "\007", "delete threshold crossed first in separate visit");
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_SUCCESS,
        DMS_D1_SCHEDULE_COMPLETE, 2UL, 3U, 0U, "\004\005\007", "both due despite earlier delete threshold");
    put32(r + 158U, 4UL); put32(r + 162U, 2UL);
    put16(r + 166U, 65535U);
    schedule_check(r, 10UL, 2U, 1U, DMS_D1_ALLOCATION_FAILURE,
        DMS_D1_SCHEDULE_COMPLETE, 0UL, 3U, 65535U, "\001\002", "invalid spawn skips deletion");
    put16(r + 166U, 2U);
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_FAILURE,
        DMS_D1_SCHEDULE_COMPLETE, 2UL, 3U, 2U, "\002", "spawn beyond current high-water");
    put16(r + 166U, 1U);
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_SUCCESS,
        DMS_D1_SCHEDULE_UNRESOLVED, 2UL, 3U, 1U, "\003", "alias not simulated");
    put32(r + 158U, 0xffffffffUL); put16(r + 166U, 65535U);
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_COMPLETE, 2UL, 2U, 65535U, "\007", "delete-only path has no index guard");
    put16(r + 166U, 349U);
    schedule_check(r, 8UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_COMPLETE, 2UL, 2U, 349U, "\007", "delete beyond prefix but within array");
    put32(r + 162U, 0x80000000UL);
    schedule_check(r, 11UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_COMPLETE, 0UL, 0U, 0U, "\001", "negative timers inactive after clamp");
    put32(r + 90U, 0x80000000UL);
    schedule_check(r, 1UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_UNDERFLOW, 0UL, 0U, 0U, "", "signed subtraction underflow");
    schedule_check(r, 0UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_COMPLETE, 0UL, 0U, 0U, "\001", "INT32_MIN with zero frame");
    put32(r + 90U, 0x3fffffffUL); put32(r + 158U, 0x3fffffffUL);
    put16(r + 166U, 0U);
    schedule_check(r, 0x7fffffffUL, 2U, 1U, DMS_D1_ALLOCATION_SUCCESS,
        DMS_D1_SCHEDULE_COMPLETE, 0x3fffffffUL, 1U, 0U, "\004\005", "immortal sentinel not decremented");
    schedule_check(r, 0x80000000UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_INVALID, 0UL, 0U, 0U, "", "negative raw frame not accepted");
    schedule_check(r, 0UL, 351U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_INVALID, 0UL, 0U, 0U, "", "count invalid");
    schedule_check(r, 0UL, 2U, 2U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_INVALID, 0UL, 0U, 0U, "", "source outside prefix");
    schedule_check(r, 0UL, 2U, 1U, (DmsD1ExplosionAllocation)3,
        DMS_D1_SCHEDULE_INVALID, 0UL, 0U, 0U, "", "unknown enum rejected");
    r[13] = 2U;
    schedule_check(r, 0UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_INACTIVE, 0UL, 0U, 0U, "", "already pending before visit");
    r[13] = 0U; r[4] = 255U;
    schedule_check(r, 0UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_INACTIVE, 0UL, 0U, 0U, "", "unused union");
    r[4] = 1U; r[10] = 0U;
    schedule_check(r, 0UL, 2U, 1U, DMS_D1_ALLOCATION_UNKNOWN,
        DMS_D1_SCHEDULE_INACTIVE, 0UL, 0U, 0U, "", "nonexplosion control");
    identity_expect(dms_d1_explosion_schedule(r, 0UL, 2U, 1U,
        DMS_D1_ALLOCATION_UNKNOWN, NULL) == DMS_D1_SCHEDULE_INVALID, "null report");
}

static void homing_dot_checks(void)
{
    unsigned long f, got, expected;
    for (f = 436UL; f <= 13107UL; ++f) {
        expected = f <= 4096UL ? 61440UL :
            49152UL + (16384UL * (65536UL - 4UL*f))/65536UL;
        got = 0UL;
        identity_expect(dms_d1_homing_retention_dot_limit(f, &got) &&
            got == expected, "ordinary homing retention dot");
    }
    got = 77UL;
    identity_expect(!dms_d1_homing_retention_dot_limit(435UL, &got) &&
        got == 77UL, "below ordinary duration");
    identity_expect(!dms_d1_homing_retention_dot_limit(13108UL, &got) &&
        got == 77UL, "above ordinary duration");
    identity_expect(!dms_d1_homing_retention_dot_limit(0UL, &got) &&
        got == 77UL, "zero duration");
    identity_expect(!dms_d1_homing_retention_dot_limit(0xffffffffUL, &got) &&
        got == 77UL, "negative raw duration");
    identity_expect(!dms_d1_homing_retention_dot_limit(4096UL, NULL),
        "null retention output");
    identity_expect(dms_d1_homing_retention_dot_limit(13107UL, &got) &&
        59918UL >= got, "synthetic target retained at 5 Hz");
    identity_expect(dms_d1_homing_retention_dot_limit(1092UL, &got) &&
        59918UL < got, "same target fails retention dot at 60 Hz");
}

/* Compare every possible raw danger slot encoding against the
   independent signed-domain definition, without dereferencing a target. */
static void danger_domain_checks(void)
{
    unsigned char record[264] = {0};
    long n;
    int ok = 1;
    record[4] = 2U; record[10] = 1U;
    put16(record + 16U, 65535U);
    for (n = -32768L; n <= 32767L; ++n) {
        put16(record + 186U, (unsigned int)((unsigned long)n & 65535UL));
        if (!!dms_d1_object_record(&refs, 1U, 0U, record) != (n >= -1L && n < 350L))
            ok = 0;
    }
    ++checks;
    if (!ok) {
        ++failures;
        fprintf(stderr, "FAIL: all 65536 signed danger slot encodings\n");
    }
}

int main(int argc, char **argv)
{
    if (argc != 1) {
        if (argc != 3 || strcmp(argv[1], "--check-objects") != 0) return 2;
        return check_file(argv[2]) ? 0 : 1;
    }
    smart_chains();
    identity_checks();
    schedule_checks();
    consumer_checks();
    danger_domain_checks();
    weapon_relation_checks();
    weapon_pair_relation_checks();
    target_checks();
    homing_dot_checks();
    reset(); expect(1, "base");
    ++checks;
    if (!dms_d1_object_live(&refs, 4U, 0U) ||
        dms_d1_object_live(&refs, 4U, 3U) ||
        dms_d1_object_live(&refs, 4U, 4U) ||
        dms_d1_object_live(&refs, 351U, 0U) ||
        dms_d1_object_live(NULL, 4U, 0U)) {
        ++failures;
        fprintf(stderr, "FAIL: live object query\n");
    }
    records[3][10] = 255U; expect(1, "unused union");
    records[3][10] = 11U; records[3][12] = 6U;
    expect(1, "unused morph selectors ignored");
    records[0][4] = 2U; records[0][10] = 11U; records[0][12] = 6U;
    expect(0, "occupied morph state is not saved by normal writer");
    records[0][12] = 1U; expect(0, "morph control without morph render");
    records[0][10] = 1U; records[0][12] = 6U;
    expect(0, "morph render without morph control");
    records[0][12] = 1U; expect(1, "completed AI polygon robot");
    records[0][10] = 0U; expect(1, "inert polygon robot");
    reset();
    records[0][10] = 3U; expect(0, "invalid control");
    records[0][10] = 1U; put16(records[0] + 186U, 349U); expect(1, "stale danger slot");
    put16(records[0] + 186U, 350U); expect(0, "danger out of array");
    put16(records[0] + 186U, 65535U); expect(1, "no danger");
    records[0][10] = 9U; put16(records[0] + 160U, 349U); expect(1, "stale shooter slot");
    put16(records[0] + 160U, 350U); expect(0, "shooter out of array");
    put16(records[0] + 160U, 65535U); expect(0, "negative shooter");
    reset(); child(1U, 0U, 65535U, 2U); child(2U, 0U, 1U, 65535U);
    put16(records[0] + 16U, 1U); expect(1, "two attached fireballs");
    put16(records[0] + 16U, 3U); expect(0, "unused head");
    put16(records[0] + 16U, 4U); expect(0, "head outside count");
    put16(records[0] + 16U, 0U); expect(0, "self head");
    put16(records[0] + 16U, 65535U); expect(0, "orphaned children");
    put16(records[0] + 16U, 1U); put16(records[2] + 170U, 65535U); expect(0, "bad backlink");
    put16(records[2] + 170U, 1U); put16(records[2] + 172U, 1U); expect(0, "cycle");
    put16(records[2] + 172U, 65535U); put16(records[2] + 168U, 3U); expect(0, "wrong parent");
    put16(records[2] + 168U, 0U); records[2][13] = 0U; expect(0, "unflagged child");
    records[2][13] = 16U; records[2][10] = 9U; expect(0, "wrong child union");
    records[2][10] = 2U; expect(1, "restored chain");
    reset(); records[1][10] = 2U; memset(records[1] + 158U, 255, 10U);
    expect(1, "inactive delete index");
    memset(records[1] + 158U, 0, 4U); expect(0, "scheduled negative target");
    put16(records[1] + 166U, 0U); expect(1, "scheduled target");
    put16(records[1] + 166U, 4U); expect(0, "scheduled target outside count");
    put16(records[1] + 166U, 1U); expect(0, "scheduled self target");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
