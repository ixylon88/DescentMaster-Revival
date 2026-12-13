#include "dms_d1_side.h"
#include "dms_d1_normal.h"
#include <string.h>

static void ordered(const unsigned int ids[4], unsigned int order[4],
    unsigned int count)
{
    unsigned int i, j, key;
    for (i = 1U; i < count; ++i) {
        key = order[i];
        j = i;
        while (j && ids[order[j-1U]] > ids[key]) {
            order[j] = order[j-1U];
            --j;
        }
        order[j] = key;
    }
}

static int canonical(const unsigned int ids[4], const long points[12],
    const unsigned int face[3], long normal[3])
{
    unsigned int order[4] = {0U, 1U, 2U, 3U};
    unsigned int keys[4], i;
    for (i = 0U; i < 3U; ++i) keys[i] = ids[face[i]];
    ordered(keys, order, 3U);
    if (!dms_d1_normal(points+3U*(face[order[0]]),
        points+3U*(face[order[1]]),
        points+3U*(face[order[2]]), normal)) return 0;
    if ((order[0]+3U)%4U == order[1] || (order[1]+3U)%4U == order[2]) {
        for (i = 0U; i < 3U; ++i) normal[i] = -normal[i];
    }
    return 1;
}

static int sign(long d)
{
    return d > 250L ? 1 : d < -251L ? -1 : 0;
}

int dms_d1_side(const unsigned int ids[4], const long points[12],
    int internal, DmsD1Side *out)
{
    static const unsigned int triangles[2][2][3] = {
        {{0U,1U,2U},{0U,2U,3U}}, {{0U,1U,3U},{1U,2U,3U}}
    };
    unsigned int order[4] = {0U,1U,2U,3U};
    unsigned int i, j, split, anchor, opposite;
    long quad[3], raw[3], d, d0, d1;
    DmsD1Side result;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    memset(&result, 0, sizeof(result));
    if (!ids || !points || (internal != 0 && internal != 1)) return 0;
    for (i = 0U; i < 4U; ++i) {
        if (ids[i] >= 3600U) return 0;
        for (j = 0U; j < i; ++j) if (ids[i] == ids[j]) return 0;
    }
    ordered(ids, order, 4U);
    if (!dms_d1_normal(points+3U*order[0], points+3U*order[1],
        points+3U*order[2], raw) ||
        !dms_d1_plane_distance(raw, points+3U*order[0], points+3U*order[3], &d)) return 0;
    for (i = 0U; i < 3U; ++i) {
        quad[i] = raw[i];
        if ((order[0]+3U)%4U == order[1] || (order[1]+3U)%4U == order[2])
            quad[i] = -quad[i];
    }
    result.candidate = DMS_D1_SIDE_QUAD;
    result.type = DMS_D1_SIDE_QUAD;
    if (d > 250L || d < -250L) {
        if (internal) split = order[0] % 2U;
        else {
            if (!dms_d1_normal(points, points+3, points+6, raw) ||
                !dms_d1_plane_distance(raw, points+3, points+9, &d)) return 0;
            split = d >= 0L ? 0U : 1U;
        }
        result.candidate = split ? DMS_D1_SIDE_TRI13 : DMS_D1_SIDE_TRI02;
        for (i = 0U; i < 2U; ++i) {
            const unsigned int *face = triangles[split][i];
            if (internal) {
                if (!canonical(ids, points, face, result.normals[i])) return 0;
            } else if (!dms_d1_normal(points+3U*face[0], points+3U*face[1],
                points+3U*face[2], result.normals[i])) return 0;
        }
        anchor = ids[split] < ids[split+2U] ? split : split+2U;
        opposite = 1U-split;
        if (!dms_d1_plane_distance(result.normals[1], points+3U*anchor,
            points+3U*opposite, &d0) ||
            !dms_d1_plane_distance(result.normals[0], points+3U*anchor,
            points+3U*(opposite+2U), &d1)) return 0;
        if (sign(d0) && sign(d0) == sign(d1)) result.type = result.candidate;
    }
    if (result.type == DMS_D1_SIDE_QUAD) {
        for (i = 0U; i < 3U; ++i) result.normals[0][i] = result.normals[1][i] = quad[i];
    }
    *out = result;
    return 1;
}
