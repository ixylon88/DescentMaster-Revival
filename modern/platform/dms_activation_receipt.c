#include "dms_activation_receipt.h"
#include "dms_receipt_wire_internal.h"
#include <string.h>
#include "../core/dms_d1_edit_intent_internal.h"

#define U32_MAX_VALUE 0xffffffffUL

static int valid_id(const DmsReceiptId *id)
{
    return id->volume <= U32_MAX_VALUE && id->high <= U32_MAX_VALUE &&
        id->low <= U32_MAX_VALUE && (id->high || id->low);
}

int dms_receipt_id_equal(const DmsReceiptId *a, const DmsReceiptId *b)
{
    return a && b && a->volume == b->volume &&
        a->high == b->high && a->low == b->low;
}

int dms_receipt_object_equal(const DmsReceiptObject *a, const DmsReceiptObject *b)
{
    return a && b && dms_receipt_id_equal(&a->id, &b->id) &&
        a->size_high == b->size_high && a->size_low == b->size_low &&
        !memcmp(a->sha256, b->sha256, DMS_RECEIPT_DIGEST);
}

static int alnum_ascii(unsigned char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9');
}

static unsigned char upper_ascii(unsigned char c)
{
    return (unsigned char)(c >= 'a' && c <= 'z' ? c - 'a' + 'A' : c);
}

int dms_receipt_wire_name_equal(const char *a, const char *b)
{
    while (*a && *b && upper_ascii((unsigned char)*a) ==
                         upper_ascii((unsigned char)*b)) { ++a; ++b; }
    return *a == *b;
}

int dms_receipt_wire_valid_leaf(const char *s)
{
    size_t i, stem = 0;
    char base[DMS_RECEIPT_LEAF];
    if (!alnum_ascii((unsigned char)s[0])) return 0;
    for (i = 0; i < DMS_RECEIPT_LEAF && s[i]; ++i) {
        if (!alnum_ascii((unsigned char)s[i]) &&
            s[i] != '-' && s[i] != '_' && s[i] != '.') return 0;
    }
    if (i == DMS_RECEIPT_LEAF || !alnum_ascii((unsigned char)s[i-1])) return 0;
    /* Canonical NUL padding; reject DOS device stems and explicit
       short-name aliases (~ is outside this format's alphabet). */
    while (i < DMS_RECEIPT_LEAF) if (s[i++]) return 0;
    while (s[stem] && s[stem] != '.') {
        base[stem] = (char)upper_ascii((unsigned char)s[stem]);
        ++stem;
    }
    base[stem] = '\0';
    if (!strcmp(base, "CON") || !strcmp(base, "PRN") ||
        !strcmp(base, "AUX") || !strcmp(base, "NUL")) return 0;
    if (stem == 4 && base[3] >= '1' && base[3] <= '9' &&
        (!strncmp(base, "COM", 3) || !strncmp(base, "LPT", 3))) return 0;
    return 1;
}

int dms_receipt_wire_valid_object(const DmsReceiptObject *o)
{
    return valid_id(&o->id) && o->size_high <= U32_MAX_VALUE &&
        o->size_low <= U32_MAX_VALUE;
}

int dms_receipt_names_valid(const DmsActivationReceipt *r)
{
    return r && dms_receipt_wire_valid_leaf(r->leaf[0]) && dms_receipt_wire_valid_leaf(r->leaf[1]) &&
        dms_receipt_wire_valid_leaf(r->leaf[2]) &&
        !dms_receipt_wire_name_equal(r->leaf[0], r->leaf[1]) &&
        !dms_receipt_wire_name_equal(r->leaf[0], r->leaf[2]) &&
        !dms_receipt_wire_name_equal(r->leaf[1], r->leaf[2]);
}

