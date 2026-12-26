/* Research-only, single-query bounded witness. No game code or hooks. */
#ifdef WITNESS_GCC_FREESTANDING
/* GCC target macros avoid depending on a 32-bit host libc. */
#define CHAR_BIT __CHAR_BIT__
#define INT_MAX __INT_MAX__
#define INT_MIN (-INT_MAX - 1)
#define UINT_MAX (2U * INT_MAX + 1U)
#else
#include <limits.h>
#endif

typedef unsigned int word;
typedef int sword;
typedef char witness_word_width[(CHAR_BIT == 8 && sizeof(word) == 4 &&
    UINT_MAX == 4294967295U && INT_MAX == 2147483647 &&
    INT_MIN == (-2147483647 - 1)) ? 1 : -1];

#define CAPACITY 256U
#define DEPTH_LIMIT 16U
#define PAYLOAD 4U
enum status { IDLE, RECORDING, COMPLETE, FULL, TOO_DEEP, INVALID };
enum kind { OPEN = 1, CLOSE, FINISH, QUERY, POINT, IDENTITY, RESET,
    BAD_START, PASS, MASKS, OBJECT_WIN, FACE, PORTAL, VISIT,
    CHILD_DECISION, WALL_WIN, RESTORE, SUB_RESULT, RETRY_COPY,
    PUBLIC_RESULT, CALLER_RESULT, GLOBAL_WRITE, CONTEXT, FALLBACK };
enum scope_type { CALLER = 1, WRAPPER, FIRST_PASS, RETRY_PASS, VISIT_SCOPE };

struct event {
    word sequence, scope, parent, kind, mask;
    sword value[PAYLOAD];
};
typedef char witness_record_width[(sizeof(struct event) == 36) ? 1 : -1];

struct witness {
    struct event entries[CAPACITY];
    word stack[DEPTH_LIMIT];
    word count, depth, next;
    enum status state;
};

static void init(struct witness *w)
{
    w->count = w->depth = 0;
    w->next = 1;
    w->state = RECORDING;
}

/* Caller must supply only qualified scalars. Never read an absent slot.
 * No recording API is permitted to control a game branch. */
static void append(struct witness *w, word kind, word scope, word parent,
                   word mask, const sword *value)
{
    struct event *e;
    word i;
    if (w->state != RECORDING)
        return;
    if (mask > 15U || (mask != 0 && value == 0)) {
        w->state = INVALID;
        return;
    }
    if (w->count == CAPACITY) {
        w->state = FULL;
        return;
    }
    e = &w->entries[w->count];
    e->sequence = w->count + 1;
    e->scope = scope;
    e->parent = parent;
    e->kind = kind;
    e->mask = mask;
    for (i = 0; i < PAYLOAD; ++i)
        e->value[i] = (mask & (1U << i)) ? value[i] : 0;
    ++w->count;
}

static word current(const struct witness *w)
{
    return w->depth ? w->stack[w->depth - 1] : 0;
}

static word parent(const struct witness *w)
{
    return w->depth > 1 ? w->stack[w->depth - 2] : 0;
}

static void enter(struct witness *w, sword type)
{
    sword v[PAYLOAD];
    if (w->state != RECORDING)
        return;
    if (w->depth == DEPTH_LIMIT) {
        w->state = TOO_DEEP;
        return;
    }
    if (type < CALLER || type > VISIT_SCOPE ||
        (w->next == 1 && type != CALLER) ||
        (w->next != 1 && (w->depth == 0 || type == CALLER))) {
        w->state = INVALID;
        return;
    }
    v[0] = type;
    append(w, OPEN, w->next, current(w), 1U, v);
    if (w->state == RECORDING)
        w->stack[w->depth++] = w->next++;
}

static void observe(struct witness *w, word kind, word mask, const sword *v)
{
    if (w->state != RECORDING)
        return;
    if (!w->depth || kind < QUERY || kind > FALLBACK) {
        w->state = INVALID;
        return;
    }
    append(w, kind, current(w), parent(w), mask, v);
}

static void leave(struct witness *w)
{
    if (w->state != RECORDING)
        return;
    if (!w->depth) {
        w->state = INVALID;
        return;
    }
    append(w, CLOSE, current(w), parent(w), 0, 0);
    if (w->state == RECORDING)
        --w->depth;
}

/* Only invoked after actual caller completion; no synthetic end on overflow. */
static void finish(struct witness *w)
{
    if (w->state != RECORDING)
        return;
    if (w->depth || w->next == 1) {
        w->state = INVALID;
        return;
    }
    append(w, FINISH, 0, 0, 0, 0);
    if (w->state == RECORDING)
        w->state = COMPLETE;
}

/* Compile a real call path into the freestanding object; not a game hook. */
void witness_example(struct witness *w)
{
    sword v[PAYLOAD];
    init(w);
    enter(w, CALLER);
    v[0] = 0;
    v[2] = -1;
    observe(w, QUERY, 5U, v);
    enter(w, WRAPPER);
    enter(w, FIRST_PASS);
    enter(w, VISIT_SCOPE);
    observe(w, FACE, 0, 0);
    leave(w);
    leave(w);
    leave(w);
    leave(w);
    finish(w);
}

#ifdef WITNESS_TEST
#include <stdio.h>
#include <stdlib.h>

static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { \
    fprintf(stderr, "check failed at %d: %s\n", __LINE__, #x); \
    exit(1); } } while (0)

static struct witness w;
static struct event saved[CAPACITY];

static void save_prefix(void)
{
    word i;
    for (i = 0; i < w.count; ++i)
        saved[i] = w.entries[i];
}

