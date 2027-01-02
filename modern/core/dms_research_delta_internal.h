#ifndef DMS_RESEARCH_DELTA_INTERNAL_H
#define DMS_RESEARCH_DELTA_INTERNAL_H

#include "dms_research_delta.h"
#include "dms_research_stream.h"

/* Internal prospective authority visitor. Two independently ordered
   streams: replacement rows and remaining/overlaid basis rows. The
   recipient owns temporary storage and discards it on ANY failure.
   Keys/types/values are borrowed for this callback only. Returning zero
   aborts collection; envelope failures still take precedence. */
typedef int (*DmsResearchCollect)(void *context,int replacement,
                                  const char *key,const char *type,
                                  const char *value);
DmsResearchDeltaStatus dms_research_collect_delta(
    FILE *archive,FILE *basis,DmsResearchDeltaInfo *out,
    DmsResearchCollect collect,void *context);

/* Namespace roles are not evidence of membership. First look up the
   actual row in the verified candidate. Reuse the parser's rules. */
typedef enum DmsResearchKeyRole {
    DMS_KEY_EXCLUDED, DMS_KEY_ENTRY, DMS_KEY_ANCHOR,
    DMS_KEY_COLLECTION, DMS_KEY_SCALAR
} DmsResearchKeyRole;
DmsResearchKeyRole dms_research_key_role(const char *key);

/* Internal registered-basis iteration over the envelope's SAME hashed
   stream. The callback consumes the cursor synchronously. next returns
   1 row (borrowed until next), 0 end, -1 malformed. No public admission. */
typedef int (*DmsResearchBasisNext)(void *cursor,const char **key,
                                   const char **type,const char **value);
typedef int (*DmsResearchBasisWalk)(void *context,DmsResearchBasisNext next,void *cursor);
int dms_research_walk_basis(DmsResearchStream *stream,DmsResearchBasisWalk walk,void *context);
/* Exact ordered owner descriptors; a negative index means not an owner leaf. */
int dms_research_owner_index(const char *key);
const char *dms_research_owner_name(unsigned index);

#endif
