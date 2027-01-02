#ifndef DMS_RESEARCH_GENERATION_H
#define DMS_RESEARCH_GENERATION_H
#include "dms_research_successor.h"

/* D1GL v1: prospective directed edge, not a proof of completion.
   Independent D1RX receipts are unchanged. No write permission. */
#define DMS_RESEARCH_GENERATION_SIZE 1488
typedef struct DmsResearchGeneration {
    char prior_active[DMS_RECEIPT_LEAF], archive[DMS_RECEIPT_LEAF],
         next_active[DMS_RECEIPT_LEAF], leaf[DMS_RECEIPT_LEAF];
    DmsReceiptObject prior_archive;
    unsigned char prior[DMS_RESEARCH_RECEIPT_SIZE], next[DMS_RESEARCH_RECEIPT_SIZE];
} DmsResearchGeneration;

/* Structural and relational validation only. Outputs unchanged on refusal. */
int dms_research_generation_encode(const DmsResearchGeneration *g,
    unsigned char *out,size_t size);
int dms_research_generation_decode(const unsigned char *wire,size_t size,
    DmsResearchGeneration *g);
/* Assemble from a successful read-only handover; does not extend its lifetime. */
int dms_research_generation_prepare(const DmsResearchSuccessorReport *review,
    const char *leaf,DmsResearchGeneration *g);
/* Read exact bytes from a caller-held binary stream and verify selected name.
   Does not bind the file identity or validate an independent request. */
int dms_research_generation_read(FILE *stream,const char *leaf,DmsResearchGeneration *g);
/* Compare complete canonical records against an independently derived expectation. */
int dms_research_generation_equal(const DmsResearchGeneration *a,const DmsResearchGeneration *b);
/* Read the held archived predecessor and require the exact measured object
   plus exact bytes; the actual current slot is deliberately NOT inferred. */
int dms_research_generation_archive(const DmsResearchGeneration *g,FILE *stream,
    const char *leaf,const DmsReceiptObject *meta);
/* Match exact successor receipt bytes at the selected active leaf.
   No successor receipt file ID was available at preparation. NOT a completion
   claim or authorization; no implicit search of archived receipts. */
int dms_research_generation_next(const DmsResearchGeneration *g,FILE *stream,const char *leaf);
#endif
