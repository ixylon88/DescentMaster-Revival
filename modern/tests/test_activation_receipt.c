#include <stdio.h>
#include <string.h>
#include <limits.h>
#include "../platform/dms_activation_receipt.h"

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static void fixture(DmsActivationReceipt *r)
{
    memset(r, 0, sizeof(*r));
    r->operation = 1;
    strcpy(r->leaf[0], "slot.bin");
    strcpy(r->leaf[1], "backup.bin");
    strcpy(r->leaf[2], "stage.tmp");
    r->directory.volume = r->original.id.volume = r->stage.id.volume = 0x12345678UL;
    r->directory.low = 1; r->original.id.low = 2; r->stage.id.low = 3;
    r->original.size_low = 1; r->stage.size_low = 2;
    memset(r->original.sha256, 0x55, DMS_RECEIPT_DIGEST);
    memset(r->stage.sha256, 0xaa, DMS_RECEIPT_DIGEST);
}

int main(void)
{
    DmsActivationReceipt r, out, invalid;
    DmsReceiptObject object;
    unsigned char wire[DMS_RECEIPT_SIZE + 1], copy[DMS_RECEIPT_SIZE];
    size_t i;
    unsigned int bit;
    /* Independent zlib CRC-32 vectors over the canonical fixture with
       one deliberately invalid semantic field (not mere bit damage). */
    static const struct { unsigned int offset, value; unsigned long crc; } bad_wire[] = {
        {4, 2, 0xaee11730UL}, {5, 3, 0xac9b9be7UL},
        {6, 1, 0xd19cafe5UL}, {9, 47, 0x83de9feaUL},
        {25, 1, 0x92ca6cf8UL}, {272, 2, 0x0ce3b52aUL}
    };
    static const char *const bad[] = {
        "", ".", "..", "a/b", "a\\b", "a:b", "x~1.bin", "name.",
        " name", "a b", "NUL.txt", "com1.bin", "LPT9", "PRN", "Slot.BIN"
    };
    fixture(&r);
    check(dms_receipt_encode(&r, wire, DMS_RECEIPT_SIZE), "encode");
    check(!memcmp(wire, "DMSR\1\1\0\0", 8) && wire[200] == 0x78 &&
          wire[201] == 0x56 && wire[202] == 0x34 && wire[203] == 0x12 &&
          wire[268] == 0 && wire[272] == 3 && wire[276] == 0 &&
          wire[280] == 2 && wire[284] == 0xaa, "wire layout little endian");
    check(dms_receipt_decode(wire, DMS_RECEIPT_SIZE, &out) &&
          dms_receipt_encode(&out, copy, sizeof(copy)) &&
          !memcmp(wire, copy, sizeof(copy)), "canonical roundtrip");
    check(wire[316] == 0x48 && wire[317] == 0x8d &&
          wire[318] == 0xcb && wire[319] == 0x26, "independent CRC-32 vector");
    for (i = 0; i < sizeof(bad_wire)/sizeof(bad_wire[0]); ++i) {
        memcpy(copy, wire, sizeof(copy));
        copy[bad_wire[i].offset] = (unsigned char)bad_wire[i].value;
        for (bit = 0; bit < 4; ++bit)
            copy[316 + bit] = (unsigned char)(bad_wire[i].crc >> (8 * bit));
        check(!dms_receipt_decode(copy, sizeof(copy), &out), "valid CRC but invalid fields");
    }
    for (i = 0; i < DMS_RECEIPT_SIZE; ++i) {
        check(!dms_receipt_decode(wire, i, &out), "every truncation refused");
        for (bit = 0; bit < 8; ++bit) {
            wire[i] ^= (unsigned char)(1U << bit);
            check(!dms_receipt_decode(wire, DMS_RECEIPT_SIZE, &out), "every one-bit corruption refused");
            wire[i] ^= (unsigned char)(1U << bit);
        }
    }
    check(!dms_receipt_decode(wire, sizeof(wire), &out), "trailing byte refused");
    check(dms_receipt_encode(&out, copy, sizeof(copy)) &&
          !memcmp(wire, copy, sizeof(copy)), "failed decode leaves destination unchanged");
    for (i = 0; i < sizeof(bad)/sizeof(bad[0]); ++i) {
        invalid = r;
        memset(invalid.leaf[1], 0, DMS_RECEIPT_LEAF);
        strcpy(invalid.leaf[1], bad[i]);
        check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "invalid leaf");
    }
    invalid = r; memset(invalid.leaf[1], 'X', DMS_RECEIPT_LEAF);
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "unterminated leaf");
    invalid = r; invalid.leaf[1][20] = 'X';
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "noncanonical padding");
    invalid = r; invalid.operation = 3;
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "unknown operation");
    invalid = r; invalid.original.id = invalid.stage.id;
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "aliased objects");
    invalid = r; invalid.directory = invalid.stage.id;
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "directory aliases object");
    invalid = r; invalid.original.id.volume++;
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "different volume");
    invalid = r; invalid.original.id.low = 0;
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "zero identity");
#if ULONG_MAX > 0xffffffffUL
    invalid = r; invalid.original.size_high = 0xffffffffUL + 1UL;
    check(!dms_receipt_encode(&invalid, copy, sizeof(copy)), "oversized host word");
#endif
    r.operation = 2;
    check(dms_receipt_encode(&r, wire, DMS_RECEIPT_SIZE) &&
          dms_receipt_decode(wire, DMS_RECEIPT_SIZE, &out) &&
          out.operation == 2, "restore record");
    check(dms_receipt_observe(&r, &r.original) == DMS_REC_ORIGINAL, "original");
    check(dms_receipt_observe(&r, &r.stage) == DMS_REC_STAGE, "stage");
    object = r.original; object.sha256[0] ^= 1;
    check(dms_receipt_observe(&r, &object) == DMS_REC_UNKNOWN, "same ID changed digest");
    object = r.original; object.size_low++;
    check(dms_receipt_observe(&r, &object) == DMS_REC_UNKNOWN, "same ID changed size");
    object = r.original; object.id.low = 123;
    check(dms_receipt_observe(&r, &object) == DMS_REC_OTHER, "same bytes different ID");
    object = r.original; object.id.volume++;
    check(dms_receipt_observe(&r, &object) == DMS_REC_UNKNOWN, "foreign volume");
    printf("Receipt codec: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
