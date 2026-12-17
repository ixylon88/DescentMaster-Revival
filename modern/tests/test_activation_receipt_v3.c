#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "../platform/dms_activation_receipt.h"

static unsigned int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

/* Independent nibble-table CRC, also used for correct-CRC negative cases. */
static unsigned long reference_crc(const unsigned char *p, size_t n)
{
    static const unsigned long table[16] = {
        0x00000000UL, 0x1db71064UL, 0x3b6e20c8UL, 0x26d930acUL,
        0x76dc4190UL, 0x6b6b51f4UL, 0x4db26158UL, 0x5005713cUL,
        0xedb88320UL, 0xf00f9344UL, 0xd6d6a3e8UL, 0xcb61b38cUL,
        0x9b64c2b0UL, 0x86d3d2d4UL, 0xa00ae278UL, 0xbdbdf21cUL
    };
    unsigned long c = 0xffffffffUL;
    while (n--) {
        c ^= *p++;
        c = (c >> 4) ^ table[c & 15UL];
        c = (c >> 4) ^ table[c & 15UL];
    }
    return c ^ 0xffffffffUL;
}

static void word(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
    p[2] = (unsigned char)(v >> 16);
    p[3] = (unsigned char)(v >> 24);
}

static void seal(unsigned char *p)
{
    word(p + 944U, reference_crc(p, 944U));
}

static const char *const leaves[8] = {
    "A.HOG", "A.MSN", "B.HOG", "B.MSN", "DESCENT.HOG",
    "DESCENT.PIG", "LEVEL01.RDL", "LEVEL02.RDL"
};

static void entry(DmsReceiptResource *e, const char *name, unsigned long id)
{
    memset(e, 0, sizeof(*e));
    strcpy(e->leaf, name);
    if (id) {
        e->present = 1U;
        e->object.id.volume = 0x87654321UL;
        e->object.id.high = 0x12345678UL;
        e->object.id.low = id;
        e->object.size_high = 1UL;
        e->object.size_low = 0xabcdef01UL;
        memset(e->object.sha256, (int)id, DMS_RECEIPT_DIGEST);
    }
}

static void fixture(DmsActivationReceiptV3 *r, unsigned int operation)
{
    DmsActivationReceipt *p;
    unsigned int i;
    memset(r, 0, sizeof(*r));
    p = &r->activation.pair;
    p->operation = operation;
    strcpy(p->leaf[0], "slot.sG0");
    strcpy(p->leaf[1], "backup.bin");
    strcpy(p->leaf[2], "stage.tmp");
    p->directory.volume = p->original.id.volume = p->stage.id.volume = 11UL;
    p->directory.low = 1UL;
    p->original.id.low = 2UL;
    p->stage.id.low = 3UL;
    p->original.size_low = p->stage.size_low = 5500UL;
    memset(p->original.sha256, 0x55, DMS_RECEIPT_DIGEST);
    memset(p->stage.sha256, 0xaa, DMS_RECEIPT_DIGEST);
    r->game_directory.volume = 0x87654321UL;
    r->game_directory.high = 0x10203040UL;
    r->game_directory.low = 9UL;
    if (operation == 1U) {
        r->activation.intent.save.lives = 17U;
        r->resource_count = 3U;
        entry(&r->resource[0], "DESCENT.HOG", 11UL);
        entry(&r->resource[1], "DESCENT.PIG", 12UL);
        entry(&r->resource[2], "LEVEL01.RDL", 0UL);
    } else {
        r->activation.intent.restore.parent.volume = 11UL;
        r->activation.intent.restore.parent.low = 6UL;
        r->activation.intent.restore.source = p->stage;
        r->activation.intent.restore.source.id.low = 7UL;
        r->resource_count = 8U;
        for (i = 0U; i < 8U; ++i)
            entry(&r->resource[i], leaves[i], i == 2U || i >= 6U ? 0UL : 21UL + i);
    }
}

static int roundtrip(const DmsActivationReceiptV3 *r, unsigned char *wire)
{
    DmsActivationReceiptV3 out;
    unsigned char copy[DMS_RECEIPT_V3_SIZE];
    return dms_receipt_v3_encode(r, wire, DMS_RECEIPT_V3_SIZE) &&
        dms_receipt_v3_decode(wire, DMS_RECEIPT_V3_SIZE, &out) &&
        dms_receipt_v3_encode(&out, copy, sizeof(copy)) &&
        !memcmp(copy, wire, sizeof(copy));
}

static void invalid_wire(unsigned char *wire, const unsigned char *good,
                         size_t offset, unsigned char value, const char *label)
{
    DmsActivationReceiptV3 out, sentinel;
    memcpy(wire, good, DMS_RECEIPT_V3_SIZE);
    wire[offset] = value;
    seal(wire);
    memset(&out, 0xa5, sizeof(out));
    memcpy(&sentinel, &out, sizeof(out));
    check(!dms_receipt_v3_decode(wire, DMS_RECEIPT_V3_SIZE, &out) &&
          !memcmp(&out, &sentinel, sizeof(out)), label);
}

