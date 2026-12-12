#ifndef DMS_D1_VERTICES_H
#define DMS_D1_VERTICES_H

#include <stdio.h>

#define DMS_D1_VERTEX_BYTES 12U
#define DMS_D1_VERTEX_PAGE 8U
#define DMS_D1_VERTEX_SLOTS 8U

typedef struct DmsD1VertexPage {
    unsigned int number;
    unsigned char data[DMS_D1_VERTEX_PAGE * DMS_D1_VERTEX_BYTES];
} DmsD1VertexPage;

typedef struct DmsD1Vertices {
    FILE *file;
    long start;
    unsigned int count;
    DmsD1VertexPage pages[DMS_D1_VERTEX_SLOTS];
} DmsD1Vertices;

/* Borrow a read-only stream. Bounds are absolute offsets of the selected
   vertex table and its enclosing mine section. Do not mutate the stream's
   contents or close it while the reader is in use. No allocation. */
int dms_d1_vertices_init(DmsD1Vertices *v, FILE *file, long start,
    long end, unsigned int count);

/* Read packed coordinates, keeping the stream position on success.
   On error, output is cleared; abort the enclosing validation. */
int dms_d1_vertices_read(DmsD1Vertices *v, unsigned int index,
    unsigned char out[DMS_D1_VERTEX_BYTES]);

#endif