static int valid(const DmsActivationReceipt *r)
{
    return dms_receipt_names_valid(r) && (r->operation == 1 || r->operation == 2) &&
        valid_id(&r->directory) && dms_receipt_wire_valid_object(&r->original) &&
        dms_receipt_wire_valid_object(&r->stage) &&
        r->directory.volume == r->original.id.volume &&
        r->directory.volume == r->stage.id.volume &&
        !dms_receipt_id_equal(&r->original.id, &r->stage.id) &&
        !dms_receipt_id_equal(&r->directory, &r->original.id) &&
        !dms_receipt_id_equal(&r->directory, &r->stage.id);
}

void dms_receipt_wire_put32(unsigned char *p, unsigned long v)
{
    int i;
    for (i = 0; i < 4; ++i) { p[i] = (unsigned char)(v & 255UL); v >>= 8; }
}

unsigned long dms_receipt_wire_get32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
        ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

unsigned long dms_receipt_wire_crc32(const unsigned char *p, size_t n)
{
    unsigned long c = U32_MAX_VALUE;
    int bit;
    while (n--) {
        c ^= *p++;
        for (bit = 0; bit < 8; ++bit)
            c = (c >> 1) ^ ((c & 1UL) ? 0xedb88320UL : 0UL);
    }
    return c ^ U32_MAX_VALUE;
}

static void put_id(unsigned char *p, const DmsReceiptId *id)
{
    dms_receipt_wire_put32(p, id->volume); dms_receipt_wire_put32(p + 4, id->high); dms_receipt_wire_put32(p + 8, id->low);
}

static void get_id(const unsigned char *p, DmsReceiptId *id)
{
    id->volume = dms_receipt_wire_get32(p); id->high = dms_receipt_wire_get32(p + 4); id->low = dms_receipt_wire_get32(p + 8);
}

void dms_receipt_wire_put_object(unsigned char *p, const DmsReceiptObject *o)
{
    put_id(p, &o->id);
    dms_receipt_wire_put32(p + 12, o->size_high); dms_receipt_wire_put32(p + 16, o->size_low);
    memcpy(p + 20, o->sha256, DMS_RECEIPT_DIGEST);
}

void dms_receipt_wire_get_object(const unsigned char *p, DmsReceiptObject *o)
{
    get_id(p, &o->id);
    o->size_high = dms_receipt_wire_get32(p + 12); o->size_low = dms_receipt_wire_get32(p + 16);
    memcpy(o->sha256, p + 20, DMS_RECEIPT_DIGEST);
}

/* Shared body: offset 4 identifies the schema; CRC covers the entire
   selected layout. V1 remains independently readable, never promoted. */
static void put_body(const DmsActivationReceipt *r, unsigned char *out,
                     unsigned char version)
{
    memcpy(out, "DMSR", 4);
    out[4] = version; out[5] = (unsigned char)r->operation;
    memcpy(out + 8, r->leaf, 3 * DMS_RECEIPT_LEAF);
    put_id(out + 200, &r->directory);
    dms_receipt_wire_put_object(out + 212, &r->original);
    dms_receipt_wire_put_object(out + 264, &r->stage);
}

static int get_body(const unsigned char *data, unsigned char version,
                    DmsActivationReceipt *decoded)
{
    if (memcmp(data, "DMSR", 4) || data[4] != version || data[6] || data[7])
        return 0;
    memset(decoded, 0, sizeof(*decoded));
    decoded->operation = data[5];
    memcpy(decoded->leaf, data + 8, 3 * DMS_RECEIPT_LEAF);
    get_id(data + 200, &decoded->directory);
    dms_receipt_wire_get_object(data + 212, &decoded->original);
    dms_receipt_wire_get_object(data + 264, &decoded->stage);
    return valid(decoded);
}

int dms_receipt_encode(const DmsActivationReceipt *r,
                       unsigned char *out, size_t size)
{
    if (!out || size != DMS_RECEIPT_SIZE || !valid(r)) return 0;
    memset(out, 0, size);
    put_body(r, out, 1);
    dms_receipt_wire_put32(out + 316, dms_receipt_wire_crc32(out, 316));
    return 1;
}

