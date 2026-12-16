#ifndef DMS_READ_ACCESS_H
#define DMS_READ_ACCESS_H

#include <stdio.h>

/* Optional operation-local reader. A borrower must close (release) each
   stream; successful open starts at offset zero with EOF/error cleared.
   The default access retains the existing fopen/fclose behavior.
   A missing file must set errno=ENOENT; other errors must not permit
   resource fallback. No global reader or change to the format parsers. */
typedef struct DmsReadAccess {
    void *context;
    FILE *(*open)(void *context, const char *path);
    int (*close)(void *context, FILE *stream);
} DmsReadAccess;

#define DMS_READ_OPEN(a, p) ((a) ? (a)->open((a)->context, (p)) : fopen((p), "rb"))
#define DMS_READ_CLOSE(a, f) ((a) ? (a)->close((a)->context, (f)) : fclose(f))

#endif
