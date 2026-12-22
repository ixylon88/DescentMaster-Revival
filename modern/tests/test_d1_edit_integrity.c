#include "../core/dms_d1_edit_integrity.h"
#include <limits.h>
#include <string.h>

#define SIZE 5500U
#define BASE 5053U
static unsigned char original[SIZE], wanted[SIZE], damaged[SIZE+1U];
static DmsBytePatch plan[64];
static unsigned int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static FILE *stream(const unsigned char *data, unsigned int length)
{
    FILE *f = tmpfile();
    if (!f) return NULL;
    if (fwrite(data, 1U, length, f) != length || fflush(f)) { fclose(f); return NULL; }
    return f;
}

static unsigned int diff(void)
{
    unsigned int i, n = 0U;
    for (i = 0U; i < SIZE; ++i) {
        if (original[i] == wanted[i]) continue;
        plan[n].file_offset = (long)i;
        plan[n].original_value = original[i];
        plan[n++].new_value = wanted[i];
    }
    return n;
}

static int plan_is(const DmsD1EditIntent *r, unsigned int count, DmsD1IntegrityStatus status)
{
    FILE *f = stream(original, SIZE);
    int ok;
    if (!f) return 0;
    ok = dms_d1_verify_edit_plan(f, r, plan, count) == status;
    if (fclose(f)) ok = 0;
    return ok;
}

static int output_is(const DmsD1EditIntent *r, const unsigned char *out,
    unsigned int length, DmsD1IntegrityStatus status)
{
    FILE *a = stream(original, SIZE), *b = stream(out, length);
    int ok = a && b && dms_d1_verify_edit_output(a, b, r) == status;
    if (a && fclose(a)) ok = 0;
    if (b && fclose(b)) ok = 0;
    return ok;
}

static int restore_is(const unsigned char *a, unsigned int na,
    const unsigned char *b, unsigned int nb, DmsD1IntegrityStatus expected)
{
    FILE *source = stream(a, na);
    FILE *stage = stream(b, nb);
    int ok = 0;
    /* The fixtures are initially positioned at EOF. Verify rewind, then
       repeat from an already exhausted stream. No candidate validity. */
    if (source && stage) {
        ok = dms_d1_verify_restore_copy(source, stage) == expected &&
             dms_d1_verify_restore_copy(source, stage) == expected;
    }
    if (stage && fclose(stage)) ok = 0;
    if (source && fclose(source)) ok = 0;
    return ok;
}

static void restore_copy_tests(void)
{
    static const unsigned int lengths[] = {0U, 1U, 255U, 256U, 257U, SIZE};
    static const unsigned int differences[] = {0U, 255U, 256U, SIZE-1U};
    unsigned int i, at;
    FILE *f;
    for (i = 0U; i < SIZE; ++i) original[i] = (unsigned char)(i % 251U);
    memcpy(wanted, original, SIZE);
    for (i = 0U; i < sizeof(lengths)/sizeof(lengths[0]); ++i)
        check(restore_is(original, lengths[i], wanted, lengths[i],
              DMS_D1_INTEGRITY_OK), "exact Restore copy, block boundary");
    for (i = 0U; i < sizeof(differences)/sizeof(differences[0]); ++i) {
        at = differences[i];
        wanted[at] ^= 1U;
        check(restore_is(original, SIZE, wanted, SIZE, DMS_D1_INTEGRITY_OUTPUT),
            "single changed Restore byte");
        wanted[at] ^= 1U;
    }
    check(restore_is(original, SIZE, wanted, SIZE-1U,
          DMS_D1_INTEGRITY_OUTPUT), "Restore Stage truncated");
    check(restore_is(original, SIZE-1U, wanted, SIZE,
          DMS_D1_INTEGRITY_OUTPUT), "Restore Stage extended");
    check(restore_is(original, 0U, wanted, 1U,
          DMS_D1_INTEGRITY_OUTPUT), "empty source mismatch");
    check(dms_d1_verify_restore_copy(NULL, NULL) == DMS_D1_INTEGRITY_ARGUMENT,
          "missing Restore streams");
    f = stream(original, SIZE);
    check(f && dms_d1_verify_restore_copy(f, f) == DMS_D1_INTEGRITY_ARGUMENT,
          "identical Restore stream");
    if (f) fclose(f);
}

/* The cloak renewal contract edits the player flag and timestamp only.
   Use an opaque 128-byte tail imitating the eight cloak records at a
   synthetic offset; this is deliberately not a full DGSS layout. */
