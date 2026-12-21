#include "dms_d1_point.h"
#include "dms_d1_side.h"
#include "dms_d1_normal.h"

#define MIN32 (-2147483647L - 1L)
#define MAX32 2147483647UL

static const unsigned int segment_faces[6][4] = {
    {7U,6U,2U,3U}, {0U,4U,7U,3U}, {0U,1U,5U,4U},
    {2U,6U,5U,1U}, {4U,5U,6U,7U}, {3U,2U,1U,0U}
};

static unsigned int face_anchor(const unsigned int ids[4], unsigned int type)
{
    unsigned int anchor = 0U, i, split;
    if (type == DMS_D1_SIDE_QUAD) {
        for (i = 1U; i < 4U; ++i)
            if (ids[i] < ids[anchor]) anchor = i;
        return anchor;
    }
    split = type == DMS_D1_SIDE_TRI13 ? 1U : 0U;
    return ids[split] < ids[split+2U] ? split : split+2U;
}

static int valid_ids(const unsigned int ids[8])
{
    unsigned int i, j;
    if (!ids) return 0;
    for (i = 0U; i < 8U; ++i) {
        if (ids[i] >= 3600U) return 0;
        for (j = 0U; j < i; ++j) if (ids[i] == ids[j]) return 0;
    }
    return 1;
}

static void local_side(const unsigned int ids[8], const long points[24],
    unsigned int side, unsigned int local_ids[4], long local_points[12])
{
    unsigned int i, j, k;
    for (i = 0U; i < 4U; ++i) {
        j = segment_faces[side][i];
        local_ids[i] = ids[j];
        for (k = 0U; k < 3U; ++k) local_points[3U*i+k] = points[3U*j+k];
    }
}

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
    unsigned int anchor, split, opposite, other, selected, normal, b0, b1;
    long fold, d0, d1;

    if (!masks) return 0;
    clear_masks(masks);
    if (radius > MAX32 || !point || !dms_d1_side(ids, points, internal, &side)) return 0;
    anchor = face_anchor(ids, side.type);
    if (side.type == DMS_D1_SIDE_QUAD) {
        if (!dms_d1_plane_distance(side.normals[0], points+3U*anchor,
            point, &d0) || !radius_face(d0, radius, &b0)) return 0;
        masks->face = masks->side = b0;
        masks->center = d0 < -250L;
        return 1;
    }
    split = side.type == DMS_D1_SIDE_TRI13 ? 1U : 0U;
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
    unsigned int side, local_ids[4];
    long local_points[12];
    DmsD1PointMasks result, local;

    if (!masks) return 0;
    clear_masks(masks);
    clear_masks(&result);
    if (!valid_ids(ids) || !points || !point || internal_mask > 63U || radius > MAX32) return 0;
    for (side = 0U; side < 6U; ++side) {
        local_side(ids, points, side, local_ids, local_points);
        if (!dms_d1_side_masks(local_ids, local_points,
            (internal_mask >> side) & 1U, point, radius, &local)) return 0;
        result.face |= local.face << (2U*side);
        result.side |= local.side << side;
        result.center |= local.center << side;
    }
    *masks = result;
    return 1;
}

/* Each face distance is an affine projection before the final
   fixed shift and source dot saturation. Coordinate subtraction
   and projection extrema are attained at corners. The face
   threshold is monotone even across the unusual negative saturation
   boundary (-MAX32, MIN32, -MAX32). For radius=1, however, that
   MIN32 dip could underflow dist-radius only inside the box. In a
   non-singleton box conservatively certify radius=2 arithmetic as
   well; never substitute its face bits for the requested radius. */
int dms_d1_box_faces(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long low[3], const long high[3],
    unsigned long radius, DmsD1FaceBounds *bounds)
{
    unsigned int i, corner, spread = 0U;
    long q[3];
    DmsD1PointMasks m, guard;
    DmsD1FaceBounds result;
    if (!bounds) return 0;
    bounds->possible = bounds->certain = 0U;
    if (!low || !high) return 0;
    for (i = 0U; i < 3U; ++i) {
        if (low[i] > high[i]) return 0;
        if (low[i] != high[i]) spread = 1U;
    }
    result.possible = 0U;
    result.certain = 4095U;
    for (corner = 0U; corner < (spread ? 8U : 1U); ++corner) {
        for (i = 0U; i < 3U; ++i)
            q[i] = corner & (1U << i) ? high[i] : low[i];
        if (!dms_d1_point_masks(ids, points, internal_mask, q, radius, &m))
            return 0;
        if (radius == 1UL && spread &&
            !dms_d1_point_masks(ids, points, internal_mask, q, 2UL, &guard))
            return 0;
        result.possible |= m.face;
        result.certain &= m.face;
    }
    *bounds = result;
    return 1;
}

