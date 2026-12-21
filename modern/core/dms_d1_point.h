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

/* Arithmetic certificate for an axis-aligned box of possible centers.
   If successful, possible/certain are the union/intersection of the
   individual 12 face bits over the entire box, not aggregate side
   bits or contacts. A failed certificate does not establish that a
   reachable center would fail. Distinct outputs must not overlap inputs. */
typedef struct DmsD1FaceBounds {
    unsigned int possible, certain;
} DmsD1FaceBounds;

int dms_d1_box_faces(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, const long low[3], const long high[3],
    unsigned long radius, DmsD1FaceBounds *bounds);

/* Evaluate ONLY ordinary candidates of the initial segment: end face
   bit set, start bit clear, child != -2. Precomputed masks come from
   dms_d1_point_masks with the same radius and exact endpoints. Report
   geometric contacts, not wall or portal outcomes. On failure clear
   the report; no all-frame guarantee or special-overlap qualification. */
typedef struct DmsD1OrdinaryContacts {
    unsigned int tested, face, edge;
} DmsD1OrdinaryContacts;

int dms_d1_first_ordinary_contacts(const unsigned int ids[8], const long points[24],
    unsigned int internal_mask, unsigned int external_mask,
    const long start[3], const long end[3], unsigned long radius,
    unsigned int start_mask, unsigned int end_mask, DmsD1OrdinaryContacts *out);

/* Same report for special candidates (both start AND end face bits
   set, external child excluded). FAILED and INDETERMINATE clear it.
   INDETERMINATE is the ignored source closest-parameter failure. */
typedef enum DmsD1ContactProfile {
    DMS_D1_CONTACT_PROFILE_FAILED = 0,
    DMS_D1_CONTACT_PROFILE_CHECKED = 1,
    DMS_D1_CONTACT_PROFILE_INDETERMINATE = 2
} DmsD1ContactProfile;

DmsD1ContactProfile dms_d1_first_special_contacts(const unsigned int ids[8],
    const long points[24], unsigned int internal_mask, unsigned int external_mask,
    const long start[3], const long end[3], unsigned long radius,
    unsigned int start_mask, unsigned int end_mask, DmsD1OrdinaryContacts *out);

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

/* Read-only audit of PRECLASSIFIED portal candidates, not a ray caster.
   Face bits follow the twelve-bit mask. All distances are raw nonnegative
   distances from the same original start point. A known contact is
   either a pass or a wall; an uncertain contact stops the audit.
   Unmarked candidate faces mean definitively no contact. Children use
   65534 (external) / 65535 (boundary). Nodes remain immutable. */
typedef struct DmsD1PortalNode {
    unsigned short children[6];
    unsigned short face_mask, center_mask, pass_mask, wall_mask, unknown_mask;
    unsigned long distance[12];
} DmsD1PortalNode;

typedef enum DmsD1PortalOutcome {
    DMS_D1_PORTAL_INVALID = 0,
    DMS_D1_PORTAL_ENDPOINT,
    DMS_D1_PORTAL_WALL,
    DMS_D1_PORTAL_UNRESOLVED,
    DMS_D1_PORTAL_LIMIT,
    DMS_D1_PORTAL_UNKNOWN
} DmsD1PortalOutcome;

typedef struct DmsD1PortalReport {
    unsigned int discovered, entered, entry_skips, visited_skips;
    unsigned int endpoint, wall_segment, wall_face, stop_segment, stop_face;
    unsigned long nearest;
} DmsD1PortalReport;

/* Audit ordered, already classified contacts only. A definitive result
   requires complete exploration of this input; LIMIT and UNKNOWN never
   authorize visibility. At the original visit cap, stop globally before
   any further writes/re-entry. No game-state IO, no original FVI globals.
   Return INVALID on bad visited node; output is cleared on invalid input.
   Caller owns nodes and output; output must not overlap nodes. */
DmsD1PortalOutcome dms_d1_portal_audit(const DmsD1PortalNode nodes[],
    unsigned int segments, unsigned int start, DmsD1PortalReport *report);

#endif
