#include "dms_directory_prefixes.h"
#include <string.h>

int dms_directory_prefixes(const char *path, DmsDirectoryPrefixes *out)
{
    DmsDirectoryPrefixes plan;
    size_t n, i, start;
    unsigned char c;
    if (!out) return 0;
    memset(out, 0, sizeof(*out));
    if (!path) return 0;
    n = strlen(path);
    if (n < 3U || n >= DMS_DIRECTORY_PATH_SIZE ||
        !((path[0] >= 'A' && path[0] <= 'Z') ||
          (path[0] >= 'a' && path[0] <= 'z')) ||
        path[1] != ':' || path[2] != '\\') return 0;
    memset(&plan, 0, sizeof(plan));
    plan.end[plan.count++] = 3U;
    start = 3U;
    for (i = 3U; i < n; ++i) {
        c = (unsigned char)path[i];
        if (c == '\\') {
            if (i == start || i+1U == n ||
                path[i-1U] == '.' || path[i-1U] == ' ' ||
                plan.count == DMS_DIRECTORY_PREFIX_LIMIT) return 0;
            plan.end[plan.count++] = i;
            start = i+1U;
        } else if (c < 32U || c > 126U ||
                   strchr("<>:\"/|?*", (int)c)) return 0;
    }
    if (n != 3U) {
        if (path[n-1U] == '.' || path[n-1U] == ' ' ||
            plan.count == DMS_DIRECTORY_PREFIX_LIMIT) return 0;
        plan.end[plan.count++] = n;
    }
    *out = plan;
    return 1;
}
