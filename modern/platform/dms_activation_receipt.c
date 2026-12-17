#include "dms_activation_receipt.h"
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

static int name_equal(const char *a, const char *b)
{
    while (*a && *b && upper_ascii((unsigned char)*a) ==
                         upper_ascii((unsigned char)*b)) { ++a; ++b; }
    return *a == *b;
}

static int valid_leaf(const char *s)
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

static int valid_object(const DmsReceiptObject *o)
{
    return valid_id(&o->id) && o->size_high <= U32_MAX_VALUE &&
        o->size_low <= U32_MAX_VALUE;
}

int dms_receipt_names_valid(const DmsActivationReceipt *r)
{
    return r && valid_leaf(r->leaf[0]) && valid_leaf(r->leaf[1]) &&
        valid_leaf(r->leaf[2]) &&
        !name_equal(r->leaf[0], r->leaf[1]) &&
        !name_equal(r->leaf[0], r->leaf[2]) &&
        !name_equal(r->leaf[1], r->leaf[2]);
}

static int valid(const DmsActivationReceipt *r)
{
    return dms_receipt_names_valid(r) && (r->operation == 1 || r->operation == 2) &&
        valid_id(&r->directory) && valid_object(&r->original) &&
        valid_object(&r->stage) &&
        r->directory.volume == r->original.id.volume &&
        r->directory.volume == r->stage.id.volume &&
        !dms_receipt_id_equal(&r->original.id, &r->stage.id) &&
        !dms_receipt_id_equal(&r->directory, &r->original.id) &&
        !dms_receipt_id_equal(&r->directory, &r->stage.id);
}

static void put32(unsigned char *p, unsigned long v)
{
    int i;
    for (i = 0; i < 4; ++i) { p[i] = (unsigned char)(v & 255UL); v >>= 8; }
}

static unsigned long get32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
        ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned long crc32(const unsigned char *p, size_t n)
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
    put32(p, id->volume); put32(p + 4, id->high); put32(p + 8, id->low);
}

static void get_id(const unsigned char *p, DmsReceiptId *id)
{
    id->volume = get32(p); id->high = get32(p + 4); id->low = get32(p + 8);
}

static void put_object(unsigned char *p, const DmsReceiptObject *o)
{
    put_id(p, &o->id);
    put32(p + 12, o->size_high); put32(p + 16, o->size_low);
    memcpy(p + 20, o->sha256, DMS_RECEIPT_DIGEST);
}

static void get_object(const unsigned char *p, DmsReceiptObject *o)
{
    get_id(p, &o->id);
    o->size_high = get32(p + 12); o->size_low = get32(p + 16);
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
    put_object(out + 212, &r->original);
    put_object(out + 264, &r->stage);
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
    get_object(data + 212, &decoded->original);
    get_object(data + 264, &decoded->stage);
    return valid(decoded);
}

int dms_receipt_encode(const DmsActivationReceipt *r,
                       unsigned char *out, size_t size)
{
    if (!out || size != DMS_RECEIPT_SIZE || !valid(r)) return 0;
    memset(out, 0, size);
    put_body(r, out, 1);
    put32(out + 316, crc32(out, 316));
    return 1;
}

int dms_receipt_decode(const unsigned char *data, size_t size,
                       DmsActivationReceipt *r)
{
    DmsActivationReceipt decoded;
    if (!data || !r || size != DMS_RECEIPT_SIZE ||
        get32(data + 316) != crc32(data, 316) ||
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
    return valid_id(&b->parent) && valid_object(&b->source) &&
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
    put32(p, g);
    put32(p + 4, r->lives);
    if (g & DMS_D1_EDIT_STATS) {
        put32(p + 8, (unsigned long)r->energy);
        put32(p + 12, (unsigned long)r->shields);
    }
    if (g & DMS_D1_EDIT_PRIMARY) put32(p + 16, r->primary);
    if (g & DMS_D1_EDIT_AMMO) {
        put32(p + 20, r->secondary);
        put32(p + 24, r->inventory);
        put32(p + 28, r->vulcan);
        for (i = 0U; i < 5U; ++i) put32(p + 32 + 4U*i, r->secondary_ammo[i]);
    }
    if (g & DMS_D1_EDIT_EFFECTS) {
        put32(p + 52, r->cloak);
        put32(p + 56, r->invulnerable);
    }
    if (g & DMS_D1_EDIT_LASER) put32(p + 60, r->laser);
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
    for (i = 0U; i < 16U; ++i) w[i] = get32(p + 4U*i);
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

int dms_receipt_v2_encode(const DmsActivationReceiptV2 *r,
                          unsigned char *out, size_t size)
{
    if (!out || size != DMS_RECEIPT_V2_SIZE || !valid_v2(r)) return 0;
    memset(out, 0, size);
    put_body(&r->pair, out, 2);
    if (r->pair.operation == 1U) put_save(out + 316, &r->intent.save);
    else {
        put_id(out + 316, &r->intent.restore.parent);
        put_object(out + 328, &r->intent.restore.source);
    }
    put32(out + 380, crc32(out, 380));
    return 1;
}

int dms_receipt_v2_decode(const unsigned char *data, size_t size,
                          DmsActivationReceiptV2 *r)
{
    DmsActivationReceiptV2 decoded;
    if (!data || !r || size != DMS_RECEIPT_V2_SIZE ||
        get32(data + 380) != crc32(data, 380)) return 0;
    memset(&decoded, 0, sizeof(decoded));
    if (!get_body(data, 2, &decoded.pair)) return 0;
    if (decoded.pair.operation == 1U) {
        if (!get_save(data + 316, &decoded.intent.save)) return 0;
    } else {
        get_id(data + 316, &decoded.intent.restore.parent);
        get_object(data + 328, &decoded.intent.restore.source);
    }
    if (!valid_v2(&decoded)) return 0;
    *r = decoded;
    return 1;
}

DmsRecoveryObservation dms_receipt_observe(const DmsActivationReceipt *r,
                                          const DmsReceiptObject *actual)
{
    const DmsReceiptObject *expected;
    DmsRecoveryObservation result;
    if (!valid(r) || !actual || !valid_object(actual) ||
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
