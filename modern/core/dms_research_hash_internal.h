#ifndef DMS_RESEARCH_HASH_INTERNAL_H
#define DMS_RESEARCH_HASH_INTERNAL_H

#include <limits.h>

#if CHAR_BIT != 8
#error Eight-bit bytes required
#endif
#if UINT_MAX == 0xffffffffUL
typedef unsigned int DmsResearchWord;
#elif ULONG_MAX == 0xffffffffUL
typedef unsigned long DmsResearchWord;
#else
#error Exact unsigned 32-bit type required
#endif

/* Internal shared primitives for reader and writer, not a generic
   cryptography API. One bounded pass; finish exactly once. */
typedef struct DmsResearchDigest {
    DmsResearchWord h[8];
    unsigned char block[64];
    unsigned used;
    unsigned long length;
} DmsResearchDigest;

typedef struct DmsResearchHash {
    DmsResearchDigest digest;
    DmsResearchWord crc;
} DmsResearchHash;

void dms_research_hash_init(DmsResearchHash *hash);
int dms_research_hash_add(DmsResearchHash *hash,const unsigned char *bytes,unsigned size);
/* Separate archive extent; the existing member limit stays unchanged. */
int dms_research_hash_add_archive(DmsResearchHash *hash,const unsigned char *bytes,unsigned size);
void dms_research_hash_finish(DmsResearchHash *hash,char sha256[65],unsigned long *crc32);

#endif
