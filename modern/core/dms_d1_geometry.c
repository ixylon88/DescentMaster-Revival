#include "dms_d1_geometry.h"
#include <string.h>

static unsigned int le16(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

typedef struct MineReader {
    FILE *file;
    long remaining;
} MineReader;

static int take(MineReader *r, unsigned char *p, unsigned int size)
{
    if ((long)size > r->remaining || fread(p, 1U, size, r->file) != size) return 0;
    r->remaining -= (long)size;
    return 1;
}

static int segment(MineReader *r, unsigned int index, unsigned int vertices,
    unsigned int segments, DmsD1Geometry *out)
{
    unsigned char b[24], mask, walls, bit, boundary = 0U, external = 0U;
    unsigned int i, j, child, v[8];
    if (!take(r, &mask, 1U) || (mask & 128U)) return 0;
    for (i = 0U; i < 6U; ++i) {
        bit = (unsigned char)(1U << i);
        child = 65535U;
        if (mask & bit) {
            if (!take(r, b, 2U)) return 0;
            child = le16(b);
        }
        if (child == 65535U) boundary |= bit;
        else if (child == 65534U) external |= bit;
        else if (child >= segments || child == index) return 0;
    }
    if (!take(r, b, 16U)) return 0;
    for (i = 0U; i < 8U; ++i) {
        v[i] = le16(b + 2U*i);
        if (v[i] >= vertices) return 0;
        for (j = 0U; j < i; ++j) if (v[j] == v[i]) return 0;
    }
    if ((mask & 64U) && !take(r, b, 4U)) return 0;
    if (!take(r, b, 2U) || !take(r, &walls, 1U) || (walls & 192U)) return 0;
    for (i = 0U; i < 6U; ++i) {
        bit = (unsigned char)(1U << i);
        if (walls & bit) {
            if (!take(r, b, 1U)) return 0;
            if (b[0] == 255U) walls &= (unsigned char)~bit;
            else if (b[0] >= 175U) return 0;
        }
    }
    for (i = 0U; i < 6U; ++i) {
        bit = (unsigned char)(1U << i);
        if ((boundary | walls) & bit) {
            if (!take(r, b, 2U)) return 0;
            if ((b[1] & 128U) && !take(r, b, 2U)) return 0;
            if (!take(r, b, 24U)) return 0;
        }
    }
    out->boundary[index] = boundary;
    out->external[index] = external;
    return 1;
}

int dms_d1_geometry_read(FILE *file, long start, long end,
    unsigned int vertices, unsigned int segments, DmsD1Geometry *out)
{
    MineReader r;
    unsigned int i;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!file || start < 0L || end < start || vertices < 1U || vertices > 3600U ||
        segments < 1U || segments > 900U || fseek(file, start, SEEK_SET) != 0) return 0;
    r.file = file;
    r.remaining = end - start;
    for (i = 0U; i < segments; ++i) {
        if (!segment(&r, i, vertices, segments, out)) break;
    }
    if (i != segments || r.remaining != 0L) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->segments = segments;
    return 1;
}

int dms_d1_geometry_texture(const DmsD1Geometry *g, unsigned int segment,
    unsigned int side, unsigned int wall_type, unsigned int textures,
    unsigned int primary, unsigned int secondary)
{
    unsigned int bit;
    if (!g || segment >= g->segments || segment >= 900U || side >= 6U ||
        textures < 1U || textures > 800U || (wall_type > 5U && wall_type != 255U)) return 0;
    bit = 1U << side;
    /* Original WALL_IS_DOORWAY checks boundary/external before wall type.
       Other wall states can change later: conservatively check their textures. */
    if (!(g->boundary[segment] & bit) && ((g->external[segment] & bit) ||
        wall_type == 255U || wall_type == 4U)) return 1;
    return primary < textures && (secondary & 16383U) < textures;
}
