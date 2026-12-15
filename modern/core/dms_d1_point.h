#ifndef DMS_D1_POINT_H
#define DMS_D1_POINT_H

/* Geometry diagnostics for a fixed-point sphere. Face bits occupy two
   slots per side (quad uses only the even bit); the side/center masks
   each occupy six bits. A side mask includes radius, center does not.
   The general visibility wrapper requests radius 16 (raw 16.16);
   the collision policy reduces it to zero for fireball/wall pairs.
   This is not a ray cast or a determination of visibility. */
#define DMS_D1_VISIBILITY_RADIUS 16UL

typedef struct DmsD1PointMasks {
    unsigned int face, side, center;
} DmsD1PointMasks;

/* Local side uses face bits 0/1 and side/center bit 0.
   Outputs are cleared on failure, must not overlap inputs.
   Check signed 32-bit dist-radius before forming the predicate. */
int dms_d1_side_masks(const unsigned int ids[4], const long points[12],
    int internal, const long point[3], unsigned long radius,
    DmsD1PointMasks *masks);

int dms_d1_point_masks(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long point[3], unsigned long radius,
    DmsD1PointMasks *masks);

/* Registered 1.5 center classification (radius zero). Inputs in local
   side/segment order. Output must not overlap inputs. Return 0 on
   invalid input or unsupported arithmetic, clearing non-null output.
   Success is a classification, not proof of valid geometry. */
int dms_d1_side_point(const unsigned int ids[4], const long points[12],
    int internal, const long point[3], unsigned int *outside);

/* Six-bit centermask: bit i means outside side i. Zero means accepted
   by the modeled center test. internal_mask uses the same side order. */
int dms_d1_point_mask(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long point[3], unsigned int *mask);

typedef enum DmsD1PointLocation {
    DMS_D1_POINT_FAILED = 0,
    DMS_D1_POINT_DECLARED,
    DMS_D1_POINT_ALTERNATIVE,
    DMS_D1_POINT_NOT_FOUND
} DmsD1PointLocation;

#define DMS_D1_POINT_NO_SEGMENT 65535U

/* Query a validated segment using the same center-mask arithmetic.
   Return zero on read/calculation failure, otherwise a six-bit mask. */
typedef int (*DmsD1PointQuery)(void *context, unsigned int segment,
    const long point[3], unsigned int *mask);

/* Existence diagnostic, not the engine's recursive relocation order.
   Check declared segment, distinct direct children in side order, then
   other segments in index order. Each is queried at most once.
   children uses 65534/65535 for external/boundary sides.
   On failure clear declared_mask and set found to NO_SEGMENT.
   Outputs must be distinct and not overlap inputs. */
DmsD1PointLocation dms_d1_locate_point(unsigned int segments,
    unsigned int declared, const unsigned short children[6],
    const long point[3], DmsD1PointQuery query, void *context,
    unsigned int *declared_mask, unsigned int *found);

#endif
