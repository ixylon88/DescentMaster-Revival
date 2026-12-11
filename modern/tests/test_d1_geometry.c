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

int main(void)
{
    unsigned char data[152];
    DmsD1Geometry g;
    unsigned int i;
    /* Side 0 external; other five are boundary sides. No wall or overlay. */
    memset(data, 0, sizeof(data));
    data[0] = 1U; data[1] = 254U; data[2] = 255U;
    for (i = 0U; i < 8U; ++i) data[3U + 2U*i] = (unsigned char)i;
    check(read_fixture(data, sizeof(data), &g), "exact segment layout");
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
    check(!read_fixture(data, sizeof(data)-1U, &g) && !g.segments, "truncated section clears output");
    data[1] = 0U; data[2] = 0U;
    check(!read_fixture(data, sizeof(data), &g), "self child");
    data[1] = 1U;
    check(!read_fixture(data, sizeof(data), &g), "child out of range");
    data[1] = 254U; data[2] = 255U; data[3] = 8U;
    check(!read_fixture(data, sizeof(data), &g), "vertex out of range");
    data[3] = 1U;
    check(!read_fixture(data, sizeof(data), &g), "duplicate vertex");
    data[3] = 0U; data[21] = 128U;
    check(!read_fixture(data, sizeof(data), &g), "reserved wall mask bit");
    data[21] = 0U;
    check(read_fixture(data, sizeof(data), &g), "restored fixture");
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
