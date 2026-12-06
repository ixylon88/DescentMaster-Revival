#ifndef DMS_PILOT_DISCOVERY_H
#define DMS_PILOT_DISCOVERY_H

#include "../core/dms_pilot_slots.h"

/* The Windows filesystem search is deliberately shallow:
   selected game directory plus its immediate "Players" subdirectory.
   Do not recursively scan installation files or write anything. */
#define DMS_PILOT_CATALOG_LIMIT 64U

typedef struct DmsPilotCatalog {
    unsigned int count;
    int truncated;
    DmsPilotInfo entries[DMS_PILOT_CATALOG_LIMIT];
} DmsPilotCatalog;

/* Returns zero for an inaccessible/non-directory path or an overlong path.
   A valid folder with no recognized .PLR files is a successful empty list. */
int dms_discover_pilots(const char *directory, DmsPilotCatalog *catalog);

#endif
