/* One selected live AI caller, boundary-only capture; no game code. */
#include "d1_dos_ai_witness.h"
#include "probe_d1_dos_witness.c"
#include <stdio.h>

#ifndef D1W_LEVEL
#define D1W_LEVEL 1
#endif
#ifndef D1W_FRAME
#define D1W_FRAME 0
#endif
#ifndef D1W_SLOT
#define D1W_SLOT (-1)
#endif
#ifndef D1W_FILE
#define D1W_FILE "D1WIT.TSV"
#endif

static struct witness trace;
static int query_armed, wrapper_open, pass_open, exported;

int d1w_eligible(int level, int frame, int slot)
{
    return trace.state == IDLE && level == D1W_LEVEL &&
        frame >= D1W_FRAME && slot >= 0 && slot < 350 &&
        (D1W_SLOT == -1 || slot == D1W_SLOT);
}

int d1w_active(void)
{
    return trace.state == RECORDING;
}

int d1w_query_active(void)
{
    return d1w_active() && query_armed;
}

static void row(word kind, word mask, sword a, sword b, sword c, sword d)
{
    sword v[4];
    v[0] = a; v[1] = b; v[2] = c; v[3] = d;
    observe(&trace, kind, mask, v);
}

void d1w_begin(int level, int frame, long game_time, long frame_time,
               int difficulty, int slot, int signature, int type)
{
    if (!d1w_eligible(level, frame, slot))
        return;
    init(&trace);
    enter(&trace, CALLER);
    row(CONTEXT, 15, level, frame, (sword)game_time, (sword)frame_time);
    row(IDENTITY, 15, 1, slot, signature, type);
    row(CONTEXT, 3, 1, difficulty, 0, 0);
}

void d1w_player(int slot, int signature, int type)
{
    if (d1w_active())
        row(IDENTITY, 15, 2, slot, signature, type);
}

void d1w_fallback(int branch)
{
    if (d1w_active())
        row(FALLBACK, 1, branch, 0, 0, 0);
}

void d1w_query(int seg, long radius, int slot, int flags)
{
    if (!d1w_active())
        return;
    if (query_armed || wrapper_open || pass_open) {
        trace.state = INVALID;
        return;
    }
    row(QUERY, 15, seg, (sword)radius, slot, flags);
    query_armed = 1;
}

void d1w_point(int role, long x, long y, long z)
{
    if (d1w_active())
        row(POINT, 15, role, (sword)x, (sword)y, (sword)z);
}

void d1w_wrapper_enter(void)
{
    if (!d1w_active() || !query_armed)
        return;
    if (wrapper_open) {
        trace.state = INVALID;
        return;
    }
    enter(&trace, WRAPPER);
    wrapper_open = 1;
}

void d1w_pass_enter(int retry, long radius, int visited, int ordinal)
{
    if (!d1w_active() || !wrapper_open)
        return;
    if (pass_open) {
        trace.state = INVALID;
        return;
    }
    enter(&trace, retry ? RETRY_PASS : FIRST_PASS);
    row(PASS, 15, retry, (sword)radius, visited, ordinal);
    pass_open = 1;
}

void d1w_pass_exit(int kind, int seg)
{
    if (!d1w_active() || !wrapper_open)
        return;
    if (!pass_open) {
        trace.state = INVALID;
        return;
    }
    /* Native output scalars only, not qualified geometry. */
    row(SUB_RESULT, 3, kind, seg, 0, 0);
    leave(&trace);
    pass_open = 0;
}

void d1w_wrapper_exit(int kind, int seg)
{
    if (!d1w_active() || !query_armed)
        return;
    if (!wrapper_open || pass_open) {
        trace.state = INVALID;
        return;
    }
    row(PUBLIC_RESULT, 3, kind, seg, 0, 0);
    leave(&trace);
    wrapper_open = 0;
    query_armed = 0;
}

void d1w_caller_exit(int result, int qualified_dot, long dot, long fov)
{
    if (!d1w_active())
        return;
    if (query_armed || wrapper_open || pass_open ||
        result < 0 || result > 2 || (!!qualified_dot != (result != 0))) {
        trace.state = INVALID;
        return;
    }
    row(CALLER_RESULT, qualified_dot ? 7 : 1, result,
        (sword)dot, (sword)fov, 0);
    leave(&trace);
    finish(&trace);
}

/* Shutdown only; no native structure serialization or file I/O in hooks.
 * A fresh, disposable run directory is a required operational precondition.
 * Existing files are not knowingly overwritten. No trace errors affect gameplay. */
void d1w_export(void)
{
    FILE *f;
    word i;
    if (exported)
        return;
    exported = 1;
    f = fopen(D1W_FILE, "rb");
    if (f) {
        fclose(f);
        return;
    }
    f = fopen(D1W_FILE, "w");
    if (!f)
        return;
    fprintf(f, "D1WIT1\t%d\t%u\t%u\t%d\t%d\t%d\n",
            (int)trace.state, trace.count, trace.depth,
            D1W_LEVEL, D1W_FRAME, D1W_SLOT);
    for (i = 0; i < trace.count; ++i) {
        const struct event *e = &trace.entries[i];
        fprintf(f, "%u\t%u\t%u\t%u\t%u\t%d\t%d\t%d\t%d\n",
            e->sequence, e->scope, e->parent, e->kind, e->mask,
            e->value[0], e->value[1], e->value[2], e->value[3]);
    }
    fprintf(f, "END\t%u\n", trace.count);
    fclose(f);
}
