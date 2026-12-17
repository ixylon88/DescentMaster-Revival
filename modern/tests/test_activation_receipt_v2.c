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

/* Independent nibble-table CRC implementation for well-formed but
   semantically wrong wire records, and an independent layout oracle. */
static unsigned long reference_crc(const unsigned char *p, size_t size)
{
    static const unsigned long t[16] = {
        0x00000000UL, 0x1db71064UL, 0x3b6e20c8UL, 0x26d930acUL,
        0x76dc4190UL, 0x6b6b51f4UL, 0x4db26158UL, 0x5005713cUL,
        0xedb88320UL, 0xf00f9344UL, 0xd6d6a3e8UL, 0xcb61b38cUL,
        0x9b64c2b0UL, 0x86d3d2d4UL, 0xa00ae278UL, 0xbdbdf21cUL
    };
    unsigned long c = 0xffffffffUL;
    while (size--) {
        c ^= *p++;
        c = (c >> 4) ^ t[c & 15UL];
        c = (c >> 4) ^ t[c & 15UL];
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
    word(p + 380, reference_crc(p, 380U));
}

static void fixture(DmsActivationReceiptV2 *r, unsigned int operation)
{
    DmsActivationReceipt *p;
    memset(r, 0, sizeof(*r));
    p = &r->pair;
    p->operation = operation;
    strcpy(p->leaf[0], "slot.bin");
    strcpy(p->leaf[1], "backup.bin");
    strcpy(p->leaf[2], "stage.tmp");
    p->directory.volume = p->original.id.volume = p->stage.id.volume = 0x12345678UL;
    p->directory.low = 1; p->original.id.low = 2; p->stage.id.low = 3;
    p->original.size_low = p->stage.size_low = 5500UL;
    memset(p->original.sha256, 0x55, DMS_RECEIPT_DIGEST);
    memset(p->stage.sha256, 0xaa, DMS_RECEIPT_DIGEST);
    if (operation == 1U) {
        DmsD1EditIntent *s = &r->intent.save;
        unsigned int i;
        s->groups = 31U; s->lives = 255U;
        s->energy = -2147483647L - 1L; s->shields = 2147483647L;
        s->primary = 255U; s->secondary = 128U;
        s->inventory = 0xfedcba98UL; s->vulcan = 65535UL;
        for (i = 0U; i < 5U; ++i) s->secondary_ammo[i] = 0x1234UL + i;
        s->cloak = 2U; s->invulnerable = 1U; s->laser = 255U;
    } else {
        r->intent.restore.parent.volume = 0xabcdef01UL;
        r->intent.restore.parent.low = 6UL;
        r->intent.restore.source = p->stage;
        r->intent.restore.source.id.volume = 0xabcdef01UL;
        r->intent.restore.source.id.high = 0x10203040UL;
        r->intent.restore.source.id.low = 7UL;
    }
}

static int roundtrip(const DmsActivationReceiptV2 *r,
    unsigned char wire[DMS_RECEIPT_V2_SIZE])
{
    DmsActivationReceiptV2 out;
    unsigned char copy[DMS_RECEIPT_V2_SIZE];
    return dms_receipt_v2_encode(r, wire, DMS_RECEIPT_V2_SIZE) &&
        dms_receipt_v2_decode(wire, DMS_RECEIPT_V2_SIZE, &out) &&
        dms_receipt_v2_encode(&out, copy, sizeof(copy)) &&
        !memcmp(wire, copy, sizeof(copy));
}

static void wire_matrix(unsigned int operation)
{
    DmsActivationReceiptV2 r, out;
    DmsActivationReceipt legacy;
    unsigned char wire[DMS_RECEIPT_V2_SIZE + 1], good[DMS_RECEIPT_V2_SIZE];
    unsigned char v1[DMS_RECEIPT_SIZE], expected[DMS_RECEIPT_V2_SIZE];
    static const unsigned long save_words[16] = {
        31UL, 255UL, 0x80000000UL, 0x7fffffffUL, 255UL, 128UL,
        0xfedcba98UL, 65535UL, 0x1234UL, 0x1235UL, 0x1236UL,
        0x1237UL, 0x1238UL, 2UL, 1UL, 255UL
    };
    size_t i;
    unsigned int bit;
    fixture(&r, operation);
    check(roundtrip(&r, good), "canonical roundtrip");
    check(dms_receipt_encode(&r.pair, v1, sizeof(v1)), "legacy encode");
    memcpy(expected, v1, 316U);
    expected[4] = 2;
    if (operation == 1U) {
        for (i = 0; i < 16U; ++i) word(expected + 316U + 4U*i, save_words[i]);
    } else {
        word(expected + 316, 0xabcdef01UL);
        word(expected + 320, 0UL);
        word(expected + 324, 6UL);
        word(expected + 328, 0xabcdef01UL);
        word(expected + 332, 0x10203040UL);
        word(expected + 336, 7UL);
        word(expected + 340, 0UL);
        word(expected + 344, 5500UL);
        memset(expected + 348, 0xaa, 32U);
    }
    seal(expected);
    check(!memcmp(good, expected, sizeof(good)), "independent exact wire layout and CRC");
    check(dms_receipt_v2_decode(good, sizeof(good), &out), "initial decode");
    if (operation == 1U)
        check(out.intent.save.energy == -2147483647L - 1L &&
              out.intent.save.shields == 2147483647L, "signed 32 bit decoding");
    else
        check(dms_receipt_object_equal(&out.intent.restore.source, &r.intent.restore.source) &&
              dms_receipt_id_equal(&out.intent.restore.parent, &r.intent.restore.parent),
              "restore source identity roundtrip");
    check(!dms_receipt_v2_decode(v1, sizeof(v1), &out) &&
          !dms_receipt_decode(good, sizeof(good), &legacy),
          "schemas mutually reject");
    memcpy(wire, good, sizeof(good));
    wire[DMS_RECEIPT_V2_SIZE] = 0;
    check(!dms_receipt_v2_decode(wire, sizeof(wire), &out), "trailing byte");
    for (i = 0; i < sizeof(good); ++i) {
        check(!dms_receipt_v2_decode(wire, i, &out), "every truncation");
        for (bit = 0; bit < 8U; ++bit) {
            wire[i] ^= (unsigned char)(1U << bit);
            check(!dms_receipt_v2_decode(wire, sizeof(good), &out), "every one-bit corruption");
            wire[i] ^= (unsigned char)(1U << bit);
        }
    }
    check(dms_receipt_v2_encode(&out, wire, sizeof(good)) &&
          !memcmp(wire, good, sizeof(good)), "failed decode preserves destination");

    /* Correct CRC is not sufficient. Invalid values are resealed using
       the independent oracle, and must leave the previous output intact. */
    for (i = 0U; i < 4U; ++i) {
        static const unsigned int offsets[] = {4, 5, 6, 9};
        static const unsigned char values[] = {1, 3, 1, '/'};
        memcpy(wire, good, sizeof(good));
        wire[offsets[i]] = values[i];
        seal(wire);
        check(!dms_receipt_v2_decode(wire, sizeof(good), &out), "invalid common body");
    }
    check(dms_receipt_v2_encode(&out, wire, sizeof(good)) &&
          !memcmp(wire, good, sizeof(good)), "semantic failure preserves output");
}

static void save_tests(void)
{
    DmsActivationReceiptV2 r, out, bad;
    DmsD1EditIntent *s = &r.intent.save;
    unsigned char wire[DMS_RECEIPT_V2_SIZE], original[DMS_RECEIPT_V2_SIZE];
    unsigned int g, i;
    static const struct { unsigned int offset; unsigned long value; } invalid[] = {
        {316, 32UL}, {316, 2UL}, {316, 4UL}, {316, 16UL}, {320, 256UL},
        {332, 256UL}, {336, 256UL}, {344, 65536UL}, {348, 65536UL},
        {352, 65536UL}, {356, 65536UL}, {360, 65536UL}, {364, 65536UL},
        {368, 3UL}, {372, 3UL}, {376, 256UL}, {320, 0x10000UL},
        {280, 5499UL}
    };
    fixture(&r, 1);
    check(roundtrip(&r, original), "full Save intent");
    for (i = 0U; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
        memcpy(wire, original, sizeof(wire));
        word(wire + invalid[i].offset, invalid[i].value);
        seal(wire);
        check(!dms_receipt_v2_decode(wire, sizeof(wire), &out), "resealed invalid Save field");
    }
    for (g = 0U; g <= 31U; ++g) {
        int valid = g == 0U || g == 1U || g == 3U || g == 7U ||
                    g == 15U || g == 23U || g == 31U;
        s->groups = g;
        check(roundtrip(&r, wire) == valid, "all 32 group masks");
        if (valid) {
            check(dms_receipt_v2_decode(wire, sizeof(wire), &out), "decode accepted mask");
            /* Ignored members must be zero, even if input was nonzero. */
            if (!(g & DMS_D1_EDIT_STATS)) {
                check(out.intent.save.energy == 0L && out.intent.save.shields == 0L,
                      "canonical absent stats");
                word(wire + 324, 1UL); seal(wire);
                check(!dms_receipt_v2_decode(wire, sizeof(wire), &out), "noncanonical absent stats");
            }
            if (!(g & DMS_D1_EDIT_PRIMARY))
                check(out.intent.save.primary == 0U, "canonical absent primary");
            if (!(g & DMS_D1_EDIT_AMMO))
                check(out.intent.save.secondary == 0U && out.intent.save.inventory == 0UL &&
                      out.intent.save.vulcan == 0UL && out.intent.save.secondary_ammo[4] == 0UL,
                      "canonical absent ammo");
            if (!(g & DMS_D1_EDIT_EFFECTS))
                check(out.intent.save.cloak == 0U && out.intent.save.invulnerable == 0U,
                      "canonical absent effects");
            if (!(g & DMS_D1_EDIT_LASER))
                check(out.intent.save.laser == 0U, "canonical absent laser");
        }
    }
    fixture(&r, 1);
    r.intent.save.groups = 0U;
    check(roundtrip(&r, original), "lives-only Save");
    for (i = 2U; i < 16U; ++i) {
        memcpy(wire, original, sizeof(wire));
        word(wire + 316 + 4U*i, 1UL); seal(wire);
        check(!dms_receipt_v2_decode(wire, sizeof(wire), &out), "each absent word rejected");
    }
    fixture(&r, 1);
    bad = r; bad.intent.save.lives = 256U;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "invalid lives encode");
    bad = r; bad.intent.save.vulcan = 65536UL;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "invalid ammo encode");
    bad = r; bad.intent.save.cloak = 3U;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "invalid effect encode");
