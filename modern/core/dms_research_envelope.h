#ifndef DMS_RESEARCH_ENVELOPE_H
#define DMS_RESEARCH_ENVELOPE_H

#include <stdio.h>

/* Research-only revision-1 A/P transport. NOT a save validator.
   Success authenticates neither gameplay nor provenance. In particular,
   the delta bytes are hashed but their JSON and semantics are NOT parsed.
   There is no write, load, preview of pilot values, or admission API. */
typedef enum DmsResearchEnvelopeStatus {
    DMS_RESEARCH_ENVELOPE_ONLY = 0,
    DMS_RESEARCH_IO,
    DMS_RESEARCH_ZIP,
    DMS_RESEARCH_MANIFEST,
    DMS_RESEARCH_BASIS,
    DMS_RESEARCH_DELTA_DIGEST
} DmsResearchEnvelopeStatus;

typedef struct DmsResearchEnvelope {
    char profile;
    char anchor[16];
    char basis_sha256[65];
    char delta_sha256[65];
    unsigned long delta_size;
} DmsResearchEnvelope;

/* Caller supplies distinct, seekable, binary read streams over stable
   bytes. Starts at offset zero; positions afterwards unspecified.
   No allocations and no writes. Output is unchanged on any refusal.
   The registered basis is independent of the archive and must match
   its built-in digest; no caller-provided digest grants admission. */
DmsResearchEnvelopeStatus dms_research_check_envelope(
    FILE *archive, FILE *basis, DmsResearchEnvelope *out);

const char *dms_research_envelope_status(DmsResearchEnvelopeStatus status);

#endif
