#ifndef DMS_FINGERPRINT_WIN32_H
#define DMS_FINGERPRINT_WIN32_H

#include <stdio.h>
#include "dms_activation_receipt.h"

/* Modern Win32/CNG diagnostic only, not linked into the editor.
   The caller must hold an ordinary read stream against concurrent
   writes and deletion. No pathname open and no ownership transfer.
   The hash reads the entire stream from zero, verifies its length,
   live identity and metadata, and rewinds on success. */
int dms_win32_stream_info(FILE *stream, DmsReceiptObject *object);
int dms_win32_fingerprint(FILE *stream, DmsReceiptObject *object);

#endif
