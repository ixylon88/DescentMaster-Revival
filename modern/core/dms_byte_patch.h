#ifndef DMS_BYTE_PATCH_H
#define DMS_BYTE_PATCH_H

/* One changed byte in a fixed-length save file. */
typedef struct DmsBytePatch {
    long file_offset;
    unsigned char original_value;
    unsigned char new_value;
} DmsBytePatch;

#endif