static void cloak_renewal_history(void)
{
    DmsD1EditIntent r;
    unsigned int at = SIZE - 128U, i;
    memset(original, 0, SIZE);
    memcpy(original, "DGSS\x07\0\0\0", 8U);
    original[BASE-2U] = 20U;       /* GameTime = 20 s */
    for (i = 0U; i < 8U; ++i) {
        original[at+16U*i+2U] = 8U;  /* prior estimate timestamp */
        original[at+16U*i+6U] = 16U; /* prior estimate x */
    }
    memcpy(wanted, original, SIZE);
    memset(&r, 0, sizeof(r));
    r.groups = DMS_D1_EDIT_STATS | DMS_D1_EDIT_PRIMARY |
        DMS_D1_EDIT_AMMO | DMS_D1_EDIT_EFFECTS;
    r.cloak = DMS_D1_EDIT_RENEW;
    wanted[BASE+29U] = 8U;         /* player cloak flag */
    wanted[BASE+86U] = 20U;        /* player cloak start = GameTime */
    check(diff() == 2U && plan_is(&r, 2U, DMS_D1_INTEGRITY_OK),
        "cloak renewal permits only player flag and timestamp");
    check(output_is(&r, wanted, SIZE, DMS_D1_INTEGRITY_OK),
        "cloak renewal preserves entire opaque AI history");
    for (i = 0U; i < 8U; ++i) {
        wanted[at+16U*i+2U] = 20U;
        wanted[at+16U*i+6U] = 100U;
    }
    check(output_is(&r, wanted, SIZE, DMS_D1_INTEGRITY_OUTPUT),
        "pickup-style history refresh is outside renewal intent");
}

