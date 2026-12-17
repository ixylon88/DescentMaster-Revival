#include "dms_d1_edit_integrity.h"
#include <string.h>

/* Independently checked against the packed v7 layout documentation.
   Window includes between-level flag, mission, time, player and settings. */
#define WINDOW_START 0x13a4L
#define WINDOW_SIZE 155U
#define PLAYER 25U
#define GAME_TIME 21U
#define MAX_CHANGES 36U

static unsigned long read32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
        ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static void put(unsigned char *p, unsigned long value, unsigned int width)
{
    unsigned int i;
    for (i = 0U; i < width; ++i) p[i] = (unsigned char)(value >> (8U*i));
}

static int i32(long v)
{
    return v >= (-2147483647L - 1L) && v <= 2147483647L;
}

static int ownership(unsigned int old, unsigned int wanted,
    unsigned int selected, unsigned int editable)
{
    return wanted <= 255U && !((old ^ wanted) & ~editable) &&
        !(selected < 5U && (old & (1U << selected)) && !(wanted & (1U << selected)));
}

static void effect(unsigned char *timestamp, const unsigned char *time,
    unsigned long *flags, unsigned long bit, unsigned int mode)
{
    if (mode == DMS_D1_EDIT_OFF) *flags &= ~bit;
    if (mode == DMS_D1_EDIT_RENEW) {
        *flags |= bit;
        memcpy(timestamp, time, 4U);
    }
}

static DmsD1IntegrityStatus expected(FILE *source, const DmsD1EditIntent *r,
    unsigned char before[WINDOW_SIZE], unsigned char after[WINDOW_SIZE])
{
    unsigned char header[8];
    unsigned char *p;
    const unsigned char *old;
    unsigned int g, i;
    unsigned long flags, time;
    if (!source || !r) return DMS_D1_INTEGRITY_ARGUMENT;
    if (fseek(source, 0L, SEEK_SET) || fread(header, 1U, 8U, source) != 8U)
        return DMS_D1_INTEGRITY_IO;
    if (memcmp(header, "DGSS\x07\0\0\0", 8U)) return DMS_D1_INTEGRITY_FORMAT;
    if (fseek(source, WINDOW_START, SEEK_SET) ||
        fread(before, 1U, WINDOW_SIZE, source) != WINDOW_SIZE)
        return DMS_D1_INTEGRITY_IO;
    if (read32(before)) return DMS_D1_INTEGRITY_FORMAT;
    g = r->groups;
    if (g > 31U || r->lives > 255U ||
        ((g & DMS_D1_EDIT_PRIMARY) && !(g & DMS_D1_EDIT_STATS)) ||
        ((g & DMS_D1_EDIT_AMMO) && !(g & DMS_D1_EDIT_PRIMARY)) ||
        ((g & (DMS_D1_EDIT_EFFECTS | DMS_D1_EDIT_LASER)) && !(g & DMS_D1_EDIT_AMMO)))
        return DMS_D1_INTEGRITY_INTENT;
    memcpy(after, before, WINDOW_SIZE);
    p = after + PLAYER;
    old = before + PLAYER;
    p[40] = (unsigned char)r->lives;
    if (g & DMS_D1_EDIT_STATS) {
        if (!i32(r->energy) || !i32(r->shields)) return DMS_D1_INTEGRITY_INTENT;
        put(p+32, (unsigned long)r->energy, 4U);
        put(p+36, (unsigned long)r->shields, 4U);
    }
    if (g & DMS_D1_EDIT_PRIMARY) {
        if (!ownership(old[46], r->primary, old[116], 30U)) return DMS_D1_INTEGRITY_INTENT;
        p[46] = (unsigned char)r->primary;
    }
    if (g & DMS_D1_EDIT_AMMO) {
        /* Only the five D1 ownership bits and documented stable inventory
           bits may change. Preserve unknown and timed bits independently. */
        if (!ownership(old[47], r->secondary, old[117], 31U) ||
            r->inventory > 0xffffffffUL ||
            ((r->inventory ^ read32(old+28)) & ~0x44eUL) || r->vulcan > 65535UL)
            return DMS_D1_INTEGRITY_INTENT;
        p[47] = (unsigned char)r->secondary;
        flags = r->inventory;
        put(p+50, r->vulcan, 2U);
        for (i = 0U; i < 5U; ++i) {
            if (r->secondary_ammo[i] > 65535UL) return DMS_D1_INTEGRITY_INTENT;
            put(p+58U+2U*i, r->secondary_ammo[i], 2U);
        }
        if (g & DMS_D1_EDIT_EFFECTS) {
            time = read32(before+GAME_TIME);
            if (r->cloak > 2U || r->invulnerable > 2U ||
                ((r->cloak == 2U || r->invulnerable == 2U) && time > 32136UL*65536UL))
                return DMS_D1_INTEGRITY_INTENT;
            effect(p+84, before+GAME_TIME, &flags, 2048UL, r->cloak);
            effect(p+88, before+GAME_TIME, &flags, 1UL, r->invulnerable);
        }
        put(p+28, flags, 4U);
    }
    if (g & DMS_D1_EDIT_LASER) {
        if (r->laser > 255U) return DMS_D1_INTEGRITY_INTENT;
        p[42] = (unsigned char)r->laser;
    }
    return DMS_D1_INTEGRITY_OK;
}

