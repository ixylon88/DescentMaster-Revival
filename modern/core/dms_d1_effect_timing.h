#ifndef DMS_D1_EFFECT_TIMING_H
#define DMS_D1_EFFECT_TIMING_H

#include <stdio.h>

/* Mathematical interpretation of the saved signed 16.16 values.
   No claim of original executable behavior on overflowing expressions. */
typedef enum DmsD1EffectState {
    DMS_D1_EFFECT_OFF = 0,
    DMS_D1_EFFECT_RUNNING,
    DMS_D1_EFFECT_BOUNDARY,
    DMS_D1_EFFECT_EXPIRED,
    DMS_D1_EFFECT_FUTURE
} DmsD1EffectState;

#define DMS_D1_TIME_EXPIRY_OVERFLOW 1U
#define DMS_D1_TIME_HUD_ADD_OVERFLOW 2U
#define DMS_D1_TIME_HUD_SUB_OVERFLOW 4U

typedef struct DmsD1EffectTiming {
    DmsD1EffectState state;
    unsigned int risks;
    unsigned long magnitude; /* absolute mathematical elapsed, raw units */
} DmsD1EffectTiming;

typedef struct DmsD1TimingReport {
    unsigned long game_time_bits;
    DmsD1EffectTiming cloak, invulnerable;
} DmsD1TimingReport;

/* All bit inputs are unsigned 32-bit encodings. Inactive timestamp is
   not interpreted. Output cleared on error; no floating point or native64. */
int dms_d1_effect_timing(unsigned long now, unsigned long start, int active,
    DmsD1EffectTiming *out);

/* Read-only in-level v7 diagnostic, not full validation. Borrowed stable
   seekable binary stream; position unspecified after call. */
int dms_d1_read_effect_timing(FILE *source, DmsD1TimingReport *out);

#endif