static void wire_matrix(unsigned int operation)
{
    DmsActivationReceiptV3 r, out;
    DmsActivationReceiptV2 v2;
    DmsActivationReceipt v1;
    unsigned char good[DMS_RECEIPT_V3_SIZE], wire[DMS_RECEIPT_V3_SIZE + 1U];
    unsigned char expected[DMS_RECEIPT_V3_SIZE], previous[DMS_RECEIPT_V2_SIZE];
    unsigned char old[DMS_RECEIPT_SIZE];
    unsigned int i, bit;
    size_t pos;
    fixture(&r, operation);
    check(roundtrip(&r, good), "canonical roundtrip");
    check(dms_receipt_v2_encode(&r.activation, previous, sizeof(previous)), "encode existing V2");
    check(dms_receipt_encode(&r.activation.pair, old, sizeof(old)), "encode existing V1");
    memset(expected, 0, sizeof(expected));
    memcpy(expected, previous, 380U);
    expected[4] = 3;
    word(expected + 380, 0x87654321UL);
    word(expected + 384, 0x10203040UL);
    word(expected + 388, 9UL);
    word(expected + 392, operation == 1U ? 3UL : 8UL);
    for (i = 0U; i < (operation == 1U ? 3U : 8U); ++i) {
        unsigned char *p = expected + 400U + 68U*i;
        unsigned long id = operation == 1U ? (i == 2U ? 0UL : 11UL + i) :
            (i == 2U || i >= 6U ? 0UL : 21UL + i);
        strcpy((char *)p, leaves[operation == 1U ? i + 4U : i]);
        if (id) {
            p[13] = 1;
            word(p + 16, 0x87654321UL);
            word(p + 20, 0x12345678UL);
            word(p + 24, id);
            word(p + 28, 1UL);
            word(p + 32, 0xabcdef01UL);
            memset(p + 36, (int)id, 32U);
        }
    }
    seal(expected);
    check(!memcmp(expected, good, sizeof(good)), "independent wire layout and CRC");
    check(!dms_receipt_decode(good, sizeof(good), &v1), "V1 rejects V3");
    check(!dms_receipt_v2_decode(good, sizeof(good), &v2), "V2 rejects V3");
    check(!dms_receipt_v3_decode(previous, sizeof(previous), &out), "V3 rejects V2");
    check(!dms_receipt_v3_decode(old, sizeof(old), &out), "V3 rejects V1");
    memcpy(wire, good, sizeof(good));
    word(wire + 380, reference_crc(wire, 380U));
    check(!dms_receipt_v2_decode(wire, 384U, &v2), "V2 rejects recomputed truncated V3");
    word(wire + 316, reference_crc(wire, 316U));
    check(!dms_receipt_decode(wire, 320U, &v1), "V1 rejects recomputed truncated V3");
    memcpy(wire, previous, sizeof(previous));
    memset(wire + sizeof(previous), 0, sizeof(good) - sizeof(previous));
    seal(wire);
    check(!dms_receipt_v3_decode(wire, sizeof(good), &out), "V3 rejects padded V2 with correct CRC");
    check(!dms_receipt_v3_decode(NULL, sizeof(good), &out) &&
          !dms_receipt_v3_decode(good, sizeof(good), NULL), "null decode arguments");
    check(!dms_receipt_v3_encode(NULL, wire, sizeof(good)) &&
          !dms_receipt_v3_encode(&r, NULL, sizeof(good)), "null encode arguments");
    for (pos = 0U; pos < sizeof(good); ++pos)
        check(!dms_receipt_v3_decode(good, pos, &out), "every truncation");
    memcpy(wire, good, sizeof(good));
    wire[sizeof(good)] = 0U;
    check(!dms_receipt_v3_decode(wire, sizeof(wire), &out), "trailing byte");
    check(!dms_receipt_v3_encode(&r, wire, sizeof(wire)), "oversize encode");
    check(!dms_receipt_v3_encode(&r, wire, sizeof(good)-1U), "undersize encode");
    for (pos = 0U; pos < sizeof(good); ++pos) {
        for (bit = 0U; bit < 8U; ++bit) {
            wire[pos] = (unsigned char)(good[pos] ^ (1U << bit));
            check(!dms_receipt_v3_decode(wire, sizeof(good), &out), "every single-bit change");
        }
        wire[pos] = good[pos];
    }
    invalid_wire(wire, good, 4U, 2U, "correct CRC wrong version");
    invalid_wire(wire, good, 6U, 1U, "common header reserved");
    invalid_wire(wire, good, 392U, 1U, "too few resources");
    invalid_wire(wire, good, 392U, 9U, "too many resources");
    invalid_wire(wire, good, 394U, 1U, "count checked before narrowing");
    for (pos = 396U; pos < 400U; ++pos)
        invalid_wire(wire, good, pos, 1U, "header extension zero");
    for (i = 0U; i < r.resource_count; ++i) {
        pos = 400U + 68U*i;
        invalid_wire(wire, good, pos, (unsigned char)'a', "lowercase leaf");
        invalid_wire(wire, good, pos + 13U, 2U, "unknown presence");
        invalid_wire(wire, good, pos + 14U, 1U, "entry reserved 1");
        invalid_wire(wire, good, pos + 15U, 1U, "entry reserved 2");
        if (!r.resource[i].present) {
            size_t j;
            for (j = 16U; j < 68U; ++j)
                invalid_wire(wire, good, pos + j, 1U, "missing object must be all zero");
        }
    }
    for (pos = 400U + 68U*r.resource_count; pos < 944U; ++pos)
        invalid_wire(wire, good, pos, 1U, "unused entries must be all zero");
    if (operation == 1U)
        invalid_wire(wire, good, 412U, 1U, "noncanonical name padding");
    memcpy(wire, good, sizeof(good));
    memcpy(wire + 468U, wire + 400U, 13U);
    seal(wire);
    check(!dms_receipt_v3_decode(wire, sizeof(good), &out), "duplicate wire name");
    memcpy(wire, good, sizeof(good));
    memcpy(wire + 484U, wire + 416U, 12U);
    seal(wire);
    check(!dms_receipt_v3_decode(wire, sizeof(good), &out), "duplicate wire identity");
}

