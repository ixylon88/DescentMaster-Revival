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

int main(int argc, char **argv)
{
    if (argc != 1) {
        if (argc != 3 || strcmp(argv[1], "--check-objects") != 0) return 2;
        return check_file(argv[2]) ? 0 : 1;
    }
    smart_chains();
    identity_checks();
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