/* Shared initial-face traversal: entry_seg=-2 excludes external
   children. The start bit selects the ordinary or special geometry
   predicate; masks were validated for these exact endpoints. */
static DmsD1ContactProfile first_contacts(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, unsigned int external_mask,
    const long start[3], const long end[3], unsigned long radius,
    unsigned int start_mask, unsigned int end_mask, int special, DmsD1OrdinaryContacts *out)
{
    /* Original polygon winding, including cyclic starts: the first
       outside edge can depend on that start, unlike a face normal. */
    static const unsigned int order[2][2][3] = {
        {{0U,1U,2U},{2U,3U,0U}}, {{3U,0U,1U},{1U,2U,3U}}
    };
    DmsD1OrdinaryContacts result = {0U,0U,0U};
    unsigned int side, candidates, local_ids[4], anchor, f, count, i, j, k, bit;
    long local_points[12], vertices[12], special_hit[3];
    DmsD1Side layout;
    DmsD1FaceContact hit;
    DmsD1Contact code;
    if (!out) return DMS_D1_CONTACT_PROFILE_FAILED;
    *out = result;
    if (!valid_ids(ids) || !points || !start || !end || radius > MAX32 ||
        start_mask > 4095U || end_mask > 4095U || internal_mask > 63U ||
        external_mask > 63U || (external_mask & internal_mask)) return DMS_D1_CONTACT_PROFILE_FAILED;
    for (side = 0U; side < 6U; ++side) {
        if (external_mask & (1U << side)) continue;
        candidates = ((end_mask & (special ? start_mask : ~start_mask)) >> (2U*side)) & 3U;
        if (!candidates) continue;
        local_side(ids, points, side, local_ids, local_points);
        if (!dms_d1_side(local_ids, local_points, (internal_mask >> side) & 1U, &layout)) return DMS_D1_CONTACT_PROFILE_FAILED;
        count = layout.type == DMS_D1_SIDE_QUAD ? 4U : 3U;
        if (count == 4U && (candidates & 2U)) return DMS_D1_CONTACT_PROFILE_FAILED;
        anchor = face_anchor(local_ids, layout.type);
        for (f = 0U; f < 2U; ++f) {
            if (!(candidates & (1U << f))) continue;
            for (i = 0U; i < count; ++i) {
                j = count == 4U ? i : order[layout.type == DMS_D1_SIDE_TRI13][f][i];
                for (k = 0U; k < 3U; ++k) vertices[3U*i+k] = local_points[3U*j+k];
            }
            if (special)
                code = dms_d1_special_line_face(start, end, local_points+3U*anchor,
                    layout.normals[f], vertices, count, radius, special_hit);
            else
                code = dms_d1_line_face(start, end, local_points+3U*anchor,
                    layout.normals[f], vertices, count, radius, &hit);
            if (code == DMS_D1_CONTACT_INDETERMINATE) return DMS_D1_CONTACT_PROFILE_INDETERMINATE;
            if (code == DMS_D1_CONTACT_UNSUPPORTED) return DMS_D1_CONTACT_PROFILE_FAILED;
            bit = 1U << (2U*side+f);
            result.tested |= bit;
            if (code == DMS_D1_CONTACT_FACE) result.face |= bit;
            else if (code == DMS_D1_CONTACT_EDGE) result.edge |= bit;
        }
    }
    *out = result;
    return DMS_D1_CONTACT_PROFILE_CHECKED;
}

int dms_d1_first_ordinary_contacts(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, unsigned int external_mask,
    const long start[3], const long end[3], unsigned long radius,
    unsigned int start_mask, unsigned int end_mask, DmsD1OrdinaryContacts *out)
{
    return first_contacts(ids,points,internal_mask,external_mask,start,end,radius,
        start_mask,end_mask,0,out) == DMS_D1_CONTACT_PROFILE_CHECKED;
}

