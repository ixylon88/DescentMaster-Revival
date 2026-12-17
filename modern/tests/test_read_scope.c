#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "../platform/dms_read_scope_stage_internal.h"
#include <errno.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#endif

static const char one[] = "dms-read-scope-one.tmp";
static const char two[] = "dms-read-scope-two.tmp";
static const char three[] = "dms-read-scope-three.tmp";
static int checks, fails;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++fails; fprintf(stderr, "FAIL: %s\n", label); }
}
static int create(const char *path, int value)
{
    FILE *f = fopen(path, "wb");
    int ok;
    if (!f) return 0;
    ok = fputc(value, f) == value;
    return fclose(f) == 0 && ok;
}
static int linked(const char *path, const char *target)
{
#ifdef _WIN32
    return CreateHardLinkA(path, target, NULL) != 0;
#else
    return link(target, path) == 0;
#endif
}
static FILE *get(DmsReadScope *s, const char *path)
{
    DmsReadAccess *a = dms_read_scope_access(s);
    return a->open(a->context, path);
}
static int put(DmsReadScope *s, FILE *f)
{
    DmsReadAccess *a = dms_read_scope_access(s);
    return a->close(a->context, f);
}
static void finish(DmsReadScope *s, DmsReadScopeStatus expected,
    unsigned int opened, unsigned int missing, unsigned int reused)
{
    DmsReadScopeReport r;
    check(dms_read_scope_finish(s, &r) == expected && r.status == expected,
        "scope final status");
    check(r.opened == opened && r.missing == missing && r.reused == reused,
        "exact scope acquisition counters");
}

static int byte_is(const char *path, int value)
{
    FILE *f = fopen(path, "rb");
    int ok;
    if (!f) return 0;
    ok = fgetc(f) == value && fgetc(f) == EOF;
    return fclose(f) == 0 && ok;
}

