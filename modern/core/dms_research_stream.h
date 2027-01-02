#ifndef DMS_RESEARCH_STREAM_H
#define DMS_RESEARCH_STREAM_H

#include "dms_research_envelope.h"

/* Internal bounded byte visitor used by the independent delta checker.
   The envelope owns both readers. Bytes returned to the visitor are the
   SAME bytes hashed for delta and registered basis identity, not a second
   unverified file pass. EOF means boundary or read failure; the enclosing
   envelope still checks exact length, CRC, SHA and identity. The visitor
   publishes nothing; the owning checker commits its result only after
   both layers pass. */
typedef struct DmsResearchStream DmsResearchStream;
typedef void (*DmsResearchVisit)(void *context, DmsResearchStream *delta,
                                 DmsResearchStream *basis);

int dms_research_stream_get(DmsResearchStream *stream);
DmsResearchEnvelopeStatus dms_research_visit_envelope(
    FILE *archive, FILE *basis, DmsResearchEnvelope *out,
    DmsResearchVisit visit, void *context);

#endif
