#ifndef DMS_RENAME_WIN32_H
#define DMS_RENAME_WIN32_H

#include <windows.h>

/* Single native no-replace attempt. The caller owns all handles and
   verifies source, destination and directory bindings. A non-NULL
   root is retained only for the separate relative capability probe.
   No retry, copy, delete or fallback. */
int dms_win32_rename_no_replace(HANDLE object, HANDLE root,
    const char *destination, DWORD *error);

#endif