DmsD1ContactProfile dms_d1_first_special_contacts(const unsigned int ids[8],
    const long points[24], unsigned int internal_mask, unsigned int external_mask,
    const long start[3], const long end[3], unsigned long radius,
    unsigned int start_mask, unsigned int end_mask, DmsD1OrdinaryContacts *out)
{
    return first_contacts(ids,points,internal_mask,external_mask,start,end,radius,
        start_mask,end_mask,1,out);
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

#define PORTAL_CAP 100U
#define PORTAL_EXTERNAL 65534U
#define PORTAL_BOUNDARY 65535U
#define PORTAL_DISTANCE_MAX 2147483647UL

typedef struct PortalFrame {
    unsigned short segment, entry, next_face;
} PortalFrame;

static void portal_clear(DmsD1PortalReport *r)
{
    r->discovered = r->entered = r->entry_skips = r->visited_skips = 0U;
    r->endpoint = r->wall_segment = r->wall_face = PORTAL_BOUNDARY;
    r->stop_segment = r->stop_face = PORTAL_BOUNDARY;
    r->nearest = PORTAL_DISTANCE_MAX;
}

static int portal_node_valid(const DmsD1PortalNode *n, unsigned int count,
    unsigned int segment)
{
    unsigned int s, masks = n->pass_mask | n->wall_mask | n->unknown_mask;
    if (n->face_mask > 4095U || n->center_mask > 63U ||
        (masks & ~n->face_mask) ||
        (n->pass_mask & n->wall_mask) ||
        (n->pass_mask & n->unknown_mask) || (n->wall_mask & n->unknown_mask))
        return 0;
    for (s=0U;s<6U;++s) {
        unsigned int c = n->children[s];
        if (c == segment || (c >= count && c < PORTAL_EXTERNAL) ||
            ((n->pass_mask & (3U << (2U*s))) && c >= count)) return 0;
    }
    for (s=0U;s<12U;++s)
        if ((n->wall_mask & (1U<<s)) && n->distance[s] > PORTAL_DISTANCE_MAX)
            return 0;
    return 1;
}

DmsD1PortalOutcome dms_d1_portal_audit(const DmsD1PortalNode nodes[],
    unsigned int segments, unsigned int start, DmsD1PortalReport *report)
{
    PortalFrame frames[PORTAL_CAP-1U], *f;
    unsigned short visited[PORTAL_CAP];
    unsigned int depth, face, bit, child, i;
    const DmsD1PortalNode *n;
    DmsD1PortalReport r;
    if (!report) return DMS_D1_PORTAL_INVALID;
    portal_clear(report);
    portal_clear(&r);
    if (!nodes || !segments || segments > 900U || start >= segments ||
        !portal_node_valid(&nodes[start],segments,start)) return DMS_D1_PORTAL_INVALID;
    depth = 1U;
    visited[0] = (unsigned short)start;
    frames[0].segment = (unsigned short)start;
    frames[0].entry = PORTAL_EXTERNAL;
    frames[0].next_face = 0U;
    r.discovered = r.entered = 1U;
    if (!nodes[start].center_mask) r.endpoint = start;
    while (depth) {
        f = &frames[depth-1U];
        n = &nodes[f->segment];
        if (f->next_face == 12U) { --depth; continue; }
        face = f->next_face++;
        bit = 1U<<face;
        if (!(n->face_mask & bit)) continue;
        child = n->children[face/2U];
        if (child == f->entry) { ++r.entry_skips; continue; }
        if (n->unknown_mask & bit) {
            r.stop_segment = f->segment;
            r.stop_face = face;
            *report = r;
            return DMS_D1_PORTAL_UNKNOWN;
        }
        if (n->wall_mask & bit) {
            if (n->distance[face] < r.nearest) {
                r.nearest = n->distance[face];
                r.wall_segment = f->segment;
                r.wall_face = face;
            }
            continue;
        }
        if (!(n->pass_mask & bit)) continue;
        for (i=0U;i<r.discovered && visited[i]!=child;++i) {}
        if (i < r.discovered) { ++r.visited_skips; continue; }
        if (r.discovered == PORTAL_CAP-1U) {
            /* The source records the 100th discovery before quitting
               only its current frame. Our audit stops the entire walk
               and never enters the 100th node. */
            ++r.discovered;
            r.stop_segment = f->segment;
            r.stop_face = face;
            *report = r;
            return DMS_D1_PORTAL_LIMIT;
        }
        if (!portal_node_valid(&nodes[child],segments,child))
            return DMS_D1_PORTAL_INVALID;
        visited[r.discovered++] = (unsigned short)child;
        frames[depth].segment = (unsigned short)child;
        frames[depth].entry = f->segment;
        frames[depth].next_face = 0U;
        ++depth;
        ++r.entered;
        if (!nodes[child].center_mask) r.endpoint = child;
    }
    *report = r;
    if (r.wall_segment != PORTAL_BOUNDARY) return DMS_D1_PORTAL_WALL;
    return r.endpoint != PORTAL_BOUNDARY ? DMS_D1_PORTAL_ENDPOINT : DMS_D1_PORTAL_UNRESOLVED;
}
