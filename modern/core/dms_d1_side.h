#ifndef DMS_D1_SIDE_H
#define DMS_D1_SIDE_H

#define DMS_D1_SIDE_QUAD 1U
#define DMS_D1_SIDE_TRI02 2U
#define DMS_D1_SIDE_TRI13 3U

typedef struct DmsD1Side {
    unsigned int type;
    unsigned int candidate;
    long normals[2][3];
} DmsD1Side;

/* Registered 1.5 stored-normal arithmetic. Four distinct global vertex
   IDs (0..3599) and twelve raw coordinates in local face order. Internal
   must be 0 or 1; output must not overlap inputs. On failure output is
   cleared. Success models construction, not geometric validity. */
int dms_d1_side(const unsigned int ids[4], const long points[12],
    int internal, DmsD1Side *out);

#endif