static void stage_checks(void)
{
    DmsReadScope *s;
    FILE *f, *writer, *reader;
    int created;
#ifdef _WIN32
    HANDLE other;
    static const char four[] = "dms-read-scope-other.tmp";
    remove(four);
#endif
    remove(three);
    check(create(one, 'A'), "reset source for retained-stage tests");
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin source before stage");
    writer = dms_read_scope_stage_begin(s, three, &created);
    check(writer && created, "create and retain exclusive stage");
    check(writer && fputc('C', writer) == 'C' &&
        dms_read_scope_stage_seal(s, writer), "write and seal same stream");
    check(dms_read_scope_check(s) == DMS_SCOPE_STABLE_OBSERVED,
        "checkpoint after seal while original writer is held");
#ifdef _WIN32
    other = CreateFileA(three, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE |
        FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    check(other == INVALID_HANDLE_VALUE, "exclusive stage denies ordinary reader");
    if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
    other = CreateFileA(three, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE |
        FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    check(other == INVALID_HANDLE_VALUE, "exclusive stage denies ordinary writer");
    if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
    check(!DeleteFileA(three), "exclusive stage denies delete");
    check(rename(three, four) != 0, "exclusive stage denies rename");
    remove(four);
    reader = get(s, three);
    check(reader && reader == writer && fgetc(reader) == 'C' && put(s, reader) == 0,
        "read sealed bytes from original stream");
    finish(s, DMS_SCOPE_STABLE_OBSERVED, 2U, 0U, 1U);
    check(byte_is(three, 'C') && byte_is(one, 'A'), "stage and source unchanged");
#else
    check(rename(three, two) == 0 && create(three, 'N'), "substitute sealed stage path");
    reader = get(s, three);
    check(reader && reader == writer && fgetc(reader) == 'C' && put(s, reader) == 0,
        "read original stage even after substitution");
    check(dms_read_scope_check(s) == DMS_SCOPE_CHANGED, "detect stage substitution");
    finish(s, DMS_SCOPE_CHANGED, 2U, 0U, 1U);
    check(byte_is(two, 'C') && byte_is(three, 'N') && byte_is(one, 'A'),
        "quarantine and replacement untouched");
    check(create(two, 'B'), "restore second fixture");
#endif
    check(remove(three) == 0, "release stage permits cleanup");

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin source for unsealed stage");
    writer = dms_read_scope_stage_begin(s, three, &created);
    check(writer && created && fputc('U', writer) == 'U', "create unsealed stage");
    check(get(s, three) == NULL && errno != ENOENT,
        "unsealed writer unavailable to parser");
    check(put(s, writer) != 0, "parser cannot release unsealed writer");
    check(!dms_read_scope_stage_seal(s, writer), "sticky failure cannot be sealed");
    finish(s, DMS_SCOPE_BUSY, 2U, 0U, 0U);
    check(byte_is(three, 'U') && remove(three) == 0,
        "failed stage kept in quarantine");

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin source for missing-binding refusal");
    check(get(s, three) == NULL && errno == ENOENT, "record missing path");
    check(dms_read_scope_stage_begin(s, three, &created) == NULL && !created,
        "cannot turn cached missing binding into a stage");
    finish(s, DMS_SCOPE_STABLE_OBSERVED, 1U, 1U, 0U);

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin source for invalid seal");
    check(!dms_read_scope_stage_seal(s, f), "ordinary reader cannot become stage");
    finish(s, DMS_SCOPE_ARGUMENT, 1U, 0U, 0U);

#ifndef _WIN32
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin source for sealed in-place mutation");
    writer = dms_read_scope_stage_begin(s, three, &created);
    check(writer && created && fputc('C', writer) == 'C' &&
        dms_read_scope_stage_seal(s, writer), "seal before POSIX mutation");
    reader = fopen(three, "ab");
    check(reader && fputc('X', reader) == 'X' && fclose(reader) == 0,
        "POSIX permits in-place modification of held stage");
    finish(s, DMS_SCOPE_CHANGED, 2U, 0U, 0U);
    check(remove(three) == 0, "changed stage kept until cleanup");
#endif
}

#ifdef _WIN32
static void preparation_checks(void)
{
    DmsReadScope *s;
    DmsRecoveryScopeEvidence evidence;
    FILE *f, *writer, *reader;
    HANDLE h;
    int created;
    remove(three);
    s = dms_read_scope_create_recovery(0);
    f = get(s, one);
    check(f && put(s, f) == 0, "strict read-only source");
    check(!dms_read_scope_stage_begin(s, three, &created) && !created,
        "ordinary recovery cannot create stage");
    finish(s, DMS_SCOPE_ARGUMENT, 1U, 0U, 0U);

    s = dms_read_scope_create_preparation(three, 0);
    f = get(s, one);
    check(f && put(s, f) == 0, "strict preparation source");
    check(!dms_read_scope_recovery_evidence(s, &evidence),
        "preparation cannot export confirmation evidence");
    check(!dms_read_scope_stage_begin(s, two, &created) && !created,
        "strict preparation refuses undesignated stage");
    finish(s, DMS_SCOPE_ARGUMENT, 1U, 0U, 0U);

    s = dms_read_scope_create_preparation(three, 1);
    f = get(s, one);
    check(f && put(s, f) == 0, "strict preflight source");
    writer = dms_read_scope_stage_begin(s, three, &created);
    check(writer && created && fputc('Q', writer) == 'Q' &&
        dms_read_scope_stage_seal(s, writer), "strict stage created and sealed");
    check(dms_read_scope_check(s) == DMS_SCOPE_STABLE_OBSERVED,
        "strict stage binding stable");
    h = CreateFileA(three, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE |
        FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    check(h == INVALID_HANDLE_VALUE, "strict stage denies competing reader");
    if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
    check(!DeleteFileA(three), "strict stage denies competing deletion");
    reader = get(s, three);
    check(reader && reader == writer && fgetc(reader) == 'Q' && put(s, reader) == 0,
        "strict parser reuses same writer");
    finish(s, DMS_SCOPE_STABLE_OBSERVED, 2U, 0U, 1U);
    check(byte_is(three, 'Q') && byte_is(one, 'A') && remove(three) == 0,
        "strict stage and source preserved after release");
}
#endif

static void capacity_checks(void)
{
    DmsReadScope *s = dms_read_scope_create();
    FILE *f;
    unsigned int i;
    char path[64] = "";
    char name[64];

    f = get(s, one);
    check(f && put(s, f) == 0, "retain source before filling scope");
    for (i = 0U; i < 9U; ++i) {
        /* Distinct spellings of a currently absent fixture fill the
           bounded cache without creating any additional files. */
        strcat(path, "./");
        strcpy(name, path);
        strcat(name, three);
        check(get(s, name) == NULL && errno == ENOENT, "cache absent binding");
    }
    check(dms_read_scope_check(s) == DMS_SCOPE_STABLE_OBSERVED,
        "ten bindings fit in the scope");
    check(get(s, three) == NULL && errno != ENOENT, "eleventh binding held");
    check(get(s, one) == NULL, "capacity hold is sticky");
    finish(s, DMS_SCOPE_CAPACITY, 1U, 9U, 0U);
}

/* Called by the native structure diagnostic; fixtures never use user paths. */
int dms_test_read_scope(void)
{
    DmsReadScope *s;
    FILE *f, *g;
    int rc;
#ifndef _WIN32
    struct timespec stamp[2];
#endif
#ifdef _WIN32
    HANDLE writer;
#endif
    remove(one); remove(two); remove(three);
    check(create(one, 'A') && create(two, 'B'), "create distinct files");

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && fgetc(f) == 'A' && fgetc(f) == EOF && put(s, f) == 0,
        "first read and release");
    check(dms_read_scope_check(s) == DMS_SCOPE_STABLE_OBSERVED,
        "checkpoint retains scope");
    g = get(s, one);
    check(g && g == f && fgetc(g) == 'A' && !feof(g) && put(s, g) == 0,
        "same stream rewound, EOF cleared");
    g = get(s, two);
    check(g && g != f && fgetc(g) == 'B' && put(s, g) == 0,
        "distinct file object");
    finish(s, DMS_SCOPE_STABLE_OBSERVED, 2U, 0U, 1U);

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin first alias");
    check(get(s, "./dms-read-scope-one.tmp") == NULL && errno != ENOENT,
        "dot alias does not become a resource miss");
    finish(s, DMS_SCOPE_ALIAS, 2U, 0U, 0U);

    check(linked(three, one), "create hardlink");
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0 && get(s, three) == NULL, "hardlink held");
    finish(s, DMS_SCOPE_ALIAS, 2U, 0U, 0U);
    check(remove(three) == 0, "remove hardlink");
#ifndef _WIN32
    check(symlink(one, three) == 0, "create symlink");
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0 && get(s, three) == NULL, "symlink held");
    finish(s, DMS_SCOPE_ALIAS, 2U, 0U, 0U);
    check(remove(three) == 0, "remove symlink");
#endif

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && get(s, one) == NULL && put(s, f) == 0, "overlapping borrow held");
    finish(s, DMS_SCOPE_BUSY, 1U, 0U, 0U);

    s = dms_read_scope_create();
    check(get(s, three) == NULL && errno == ENOENT, "record absent path");
    check(create(three, 'C'), "create higher priority path");
    check(get(s, three) == NULL && errno == ENOENT, "do not silently change selection");
    check(dms_read_scope_check(s) == DMS_SCOPE_CHANGED, "checkpoint detects new path");
    check(remove(three) == 0, "remove higher priority fixture");
    check(dms_read_scope_check(s) == DMS_SCOPE_CHANGED, "checkpoint failure is sticky");
    finish(s, DMS_SCOPE_CHANGED, 0U, 1U, 0U);

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin before replacement");
    rc = rename(one, three);
