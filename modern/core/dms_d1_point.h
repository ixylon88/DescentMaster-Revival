#ifndef DMS_D1_POINT_H
#define DMS_D1_POINT_H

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

#endif
