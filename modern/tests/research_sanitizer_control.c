/* Test-only negative controls. Never link to the editor or codec. */
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int heap_control(int offset, int release)
{
    volatile unsigned char *p = malloc(8);
    if (!p)
        return 2;
    p[offset] = 7;
    if (release)
        free((void *)p);
    return 0;
}

int main(int argc, char **argv)
{
    volatile int high = INT_MAX;
    volatile int result;
    if (argc != 2)
        return 2;
    if (!strcmp(argv[1], "clean"))
        return heap_control(0, 1);
    if (!strcmp(argv[1], "leak"))
        return heap_control(0, 0);
    if (!strcmp(argv[1], "bounds"))
        return heap_control(8, 1);
    if (!strcmp(argv[1], "overflow")) {
        result = high + argc;
        return result == 0;
    }
    return 2;
}