#ifdef _WIN32
    check(rc != 0, "rename denied with read-only share");
    writer = CreateFileA(one, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    check(writer == INVALID_HANDLE_VALUE, "ordinary writer denied");
    if (writer != INVALID_HANDLE_VALUE) CloseHandle(writer);
    check(!DeleteFileA(one), "delete denied");
    g = get(s, one);
    check(g && g == f && fgetc(g) == 'A' && put(s, g) == 0, "read retained bytes");
    finish(s, DMS_SCOPE_STABLE_OBSERVED, 1U, 0U, 1U);
    writer = CreateFileA(one, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    check(writer != INVALID_HANDLE_VALUE, "writer can open after release");
    s = dms_read_scope_create();
    check(get(s, one) == NULL && errno != ENOENT, "preexisting writer prevents scope acquisition");
    finish(s, DMS_SCOPE_IO, 0U, 0U, 0U);
    if (writer != INVALID_HANDLE_VALUE) CloseHandle(writer);
#else
    check(rc == 0 && rename(two, one) == 0, "substitute bound pathname");
    g = get(s, one);
    check(g && g == f && fgetc(g) == 'A' && put(s, g) == 0, "read pinned original, not replacement");
    finish(s, DMS_SCOPE_CHANGED, 1U, 0U, 1U);
    check(rename(one, two) == 0 && rename(three, one) == 0, "restore fixture names");

    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin before in-place change");
    check(create(one, 'Z'), "POSIX permits concurrent write");
    /* Force a size change as well: works even on a coarse-timestamp filesystem. */
    g = fopen(one, "ab");
    check(g && fputc('Z', g) == 'Z' && fclose(g) == 0, "change size");
    finish(s, DMS_SCOPE_CHANGED, 1U, 0U, 0U);

    check(create(one, 'A'), "reset same-length mutation fixture");
    stamp[0].tv_sec = stamp[1].tv_sec = 1000000000L;
    stamp[0].tv_nsec = stamp[1].tv_nsec = 0L;
    check(utimensat(AT_FDCWD, one, stamp, 0) == 0, "set known old timestamp");
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "pin before same-length overwrite");
    check(create(one, 'Z'), "same-length overwrite");
    finish(s, DMS_SCOPE_CHANGED, 1U, 0U, 0U);
#endif
    stage_checks();
#ifdef _WIN32
    preparation_checks();
#endif
    capacity_checks();
#ifndef _WIN32
    check(dms_read_scope_create_rotation(one) == NULL,
          "POSIX does not claim exclusive rotation capability");
    check(dms_read_scope_create_activation(one, three, 1) == NULL,
          "POSIX does not claim strict activation capability");
    check(dms_read_scope_create_preparation(three, 1) == NULL,
          "POSIX does not claim strict preparation capability");
    check(dms_read_scope_create_recovery_move(one, 1) == NULL,
          "POSIX does not claim exclusive receipt archive capability");
#endif
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "ordinary scope before invalid handoff");
    check(!dms_read_scope_rotation_handoff(s, three, &f, &g) && !f && !g,
          "ordinary scope cannot hand off rename operands");
    finish(s, DMS_SCOPE_ARGUMENT, 1U, 0U, 0U);
    s = dms_read_scope_create();
    f = get(s, one);
    check(f && put(s, f) == 0, "ordinary scope before invalid archive handoff");
    check(!dms_read_scope_recovery_move_handoff(s, &f) && !f,
          "ordinary scope cannot hand off receipt archive operand");
    finish(s, DMS_SCOPE_ARGUMENT, 1U, 0U, 0U);
    check(remove(one) == 0 && remove(two) == 0, "release allows cleanup");
    printf("Native read scope: %d checks, %d failures\n", checks, fails);
    return fails != 0;
}