static void shape_matrix(void)
{
    DmsActivationReceiptV3 r;
    DmsReceiptResource temp;
    unsigned char wire[DMS_RECEIPT_V3_SIZE], old[DMS_RECEIPT_V3_SIZE];
    static const char *const bad[] = {
        "level01.RDL", "A/B.RDL", "A\\B.RDL", "A:B.RDL", "A~1.RDL",
        "CON.RDL", "COM0.RDL", "LPT9.RDL", "A..RDL", ".RDL",
        "ABCDEFGHI.RDL", "A.RDL.", "A.TXT", "A.PIG", "A .RDL"
    };
    size_t i;
    fixture(&r, 1U);
    check(roundtrip(&r, old), "baseline");
    for (i = 0U; i < sizeof(bad)/sizeof(bad[0]); ++i) {
        size_t n = strlen(bad[i]);
        /* Keep sorting valid so an illegal spelling cannot pass the
           test merely because its position was already invalid. */
        fixture(&r, 1U);
        r.resource_count = 2U;
        if (strcmp(bad[i], "DESCENT.PIG") < 0) {
            entry(&r.resource[0], "A.RDL", 44UL);
            memset(r.resource[0].leaf, 0, DMS_RECEIPT_RESOURCE_LEAF);
            memcpy(r.resource[0].leaf, bad[i], n < DMS_RECEIPT_RESOURCE_LEAF ?
                n : DMS_RECEIPT_RESOURCE_LEAF);
        } else {
            r.resource[0] = r.resource[1];
            entry(&r.resource[1], "Z.RDL", 44UL);
            memset(r.resource[1].leaf, 0, DMS_RECEIPT_RESOURCE_LEAF);
            memcpy(r.resource[1].leaf, bad[i], n < DMS_RECEIPT_RESOURCE_LEAF ?
                n : DMS_RECEIPT_RESOURCE_LEAF);
        }
        memcpy(wire, old, sizeof(wire));
        check(!dms_receipt_v3_encode(&r, wire, sizeof(wire)) &&
              !memcmp(wire, old, sizeof(wire)), "reject invalid leaf without output change");
    }
    fixture(&r, 1U);
    r.resource[2].object.size_low = 1UL;
    check(!roundtrip(&r, wire), "nonzero missing object in memory");
    fixture(&r, 1U);
    r.resource[0].object.id = r.game_directory;
    check(!roundtrip(&r, wire), "resource aliases game directory");
    fixture(&r, 1U);
    r.resource[0].object.id.volume ^= 1UL;
    check(!roundtrip(&r, wire), "resource on wrong volume");
    fixture(&r, 1U);
    r.resource[0].object.id.high = r.resource[0].object.id.low = 0UL;
    check(!roundtrip(&r, wire), "zero present identity");
    fixture(&r, 1U);
    r.game_directory = r.activation.pair.original.id;
    check(!roundtrip(&r, wire), "game directory aliases original");
    fixture(&r, 1U);
    r.game_directory = r.activation.pair.directory;
    r.resource[0].object.id.volume = r.resource[1].object.id.volume = 11UL;
    check(roundtrip(&r, wire), "same game and save directory allowed");
    temp = r.resource[0];
    r.resource[0].object.id = r.activation.pair.original.id;
    check(!roundtrip(&r, wire), "resource aliases original");
    r.resource[0].object.id = r.activation.pair.stage.id;
    check(!roundtrip(&r, wire), "resource aliases Stage");
    r.resource[0].object.id = r.activation.pair.directory;
    check(!roundtrip(&r, wire), "resource aliases save directory");
    r.resource[0] = temp;
    strcpy(r.activation.pair.leaf[0], "level01.rdl");
    check(!roundtrip(&r, wire), "absent probe aliases slot leaf in same directory");
    fixture(&r, 1U);
    r.resource[0].object.id = r.resource[1].object.id;
    check(!roundtrip(&r, wire), "duplicate present identities");
    fixture(&r, 1U);
    temp = r.resource[0]; r.resource[0] = r.resource[1]; r.resource[1] = temp;
    check(!roundtrip(&r, wire), "noncanonical order");
    fixture(&r, 1U);
    r.resource[0].present = 0U;
    memset(&r.resource[0].object, 0, sizeof(r.resource[0].object));
    check(!roundtrip(&r, wire), "absent base HOG");
    fixture(&r, 1U);
    r.resource[1].present = 0U;
    memset(&r.resource[1].object, 0, sizeof(r.resource[1].object));
    check(!roundtrip(&r, wire), "absent PIG");
    fixture(&r, 1U);
    r.resource_count = 2U;
    check(!roundtrip(&r, wire), "missing loose RDL probe");
    fixture(&r, 1U);
    r.resource_count = 2U;
    r.resource[0] = r.resource[1];
    entry(&r.resource[1], "_-123456.RDL", 44UL);
    check(roundtrip(&r, wire), "minimal loose level and PIG, 8-char stem");
    r.resource[1].object.size_high = r.resource[1].object.size_low = 0UL;
    check(roundtrip(&r, wire), "present zero-length object distinct from absence (shape only)");
    r.resource[1].present = 0U;
    memset(&r.resource[1].object, 0, sizeof(r.resource[1].object));
    check(!roundtrip(&r, wire), "no present level");
    fixture(&r, 1U);
    r.resource_count = 5U;
    entry(&r.resource[0], "A.HOG", 0UL);
    entry(&r.resource[1], "A.MSN", 42UL);
    entry(&r.resource[2], "DESCENT.HOG", 43UL);
    entry(&r.resource[3], "DESCENT.PIG", 44UL);
    entry(&r.resource[4], "LEVEL01.RDL", 0UL);
    check(roundtrip(&r, old), "maximum Save manifest");
    memset(&r.resource[5], 0xa5, sizeof(r.resource[5]));
    check(roundtrip(&r, wire) && !memcmp(old, wire, sizeof(wire)), "unused in-memory entries ignored");
    entry(&r.resource[1], "A.MSN", 0UL);
    check(!roundtrip(&r, wire), "missing MSN");
    fixture(&r, 2U);
    r.activation.pair.operation = 1U;
    memset(&r.activation.intent, 0, sizeof(r.activation.intent));
    check(!roundtrip(&r, wire), "two contexts are not a Save manifest");
    fixture(&r, 2U);
    r.game_directory.volume = 11UL;
    for (i = 0U; i < r.resource_count; ++i)
        if (r.resource[i].present) r.resource[i].object.id.volume = 11UL;
    check(roundtrip(&r, wire), "same-volume Restore");
    r.resource[0].object.id = r.activation.intent.restore.source.id;
    check(!roundtrip(&r, wire), "resource aliases Restore source");
    r.resource[0].object.id = r.activation.intent.restore.parent;
    check(!roundtrip(&r, wire), "resource aliases Restore parent");
    r.game_directory = r.activation.intent.restore.source.id;
    check(!roundtrip(&r, wire), "game directory aliases Restore source");
#if ULONG_MAX > 0xffffffffUL
    fixture(&r, 1U);
    r.game_directory.high = 0xffffffffUL + 1UL;
    check(!roundtrip(&r, wire), "wide game directory ID");
    fixture(&r, 1U);
    r.resource[0].object.size_high = 0xffffffffUL + 1UL;
    check(!roundtrip(&r, wire), "wide resource size");
    fixture(&r, 1U);
    r.resource[0].object.id.low = 0xffffffffUL + 1UL;
    check(!roundtrip(&r, wire), "wide resource identity");
#endif
}

int main(void)
{
    check(reference_crc((const unsigned char *)"123456789", 9U) == 0xcbf43926UL,
          "independent CRC check vector");
    wire_matrix(1U);
    wire_matrix(2U);
    shape_matrix();
    printf("Activation receipt V3: %u/%u checks passed\n", checks - failures, checks);
    return failures ? 1 : 0;
}
