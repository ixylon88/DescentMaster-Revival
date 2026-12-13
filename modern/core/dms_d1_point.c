#include "dms_d1_point.h"
#include "dms_d1_side.h"
#include "dms_d1_normal.h"

int dms_d1_side_point(const unsigned int ids[4], const long points[12],
    int internal, const long point[3], unsigned int *outside)
{
    DmsD1Side side;
    unsigned int i, anchor, split, opposite, other, selected, normal;
    long fold, d0, d1;

    if (!outside) return 0;
    *outside = 0U;
    if (!point || !dms_d1_side(ids, points, internal, &side)) return 0;
    if (side.type == DMS_D1_SIDE_QUAD) {
        anchor = 0U;
        for (i = 1U; i < 4U; ++i)
            if (ids[i] < ids[anchor]) anchor = i;
        if (!dms_d1_plane_distance(side.normals[0], points+3U*anchor,
            point, &d0)) return 0;
        *outside = d0 < -250L;
        return 1;
    }
    split = side.type == DMS_D1_SIDE_TRI13 ? 1U : 0U;
    anchor = ids[split] < ids[split+2U] ? split : split+2U;
    opposite = 1U-split;
    other = opposite+2U;
    /* Compare the smaller opposite vertex against the other triangle.
       The fold test and center test deliberately use different thresholds. */
    selected = ids[opposite] < ids[other] ? opposite : other;
    normal = selected == opposite ? 1U : 0U;
    if (!dms_d1_plane_distance(side.normals[normal], points+3U*anchor,
        points+3U*selected, &fold) ||
        !dms_d1_plane_distance(side.normals[0], points+3U*anchor, point, &d0) ||
        !dms_d1_plane_distance(side.normals[1], points+3U*anchor, point, &d1))
        return 0;
    if (fold > 250L) *outside = d0 < -250L || d1 < -250L;
    else *outside = d0 < -250L && d1 < -250L;
    return 1;
}

int dms_d1_point_mask(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long point[3], unsigned int *mask)
{
    static const unsigned int face[6][4] = {
        {7U,6U,2U,3U}, {0U,4U,7U,3U}, {0U,1U,5U,4U},
        {2U,6U,5U,1U}, {4U,5U,6U,7U}, {3U,2U,1U,0U}
    };
    unsigned int i, j, k, side, outside, result = 0U, local_ids[4];
    long local_points[12];

    if (!mask) return 0;
    *mask = 0U;
    if (!ids || !points || !point || internal_mask > 63U) return 0;
    for (i = 0U; i < 8U; ++i) {
        if (ids[i] >= 3600U) return 0;
        for (j = 0U; j < i; ++j) if (ids[i] == ids[j]) return 0;
    }
    for (side = 0U; side < 6U; ++side) {
        for (i = 0U; i < 4U; ++i) {
            j = face[side][i];
            local_ids[i] = ids[j];
            for (k = 0U; k < 3U; ++k) local_points[3U*i+k] = points[3U*j+k];
        }
        if (!dms_d1_side_point(local_ids, local_points,
            (internal_mask >> side) & 1U, point, &outside)) return 0;
        if (outside) result |= 1U << side;
    }
    *mask = result;
    return 1;
}

DmsD1PointLocation dms_d1_locate_point(unsigned int segments,
    unsigned int declared, const unsigned short children[6],
    const long point[3], DmsD1PointQuery query, void *context,
    unsigned int *declared_mask, unsigned int *found)
{
    unsigned int initial, mask, side, previous, candidate;
    if (declared_mask) *declared_mask = 0U;
    if (found) *found = DMS_D1_POINT_NO_SEGMENT;
    if (!declared_mask || !found || declared_mask == found || !children ||
        !point || !query || segments < 1U || segments > 900U ||
        declared >= segments) return DMS_D1_POINT_FAILED;
    for (side = 0U; side < 6U; ++side)
        if (children[side] < 65534U &&
            (children[side] >= segments || children[side] == declared))
            return DMS_D1_POINT_FAILED;
    if (!query(context, declared, point, &initial) || initial > 63U)
        return DMS_D1_POINT_FAILED;
    if (!initial) {
        *found = declared;
        return DMS_D1_POINT_DECLARED;
    }
    for (side = 0U; side < 6U; ++side) {
        candidate = children[side];
        if (candidate >= 65534U) continue;
        for (previous = 0U; previous < side; ++previous)
            if (children[previous] == candidate) break;
        if (previous != side) continue;
        if (!query(context, candidate, point, &mask) || mask > 63U)
            return DMS_D1_POINT_FAILED;
        if (!mask) {
            *declared_mask = initial;
            *found = candidate;
            return DMS_D1_POINT_ALTERNATIVE;
        }
    }
    for (candidate = 0U; candidate < segments; ++candidate) {
        if (candidate == declared) continue;
        for (side = 0U; side < 6U; ++side)
            if (children[side] == candidate) break;
        if (side != 6U) continue;
        if (!query(context, candidate, point, &mask) || mask > 63U)
            return DMS_D1_POINT_FAILED;
        if (!mask) {
            *declared_mask = initial;
            *found = candidate;
            return DMS_D1_POINT_ALTERNATIVE;
        }
    }
    *declared_mask = initial;
    return DMS_D1_POINT_NOT_FOUND;
}
