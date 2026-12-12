#ifndef DMS_D1_NORMAL_H
#define DMS_D1_NORMAL_H

/* Standalone DOS arithmetic model. Components are signed raw 16.16 values
   carried in long, even on hosts where long is wider than 32 bits.
   Return zero for unsupported arithmetic domains; a zero normal is a
   successful calculation, not a geometric validity verdict. */
int dms_d1_normal(const long a[3], const long b[3], const long c[3], long out[3]);

/* Plane distance with a modeled normal (components in [-65536,65536]).
   Reject unrepresentable coordinate differences, saturate the dot result. */
int dms_d1_plane_distance(const long normal[3], const long origin[3],
    const long point[3], long *out);

#endif
