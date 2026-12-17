#ifndef DMS_DIRECTORY_CHAIN_WIN32_H
#define DMS_DIRECTORY_CHAIN_WIN32_H

#include "dms_directory_prefixes.h"

/* Experimental metadata-only observation, not used by editor or moves.
   Input must satisfy dms_directory_prefixes. Each accepted directory
   remains open until close. The caller must not infer historical
   identity, a security boundary or authorization to write. */
typedef struct DmsDirectoryChain DmsDirectoryChain;

typedef enum DmsDirectoryChainStatus {
    DMS_CHAIN_ARGUMENT = 0,
    DMS_CHAIN_HELD,
    DMS_CHAIN_OBSERVED
} DmsDirectoryChainStatus;

typedef struct DmsDirectoryChainReport {
    DmsDirectoryChainStatus status;
    size_t acquired; /* prefix handles successfully checked, even on hold */
} DmsDirectoryChainReport;

DmsDirectoryChain *dms_directory_chain_open(const char *path,
    DmsDirectoryChainReport *report);
int dms_directory_chain_matches(const DmsDirectoryChain *chain);
int dms_directory_chain_close(DmsDirectoryChain *chain);

#endif
