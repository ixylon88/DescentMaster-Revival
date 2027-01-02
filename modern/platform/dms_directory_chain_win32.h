#ifndef DMS_DIRECTORY_CHAIN_WIN32_H
#define DMS_DIRECTORY_CHAIN_WIN32_H

#include "dms_directory_prefixes.h"
#include "dms_activation_receipt.h"

/* Experimental metadata-only directory observation.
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
/* Recheck the whole retained chain (including the exact path spelling)
   and return its selected leaf ID. No borrowed native handle escapes. */
int dms_directory_chain_observe(const DmsDirectoryChain *chain,
    const char *path, DmsReceiptId *id);
/* Ordered independently re-observed directory ancestry, not a wire
   representation. No timestamps: unrelated directory entries can change.
   Every prefix identity and exact selected path must match at confirmation. */
typedef struct DmsDirectoryChainEvidence {
    char path[DMS_DIRECTORY_PATH_SIZE];
    size_t count;
    DmsReceiptId id[DMS_DIRECTORY_PREFIX_LIMIT];
} DmsDirectoryChainEvidence;
int dms_directory_chain_evidence(const DmsDirectoryChain *chain,
    DmsDirectoryChainEvidence *out);
int dms_directory_chain_same_evidence(const DmsDirectoryChainEvidence *a,
    const DmsDirectoryChainEvidence *b);
int dms_directory_chain_close(DmsDirectoryChain *chain);

#endif
