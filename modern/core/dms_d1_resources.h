#ifndef DMS_D1_RESOURCES_H
#define DMS_D1_RESOURCES_H

#include "dms_d1_pig.h"

/* Selected save references to independently read DOS Registered PIG metadata. */
int dms_d1_resource_object(const DmsD1PigMetadata *m, const unsigned char p[264]);
int dms_d1_resource_wall(const DmsD1PigMetadata *m, const unsigned char p[24]);

#endif