DmsD1IntegrityStatus dms_d1_verify_edit_plan(FILE *source,
    const DmsD1EditIntent *intent, const DmsBytePatch *bytes, unsigned int count)
{
    unsigned char before[WINDOW_SIZE], after[WINDOW_SIZE];
    unsigned int i, n = 0U;
    DmsD1IntegrityStatus status;
    if ((count && !bytes) || count > MAX_CHANGES) return DMS_D1_INTEGRITY_PLAN;
    status = expected(source, intent, before, after);
    if (status != DMS_D1_INTEGRITY_OK) return status;
    for (i = 0U; i < WINDOW_SIZE; ++i) {
        if (before[i] == after[i]) continue;
        if (n >= count || bytes[n].file_offset != WINDOW_START+(long)i ||
            bytes[n].original_value != before[i] || bytes[n].new_value != after[i])
            return DMS_D1_INTEGRITY_PLAN;
        ++n;
    }
    return n == count ? DMS_D1_INTEGRITY_OK : DMS_D1_INTEGRITY_PLAN;
}

DmsD1IntegrityStatus dms_d1_verify_edit_output(FILE *source, FILE *staged,
    const DmsD1EditIntent *intent)
{
    unsigned char before[WINDOW_SIZE], after[WINDOW_SIZE], a[256], b[256];
    unsigned long offset = 0UL, pos;
    unsigned int i;
    size_t n, m;
    DmsD1IntegrityStatus status;
    if (!source || !staged || source == staged) return DMS_D1_INTEGRITY_ARGUMENT;
    status = expected(source, intent, before, after);
    if (status != DMS_D1_INTEGRITY_OK) return status;
    if (fseek(source, 0L, SEEK_SET) || fseek(staged, 0L, SEEK_SET)) return DMS_D1_INTEGRITY_IO;
    for (;;) {
        n = fread(a, 1U, sizeof(a), source);
        m = fread(b, 1U, sizeof(b), staged);
        if (ferror(source) || ferror(staged)) return DMS_D1_INTEGRITY_IO;
        if (n != m) return DMS_D1_INTEGRITY_OUTPUT;
        if (!n) return offset >= WINDOW_START+WINDOW_SIZE ? DMS_D1_INTEGRITY_OK : DMS_D1_INTEGRITY_IO;
        if (offset > 2147483647UL-(unsigned long)n) return DMS_D1_INTEGRITY_IO;
        for (i = 0U; i < n; ++i) {
            pos = offset+i;
            if (pos >= WINDOW_START && pos < WINDOW_START+WINDOW_SIZE) {
                unsigned int k = (unsigned int)(pos-WINDOW_START);
                if (a[i] != before[k]) return DMS_D1_INTEGRITY_IO;
                if (b[i] != after[k]) return DMS_D1_INTEGRITY_OUTPUT;
            } else if (a[i] != b[i]) return DMS_D1_INTEGRITY_OUTPUT;
        }
        offset += (unsigned long)n;
    }
}

DmsD1IntegrityStatus dms_d1_verify_restore_copy(FILE *backup, FILE *staged)
{
    unsigned char a[256], b[256];
    size_t n, m;
    if (!backup || !staged || backup == staged) return DMS_D1_INTEGRITY_ARGUMENT;
    if (ferror(backup) || ferror(staged) ||
        fseek(backup, 0L, SEEK_SET) || fseek(staged, 0L, SEEK_SET))
        return DMS_D1_INTEGRITY_IO;
    for (;;) {
        n = fread(a, 1U, sizeof(a), backup);
        m = fread(b, 1U, sizeof(b), staged);
        if (ferror(backup) || ferror(staged)) return DMS_D1_INTEGRITY_IO;
        if (n != m || memcmp(a, b, n)) return DMS_D1_INTEGRITY_OUTPUT;
        if (!n) return feof(backup) && feof(staged) ?
            DMS_D1_INTEGRITY_OK : DMS_D1_INTEGRITY_IO;
    }
}
