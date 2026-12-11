#ifndef DMS_D1_SPATIAL_H
#define DMS_D1_SPATIAL_H

/* Three packed little-endian signed 16.16 coordinates per point.
   True for exact collinearity, including coincident points. No rounding. */
int dms_d1_spatial_collinear(const unsigned char a[12],
    const unsigned char b[12], const unsigned char c[12]);

#endif