int dms_receipt_decode(const unsigned char *data, size_t size,
                       DmsActivationReceipt *r)
{
    DmsActivationReceipt decoded;
    if (!data || !r || size != DMS_RECEIPT_SIZE ||
        dms_receipt_wire_get32(data + 316) != dms_receipt_wire_crc32(data, 316) ||
        !get_body(data, 1, &decoded)) return 0;
    *r = decoded;
    return 1;
}

static int same_size(const DmsReceiptObject *a, const DmsReceiptObject *b)
{
    return a->size_high == b->size_high && a->size_low == b->size_low;
}

static int valid_v2(const DmsActivationReceiptV2 *r)
{
    const DmsActivationReceipt *p;
    const DmsRestoreIntent *b;
    if (!r || !valid(&r->pair)) return 0;
    p = &r->pair;
    if (p->operation == 1U)
        return same_size(&p->original, &p->stage) &&
            dms_d1_edit_intent_in_range(&r->intent.save);
    b = &r->intent.restore;
    return valid_id(&b->parent) && dms_receipt_wire_valid_object(&b->source) &&
        b->parent.volume == b->source.id.volume &&
        !dms_receipt_id_equal(&b->source.id, &b->parent) &&
        !dms_receipt_id_equal(&b->source.id, &p->directory) &&
        !dms_receipt_id_equal(&b->source.id, &p->original.id) &&
        !dms_receipt_id_equal(&b->source.id, &p->stage.id) &&
        !dms_receipt_id_equal(&b->parent, &p->original.id) &&
        !dms_receipt_id_equal(&b->parent, &p->stage.id) &&
        same_size(&b->source, &p->stage) &&
        !memcmp(b->source.sha256, p->stage.sha256, DMS_RECEIPT_DIGEST);
}

/* Sixteen little-endian words. Unrequested members are deliberately
   absent (canonical zero), not sampled from the Stage. */
static void put_save(unsigned char *p, const DmsD1EditIntent *r)
{
    unsigned int g = r->groups, i;
    dms_receipt_wire_put32(p, g);
    dms_receipt_wire_put32(p + 4, r->lives);
    if (g & DMS_D1_EDIT_STATS) {
        dms_receipt_wire_put32(p + 8, (unsigned long)r->energy);
        dms_receipt_wire_put32(p + 12, (unsigned long)r->shields);
    }
    if (g & DMS_D1_EDIT_PRIMARY) dms_receipt_wire_put32(p + 16, r->primary);
    if (g & DMS_D1_EDIT_AMMO) {
        dms_receipt_wire_put32(p + 20, r->secondary);
        dms_receipt_wire_put32(p + 24, r->inventory);
        dms_receipt_wire_put32(p + 28, r->vulcan);
        for (i = 0U; i < 5U; ++i) dms_receipt_wire_put32(p + 32 + 4U*i, r->secondary_ammo[i]);
    }
    if (g & DMS_D1_EDIT_EFFECTS) {
        dms_receipt_wire_put32(p + 52, r->cloak);
        dms_receipt_wire_put32(p + 56, r->invulnerable);
    }
    if (g & DMS_D1_EDIT_LASER) dms_receipt_wire_put32(p + 60, r->laser);
}

static long signed32(unsigned long v)
{
    /* Avoid implementation-defined conversion of large unsigned values
       on ILP32 and preserve sign on LP64. */
    return v <= 0x7fffffffUL ? (long)v : -1L - (long)(U32_MAX_VALUE - v);
}

