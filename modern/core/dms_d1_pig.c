#include "dms_d1_pig.h"
#include <stdio.h>
#include <string.h>

static unsigned long le32(const unsigned char *p)
{
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) |
           ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

typedef struct PigReader {
    FILE *file;
    unsigned long pos, limit;
} PigReader;

static int take(PigReader *r, unsigned char *p, unsigned int n)
{
    if ((unsigned long)n > r->limit - r->pos || fread(p, 1U, n, r->file) != n)
        return 0;
    r->pos += n;
    return 1;
}

static int skip(PigReader *r, unsigned long n)
{
    if (n > r->limit - r->pos || fseek(r->file, (long)n, SEEK_CUR) != 0)
        return 0;
    r->pos += n;
    return 1;
}

static int count(PigReader *r, unsigned int max, unsigned int *out)
{
    unsigned char b[4];
    unsigned long n;
    if (!take(r, b, 4U)) return 0;
    n = le32(b);
    if (n > max) return 0;
    *out = (unsigned int)n;
    return 1;
}

static int frames(PigReader *r, unsigned char *out, unsigned int slots,
    unsigned int width, unsigned int max, int short_count)
{
    unsigned int i;
    unsigned long n;
    unsigned char b[4];
    for (i = 0U; i < slots; ++i) {
        if (!skip(r, 4UL) || !take(r, b, short_count ? 2U : 4U)) return 0;
        n = short_count ? (unsigned long)b[0] + 256UL * b[1] : le32(b);
        if (n == (short_count ? 65535UL : 0xffffffffUL)) out[i] = 0U;
        else if (n < 1UL || n > max) return 0;
        else out[i] = (unsigned char)n;
        if (!skip(r, width - (short_count ? 6U : 8U))) return 0;
    }
    return 1;
}

/* Only physical capacity rules here; model-relative bounds and the
   declared joint count are separate questions. Normal AI animation
   does not consume the body lists of zero-gun robots. */
static int robot(PigReader *r, unsigned char *boss, unsigned char used[75])
{
    unsigned char b[486];
    unsigned long guns;
    unsigned int i, n, offset, j;
    if (!take(r, b, sizeof(b))) return 0;
    guns = le32(b + 4U);
    if (guns > 8UL) return 0;
    for (i = 0U; i < guns; ++i)
        if (b[104U + i] >= 10U) return 0;
    if (guns != 0UL) {
        for (i = 0U; i < (guns + 1UL) * 5UL; ++i) {
            const unsigned char *p = b + 302U + 4U*i;
            n = (unsigned int)p[0] | ((unsigned int)p[1] << 8);
            offset = (unsigned int)p[2] | ((unsigned int)p[3] << 8);
            if (offset > 600U || n > 600U - offset) return 0;
            for (j = offset; j < offset + n; ++j)
                used[j / 8U] |= (unsigned char)(1U << (j % 8U));
        }
    }
    *boss = b[298];
    return 1;
}

/* All physical joint records are present even when the declared count
   is smaller. Interpret only indices referenced by active lists. */
static int joints(PigReader *r, const unsigned char used[75])
{
    unsigned int i, index;
    unsigned char b[8];
    for (i = 0U; i < 600U; ++i) {
        if (!take(r, b, sizeof(b))) return 0;
        if (used[i / 8U] & (1U << (i % 8U))) {
            index = (unsigned int)b[0] | ((unsigned int)b[1] << 8);
            if (index >= 10U) return 0;
        }
    }
    return 1;
}

static int read_metadata(PigReader *r, DmsD1PigMetadata *m)
{
    unsigned int n, i;
    unsigned char b[22], used[75];
    unsigned long payload = 0UL, size;
    memset(used, 0, sizeof(used));
    if (!count(r, 800U, &m->textures) || !skip(r, 800UL * 28UL + 500UL) ||
        !count(r, 70U, &n) || !frames(r, m->vclip_frames, 70U, 82U, 30U, 0) ||
        !count(r, 60U, &n) || !skip(r, 60UL * 130UL) ||
        !count(r, 30U, &n) || !frames(r, m->wall_frames, 30U, 66U, 20U, 1) ||
        !count(r, 30U, &m->robots)) return 0;
    /* Do not interpret unused capacity or enforce canonical boss flags. */
    for (i = 0U; i < 30U; ++i) {
        if (i < m->robots) {
            if (!robot(r, &m->boss_flags[i], used)) return 0;
        } else if (!skip(r, 486UL)) return 0;
    }
    if (!count(r, 600U, &n) || !joints(r, used) ||
        !count(r, 30U, &m->weapons)) return 0;
    for (i = 0U; i < 30U; ++i) {
        if (!take(r, b, 22U) || !skip(r, 115UL - 22UL)) return 0;
        if (i < m->weapons) m->homing[i] = b[19] != 0U;
    }
    if (!count(r, 29U, &m->powerups) || !skip(r, 29UL * 16UL) ||
        !count(r, 85U, &m->models)) return 0;
    for (i = 0U; i < m->models; ++i) {
        if (!take(r, b, 8U) || !skip(r, 734UL - 8UL)) return 0;
        if (le32(b) < 1UL || le32(b) > 10UL) return 0;
        size = le32(b + 4U);
        if (size == 0UL || size > r->limit - payload) return 0;
        payload += size;
    }
    /* Remaining fixed tables and bitmap translation in this DOS ABI. */
    return skip(r, payload) && skip(r, 6640UL) && r->pos == r->limit;
}

int dms_d1_pig_metadata(const char *path, DmsD1PigMetadata *out)
{
    PigReader r;
    DmsD1PigMetadata m;
    unsigned char raw[8];
    long length;
    unsigned long bitmaps, sounds;
    int ok = 0;
    if (out == NULL) return 0;
    memset(out, 0, sizeof(*out));
    if (path == NULL || !*path) return 0;
    r.file = fopen(path, "rb");
    if (r.file == NULL) return 0;
    memset(&m, 0, sizeof(m));
    if (fseek(r.file, 0L, SEEK_END) != 0 || (length = ftell(r.file)) < 12L ||
        fseek(r.file, 0L, SEEK_SET) != 0 || fread(raw, 1U, 4U, r.file) != 4U) goto done;
    r.limit = le32(raw);
    r.pos = 4UL;
    if (r.limit < 4UL || r.limit > (unsigned long)length - 8UL ||
        !read_metadata(&r, &m) || fread(raw, 1U, 8U, r.file) != 8U) goto done;
    bitmaps = le32(raw);
    sounds = le32(raw + 4U);
    if (bitmaps >= 1800UL || sounds > 250UL ||
        bitmaps * 17UL + sounds * 20UL > (unsigned long)length - r.limit - 8UL) goto done;
    ok = 1;
done:
    if (fclose(r.file) != 0) ok = 0;
    if (ok) *out = m;
    return ok;
}
