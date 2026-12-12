#include "dms_d1_geometry.h"
#include <string.h>
#include <stdlib.h>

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

/* DOS segment side numbering (left, top, right, bottom, back, front). */
static const unsigned char face[6][4] = {
    {7,6,2,3}, {0,4,7,3}, {0,1,5,4},
    {2,6,5,1}, {4,5,6,7}, {3,2,1,0}
};

static int matching_face(const DmsD1SegmentVertices *a, unsigned int sa,
    const DmsD1SegmentVertices *b, unsigned int sb)
{
    unsigned int start, i;
    for (start = 0U; start < 4U; ++start) {
        for (i = 0U; i < 4U; ++i) {
            if (a->vertices[face[sa][i]] != b->vertices[face[sb][(start + 4U - i) % 4U]]) break;
        }
        if (i == 4U) return 1;
    }
    return 0;
}

static int topology(const DmsD1Geometry *g, const DmsD1SegmentVertices *links, unsigned int count)
{
    unsigned int i, s, t, child, reverse, matches;
    for (i = 0U; i < count; ++i) {
        for (s = 0U; s < 6U; ++s) {
            child = g->children[i][s];
            if (child >= 65534U) continue;
            if (child >= count || child == i) return 0;
            matches = 0U;
            reverse = 0U;
            for (t = 0U; t < 6U; ++t) {
                if (g->children[child][t] == i) {
                    ++matches;
                    reverse = t;
                }
            }
            if (matches != 1U || !matching_face(&links[i], s, &links[child], reverse)) return 0;
        }
    }
    return 1;
}

static int segment(MineReader *r, unsigned int index, unsigned int vertices,
    unsigned int segments, DmsD1Geometry *out, DmsD1SegmentVertices *link)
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
        out->children[index][i] = (unsigned short)child;
        if (child == 65535U) boundary |= bit;
        else if (child == 65534U) external |= bit;
        else if (child >= segments || child == index) return 0;
    }
    if (!take(r, b, 16U)) return 0;
    for (i = 0U; i < 8U; ++i) {
        v[i] = le16(b + 2U*i);
        link->vertices[i] = (unsigned short)v[i];
        if (v[i] >= vertices) return 0;
        for (j = 0U; j < i; ++j) if (v[j] == v[i]) return 0;
    }
    if (mask & 64U) {
        unsigned int special;
        if (!take(r, b, 4U)) return 0;
        special = b[0];
        /* fuelcen_activate assigns station and robot indices in segment order,
           replacing the serialized matcen_num and value fields. */
        if (special > 4U) return 0;
        if (special) {
            if (out->stations >= 50U) return 0;
            if (special == 4U) {
                if (out->robot_centers >= 20U) return 0;
                out->robot_station[out->robot_centers++] = (unsigned short)out->stations;
            }
            out->station_type[out->stations] = (unsigned char)special;
            out->station_segment[out->stations++] = (unsigned short)index;
        }
    }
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

int dms_d1_geometry_read_indexed(FILE *file, long start, long end,
    unsigned int vertices, unsigned int segments, DmsD1Geometry *out,
    DmsD1SegmentVertices *index)
{
    MineReader r;
    DmsD1SegmentVertices *links;
    unsigned int i;
    int ok;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!file || start < 0L || end < start || vertices < 1U || vertices > 3600U ||
        segments < 1U || segments > 900U || fseek(file, start, SEEK_SET) != 0) return 0;
    links = index;
    if (!links) links = (DmsD1SegmentVertices *)malloc((size_t)segments * sizeof(*links));
    if (!links) return 0;
    r.file = file;
    r.remaining = end - start;
    for (i = 0U; i < segments; ++i) {
        if (!segment(&r, i, vertices, segments, out, &links[i])) break;
    }
    ok = i == segments && r.remaining == 0L && topology(out, links, segments);
    if (!index) free(links);
    if (!ok) {
        memset(out, 0, sizeof(*out));
        return 0;
    }
    out->segments = segments;
    return 1;
}

int dms_d1_geometry_read(FILE *file, long start, long end,
    unsigned int vertices, unsigned int segments, DmsD1Geometry *out)
{
    return dms_d1_geometry_read_indexed(file, start, end, vertices, segments, out, NULL);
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

int dms_d1_geometry_path_step(const DmsD1Geometry *g,
    unsigned int from, unsigned int to)
{
    unsigned int side;
    if (!g || g->segments > 900U || from >= g->segments || to >= g->segments) return 0;
    if (from == to) return 1;
    for (side = 0U; side < 6U; ++side) {
        if (g->children[from][side] == to) return 1;
    }
    return 0;
}
