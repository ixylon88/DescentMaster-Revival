#include "../core/dms_d1_vertices.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int checks, failures;

static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

static void record(unsigned char *p, unsigned int i)
{
    unsigned int j;
    for (j = 0U; j < 12U; ++j) p[j] = (unsigned char)(i + j * 19U);
    p[0] = (unsigned char)i;
    p[1] = (unsigned char)(i >> 8);
}

static int equal_read(DmsD1Vertices *v, unsigned int i, long pos)
{
    unsigned char a[12], b[12];
    record(b, i);
    return dms_d1_vertices_read(v, i, a) && memcmp(a,b,12U) == 0 &&
        ftell(v->file) == pos;
}

int main(void)
{
    FILE *f = tmpfile();
    DmsD1Vertices v;
    unsigned char a[12], zero[12];
    unsigned int i;
    const long start = 23L, end = 23L + 3600L * 12L;
    if (!f) return 1;
    memset(zero,0,sizeof(zero));
    if (fseek(f,start,SEEK_SET) != 0) return 1;
    for (i = 0U; i < 3600U; ++i) {
        record(a,i);
        if (fwrite(a,1U,12U,f) != 12U) return 1;
    }
    if (fseek(f,7L,SEEK_SET) != 0) return 1;
    check(dms_d1_vertices_init(&v,f,start,end,3600U), "maximum table at nonzero offset");
    check(ftell(f) == 7L, "init preserves position");
    check(equal_read(&v,0U,7L), "first miss");
    check(equal_read(&v,7U,7L), "same page hit");
    check(equal_read(&v,8U,7L), "next page");
    check(equal_read(&v,64U,7L), "conflicting page replacement");
    check(equal_read(&v,0U,7L), "evicted page reload");
    check(equal_read(&v,3599U,7L), "last vertex");
    check(fseek(f,321L,SEEK_SET) == 0 && equal_read(&v,3599U,321L), "hit preserves changed stream position");
    memset(a,255,sizeof(a));
    check(!dms_d1_vertices_read(&v,3600U,a) && memcmp(a,zero,12U) == 0, "index beyond table clears output");
    check(!dms_d1_vertices_read(&v,0U,NULL), "null output");
    check(!dms_d1_vertices_init(&v,f,start,end-1L,3600U) && !v.file, "enclosing bound short");
    check(!dms_d1_vertices_init(&v,f,-1L,end,1U), "negative start");
    check(!dms_d1_vertices_init(&v,f,10L,9L,1U), "reversed bounds");
    check(!dms_d1_vertices_init(&v,f,start,end,0U), "zero vertices");
    check(!dms_d1_vertices_init(&v,f,start,end,3601U), "too many vertices");
    check(!dms_d1_vertices_init(&v,f,LONG_MAX-5L,LONG_MAX,1U), "overflow prevented by bound");
    check(!dms_d1_vertices_init(&v,NULL,start,end,1U), "null stream");
    check(!dms_d1_vertices_init(NULL,f,start,end,1U), "null reader");
    check(dms_d1_vertices_init(&v,f,start,start+9L*12L,9U) && equal_read(&v,8U,321L), "partial final page");
    check(dms_d1_vertices_init(&v,f,end-12L,end,1U) && equal_read(&v,0U,321L)==0, "reinit invalidates cached data");
    record(a,3599U);
    { unsigned char b[12]; check(dms_d1_vertices_read(&v,0U,b) && memcmp(a,b,12U)==0, "reinitialized table value"); }
    check(dms_d1_vertices_init(&v,f,end-12L,end+12L,2U), "declared table longer than physical stream");
    memset(a,255,sizeof(a));
    check(!dms_d1_vertices_read(&v,0U,a) && memcmp(a,zero,12U)==0 && ftell(f)==321L, "short page fails and restores position");
    check(!dms_d1_vertices_read(&v,0U,a), "failed page not cached");
    check(fclose(f)==0, "close fixture");
    printf("%d checks, %d failures; reader %lu bytes\n", checks, failures, (unsigned long)sizeof(v));
    return failures != 0;
}
