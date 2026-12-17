#ifndef DMS_DIRECTORY_PREFIXES_H
#define DMS_DIRECTORY_PREFIXES_H

#include <stddef.h>

/* Deliberately narrow experimental input: absolute ASCII Win32 drive
   paths, no normalization, at most 259 characters excluding NUL. */
#define DMS_DIRECTORY_PATH_SIZE 260
#define DMS_DIRECTORY_PREFIX_LIMIT (DMS_DIRECTORY_PATH_SIZE / 2)

typedef struct DmsDirectoryPrefixes {
    size_t count;
    size_t end[DMS_DIRECTORY_PREFIX_LIMIT]; /* exclusive prefix lengths */
} DmsDirectoryPrefixes;

/* Root first (e.g. C:\\), then every component through the selected
   directory. Output is cleared on refusal. No filesystem access. */
int dms_directory_prefixes(const char *path, DmsDirectoryPrefixes *out);

#endif