static int get_save(const unsigned char *p, DmsD1EditIntent *r)
{
    unsigned long w[16];
    unsigned int i;
    unsigned char canonical[64];
    for (i = 0U; i < 16U; ++i) w[i] = dms_receipt_wire_get32(p + 4U*i);
    /* Check before narrowing even on a 16-bit unsigned int host. */
    if (w[0] > 31UL || w[1] > 255UL || w[4] > 255UL ||
        w[5] > 255UL || w[13] > 2UL || w[14] > 2UL || w[15] > 255UL) return 0;
    r->groups = (unsigned int)w[0]; r->lives = (unsigned int)w[1];
    r->energy = signed32(w[2]); r->shields = signed32(w[3]);
    r->primary = (unsigned int)w[4]; r->secondary = (unsigned int)w[5];
    r->inventory = w[6]; r->vulcan = w[7];
    for (i = 0U; i < 5U; ++i) r->secondary_ammo[i] = w[8+i];
    r->cloak = (unsigned int)w[13]; r->invulnerable = (unsigned int)w[14];
    r->laser = (unsigned int)w[15];
    if (!dms_d1_edit_intent_in_range(r)) return 0;
    memset(canonical, 0, sizeof(canonical));
    put_save(canonical, r);
    /* Nonzero unrequested members are never accepted from the wire. */
    return !memcmp(canonical, p, sizeof(canonical));
}

/* Shared schema-2 intent body, with an explicit outer schema version. */
static void put_intent_body(const DmsActivationReceiptV2 *r,
                            unsigned char *out, unsigned char version)
{
    put_body(&r->pair, out, version);
    if (r->pair.operation == 1U) put_save(out + 316, &r->intent.save);
    else {
        put_id(out + 316, &r->intent.restore.parent);
        dms_receipt_wire_put_object(out + 328, &r->intent.restore.source);
    }
}

static int get_intent_body(const unsigned char *data, unsigned char version,
                           DmsActivationReceiptV2 *decoded)
{
    memset(decoded, 0, sizeof(*decoded));
    if (!get_body(data, version, &decoded->pair)) return 0;
    if (decoded->pair.operation == 1U) {
        if (!get_save(data + 316, &decoded->intent.save)) return 0;
    } else {
        get_id(data + 316, &decoded->intent.restore.parent);
        dms_receipt_wire_get_object(data + 328, &decoded->intent.restore.source);
    }
    return valid_v2(decoded);
}

int dms_receipt_v2_encode(const DmsActivationReceiptV2 *r,
                          unsigned char *out, size_t size)
{
    if (!out || size != DMS_RECEIPT_V2_SIZE || !valid_v2(r)) return 0;
    memset(out, 0, size);
    put_intent_body(r, out, 2);
    dms_receipt_wire_put32(out + 380, dms_receipt_wire_crc32(out, 380));
    return 1;
}

int dms_receipt_v2_decode(const unsigned char *data, size_t size,
                          DmsActivationReceiptV2 *r)
{
    DmsActivationReceiptV2 decoded;
    if (!data || !r || size != DMS_RECEIPT_V2_SIZE ||
        dms_receipt_wire_get32(data + 380) != dms_receipt_wire_crc32(data, 380) ||
        !get_intent_body(data, 2, &decoded)) return 0;
    *r = decoded;
    return 1;
}

/* The resource key is a canonical DOS 8.3 leaf, not a path. Its
   extension identifies the resource kind; no redundant role byte. */
typedef enum ResourceKind {
    RESOURCE_INVALID, RESOURCE_MSN, RESOURCE_RDL,
    RESOURCE_MISSION_HOG, RESOURCE_BASE_HOG, RESOURCE_PIG
} ResourceKind;

static ResourceKind resource_kind(const char *s)
{
    char base[9];
    size_t i = 0U, stem, n;
    while (i < 8U && s[i] && s[i] != '.') {
        unsigned char c = (unsigned char)s[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
              c == '_' || c == '-')) return RESOURCE_INVALID;
        base[i++] = (char)c;
    }
    stem = i;
    if (!stem || s[i] != '.') return RESOURCE_INVALID;
    base[stem] = '\0';
    if (!strcmp(base, "CON") || !strcmp(base, "PRN") ||
        !strcmp(base, "AUX") || !strcmp(base, "NUL") ||
        (stem == 4U && base[3] >= '0' && base[3] <= '9' &&
         (!memcmp(base, "COM", 3U) || !memcmp(base, "LPT", 3U))))
        return RESOURCE_INVALID;
    n = stem + 4U;
    for (i = n; i < DMS_RECEIPT_RESOURCE_LEAF; ++i)
        if (s[i]) return RESOURCE_INVALID;
    if (!memcmp(s + stem, ".MSN", 4U)) return RESOURCE_MSN;
    if (!memcmp(s + stem, ".RDL", 4U)) return RESOURCE_RDL;
    if (!memcmp(s + stem, ".HOG", 4U))
        return !strcmp(base, "DESCENT") ? RESOURCE_BASE_HOG : RESOURCE_MISSION_HOG;
    if (!strcmp(s, "DESCENT.PIG")) return RESOURCE_PIG;
    return RESOURCE_INVALID;
}

