#ifndef DMS_FIXED16_H
#define DMS_FIXED16_H

/* Signed 16.16 values are stored as 32-bit little-endian integers.
   Display five decimal places to recover every original raw value exactly.
   Parsing is locale-independent and rounds to the nearest 16.16 unit. */
int dms_parse_fixed16(const char *text, long *raw);
int dms_format_fixed16(long raw, char *text, unsigned int capacity);

#endif
