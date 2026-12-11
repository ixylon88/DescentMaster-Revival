#include "../core/dms_d1_geometry.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static int read_fixture(unsigned char *data, unsigned int size, DmsD1Geometry *g)
{
    FILE *f = tmpfile();
    int ok;
    if (!f) return 0;
    ok = fwrite(data, 1U, size, f) == size &&
         dms_d1_geometry_read(f, 0L, (long)size, 8U, 1U, g);
    if (fclose(f) != 0) return 0;
    return ok;
}

/* Each connected side consumes two bytes instead of a boundary texture/UVL
   record. The synthetic pair uses twelve distinct global vertices. */
static unsigned int make_segment(unsigned char *p, unsigned int child,
    int duplicate, const unsigned char *verts)
{
    unsigned int i, pos = 0U;
    p[pos++] = duplicate ? 3U : 1U;
    p[pos++] = (unsigned char)child;
    p[pos++] = (unsigned char)(child >> 8);
    if (duplicate) {
        p[pos++] = (unsigned char)child;
        p[pos++] = (unsigned char)(child >> 8);
    }
    for (i = 0U; i < 8U; ++i) {
        p[pos++] = verts[i];
        p[pos++] = 0U;
    }
    memset(p + pos, 0, 3U + (duplicate ? 4U : 5U) * 26U);
    return pos + 3U + (duplicate ? 4U : 5U) * 26U;
}

static int read_pair(unsigned int back, int duplicate, const unsigned char *verts)
{
    static const unsigned char first[] = {0,1,2,3,4,5,6,7};
    unsigned char data[304];
    unsigned int n;
    DmsD1Geometry g;
    FILE *f = tmpfile();
    int ok;
    if (!f) return 0;
    n = make_segment(data, 1U, 0, first);
    n += make_segment(data + n, back, duplicate, verts);
    ok = fwrite(data, 1U, n, f) == n &&
         dms_d1_geometry_read(f, 0L, (long)n, 12U, 2U, &g);
    if (fclose(f) != 0) return 0;
    return ok;
}

static void test_topology(void)
{
    static const unsigned char reverse[] = {8,9,6,7,10,11,2,3};
    static const unsigned char rotated[] = {8,9,7,3,10,11,6,2};
    static const unsigned char same[] = {8,9,2,3,10,11,6,7};
    static const unsigned char wrong[] = {8,9,6,0,10,11,2,3};
    static const unsigned char crossed[] = {8,9,7,6,10,11,2,3};
    check(read_pair(0U, 0, reverse), "reciprocal reversed face");
    check(read_pair(0U, 0, rotated), "cyclic rotation of reversed face");
    check(!read_pair(65534U, 0, reverse), "missing return link");
    check(!read_pair(0U, 1, reverse), "ambiguous return links");
    check(!read_pair(0U, 0, same), "same winding");
    check(!read_pair(0U, 0, wrong), "different face vertex");
    check(!read_pair(0U, 0, crossed), "crossed face ordering");
}

int main(void)
{
    unsigned char data[156];
    DmsD1Geometry g;
    unsigned int i;
    /* Side 0 external; other five are boundary sides. No wall or overlay. */
    memset(data, 0, sizeof(data));
    data[0] = 1U; data[1] = 254U; data[2] = 255U;
    for (i = 0U; i < 8U; ++i) data[3U + 2U*i] = (unsigned char)i;
    check(read_fixture(data, 152U, &g), "exact segment layout");
    check(g.segments == 1U && g.boundary[0] == 62U && g.external[0] == 1U, "side masks");
    check(dms_d1_geometry_texture(&g, 0U, 0U, 255U, 584U, 1056U, 0U), "external ignores texture");
    check(!dms_d1_geometry_texture(&g, 0U, 1U, 4U, 584U, 1056U, 0U), "boundary overrides open wall");
    check(dms_d1_geometry_texture(&g, 0U, 1U, 255U, 584U, 583U, 49152U | 583U), "rotated valid overlay");
    check(!dms_d1_geometry_texture(&g, 0U, 1U, 255U, 584U, 583U, 49152U | 584U), "rotated invalid overlay");
    g.external[0] = 0U;
    check(dms_d1_geometry_texture(&g, 0U, 0U, 4U, 584U, 1056U, 0U), "open internal wall");
    check(dms_d1_geometry_texture(&g, 0U, 0U, 255U, 584U, 1056U, 0U), "internal without wall");
    check(!dms_d1_geometry_texture(&g, 0U, 0U, 2U, 584U, 1056U, 0U), "door may render");
    check(!dms_d1_geometry_texture(&g, 0U, 0U, 3U, 584U, 1056U, 0U), "illusion may render later");
    check(!dms_d1_geometry_texture(&g, 1U, 0U, 4U, 584U, 0U, 0U), "segment out of range");
    check(!read_fixture(data, 152U-1U, &g) && !g.segments, "truncated section clears output");
    data[1] = 0U; data[2] = 0U;
    check(!read_fixture(data, 152U, &g), "self child");
    data[1] = 1U;
    check(!read_fixture(data, 152U, &g), "child out of range");
    data[1] = 254U; data[2] = 255U; data[3] = 8U;
    check(!read_fixture(data, 152U, &g), "vertex out of range");
    data[3] = 1U;
    check(!read_fixture(data, 152U, &g), "duplicate vertex");
    data[3] = 0U; data[21] = 128U;
    check(!read_fixture(data, 152U, &g), "reserved wall mask bit");
    data[21] = 0U;
    check(read_fixture(data, 152U, &g), "restored fixture");
    /* Four-byte special descriptor before static light. Stale serialized
       matcen_num/value are replaced by the original activation order. */
    memmove(data + 23U, data + 19U, 133U);
    data[0] |= 64U;
    data[19] = 4U; data[20] = data[21] = data[22] = 255U;
    check(read_fixture(data, 156U, &g) && g.stations == 1U &&
        g.robot_centers == 1U && g.robot_station[0] == 0U &&
        g.station_segment[0] == 0U && g.station_type[0] == 4U,
        "robot center activation ignores saved index fields");
    data[19] = 1U;
    check(read_fixture(data, 156U, &g) && g.stations == 1U &&
        !g.robot_centers && g.station_type[0] == 1U, "fuel station activation");
    data[19] = 5U;
    check(!read_fixture(data, 156U, &g) && !g.stations, "unknown special type");
    test_topology();
    memset(&g, 0, sizeof(g));
    g.segments = 3U;
    memset(g.children, 255, sizeof(g.children));
    g.children[0][2] = 1U; g.children[1][0] = 0U;
    g.children[1][2] = 2U; g.children[2][0] = 1U;
    check(dms_d1_geometry_path_step(&g, 0U, 1U), "direct neighbor");
    check(dms_d1_geometry_path_step(&g, 1U, 0U), "reverse neighbor");
    check(dms_d1_geometry_path_step(&g, 1U, 1U), "same segment");
    check(!dms_d1_geometry_path_step(&g, 0U, 2U), "nonadjacent segments");
    check(!dms_d1_geometry_path_step(&g, 0U, 65535U), "boundary sentinel");
    check(!dms_d1_geometry_path_step(&g, 0U, 65534U), "external sentinel");
    check(!dms_d1_geometry_path_step(&g, 3U, 0U), "invalid origin");
    check(!dms_d1_geometry_path_step(NULL, 0U, 0U), "missing geometry");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