#if ULONG_MAX > 0xffffffffUL
    bad = r; bad.intent.save.inventory = 0x100000000UL;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "oversize inventory");
    bad = r; bad.intent.save.energy = 2147483648L;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "oversize signed value");
    bad = r; bad.intent.save.shields = -2147483648L - 1L;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "undersize signed value");
#endif
}

static void restore_tests(void)
{
    DmsActivationReceiptV2 r, bad, out;
    unsigned char wire[DMS_RECEIPT_V2_SIZE], good[DMS_RECEIPT_V2_SIZE];
    static const struct { unsigned int offset; unsigned long value; } invalid[] = {
        {324, 0UL}, {328, 0x12345678UL}, {332, 0UL}, {344, 5499UL},
        {340, 1UL}, {348, 0UL}
    };
    unsigned int i;
    fixture(&r, 2);
    check(roundtrip(&r, good), "cross-volume Restore source");
    for (i = 0U; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
        memcpy(wire, good, sizeof(wire));
        word(wire + invalid[i].offset, invalid[i].value);
        /* Zero high index alone is legal; use zero low index as well. */
        if (invalid[i].offset == 332U) word(wire + 336, 0UL);
        seal(wire);
        check(!dms_receipt_v2_decode(wire, sizeof(wire), &out), "resealed invalid Restore source");
    }
    bad = r; bad.intent.restore.source = r.pair.original;
    bad.intent.restore.parent = r.pair.directory;
    memcpy(bad.intent.restore.source.sha256, r.pair.stage.sha256, DMS_RECEIPT_DIGEST);
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "original alias despite equal bytes");
    bad = r; bad.intent.restore.source = r.pair.stage;
    bad.intent.restore.parent = r.pair.directory;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "stage alias");
    bad.intent.restore.source.id = r.pair.directory;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "directory alias");
    bad = r; bad.intent.restore.parent = r.pair.stage.id;
    bad.intent.restore.source.id.volume = r.pair.stage.id.volume;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "parent aliases stage");
    bad = r; bad.intent.restore.parent = r.pair.original.id;
    bad.intent.restore.source.id.volume = r.pair.original.id.volume;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "parent aliases original");
    bad = r; bad.intent.restore.source.id = r.intent.restore.parent;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "parent aliases source");
    bad = r; bad.intent.restore.parent = r.pair.directory;
    bad.intent.restore.source.id.volume = r.pair.directory.volume;
    check(roundtrip(&bad, wire), "same-directory distinct source");
    bad = r; bad.intent.restore.source.id.low = 8;
    check(roundtrip(&bad, wire) && memcmp(good, wire, sizeof(good)),
          "equal content but different selected object recorded distinctly");
    bad = r; bad.intent.restore.source.sha256[31] ^= 1U;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "different source content");
    bad = r; bad.intent.restore.source.size_high = 1UL;
    check(!dms_receipt_v2_encode(&bad, wire, sizeof(wire)), "different full size");
}

