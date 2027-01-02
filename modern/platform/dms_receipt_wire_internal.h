#ifndef DMS_RECEIPT_WIRE_INTERNAL_H
#define DMS_RECEIPT_WIRE_INTERNAL_H
#include "dms_activation_receipt.h"

/* Shared wire primitives, not authorization or native observation APIs. */
int dms_receipt_wire_valid_leaf(const char *s);
int dms_receipt_wire_name_equal(const char *a, const char *b);
int dms_receipt_wire_valid_object(const DmsReceiptObject *o);
void dms_receipt_wire_put32(unsigned char *p, unsigned long v);
unsigned long dms_receipt_wire_get32(const unsigned char *p);
unsigned long dms_receipt_wire_crc32(const unsigned char *p, size_t n);
void dms_receipt_wire_put_object(unsigned char *p, const DmsReceiptObject *o);
void dms_receipt_wire_get_object(const unsigned char *p, DmsReceiptObject *o);
#endif