static int zero_bytes(const unsigned char *p, size_t n)
{
    while (n--) if (*p++) return 0;
    return 1;
}

static int zero_object(const DmsReceiptObject *o)
{
    return !o->id.volume && !o->id.high && !o->id.low &&
        !o->size_high && !o->size_low && zero_bytes(o->sha256, DMS_RECEIPT_DIGEST);
}

static int resource_id_allowed(const DmsActivationReceiptV3 *r,
                               const DmsReceiptId *id)
{
    const DmsActivationReceipt *p = &r->activation.pair;
    return !dms_receipt_id_equal(id, &p->original.id) &&
        !dms_receipt_id_equal(id, &p->stage.id) &&
        (p->operation != 2U ||
         !dms_receipt_id_equal(id, &r->activation.intent.restore.source.id));
}

static int valid_v3(const DmsActivationReceiptV3 *r)
{
    const DmsActivationReceipt *p;
    unsigned int i, j, contexts, counts[6] = {0, 0, 0, 0, 0, 0};
    int level_present = 0;
    if (!r || !valid_v2(&r->activation) || !valid_id(&r->game_directory) ||
        !resource_id_allowed(r, &r->game_directory) ||
        r->resource_count < 2U || r->resource_count > DMS_RECEIPT_RESOURCE_MAX)
        return 0;
    p = &r->activation.pair;
    contexts = p->operation == 1U ? 1U : 2U;
    for (i = 0U; i < r->resource_count; ++i) {
        const DmsReceiptResource *e = &r->resource[i];
        ResourceKind kind = resource_kind(e->leaf);
        if (kind == RESOURCE_INVALID || e->present > 1U ||
            (i && strcmp(r->resource[i-1U].leaf, e->leaf) >= 0)) return 0;
        ++counts[kind];
        if (dms_receipt_id_equal(&p->directory, &r->game_directory)) {
            for (j = 0U; j < 3U; ++j)
                if (dms_receipt_wire_name_equal(e->leaf, p->leaf[j])) return 0;
        }
        if (!e->present) {
            /* A successful resolver cannot lack its descriptor, PIG
               or consulted base HOG. Optional higher-priority probes can. */
            if (kind == RESOURCE_MSN || kind == RESOURCE_PIG ||
                kind == RESOURCE_BASE_HOG || !zero_object(&e->object)) return 0;
            continue;
        }
        if (!dms_receipt_wire_valid_object(&e->object) ||
            e->object.id.volume != r->game_directory.volume ||
            !resource_id_allowed(r, &e->object.id) ||
            dms_receipt_id_equal(&e->object.id, &r->game_directory) ||
            dms_receipt_id_equal(&e->object.id, &p->directory) ||
            (p->operation == 2U &&
             dms_receipt_id_equal(&e->object.id, &r->activation.intent.restore.parent)))
            return 0;
        for (j = 0U; j < i; ++j)
            if (r->resource[j].present &&
                dms_receipt_id_equal(&e->object.id, &r->resource[j].object.id)) return 0;
        if (kind == RESOURCE_RDL || kind == RESOURCE_MISSION_HOG ||
            kind == RESOURCE_BASE_HOG) level_present = 1;
    }
    /* Shape only: the native resolver must prove the exact set and priority
       of probes, including per-context correlations and absent paths. */
    return counts[RESOURCE_PIG] == 1U && level_present &&
        counts[RESOURCE_RDL] >= 1U && counts[RESOURCE_RDL] <= contexts &&
        counts[RESOURCE_MSN] <= contexts && counts[RESOURCE_MISSION_HOG] <= contexts &&
        counts[RESOURCE_BASE_HOG] <= 1U;
}