static void check_prefix(word n)
{
    word i, j;
    CHECK(w.count == n);
    for (i = 0; i < n; ++i) {
        const struct event *a = &saved[i], *b = &w.entries[i];
        CHECK(a->sequence == b->sequence && a->scope == b->scope &&
              a->parent == b->parent && a->kind == b->kind &&
              a->mask == b->mask);
        for (j = 0; j < PAYLOAD; ++j)
            CHECK(a->value[j] == b->value[j]);
    }
}

int main(void)
{
    word i, n, mask, j, at;
    sword v[PAYLOAD];
    witness_example(&w);
    CHECK(w.state == COMPLETE && w.count == 11 && w.depth == 0);
    CHECK(w.entries[1].mask == 5 && w.entries[1].value[0] == 0 &&
          w.entries[1].value[1] == 0 && w.entries[1].value[2] == -1 &&
          w.entries[1].value[3] == 0);
    CHECK(w.entries[4].scope == 4 && w.entries[4].parent == 3);
    CHECK(w.entries[10].kind == FINISH && w.entries[10].scope == 0);
    save_prefix();
    observe(&w, FACE, 0, 0);
    finish(&w);
    check_prefix(11);
    /* First and retry passes are siblings; a visit can be nested recursively. */
    init(&w);
    enter(&w, CALLER);
    enter(&w, WRAPPER);
    enter(&w, FIRST_PASS);
    enter(&w, VISIT_SCOPE);
    enter(&w, VISIT_SCOPE);
    leave(&w);
    leave(&w);
    leave(&w);
    enter(&w, RETRY_PASS);
    enter(&w, VISIT_SCOPE);
    leave(&w);
    leave(&w);
    leave(&w);
    leave(&w);
    finish(&w);
    CHECK(w.state == COMPLETE && w.count == 15);
    CHECK(w.entries[2].scope == 3 && w.entries[2].parent == 2);
    CHECK(w.entries[4].scope == 5 && w.entries[4].parent == 4);
    CHECK(w.entries[8].scope == 6 && w.entries[8].parent == 2);
    CHECK(w.entries[9].scope == 7 && w.entries[9].parent == 6);
    /* A literal scalar is sufficient for mask 1: other slots cannot be read. */
    init(&w);
    enter(&w, CALLER);
    {
        sword only = -1;
        observe(&w, POINT, 1, &only);
    }
    CHECK(w.entries[1].value[0] == -1 && w.entries[1].value[3] == 0);
    for (mask = 0; mask <= 15; ++mask) {
        init(&w);
        enter(&w, CALLER);
        for (j = 0; j < PAYLOAD; ++j)
            if (mask & (1U << j))
                v[j] = (sword)j - 2;
        observe(&w, POINT, mask, mask ? v : 0);
        CHECK(w.entries[1].mask == mask);
        for (j = 0; j < PAYLOAD; ++j)
            CHECK(w.entries[1].value[j] ==
                  ((mask & (1U << j)) ? (sword)j - 2 : 0));
    }
    /* Every prefix length up to the exact full-buffer boundary. */
    for (n = 0; n < CAPACITY; ++n) {
        init(&w);
        enter(&w, CALLER);
        for (i = 0; i < n; ++i)
            observe(&w, FACE, 0, 0);
        leave(&w);
        finish(&w);
        at = n + 3;
        CHECK(w.count == (at <= CAPACITY ? at : CAPACITY));
        CHECK(w.state == (at <= CAPACITY ? COMPLETE : FULL));
        for (i = 0; i < w.count; ++i)
            CHECK(w.entries[i].sequence == i + 1);
        CHECK((w.entries[w.count - 1].kind == FINISH) ==
              (w.state == COMPLETE));
        save_prefix();
        at = w.count;
        enter(&w, VISIT_SCOPE);
        observe(&w, POINT, 0, 0);
        leave(&w);
        finish(&w);
        check_prefix(at);
    }
    init(&w);
    enter(&w, CALLER);
    for (i = 1; i < DEPTH_LIMIT; ++i)
        enter(&w, VISIT_SCOPE);
    CHECK(w.state == RECORDING && w.depth == DEPTH_LIMIT);
    enter(&w, VISIT_SCOPE);
    CHECK(w.state == TOO_DEEP && w.count == DEPTH_LIMIT);
    save_prefix();
    leave(&w);
    finish(&w);
    check_prefix(DEPTH_LIMIT);
    init(&w); finish(&w); CHECK(w.state == INVALID);
    init(&w); leave(&w); CHECK(w.state == INVALID);
    init(&w); enter(&w, WRAPPER); CHECK(w.state == INVALID);
    init(&w); enter(&w, CALLER); finish(&w); CHECK(w.state == INVALID);
    init(&w); enter(&w, CALLER); observe(&w, POINT, 16, 0);
    CHECK(w.state == INVALID && w.count == 1);
    init(&w); enter(&w, CALLER); observe(&w, POINT, 1, 0);
    CHECK(w.state == INVALID && w.count == 1);
    init(&w); enter(&w, CALLER); observe(&w, OPEN, 0, 0);
    CHECK(w.state == INVALID && w.count == 1);
    init(&w); enter(&w, CALLER); leave(&w); enter(&w, CALLER);
    CHECK(w.state == INVALID && w.count == 2);
    printf("C89 witness: %u checks, %u-byte event, %u-byte buffer\n",
           checks, (unsigned)sizeof(struct event),
           (unsigned)sizeof(w.entries));
    return 0;
}
#endif