static FILE *synthetic_save(unsigned int lives, unsigned char thumbnail,
    unsigned char primary, unsigned char selected)
{
    static unsigned char bytes[5500];
    FILE *f = tmpfile();
    if (!f) return NULL;
    memset(bytes, 0, sizeof(bytes));
    memcpy(bytes, "DGSS\x07\0\0\0", 8U);
    bytes[100] = thumbnail;
    bytes[5053U+40U] = (unsigned char)lives;
    bytes[5053U+46U] = primary;
    bytes[5053U+116U] = selected;
    if (fwrite(bytes, 1U, sizeof(bytes), f) != sizeof(bytes) || fflush(f)) {
        fclose(f);
        return NULL;
    }
    return f;
}

static void decoded_intent_tests(void)
{
    DmsActivationReceiptV2 r, recovered;
    unsigned char wire[DMS_RECEIPT_V2_SIZE];
    FILE *o, *s, *extra, *wrong;
    fixture(&r, 1);
    memset(&recovered, 0, sizeof(recovered));
    r.intent.save.groups = 0U;
    r.intent.save.lives = 9U;
    check(roundtrip(&r, wire) &&
          dms_receipt_v2_decode(wire, sizeof(wire), &recovered), "recover independent intent");
    o = synthetic_save(3U, 0U, 3U, 1U);
    s = synthetic_save(9U, 0U, 3U, 1U);
    extra = synthetic_save(9U, 1U, 3U, 1U);
    wrong = synthetic_save(8U, 0U, 3U, 1U);
    check(o && s && dms_d1_verify_edit_output(o, s, &recovered.intent.save) ==
          DMS_D1_INTEGRITY_OK, "decoded intent verifies actual expected bytes");
    check(o && extra && dms_d1_verify_edit_output(o, extra, &recovered.intent.save) ==
          DMS_D1_INTEGRITY_OUTPUT, "decoded intent rejects extra change");
    check(o && wrong && dms_d1_verify_edit_output(o, wrong, &recovered.intent.save) ==
          DMS_D1_INTEGRITY_OUTPUT, "decoded intent rejects wrong requested value");
    /* The schema knows field widths, not the equipped weapon. A decoded
       in-range request still cannot remove the equipped, owned Vulcan. */
    r.intent.save.groups = DMS_D1_EDIT_STATS | DMS_D1_EDIT_PRIMARY;
    r.intent.save.energy = r.intent.save.shields = 0L;
    r.intent.save.primary = 1U;
    check(roundtrip(&r, wire) &&
          dms_receipt_v2_decode(wire, sizeof(wire), &recovered), "source-dependent intent shape valid");
    check(o && s && dms_d1_verify_edit_output(o, s, &recovered.intent.save) ==
          DMS_D1_INTEGRITY_INTENT, "source-dependent rule still enforced");
    if (o) fclose(o);
    if (s) fclose(s);
    if (extra) fclose(extra);
    if (wrong) fclose(wrong);
}

int main(void)
{
    check(reference_crc((const unsigned char *)"123456789", 9U) == 0xcbf43926UL,
          "independent CRC known vector");
    wire_matrix(1);
    wire_matrix(2);
    save_tests();
    restore_tests();
    decoded_intent_tests();
    check(!dms_receipt_v2_encode(NULL, NULL, 0U) &&
          !dms_receipt_v2_decode(NULL, 0U, NULL), "null arguments");
    printf("Receipt v2 codec: %u checks, %u failures\n", checks, failures);
    return failures ? 1 : 0;
}
