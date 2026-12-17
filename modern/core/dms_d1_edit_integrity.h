#ifndef DMS_D1_EDIT_INTEGRITY_H
#define DMS_D1_EDIT_INTEGRITY_H

#include <stdio.h>
#include "dms_byte_patch.h"

#define DMS_D1_EDIT_STATS 1U
#define DMS_D1_EDIT_PRIMARY 2U
#define DMS_D1_EDIT_AMMO 4U
#define DMS_D1_EDIT_EFFECTS 8U
#define DMS_D1_EDIT_LASER 16U
#define DMS_D1_EDIT_KEEP 0U
#define DMS_D1_EDIT_OFF 1U
#define DMS_D1_EDIT_RENEW 2U

/* Independent raw user intent, NEVER populated from the patch plan.
   Lives always requested. Other groups follow the current writer modes:
   primary requires stats; ammo requires primary; effects/laser require
   ammo. Unrequested members are ignored. Values are raw on-disk units. */
typedef struct DmsD1EditIntent {
    unsigned int groups, lives;
    long energy, shields;
    unsigned int primary, secondary;
    unsigned long inventory, vulcan, secondary_ammo[5];
    unsigned int cloak, invulnerable, laser;
} DmsD1EditIntent;

typedef enum DmsD1IntegrityStatus {
    DMS_D1_INTEGRITY_OK = 0,
    DMS_D1_INTEGRITY_ARGUMENT,
    DMS_D1_INTEGRITY_FORMAT,
    DMS_D1_INTEGRITY_IO,
    DMS_D1_INTEGRITY_INTENT,
    DMS_D1_INTEGRITY_PLAN,
    DMS_D1_INTEGRITY_OUTPUT
} DmsD1IntegrityStatus;

/* Independent fixed-length in-level DGSS v7 byte contract. Streams are
   borrowed in binary read mode, seekable, stable for the entire operation;
   positions are unspecified afterward. No writes, no full save validation.
   Every changed byte must appear exactly once in ascending offset order. */
DmsD1IntegrityStatus dms_d1_verify_edit_plan(FILE *source,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count);

/* Compare the actual staged file to the original plus independent intent,
   including all unedited bytes and exact length. No planner is consulted. */
DmsD1IntegrityStatus dms_d1_verify_edit_output(FILE *source, FILE *staged,
    const DmsD1EditIntent *intent);

/* Restore copy contract only, with independently selected backup source.
   Compare all bytes and exact EOF after rewinding both streams. Caller
   establishes physical distinctness, stable identities and full candidate
   validation; even a matching empty/non-DGSS copy implies no validity. */
DmsD1IntegrityStatus dms_d1_verify_restore_copy(FILE *backup, FILE *staged);

#endif
