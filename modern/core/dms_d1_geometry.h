#ifndef DMS_D1_GEOMETRY_H
#define DMS_D1_GEOMETRY_H

#include <stdio.h>

/* One bit per side; no vertex coordinates or full neighbor table retained. */
typedef struct DmsD1Geometry {
    unsigned int segments;
    unsigned char boundary[900], external[900];
} DmsD1Geometry;

/* Read packed segment records within the independently bounded mine section.
   start follows the vertex table; end is the game-data offset. */
int dms_d1_geometry_read(FILE *file, long start, long end,
    unsigned int vertices, unsigned int segments, DmsD1Geometry *out);

/* wall_type 255 denotes no wall. Check potentially rendered sides only. */
int dms_d1_geometry_texture(const DmsD1Geometry *g, unsigned int segment,
    unsigned int side, unsigned int wall_type, unsigned int textures,
    unsigned int primary, unsigned int secondary);

#endif
