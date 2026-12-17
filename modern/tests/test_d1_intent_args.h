#ifndef DMS_TEST_D1_INTENT_ARGS_H
#define DMS_TEST_D1_INTENT_ARGS_H

/* Test diagnostics only: parse the shared 16 raw independent intent
   fields. The verifier, not this parser, enforces semantic constraints. */
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "../core/dms_d1_edit_integrity.h"

static int unsigned_arg(const char *s, unsigned long max, unsigned long *v)
{
    char *end;
    if (*s < '0' || *s > '9') return 0;
    errno = 0;
    *v = strtoul(s, &end, 10);
    return end != s && !*end && errno != ERANGE && *v <= max;
}

static int signed_arg(const char *s, long *v)
{
    char *end;
    errno = 0;
    *v = strtol(s, &end, 10);
    return end != s && !*end && errno != ERANGE &&
        *v >= (-2147483647L - 1L) && *v <= 2147483647L;
}

static int intent_args(char **argv, DmsD1EditIntent *intent)
{
    unsigned long fields[16], limit;
    unsigned int i;
    memset(intent, 0, sizeof(*intent));
    for (i = 0U; i < 16U; ++i) {
        if (i == 2U || i == 3U) continue;
        limit = i >= 6U && i <= 12U ? 0xffffffffUL : (unsigned long)UINT_MAX;
        if (!unsigned_arg(argv[i], limit, &fields[i])) return 0;
    }
    if (!signed_arg(argv[2], &intent->energy) ||
        !signed_arg(argv[3], &intent->shields)) return 0;
    intent->groups = (unsigned int)fields[0]; intent->lives = (unsigned int)fields[1];
    intent->primary = (unsigned int)fields[4]; intent->secondary = (unsigned int)fields[5];
    intent->inventory = fields[6]; intent->vulcan = fields[7];
    for (i = 0U; i < 5U; ++i) intent->secondary_ammo[i] = fields[8U+i];
    intent->cloak = (unsigned int)fields[13]; intent->invulnerable = (unsigned int)fields[14];
    intent->laser = (unsigned int)fields[15];
    return 1;
}

/* Same bounded triples for all synthetic plan diagnostics. */
static int patch_args(int argc, char **argv, DmsBytePatch *bytes,
    unsigned int capacity, unsigned int *count)
{
    unsigned long offset, before, after;
    unsigned int i;
    if (argc < 0 || argc % 3 || (unsigned int)(argc / 3) > capacity) return 0;
    *count = (unsigned int)(argc / 3);
    for (i = 0U; i < *count; ++i) {
        if (!unsigned_arg(argv[3U*i], 2147483647UL, &offset) ||
            !unsigned_arg(argv[3U*i+1U], 255UL, &before) ||
            !unsigned_arg(argv[3U*i+2U], 255UL, &after)) return 0;
        bytes[i].file_offset = (long)offset;
        bytes[i].original_value = (unsigned char)before;
        bytes[i].new_value = (unsigned char)after;
    }
    return 1;
}

#endif
