#ifndef DMS_READ_SCOPE_STAGE_INTERNAL_H
#define DMS_READ_SCOPE_STAGE_INTERNAL_H

#include "dms_read_scope.h"

/* Native diagnostic staging internals; not a write/activation gate.
   Begin exclusively creates a new .tmp and reserves it in the scope.
   The returned writer is borrowed only for filling the new file.
   Call seal to flush/commit it and enable normal read borrows of that
   very same stream. Never fclose or release the writer via access.close.
   On failure finish still owns/closes any acquired stream, and leaves
   an existing/created path untouched (quarantine). */
FILE *dms_read_scope_stage_begin(DmsReadScope *scope, const char *path,
    int *created);
int dms_read_scope_stage_seal(DmsReadScope *scope, FILE *writer);

#endif
