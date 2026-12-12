#ifndef DMS_D1_GEOMETRY_H
#define DMS_D1_GEOMETRY_H

#include <stdio.h>

/* Side masks and checked internal adjacency; no vertex coordinates retained. */
typedef struct DmsD1Geometry {
    unsigned int segments;
    unsigned char boundary[900], external[900];
    unsigned short children[900][6];
    unsigned int stations, robot_centers;
    unsigned short station_segment[50], robot_station[20];
    unsigned char station_type[50];
    unsigned short robot_original_segment[20];
} DmsD1Geometry;

/* Optional retained topology index; only vertex IDs, not coordinates. */
typedef struct DmsD1SegmentVertices {
    unsigned short vertices[8];
} DmsD1SegmentVertices;

/* Read packed segment records within the independently bounded mine section.
   start follows the vertex table; end is the game-data offset. */
int dms_d1_geometry_read(FILE *file, long start, long end,
    unsigned int vertices, unsigned int segments, DmsD1Geometry *out);

/* Same walk, borrowing storage for at least segments entries. On failure
   the index is unusable; geometry is cleared. NULL uses temporary storage. */
int dms_d1_geometry_read_indexed(FILE *file, long start, long end,
    unsigned int vertices, unsigned int segments, DmsD1Geometry *out,
    DmsD1SegmentVertices *index);

/* wall_type 255 denotes no wall. Check potentially rendered sides only. */
int dms_d1_geometry_texture(const DmsD1Geometry *g, unsigned int segment,
    unsigned int side, unsigned int wall_type, unsigned int textures,
    unsigned int primary, unsigned int secondary);

/* Consecutive AI points may share a segment or cross one internal face. */
int dms_d1_geometry_path_step(const DmsD1Geometry *g,
    unsigned int from, unsigned int to);

#endif
