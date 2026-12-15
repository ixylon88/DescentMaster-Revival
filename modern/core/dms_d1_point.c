#include "dms_d1_point.h"
#include "dms_d1_side.h"
#include "dms_d1_normal.h"

#define MIN32 (-2147483647L - 1L)
#define MAX32 2147483647UL

static void clear_masks(DmsD1PointMasks *masks)
{
    masks->face = masks->side = masks->center = 0U;
}

/* Preserve the engine's strict comparison and guard signed subtraction. */
static int radius_face(long distance, unsigned long radius, unsigned int *hit)
{
    if (distance < MIN32 + (long)radius) return 0;
    *hit = distance - (long)radius < -250L;
    return 1;
}

int dms_d1_side_masks(const unsigned int ids[4], const long points[12],
    int internal, const long point[3], unsigned long radius,
    DmsD1PointMasks *masks)
{
    DmsD1Side side;
    unsigned int i, anchor, split, opposite, other, selected, normal, b0, b1;
    long fold, d0, d1;

    if (!masks) return 0;
    clear_masks(masks);
    if (radius > MAX32 || !point || !dms_d1_side(ids, points, internal, &side)) return 0;
    if (side.type == DMS_D1_SIDE_QUAD) {
        anchor = 0U;
        for (i = 1U; i < 4U; ++i)
            if (ids[i] < ids[anchor]) anchor = i;
        if (!dms_d1_plane_distance(side.normals[0], points+3U*anchor,
            point, &d0) || !radius_face(d0, radius, &b0)) return 0;
        masks->face = masks->side = b0;
        masks->center = d0 < -250L;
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
        !dms_d1_plane_distance(side.normals[1], points+3U*anchor, point, &d1) ||
        !radius_face(d0, radius, &b0) || !radius_face(d1, radius, &b1))
        return 0;
    masks->face = b0 | (b1 << 1);
    if (fold > 250L) {
        masks->center = d0 < -250L || d1 < -250L;
        masks->side = b0 || b1;
    } else {
        masks->center = d0 < -250L && d1 < -250L;
        masks->side = b0 && b1;
    }
    return 1;
}

int dms_d1_side_point(const unsigned int ids[4], const long points[12],
    int internal, const long point[3], unsigned int *outside)
{
    DmsD1PointMasks masks;
    if (!outside) return 0;
    *outside = 0U;
    if (!dms_d1_side_masks(ids, points, internal, point, 0UL, &masks)) return 0;
    *outside = masks.center;
    return 1;
}

int dms_d1_point_masks(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long point[3], unsigned long radius,
    DmsD1PointMasks *masks)
{
    static const unsigned int face[6][4] = {
        {7U,6U,2U,3U}, {0U,4U,7U,3U}, {0U,1U,5U,4U},
        {2U,6U,5U,1U}, {4U,5U,6U,7U}, {3U,2U,1U,0U}
    };
    unsigned int i, j, k, side, local_ids[4];
    long local_points[12];
    DmsD1PointMasks result, local;

    if (!masks) return 0;
    clear_masks(masks);
    clear_masks(&result);
    if (!ids || !points || !point || internal_mask > 63U || radius > MAX32) return 0;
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
        if (!dms_d1_side_masks(local_ids, local_points,
            (internal_mask >> side) & 1U, point, radius, &local)) return 0;
        result.face |= local.face << (2U*side);
        result.side |= local.side << side;
        result.center |= local.center << side;
    }
    *masks = result;
    return 1;
}

int dms_d1_point_mask(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long point[3], unsigned int *mask)
{
    DmsD1PointMasks masks;
    if (!mask) return 0;
    *mask = 0U;
    if (!dms_d1_point_masks(ids, points, internal_mask, point, 0UL, &masks)) return 0;
    *mask = masks.center;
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