int main(void)
{
    DmsD1EditIntent r, bad;
    DmsBytePatch saved;
    unsigned int i, n;
    memset(original, 0, SIZE);
    memcpy(original, "DGSS\x07\0\0\0", 8U);
    original[BASE-2] = 10U; /* GameTime = 10.0 */
    original[BASE+28] = 129U; /* invulnerable + unknown radar bit */
    original[BASE+29] = 32U; /* unknown D1 flag */
    original[BASE+40] = 3U;
    original[BASE+42] = 2U;
    original[BASE+46] = 131U; /* unknown bit + laser + Vulcan */
    original[BASE+47] = 129U;
    original[BASE+48] = 99U; /* unedited primary ammo */
    original[BASE+84] = 22U;
    original[BASE+88] = 33U;
    original[BASE+116] = 1U; /* equipped Vulcan */
    original[SIZE-1] = 77U;
    memcpy(wanted, original, SIZE);
    memset(&r, 0, sizeof(r));
    r.lives = 3U;
    check(plan_is(&r, 0U, DMS_D1_INTEGRITY_OK), "no-op plan");
    check(output_is(&r, original, SIZE, DMS_D1_INTEGRITY_OK), "no-op output");
    r.lives = 9U; wanted[BASE+40] = 9U;
    check(plan_is(&r, diff(), DMS_D1_INTEGRITY_OK), "lives plan");
    check(output_is(&r, wanted, SIZE, DMS_D1_INTEGRITY_OK), "lives output");
    check(plan_is(&r, 0U, DMS_D1_INTEGRITY_PLAN), "omitted edit");
    r.groups = 31U; r.energy = 65536L; r.shields = -65536L;
    r.primary = 135U; r.secondary = 133U; r.inventory = 0x24c1UL;
    r.vulcan = 65535UL; r.laser = 255U;
    r.cloak = DMS_D1_EDIT_RENEW; r.invulnerable = DMS_D1_EDIT_OFF;
    for (i = 0U; i < 5U; ++i) r.secondary_ammo[i] = 257UL+i;
    /* Explicit independent byte expectations; not generated by the helper. */
    wanted[BASE+28] = 192U; wanted[BASE+29] = 44U;
    wanted[BASE+34] = 1U;
    wanted[BASE+38] = wanted[BASE+39] = 255U;
    wanted[BASE+42] = 255U;
    wanted[BASE+46] = 135U; wanted[BASE+47] = 133U;
    wanted[BASE+50] = wanted[BASE+51] = 255U;
    for (i = 0U; i < 5U; ++i) {
        wanted[BASE+58U+2U*i] = (unsigned char)(i+1U);
        wanted[BASE+59U+2U*i] = 1U;
    }
    wanted[BASE+84] = 0U; wanted[BASE+86] = 10U;
    n = diff();
    check(plan_is(&r, n, DMS_D1_INTEGRITY_OK), "all groups plan");
    check(output_is(&r, wanted, SIZE, DMS_D1_INTEGRITY_OK), "all groups output");
    saved = plan[0]; plan[0].original_value ^= 1U;
    check(plan_is(&r, n, DMS_D1_INTEGRITY_PLAN), "wrong old byte");
    plan[0] = saved; plan[0].new_value ^= 1U;
    check(plan_is(&r, n, DMS_D1_INTEGRITY_PLAN), "wrong requested byte");
    plan[0] = saved; plan[0].file_offset = 8L;
    check(plan_is(&r, n, DMS_D1_INTEGRITY_PLAN), "forbidden offset");
    plan[0] = plan[1];
    check(plan_is(&r, n, DMS_D1_INTEGRITY_PLAN), "duplicate offset");
    plan[0] = saved;
    check(plan_is(&r, n-1U, DMS_D1_INTEGRITY_PLAN), "missing tail edit");
    plan[n] = plan[n-1U];
    check(plan_is(&r, n+1U, DMS_D1_INTEGRITY_PLAN), "extra edit");
    check(plan_is(&r, 64U, DMS_D1_INTEGRITY_PLAN), "count bound");
    memcpy(damaged, wanted, SIZE); damaged[SIZE-1] ^= 1U;
    check(output_is(&r, damaged, SIZE, DMS_D1_INTEGRITY_OUTPUT), "unrelated tail byte");
    memcpy(damaged, wanted, SIZE); damaged[BASE+48] ^= 1U;
    check(output_is(&r, damaged, SIZE, DMS_D1_INTEGRITY_OUTPUT), "unrequested primary ammo");
    memcpy(damaged, wanted, SIZE); damaged[BASE+88] ^= 1U;
    check(output_is(&r, damaged, SIZE, DMS_D1_INTEGRITY_OUTPUT), "off preserves timestamp");
    memcpy(damaged, wanted, SIZE); damaged[BASE+116] ^= 1U;
    check(output_is(&r, damaged, SIZE, DMS_D1_INTEGRITY_OUTPUT), "preserve selection");
    memcpy(damaged, wanted, SIZE); damaged[BASE+40] ^= 1U;
    check(output_is(&r, damaged, SIZE, DMS_D1_INTEGRITY_OUTPUT), "wrong requested lives");
    check(output_is(&r, wanted, SIZE-1U, DMS_D1_INTEGRITY_OUTPUT), "truncation");
    memcpy(damaged, wanted, SIZE); damaged[SIZE] = 0U;
    check(output_is(&r, damaged, SIZE+1U, DMS_D1_INTEGRITY_OUTPUT), "trailing byte");
    check(!output_is(&r, original, SIZE, DMS_D1_INTEGRITY_OK), "unchanged not requested");
    bad = r; bad.primary = 133U;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "equipped primary");
    bad = r; bad.primary ^= 1U;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "laser ownership bit");
    bad = r; bad.secondary ^= 128U;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "unknown secondary bit");
    bad = r; bad.inventory ^= 128UL;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "unknown inventory bit");
    bad = r; bad.inventory ^= 1UL;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "timed bit outside effect request");
    bad = r; bad.vulcan = 65536UL;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "ammo overflow");
    bad = r; bad.secondary_ammo[4] = 65536UL;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "secondary overflow");
    bad = r; bad.laser = 256U;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "laser overflow");
    bad = r; bad.lives = 256U;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "lives overflow");
    bad = r; bad.groups = DMS_D1_EDIT_AMMO;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "missing required edit group");
    bad = r; bad.cloak = 3U;
    check(plan_is(&bad, n, DMS_D1_INTEGRITY_INTENT), "invalid effect mode");
    original[BASE-1] = 128U;
    check(plan_is(&r, n, DMS_D1_INTEGRITY_INTENT), "negative renewal time");
    original[BASE-1] = 0U;
    original[5028] = 1U;
    check(plan_is(&r, n, DMS_D1_INTEGRITY_FORMAT), "between-level unsupported");
    original[5028] = 0U; original[4] = 22U;
    check(plan_is(&r, n, DMS_D1_INTEGRITY_FORMAT), "D2 excluded");
    check(dms_d1_verify_edit_plan(NULL, &r, plan, n) == DMS_D1_INTEGRITY_ARGUMENT, "null stream");
    check(dms_d1_verify_edit_output(NULL, NULL, &r) == DMS_D1_INTEGRITY_ARGUMENT, "null streams");
    restore_copy_tests();
    cloak_renewal_history();
    printf("%u checks, %u failures\n", checks, failures);
    return failures != 0;
}