#define RESOURCE_OFFSET 400U
#define RESOURCE_WIDTH 68U
#define V3_CRC_OFFSET 944U

int dms_receipt_v3_encode(const DmsActivationReceiptV3 *r,
                          unsigned char *out, size_t size)
{
    unsigned int i;
    if (!out || size != DMS_RECEIPT_V3_SIZE || !valid_v3(r)) return 0;
    memset(out, 0, size);
    put_intent_body(&r->activation, out, 3);
    put_id(out + 380, &r->game_directory);
    dms_receipt_wire_put32(out + 392, r->resource_count);
    for (i = 0U; i < r->resource_count; ++i) {
        const DmsReceiptResource *e = &r->resource[i];
        unsigned char *p = out + RESOURCE_OFFSET + RESOURCE_WIDTH*i;
        memcpy(p, e->leaf, DMS_RECEIPT_RESOURCE_LEAF);
        p[13] = (unsigned char)e->present;
        if (e->present) dms_receipt_wire_put_object(p + 16, &e->object);
    }
    dms_receipt_wire_put32(out + V3_CRC_OFFSET, dms_receipt_wire_crc32(out, V3_CRC_OFFSET));
    return 1;
}

int dms_receipt_v3_decode(const unsigned char *data, size_t size,
                          DmsActivationReceiptV3 *r)
{
    DmsActivationReceiptV3 decoded;
    unsigned long count;
    unsigned int i;
    if (!data || !r || size != DMS_RECEIPT_V3_SIZE ||
        dms_receipt_wire_get32(data + V3_CRC_OFFSET) != dms_receipt_wire_crc32(data, V3_CRC_OFFSET) ||
        !zero_bytes(data + 396, 4U)) return 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!get_intent_body(data, 3, &decoded.activation)) return 0;
    get_id(data + 380, &decoded.game_directory);
    count = dms_receipt_wire_get32(data + 392);
    if (count < 2UL || count > DMS_RECEIPT_RESOURCE_MAX) return 0;
    decoded.resource_count = (unsigned int)count;
    for (i = 0U; i < DMS_RECEIPT_RESOURCE_MAX; ++i) {
        const unsigned char *p = data + RESOURCE_OFFSET + RESOURCE_WIDTH*i;
        DmsReceiptResource *e = &decoded.resource[i];
        if (i >= decoded.resource_count) {
            if (!zero_bytes(p, RESOURCE_WIDTH)) return 0;
            continue;
        }
        if (p[14] || p[15]) return 0;
        memcpy(e->leaf, p, DMS_RECEIPT_RESOURCE_LEAF);
        e->present = p[13];
        dms_receipt_wire_get_object(p + 16, &e->object);
    }
    if (!valid_v3(&decoded)) return 0;
    *r = decoded;
    return 1;
}

DmsRecoveryObservation dms_receipt_observe(const DmsActivationReceipt *r,
                                          const DmsReceiptObject *actual)
{
    const DmsReceiptObject *expected;
    DmsRecoveryObservation result;
    if (!valid(r) || !actual || !dms_receipt_wire_valid_object(actual) ||
        actual->id.volume != r->directory.volume ||
        dms_receipt_id_equal(&actual->id, &r->directory)) return DMS_REC_UNKNOWN;
    if (dms_receipt_id_equal(&actual->id, &r->original.id)) {
        expected = &r->original; result = DMS_REC_ORIGINAL;
    } else if (dms_receipt_id_equal(&actual->id, &r->stage.id)) {
        expected = &r->stage; result = DMS_REC_STAGE;
    } else return DMS_REC_OTHER;
    return dms_receipt_object_equal(actual, expected) ?
        result : DMS_REC_UNKNOWN;
}
