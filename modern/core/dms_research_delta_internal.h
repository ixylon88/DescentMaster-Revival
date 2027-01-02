#ifndef DMS_RESEARCH_DELTA_INTERNAL_H
#define DMS_RESEARCH_DELTA_INTERNAL_H

#include "dms_research_delta.h"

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

#endif
