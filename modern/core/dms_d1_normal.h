#ifndef DMS_D1_NORMAL_H
#define DMS_D1_NORMAL_H

/* Standalone DOS arithmetic model. Components are signed raw 16.16 values
   carried in long, even on hosts where long is wider than 32 bits.
   Return zero for unsupported arithmetic domains; a zero normal is a
   successful calculation, not a geometric validity verdict. */
int dms_d1_normal(const long a[3], const long b[3], const long c[3], long out[3]);

/* Shared raw signed-32 arithmetic. Multiply/shift models IMUL + SHRD
   (floor, not truncation), refusing wrap. Return 0 on invalid operands
   or unrepresentable result; out is unchanged on failure. */
int dms_d1_add32(long a, long b, long *out);
int dms_d1_mul_fixed32(long a, long b, long *out);
/* IDIV-style fixed division truncates toward zero, unlike multiply. */
int dms_d1_div_fixed32(long a, long b, long *out);

/* Normalization prerequisites: a symmetric signed root bound and a
   sufficient lower singular-value certificate for a column-major
   raw orientation. No reconstruction or mutation of the input. */
int dms_d1_length_bound(const unsigned long bounds[3]);
int dms_d1_basis_conditioned(const long a[9]);

/* Plane distance with a modeled normal (components in [-65536,65536]).
   Reject unrepresentable coordinate differences, saturate the dot result. */
int dms_d1_plane_distance(const long normal[3], const long origin[3],
    const long point[3], long *out);

/* Plane diagnostic: NONE = original no-hit/overflow guard; UNSUPPORTED =
   unrepresentable subtraction, division or position, or invalid API input.
   The fraction is raw 16.16 k; position uses the exact rational separately.
   Nonnegative radius is raw 16.16. NO lower bound on fraction here.
   Outputs are cleared on failure and must not overlap inputs. */
typedef enum DmsD1Intersection {
    DMS_D1_INTERSECTION_UNSUPPORTED = -1,
    DMS_D1_INTERSECTION_NONE = 0,
    DMS_D1_INTERSECTION_POINT = 1
} DmsD1Intersection;

typedef struct DmsD1PlaneIntersection {
    long point[3], fraction;
} DmsD1PlaneIntersection;

DmsD1Intersection dms_d1_plane_intersection(const long a[3], const long b[3],
    const long origin[3], const long normal[3], unsigned long radius,
    DmsD1PlaneIntersection *out);

/* Project a caller-selected triangle/quad in its original winding.
   Bits identify negative projected edge tests; zero is inside by
   these tests alone, not proof of a valid polygon or a ray hit.
   Return 0 on unsupported arithmetic, clearing mask; no aliasing. */
int dms_d1_projected_edges(const long vertices[], unsigned int count,
    const long normal[3], const long point[3], unsigned int *mask);

/* Ordinary finite-radius line/face contact, not the special starting-
   overlap path. The sampled point is projected from the center using
   the signed fixed product. Only the first outside edge is considered.
   Vertex-only contacts are NONE. On NONE or UNSUPPORTED clear output;
   a geometric contact is not a wall hit (portal semantics are separate).
   The caller supplies the original winding and common plane anchor.
   No aliasing. */
typedef enum DmsD1Contact {
    /* Special path has a source-level successful-return prerequisite:
       the original caller ignores a failed closest-line calculation. */
    DMS_D1_CONTACT_INDETERMINATE = -2,
    DMS_D1_CONTACT_UNSUPPORTED = -1,
    DMS_D1_CONTACT_NONE = 0,
    DMS_D1_CONTACT_FACE = 1,
    DMS_D1_CONTACT_EDGE = 2
} DmsD1Contact;

typedef struct DmsD1FaceContact {
    DmsD1PlaneIntersection plane;
    long projected[3];
    unsigned int edge_mask;
} DmsD1FaceContact;

DmsD1Contact dms_d1_line_face(const long a[3], const long b[3],
    const long origin[3], const long normal[3], const long vertices[],
    unsigned int count, unsigned long radius, DmsD1FaceContact *out);

/* Player's start-overlap path: use the original ordinary fallback if
   the projected start lies in the polygon; otherwise select the first
   outside edge, calculate the two closest-line parameters, clamp the
   distance samples, and use the original strict tolerance. INDETERMINATE
   means the original parameter routine returned failure (caller ignored
   it); never fabricate parameters or reinterpret as NONE. The output is
   the returned center only on FACE/EDGE, cleared otherwise. No aliasing. */
DmsD1Contact dms_d1_special_line_face(const long a[3], const long b[3],
    const long origin[3], const long normal[3], const long vertices[],
    unsigned int count, unsigned long radius, long out[3]);

/* Raw sphere radius composition. Reductions apply to each radius
   individually; three quarters checks the signed *3 before /4. */
typedef enum DmsD1SphereScale {
    DMS_D1_SPHERE_FULL = 0,
    DMS_D1_SPHERE_HALF = 1,
    DMS_D1_SPHERE_THREE_QUARTERS = 2
} DmsD1SphereScale;

int dms_d1_sphere_radius(long mover, DmsD1SphereScale mover_scale,
    long target, DmsD1SphereScale target_scale, long *radius);

/* Original vector-to-sphere result, not a generic geometric hit flag.
   Return 1 when arithmetic is qualified, 0 on unsupported input.
   distance is the original return value (0 = caller sees no hit;
   1 can be the special start-point sentinel). point_written records
   the source's actual point assignment, even if distance is zero.
   On unsupported arithmetic all output fields are cleared. No alias. */
typedef struct DmsD1SphereContact {
    long distance, point[3];
    unsigned int point_written;
} DmsD1SphereContact;

int dms_d1_vector_sphere(const long a[3], const long b[3],
    const long center[3], long radius, DmsD1SphereContact *out);

#endif
