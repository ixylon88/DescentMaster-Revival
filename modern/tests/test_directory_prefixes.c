#include "../platform/dms_directory_prefixes.h"
#include <stdio.h>
#include <string.h>

static int checks, failures;
static void check(int ok, const char *label)
{
    ++checks;
    if (!ok) { ++failures; fprintf(stderr, "FAIL: %s\n", label); }
}

int main(void)
{
    static const char *const bad[] = {
        "", "C:", "C:foo", "foo", "\\foo", "1:\\foo",
        "\\\\server\\share", "\\\\?\\C:\\foo", "\\\\.\\C:\\foo",
        "C:/foo", "C:\\foo/", "C:\\foo\\", "C:\\\\foo",
        "C:\\.\\foo", "C:\\..\\foo", "C:\\foo\\..", "C:\\foo.",
        "C:\\foo \\bar", "C:\\foo ", "C:\\foo:stream",
        "C:\\foo*bar", "C:\\foo?bar", "C:\\foo|bar", "C:\\foo<bar",
        "C:\\foo>bar", "C:\\foo\"bar", "C:\\foo\tbar", "C:\\\200"
    };
    DmsDirectoryPrefixes p;
    char deep[DMS_DIRECTORY_PATH_SIZE+1];
    size_t i, j, k;
    check(dms_directory_prefixes("c:\\", &p) &&
          p.count == 1U && p.end[0] == 3U, "root");
    check(dms_directory_prefixes("C:\\One\\Two Three\\.four", &p) &&
          p.count == 4U && p.end[0] == 3U && p.end[1] == 6U &&
          p.end[2] == 16U && p.end[3] == 22U, "ordered nested prefixes");
    for (i = 0U; i < sizeof(bad)/sizeof(bad[0]); ++i) {
        memset(&p, 0xff, sizeof(p));
        check(!dms_directory_prefixes(bad[i], &p) && p.count == 0U,
              "ambiguous/noncanonical input refused");
        for (j = 0U; j < DMS_DIRECTORY_PREFIX_LIMIT; ++j)
            check(p.end[j] == 0U, "refusal clears prefix");
    }
    memcpy(deep, "C:\\", 3U);
    for (i = 3U; i < DMS_DIRECTORY_PATH_SIZE; ++i)
        deep[i] = ((i-3U)%2U) ? '\\' : 'a';
    /* 259 bytes would end in a separator. 258 is the deepest valid
       one-character-component chain, and 259 is valid with a 2-byte leaf. */
    deep[258] = '\0';
    check(dms_directory_prefixes(deep, &p) && p.count == 129U,
          "maximum depth");
    for (k = 1U; k < p.count; ++k)
        check(p.end[k] == 2U*k+2U, "deep prefix positions");
    deep[258] = 'b'; deep[259] = '\0';
    check(dms_directory_prefixes(deep, &p) && p.end[p.count-1U] == 259U,
          "maximum accepted path bytes");
    deep[259] = 'b'; deep[260] = '\0';
    check(!dms_directory_prefixes(deep, &p) && !p.count, "length bound");
    check(!dms_directory_prefixes(NULL, &p) && !p.count, "null input");
    check(!dms_directory_prefixes("C:\\", NULL), "null output");
    printf("Directory prefix model: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
